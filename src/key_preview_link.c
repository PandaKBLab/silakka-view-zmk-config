/* SPDX-License-Identifier: MIT */
#include <string.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/kernel.h>
#include <pandakb/key_preview.h>
#include <zmk/event_manager.h>

#define PACKET_SIZE 20
#define PAYLOAD_SIZE (PACKET_SIZE - 2)
#define PACKET_COUNT (sizeof(struct sv_key_preview) / PAYLOAD_SIZE)
BUILD_ASSERT(PACKET_COUNT == 6 && sizeof(struct sv_key_preview) % PAYLOAD_SIZE == 0);

static struct bt_uuid_128 keys_uuid = BT_UUID_INIT_128(
    BT_UUID_128_ENCODE(0x69560002, 0xa762, 0x4b52, 0xa5ca, 0x53494c414b4b));

#if !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)

#include <zmk/events/split_peripheral_status_changed.h>

static struct bt_uuid_128 service_uuid = BT_UUID_INIT_128(
    BT_UUID_128_ENCODE(0x69560001, 0xa762, 0x4b52, 0xa5ca, 0x53494c414b4b));

static struct k_spinlock lock;
static struct sv_key_preview incoming, received;
static uint8_t generation, next;
static int64_t received_at;
static bool received_valid;

static ssize_t receive_keys(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                            const void *buf, uint16_t len, uint16_t offset, uint8_t flags) {
    ARG_UNUSED(conn);
    ARG_UNUSED(attr);
    ARG_UNUSED(flags);
    if (offset != 0) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_OFFSET);
    }
    if (len != PACKET_SIZE) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }

    const uint8_t *packet = buf;
    const uint8_t index = packet[1];
    bool updated = false;
    const k_spinlock_key_t key = k_spin_lock(&lock);
    if (index == 0) {
        generation = packet[0];
        next = 0;
    }
    if (index < PACKET_COUNT && index == next && generation == packet[0]) {
        memcpy((uint8_t *)&incoming + index * PAYLOAD_SIZE, packet + 2, PAYLOAD_SIZE);
        if (++next == PACKET_COUNT) {
            updated = !received_valid || memcmp(&received, &incoming, sizeof(incoming)) != 0;
            received = incoming;
            received_at = k_uptime_get();
            received_valid = true;
        }
    }
    k_spin_unlock(&lock, key);
    if (updated) {
        sv_preview_wake_display();
    }
    return len;
}

BT_GATT_SERVICE_DEFINE(sv_preview_service,
    BT_GATT_PRIMARY_SERVICE(&service_uuid.uuid),
    BT_GATT_CHARACTERISTIC(&keys_uuid.uuid, BT_GATT_CHRC_WRITE_WITHOUT_RESP,
                           BT_GATT_PERM_WRITE_ENCRYPT, NULL, receive_keys, NULL));

bool sv_preview_receive(struct sv_key_preview *preview) {
    const k_spinlock_key_t key = k_spin_lock(&lock);
    const bool ready = received_valid && k_uptime_get() - received_at < 3000;
    if (ready) {
        *preview = received;
    }
    k_spin_unlock(&lock, key);
    return ready;
}

