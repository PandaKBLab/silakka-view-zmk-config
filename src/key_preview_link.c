/* SPDX-License-Identifier: MIT */
#include <string.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/sys/byteorder.h>
#include <pandakb/activity_sync.h>
#include <pandakb/key_preview.h>
#include <zmk/event_manager.h>

#define PACKET_SIZE 20
#define PAYLOAD_SIZE (PACKET_SIZE - 2)
#define STATUS_PACKET UINT8_MAX
#define STATUS_VERSION 1

/* Preserve the prefix read by build 21. Byte 0 was unused on status packets. */
struct status_payload {
    uint8_t battery[2];
    uint8_t endpoint;
    uint8_t profile;
    uint8_t modifiers;
    uint8_t locks;
    uint8_t linked;
    uint8_t right_presses;
};
BUILD_ASSERT(sizeof(struct status_payload) == 8);
/* Older senders zero these spare bytes and older receivers ignore them. */
#define STATUS_IDLE_OFFSET (2 + sizeof(struct status_payload))
#define STATUS_IDLE_MARKER 0xa5
BUILD_ASSERT(STATUS_IDLE_OFFSET + 1 + sizeof(uint32_t) <= PACKET_SIZE);
#define STATUS_FRESH_MS 3000
#define DISCONNECT_GRACE_MS 5000
#define PACKET_COUNT (sizeof(struct sv_key_preview) / PAYLOAD_SIZE)
BUILD_ASSERT(PACKET_COUNT == 6 && sizeof(struct sv_key_preview) % PAYLOAD_SIZE == 0);

#define SV_PREVIEW_UUID(id) BT_UUID_128_ENCODE(id, 0xa762, 0x4b52, 0xa5ca, 0x53494c414b4b)

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL) || IS_ENABLED(CONFIG_PANDAKB_DH06)
static struct bt_uuid_128 keys_uuid = BT_UUID_INIT_128(SV_PREVIEW_UUID(0x69560002));
#endif
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL) || !IS_ENABLED(CONFIG_PANDAKB_DH06)
static struct bt_uuid_128 activity_uuid = BT_UUID_INIT_128(SV_PREVIEW_UUID(0x69560003));
#endif

#if !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)

#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/split/bluetooth/peripheral.h>

static struct bt_uuid_128 service_uuid = BT_UUID_INIT_128(SV_PREVIEW_UUID(0x69560001));
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
#define PREVIEW_RX_UUID (&keys_uuid.uuid)
#else
#define PREVIEW_RX_UUID (&activity_uuid.uuid)
#endif

static struct k_spinlock lock;
static int64_t central_idle_at;
static int64_t sleep_blocked_until;
static uint32_t central_idle_ms;
static bool central_connected, central_idle_valid;
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
static struct sv_key_preview incoming, received;
static uint8_t generation, next;
static int64_t received_at, status_at;
static bool received_valid;
static struct sv_preview_feedback received_feedback;
static bool status_valid;
#endif

uint32_t sv_adjust_idle_ms(uint32_t local_idle_ms) {
    const k_spinlock_key_t key = k_spin_lock(&lock);
    const int64_t elapsed = k_uptime_get() - central_idle_at;
    if (central_idle_valid && elapsed < STATUS_FRESH_MS) {
        local_idle_ms = (uint32_t)MIN((int64_t)local_idle_ms, central_idle_ms + elapsed);
    }
    k_spin_unlock(&lock, key);
    return local_idle_ms;
}

bool sv_can_deep_sleep(void) {
    const k_spinlock_key_t key = k_spin_lock(&lock);
    const int64_t now = k_uptime_get();
    bool allowed = !central_connected && now >= sleep_blocked_until;
#if IS_ENABLED(CONFIG_ZMK_SLEEP)
    /* A dropout just after right-hand input must not trigger an immediate sleep. */
    if (central_idle_valid &&
        central_idle_ms + (now - central_idle_at) < CONFIG_ZMK_IDLE_SLEEP_TIMEOUT) {
        allowed = false;
    }
#endif
    k_spin_unlock(&lock, key);
    /* A connection callback can run before the status listener sees the event. */
    return allowed && !zmk_split_bt_peripheral_is_connected();
}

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
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
    bool updated = false;
#endif
    const k_spinlock_key_t key = k_spin_lock(&lock);
    if (index == STATUS_PACKET) {
        const int64_t now = k_uptime_get();
        if (packet[0] == STATUS_VERSION && packet[STATUS_IDLE_OFFSET] == STATUS_IDLE_MARKER) {
            central_idle_at = now;
            central_idle_ms = sys_get_le32(packet + STATUS_IDLE_OFFSET + 1);
            central_idle_valid = true;
        }
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
        status_at = now;
        struct status_payload status;
        memcpy(&status, packet + 2, sizeof(status));
        const struct sv_preview_feedback feedback = {
            .modifiers = status.modifiers,
            .locks = status.locks,
            .right_presses = status.right_presses,
            .has_right_presses = packet[0] == STATUS_VERSION,
        };
        updated = !status_valid || received_feedback.modifiers != feedback.modifiers ||
                  received_feedback.locks != feedback.locks ||
                  received_feedback.right_presses != feedback.right_presses ||
                  received_feedback.has_right_presses != feedback.has_right_presses;
        received_feedback = feedback;
        status_valid = true;
#endif
    }
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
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
#endif
    k_spin_unlock(&lock, key);
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
    if (updated) {
        sv_preview_wake_display();
    }
#endif
    return len;
}

BT_GATT_SERVICE_DEFINE(sv_preview_service,
    BT_GATT_PRIMARY_SERVICE(&service_uuid.uuid),
    BT_GATT_CHARACTERISTIC(PREVIEW_RX_UUID, BT_GATT_CHRC_WRITE_WITHOUT_RESP,
                           BT_GATT_PERM_WRITE_ENCRYPT, NULL, receive_keys, NULL));

#if IS_ENABLED(CONFIG_PANDAKB_DH06)
bool sv_preview_receive(struct sv_key_preview *preview) {
    const k_spinlock_key_t key = k_spin_lock(&lock);
    const bool ready = received_valid && k_uptime_get() - received_at < 3000;
    if (ready) {
        *preview = received;
    }
    k_spin_unlock(&lock, key);
    return ready;
}

bool sv_preview_receive_feedback(struct sv_preview_feedback *feedback) {
    const k_spinlock_key_t key = k_spin_lock(&lock);
    const bool ready = status_valid && k_uptime_get() - status_at < STATUS_FRESH_MS;
    if (ready) {
        *feedback = received_feedback;
    }
    k_spin_unlock(&lock, key);
    return ready;
}

#endif

static int preview_link_changed(const zmk_event_t *event) {
    const struct zmk_split_peripheral_status_changed *status =
        as_zmk_split_peripheral_status_changed(event);
    if (status) {
        const k_spinlock_key_t key = k_spin_lock(&lock);
        central_connected = status->connected;
        if (!status->connected) {
            sleep_blocked_until = k_uptime_get() + DISCONNECT_GRACE_MS;
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
            received_valid = false;
            status_valid = false;
            next = PACKET_COUNT;
#endif
        }
        k_spin_unlock(&lock, key);
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
        if (!status->connected) {
            sv_preview_wake_display();
        }
#endif
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(silakka_preview_link, preview_link_changed);
ZMK_SUBSCRIPTION(silakka_preview_link, zmk_split_peripheral_status_changed);

#else

#include <zmk/battery.h>
#include <zmk/endpoints.h>
#include <zmk/hid.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/position_state_changed.h>
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
#include <zmk/hid_indicators.h>
#endif
#if IS_ENABLED(CONFIG_ZMK_STUDIO)
#include <zmk/studio/rpc.h>
#endif

static struct bt_conn *peer;
static struct bt_gatt_discover_params discovery;
static struct k_spinlock lock;
static bool discovering, discovery_done, activity_only;
static uint16_t keys_handle;
static struct sv_key_preview outgoing, previous;
static uint8_t generation, next = PACKET_COUNT;
static bool previous_valid;
static int64_t last_sent, status_sent, preview_checked;
static struct status_payload previous_status;
static atomic_t right_presses, labels_dirty;
K_SEM_DEFINE(preview_changed, 0, 1);

uint32_t sv_adjust_idle_ms(uint32_t local_idle_ms) { return local_idle_ms; }

bool sv_can_deep_sleep(void) { return true; }

void sv_preview_central_status(struct sv_display_status *status) {
    const struct zmk_endpoint_instance endpoint = zmk_endpoint_get_selected();
    const uint8_t mods = zmk_hid_get_keyboard_report()->body.modifiers;
    uint8_t local_battery = UINT8_MAX;
#if IS_ENABLED(CONFIG_ZMK_BATTERY_REPORTING)
    local_battery = zmk_battery_state_of_charge();
#endif
    *status = (struct sv_display_status){
        .endpoint = endpoint.transport == ZMK_TRANSPORT_USB ? SV_ENDPOINT_USB :
                    endpoint.transport == ZMK_TRANSPORT_BLE ? SV_ENDPOINT_BLE : SV_ENDPOINT_OFF,
        .profile = endpoint.transport == ZMK_TRANSPORT_BLE ? endpoint.ble.profile_index : 0,
        .battery = local_battery,
        .modifiers = (uint8_t)(((mods & 0x11) != 0 ? BIT(0) : 0) |
                               ((mods & 0x22) != 0 ? BIT(1) : 0) |
                               ((mods & 0x44) != 0 ? BIT(2) : 0) |
                               ((mods & 0x88) != 0 ? BIT(3) : 0)),
    };
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
    status->locks = zmk_hid_indicators_get_current_profile();
#endif
}

static int preview_event(const zmk_event_t *event) {
    const struct zmk_position_state_changed *key = as_zmk_position_state_changed(event);
    if (key) {
        if (key->state && key->source == ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL) {
            atomic_inc(&right_presses);
        }
        k_sem_give(&preview_changed);
        return ZMK_EV_EVENT_BUBBLE;
    }
#if IS_ENABLED(CONFIG_ZMK_STUDIO)
    const struct zmk_studio_rpc_notification *studio = as_zmk_studio_rpc_notification(event);
    if (studio && studio->notification.which_subsystem != zmk_studio_Notification_keymap_tag) {
        return ZMK_EV_EVENT_BUBBLE;
    }
#else
    ARG_UNUSED(event);
#endif

    atomic_set(&labels_dirty, 1);
    k_sem_give(&preview_changed);
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
    sv_preview_wake_display();
#endif
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(silakka_preview_sync, preview_event);
ZMK_SUBSCRIPTION(silakka_preview_sync, zmk_position_state_changed);
ZMK_SUBSCRIPTION(silakka_preview_sync, zmk_layer_state_changed);
#if IS_ENABLED(CONFIG_ZMK_STUDIO)
ZMK_SUBSCRIPTION(silakka_preview_sync, zmk_studio_rpc_notification);
#endif

static uint8_t discovered(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                          struct bt_gatt_discover_params *params) {
    ARG_UNUSED(params);
    const k_spinlock_key_t key = k_spin_lock(&lock);
    if (conn == peer) {
        if (attr) {
            const struct bt_gatt_chrc *chrc = attr->user_data;
            keys_handle = chrc->value_handle;
            discovery_done = true;
        } else if (activity_only) {
            discovery_done = true;
        } else {
            /* A displayless peripheral only needs the activity heartbeat. */
            activity_only = true;
        }
        discovering = false;
    }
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
    discovering = false;
    discovery_done = false;
    activity_only = false;
    keys_handle = 0;
    k_spin_unlock(&lock, key);
    if (old) {
        if (cancel_pending) {
            bt_gatt_cancel(old, &discovery);
        }
        bt_conn_unref(old);
    }
    previous_valid = false;
    status_sent = 0;
    next = PACKET_COUNT;
}

static uint16_t get_handle(bool *status_only) {
    const k_spinlock_key_t key = k_spin_lock(&lock);
    const uint16_t handle = keys_handle;
    *status_only = activity_only;
    const bool start = peer && !discovery_done && !discovering;
    if (start) {
        discovering = true;
    }
    k_spin_unlock(&lock, key);

    if (start) {
        discovery = (struct bt_gatt_discover_params){
            .uuid = *status_only ? &activity_uuid.uuid : &keys_uuid.uuid,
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

static int send_feedback(uint16_t handle, int64_t now) {
    struct sv_display_status local;
    sv_preview_central_status(&local);
    const struct status_payload status = {
        .battery = {UINT8_MAX, local.battery},
        .endpoint = local.endpoint,
        .profile = local.profile,
        .modifiers = local.modifiers,
        .locks = local.locks,
        .linked = 1,
        .right_presses = (uint8_t)atomic_get(&right_presses),
    };
    const int64_t elapsed = now - status_sent;
    if (status_sent && elapsed < 1000 && !memcmp(&status, &previous_status, sizeof(status))) {
        return 250;
    }
    /* Keep GATT writes bounded under fast typing. The counter keeps short taps visible. */
    if (status_sent && elapsed < 40) {
        return 40 - (int)elapsed;
    }
    uint8_t packet[PACKET_SIZE] = {STATUS_VERSION, STATUS_PACKET};
    memcpy(packet + 2, &status, sizeof(status));
    packet[STATUS_IDLE_OFFSET] = STATUS_IDLE_MARKER;
    sys_put_le32(sv_local_idle_ms(), packet + STATUS_IDLE_OFFSET + 1);
    const int err = bt_gatt_write_without_response(peer, handle, packet, sizeof(packet), false);
    if (err) {
        return err;
    }
    previous_status = status;
    status_sent = now;
    return 250;
}

static int transmit(void) {
    update_peer();
    bool status_only;
    const uint16_t handle = get_handle(&status_only);
    if (!handle) {
        return 125;
    }

    const int64_t now = k_uptime_get();
    const int wait_ms = send_feedback(handle, now);
    if (wait_ms < 0) {
        return 25;
    }
    if (status_only) {
        return wait_ms;
    }

    if (next == PACKET_COUNT &&
        (atomic_cas(&labels_dirty, 1, 0) || !previous_valid || now - preview_checked >= 250)) {
        preview_checked = now;
        sv_preview_build(&outgoing, false);
        if (!previous_valid || memcmp(&previous, &outgoing, sizeof(outgoing)) ||
            now - last_sent >= 1000) {
            ++generation;
            next = 0;
        }
    }

    /* The activity packet goes first. Key labels retain the six-fragment protocol. */
    while (next < PACKET_COUNT) {
        uint8_t packet[PACKET_SIZE] = {generation, next};
        memcpy(packet + 2, (const uint8_t *)&outgoing + next * PAYLOAD_SIZE, PAYLOAD_SIZE);
        if (bt_gatt_write_without_response(peer, handle, packet, sizeof(packet), false)) {
            return MIN(wait_ms, 12);
        }
        if (++next == PACKET_COUNT) {
            previous = outgoing;
            previous_valid = true;
            last_sent = now;
        }
    }
    return wait_ms;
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
                K_PRIO_PREEMPT(10), 0, 250);

#endif