static int preview_disconnect(const zmk_event_t *event) {
    const struct zmk_split_peripheral_status_changed *status =
        as_zmk_split_peripheral_status_changed(event);
    if (status && !status->connected) {
        const k_spinlock_key_t key = k_spin_lock(&lock);
        received_valid = false;
        next = PACKET_COUNT;
        k_spin_unlock(&lock, key);
        sv_preview_wake_display();
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(silakka_preview_disconnect, preview_disconnect);
ZMK_SUBSCRIPTION(silakka_preview_disconnect, zmk_split_peripheral_status_changed);

#else

#include <zmk/events/layer_state_changed.h>
#if IS_ENABLED(CONFIG_ZMK_STUDIO)
#include <zmk/studio/rpc.h>
#endif

static struct bt_conn *peer;
static struct bt_gatt_discover_params discovery;
static struct k_spinlock lock;
static bool discovering, discovery_done;
static uint16_t keys_handle;
static struct sv_key_preview outgoing, previous;
static uint8_t generation, next = PACKET_COUNT;
static bool previous_valid;
static int64_t last_sent;
K_SEM_DEFINE(preview_changed, 0, 1);

static int preview_layer_or_studio_event(const zmk_event_t *event) {
#if IS_ENABLED(CONFIG_ZMK_STUDIO)
    const struct zmk_studio_rpc_notification *studio = as_zmk_studio_rpc_notification(event);
    if (studio && studio->notification.which_subsystem != zmk_studio_Notification_keymap_tag) {
        return ZMK_EV_EVENT_BUBBLE;
    }
#else
    ARG_UNUSED(event);
#endif

    k_sem_give(&preview_changed);
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
    sv_preview_wake_display();
#endif
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(silakka_preview_sync, preview_layer_or_studio_event);
ZMK_SUBSCRIPTION(silakka_preview_sync, zmk_layer_state_changed);
#if IS_ENABLED(CONFIG_ZMK_STUDIO)
ZMK_SUBSCRIPTION(silakka_preview_sync, zmk_studio_rpc_notification);
#endif

static uint8_t discovered(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                          struct bt_gatt_discover_params *params) {
    ARG_UNUSED(params);
    const k_spinlock_key_t key = k_spin_lock(&lock);
    if (conn == peer) {
        discovery_done = true;
        if (attr) {
            const struct bt_gatt_chrc *chrc = attr->user_data;
            keys_handle = chrc->value_handle;
        }
    }
    discovering = false;
    k_spin_unlock(&lock, key);
    return BT_GATT_ITER_STOP;
}

static void find_peripheral(struct bt_conn *conn, void *user_data) {
    struct bt_conn **found = user_data;
    struct bt_conn_info info;
    if (!*found && !bt_conn_get_info(conn, &info) &&
        info.state == BT_CONN_STATE_CONNECTED && info.role == BT_CONN_ROLE_CENTRAL &&
        bt_conn_get_security(conn) >= BT_SECURITY_L2) {
        *found = bt_conn_ref(conn);
    }
}

static void update_peer(void) {
    struct bt_conn *found = NULL;
    bt_conn_foreach(BT_CONN_TYPE_LE, find_peripheral, &found);
    if (peer == found) {
        if (found) {
            bt_conn_unref(found);
        }
        return;
    }

    const k_spinlock_key_t key = k_spin_lock(&lock);
    struct bt_conn *old = peer;
    peer = found;
    const bool cancel_pending = discovering;
    discovery_done = false;
    keys_handle = 0;
    k_spin_unlock(&lock, key);
    if (old) {
        if (cancel_pending) {
            bt_gatt_cancel(old, &discovery);
        }
        bt_conn_unref(old);
    }
    previous_valid = false;
    next = PACKET_COUNT;
}

static uint16_t get_handle(void) {
    const k_spinlock_key_t key = k_spin_lock(&lock);
    const uint16_t handle = keys_handle;
    const bool start = peer && !discovery_done && !discovering;
    if (start) {
        discovering = true;
    }
    k_spin_unlock(&lock, key);

    if (start) {
        discovery = (struct bt_gatt_discover_params){
            .uuid = &keys_uuid.uuid,
            .func = discovered,
            .start_handle = BT_ATT_FIRST_ATTRIBUTE_HANDLE,
            .end_handle = BT_ATT_LAST_ATTRIBUTE_HANDLE,
            .type = BT_GATT_DISCOVER_CHARACTERISTIC,
        };
        if (bt_gatt_discover(peer, &discovery)) {
            const k_spinlock_key_t clear_key = k_spin_lock(&lock);
            discovering = false;
            k_spin_unlock(&lock, clear_key);
        }
    }
    return handle;
}

static int transmit(void) {
    update_peer();
    const uint16_t handle = get_handle();
    const int64_t now = k_uptime_get();

    if (handle) {
        if (next == PACKET_COUNT) {
            sv_preview_build(&outgoing, false);
            if (!previous_valid || memcmp(&previous, &outgoing, sizeof(outgoing)) ||
                now - last_sent >= 1000) {
                ++generation;
                next = 0;
            }
        }

        /* Queue a snapshot in one burst. Back off only when ATT cannot accept more. */
        while (next < PACKET_COUNT) {
            uint8_t packet[PACKET_SIZE] = {generation, next};
            memcpy(packet + 2, (const uint8_t *)&outgoing + next * PAYLOAD_SIZE, PAYLOAD_SIZE);
            if (bt_gatt_write_without_response(peer, handle, packet, sizeof(packet), false)) {
                return 12;
            }
            if (++next == PACKET_COUNT) {
                previous = outgoing;
                previous_valid = true;
                last_sent = now;
            }
        }
    }

    return handle ? 250 : 125;
}

static void preview_link_thread(void *unused1, void *unused2, void *unused3) {
    ARG_UNUSED(unused1);
    ARG_UNUSED(unused2);
    ARG_UNUSED(unused3);

    while (true) {
        const int wait_ms = transmit();
        k_sem_take(&preview_changed, K_MSEC(wait_ms));
    }
}

K_THREAD_DEFINE(sv_preview_link, 2304, preview_link_thread, NULL, NULL, NULL,
                K_PRIO_PREEMPT(8), 0, 250);

#endif
