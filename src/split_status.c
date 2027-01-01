/* SPDX-License-Identifier: MIT */
#include <string.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/sys/byteorder.h>
#include <pandakb/activity_sync.h>
#include <pandakb/factory.h>
#include <pandakb/split_status.h>
#include <pandakb/theme.h>
#include <zmk/activity.h>
#include <zmk/event_manager.h>

/* One clock message (tag, phase, input age, theme and modifiers), and
 * a layer message (index, padded display name) on change. Both fit ATT MTU 23.
 * The Panda UUID prevents old six-part key previews being parsed as layers. */
/* During inspection the central echoes only the left half's raw contact
 * masks. This confirms the path from the keys through the split transport.
 * 17 bytes fit the default 20-byte ATT payload. */
#define TEST_TAG 0xfe
#define TEST_SIZE 17
#define CLOCK_TAG 0xff
#define LEGACY_CLOCK_SIZE 7
#define CLOCK_SIZE 9
#define LAYER_SIZE (1 + SV_LAYER_CHARS)
#define DISCONNECT_GRACE_MS 5000
#define ACTIVE_SYNC_MS 1000
#define IDLE_SYNC_MS 10000
#define SV_UUID(id) BT_UUID_128_ENCODE(id, 0xa762, 0x4b52, 0xa5ca, 0x53494c414b4b)
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL) || IS_ENABLED(CONFIG_PANDAKB_DH06)
static struct bt_uuid_128 display_uuid = BT_UUID_INIT_128(SV_UUID(0x69560004));
#endif
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL) || !IS_ENABLED(CONFIG_PANDAKB_DH06)
static struct bt_uuid_128 activity_uuid = BT_UUID_INIT_128(SV_UUID(0x69560005));
#endif
static struct k_spinlock lock;

#if !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/split/bluetooth/peripheral.h>

static struct bt_uuid_128 service_uuid = BT_UUID_INIT_128(SV_UUID(0x69560001));
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
#define RX_UUID (&display_uuid.uuid)
static struct sv_layer received;
static bool layer_valid;
static uint16_t central_phase;
static uint8_t central_theme = SV_THEME_DEFAULT;
static uint8_t central_mods;
#else
#define RX_UUID (&activity_uuid.uuid)
#endif
static int64_t central_idle_at, sleep_blocked_until;
static uint32_t central_idle_ms;
static bool central_connected, central_idle_valid;

uint32_t sv_adjust_idle_ms(uint32_t local_idle_ms) {
    const k_spinlock_key_t key = k_spin_lock(&lock);
    if (central_idle_valid) {
        const int64_t elapsed = k_uptime_get() - central_idle_at;
        local_idle_ms = (uint32_t)MIN((int64_t)local_idle_ms, central_idle_ms + elapsed);
    }
    k_spin_unlock(&lock, key);
    return local_idle_ms;
}

bool sv_can_deep_sleep(void) {
    const k_spinlock_key_t key = k_spin_lock(&lock);
    const bool allowed = !central_connected && k_uptime_get() >= sleep_blocked_until;
    k_spin_unlock(&lock, key);
    /* sv_adjust_idle_ms also honors the last good clock through a dropout. */
    return allowed && !zmk_split_bt_peripheral_is_connected();
}

#if IS_ENABLED(CONFIG_PANDAKB_DH06)
uint16_t sv_split_display(int64_t now, struct sv_layer *layer, uint8_t *theme, uint8_t *mods) {
    const k_spinlock_key_t key = k_spin_lock(&lock);
    const bool synced = central_connected && central_idle_valid;
    const uint16_t phase = synced ? sv_phase(central_phase, MAX(0, now - central_idle_at))
                                  : sv_phase(0, now);
    *theme = central_theme;
    *mods = central_connected ? central_mods : 0;
    if (layer_valid && central_connected) {
        *layer = received;
    } else {
        *layer = (struct sv_layer){.name = DT_PROP(DT_CHILD(DT_PATH(keymap), base), display_name)};
    }
    k_spin_unlock(&lock, key);
    return phase;
}
#endif

static ssize_t receive_status(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                              const void *buf, uint16_t len, uint16_t offset, uint8_t flags) {
    ARG_UNUSED(conn);
    ARG_UNUSED(attr);
    ARG_UNUSED(flags);
    if (offset) return BT_GATT_ERR(BT_ATT_ERR_INVALID_OFFSET);
    const uint8_t *packet = buf;
    if (len == TEST_SIZE && packet[0] == TEST_TAG) {
        const struct sv_factory_view view = {
            .down = sys_get_le32(packet + 5), .seen = sys_get_le32(packet + 9),
            .flash = sys_get_le32(packet + 13),
        };
        const k_spinlock_key_t key = k_spin_lock(&lock);
        central_idle_at = k_uptime_get();
        central_idle_ms = sys_get_le32(packet + 1);
        central_idle_valid = true;
        k_spin_unlock(&lock, key);
        sv_factory_follow(&view);
        if (sys_get_le32(packet + 1) < CONFIG_ZMK_IDLE_TIMEOUT &&
            zmk_activity_get_state() != ZMK_ACTIVITY_ACTIVE) sv_check_activity();
        return len;
    }
    if ((len == CLOCK_SIZE || len == LEGACY_CLOCK_SIZE) && packet[0] == CLOCK_TAG) {
        const k_spinlock_key_t key = k_spin_lock(&lock);
        central_idle_at = k_uptime_get();
        central_idle_ms = sys_get_le32(packet + 3);
        central_idle_valid = true;
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
        central_phase = sys_get_le16(packet + 1) % SV_LOOP_MS;
        bool screen_update = false;
        if (len == CLOCK_SIZE && packet[7] < SV_THEME_COUNT) {
            screen_update = central_theme != packet[7] || central_mods != packet[8];
            central_theme = packet[7];
            central_mods = packet[8];
        }
#endif
        k_spin_unlock(&lock, key);
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
        sv_factory_follow(NULL);
        if (screen_update) sv_screen_changed();
#endif
        if (sys_get_le32(packet + 3) < CONFIG_ZMK_IDLE_TIMEOUT &&
            zmk_activity_get_state() != ZMK_ACTIVITY_ACTIVE) {
            sv_check_activity();
        }
        return len;
    }
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
    if (len == LAYER_SIZE && packet[0] != CLOCK_TAG) {
        const k_spinlock_key_t key = k_spin_lock(&lock);
        received.index = packet[0];
        memcpy(received.name, packet + 1, SV_LAYER_CHARS);
        received.name[SV_LAYER_CHARS] = 0;
        layer_valid = true;
        k_spin_unlock(&lock, key);
        sv_screen_changed();
        return len;
    }
#endif
    return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
}

BT_GATT_SERVICE_DEFINE(sv_status_service,
    BT_GATT_PRIMARY_SERVICE(&service_uuid.uuid),
    BT_GATT_CHARACTERISTIC(RX_UUID, BT_GATT_CHRC_WRITE_WITHOUT_RESP,
                           BT_GATT_PERM_WRITE_ENCRYPT, NULL, receive_status, NULL));

static int link_changed(const zmk_event_t *event) {
    const struct zmk_split_peripheral_status_changed *status =
        as_zmk_split_peripheral_status_changed(event);
    if (status) {
        const k_spinlock_key_t key = k_spin_lock(&lock);
        central_connected = status->connected;
        if (!status->connected) {
            sleep_blocked_until = k_uptime_get() + DISCONNECT_GRACE_MS;
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
            layer_valid = false;
#endif
        }
        k_spin_unlock(&lock, key);
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
        if (!status->connected) sv_factory_follow(NULL);
        sv_screen_changed();
#endif
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(silakka_link, link_changed);
ZMK_SUBSCRIPTION(silakka_link, zmk_split_peripheral_status_changed);

#else
#include <zmk/keymap.h>
#include <zmk/hid.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#if IS_ENABLED(CONFIG_ZMK_STUDIO)
#include <zmk/studio/rpc.h>
#endif

static struct bt_conn *peer;
static struct bt_gatt_discover_params discovery;
static bool discovering, discovery_done, activity_only;
static uint16_t status_handle;
static int64_t status_sent, peer_ready_after, test_sent;
static struct sv_factory_view last_test;
static uint8_t last_theme, last_mods;
static bool layer_valid, last_active;
static uint8_t last_layer[LAYER_SIZE];
K_SEM_DEFINE(changed, 0, 1);

uint32_t sv_adjust_idle_ms(uint32_t local_idle_ms) { return local_idle_ms; }
bool sv_can_deep_sleep(void) { return true; }

void sv_theme_notify(void) {
    k_sem_give(&changed);
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
    sv_screen_changed();
#endif
}

static int sync_event(const zmk_event_t *event) {
    const struct zmk_keycode_state_changed *keycode = as_zmk_keycode_state_changed(event);
    if (keycode && (sv_theme_get() != SV_EYES || keycode->usage_page != 7 ||
                    keycode->keycode < 0xe0 || keycode->keycode > 0xe7)) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    k_sem_give(&changed);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(silakka_sync, sync_event);
ZMK_SUBSCRIPTION(silakka_sync, zmk_activity_state_changed);
ZMK_SUBSCRIPTION(silakka_sync, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(silakka_sync, zmk_keycode_state_changed);
#if IS_ENABLED(CONFIG_ZMK_STUDIO)
ZMK_SUBSCRIPTION(silakka_sync, zmk_studio_rpc_notification);
#endif

/* Wake discovery after a reconnect, even in the long idle interval. */
static void peer_changed(struct bt_conn *conn, uint8_t reason) {
    ARG_UNUSED(conn);
    ARG_UNUSED(reason);
    k_sem_give(&changed);
}
BT_CONN_CB_DEFINE(sv_link_events) = {
    .connected = peer_changed,
    .disconnected = peer_changed,
};

static uint8_t discovered(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                          struct bt_gatt_discover_params *params) {
    ARG_UNUSED(params);
    const k_spinlock_key_t key = k_spin_lock(&lock);
    if (conn == peer) {
        if (attr) {
            const struct bt_gatt_chrc *chrc = attr->user_data;
            status_handle = chrc->value_handle;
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
    k_sem_give(&changed);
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
    status_handle = 0;
    k_spin_unlock(&lock, key);
    test_sent = 0;
    if (old) {
        sv_factory_unlink();
        if (cancel_pending) {
            bt_gatt_cancel(old, &discovery);
        }
        bt_conn_unref(old);
    }
    layer_valid = false;
    status_sent = 0;
    /* Let ZMK establish the mandatory split service before optional UI discovery. */
    peer_ready_after = k_uptime_get() + 1500;
}

static uint16_t get_handle(bool *status_only) {
    const k_spinlock_key_t key = k_spin_lock(&lock);
    const uint16_t handle = status_handle;
    *status_only = activity_only;
    const bool start = peer && !discovery_done && !discovering;
    if (start) {
        discovering = true;
    }
    k_spin_unlock(&lock, key);

    if (start) {
        discovery = (struct bt_gatt_discover_params){
            .uuid = *status_only ? &activity_uuid.uuid : &display_uuid.uuid,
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
    if (peer && k_uptime_get() < peer_ready_after) return 150;
    bool status_only;
    const uint16_t handle = get_handle(&status_only);
    if (!handle) return peer ? 125 : 500;

    const int64_t now = k_uptime_get();
    struct sv_factory_view view;
    if (!status_only && sv_factory_snapshot(true, &view)) {
        /* Poll only during the test. Send on changes and a periodic refresh,
         * so a missed write cannot permanently hide a short tap or release. */
        if (!test_sent || now - test_sent >= 750 || view.down != last_test.down ||
            view.seen != last_test.seen || view.flash != last_test.flash) {
            uint8_t packet[TEST_SIZE] = {TEST_TAG};
            sys_put_le32(sv_local_idle_ms(), packet + 1);
            sys_put_le32(view.down, packet + 5);
            sys_put_le32(view.seen, packet + 9);
            sys_put_le32(view.flash, packet + 13);
            if (bt_gatt_write_without_response(peer, handle, packet, sizeof(packet), false)) return 50;
            last_test = view;
            test_sent = now;
        }
        return 40;
    }
    if (test_sent) {
        test_sent = status_sent = 0;
        layer_valid = false;
    }
    const bool active = zmk_activity_get_state() == ZMK_ACTIVITY_ACTIVE;
    const int period = active ? ACTIVE_SYNC_MS : IDLE_SYNC_MS;
    const uint8_t theme = sv_theme_get();
    const uint8_t mods = theme == SV_EYES ? zmk_hid_get_explicit_mods() : 0;
    if (!status_sent || active != last_active || theme != last_theme || mods != last_mods || now - status_sent >= period) {
        uint8_t clock[CLOCK_SIZE] = {CLOCK_TAG};
        sys_put_le16(sv_phase(0, now), clock + 1);
        sys_put_le32(sv_local_idle_ms(), clock + 3);
        clock[7] = theme;
        clock[8] = mods;
        if (bt_gatt_write_without_response(peer, handle, clock, sizeof(clock), false)) return 100;
        status_sent = now;
        last_active = active;
        last_theme = theme;
        last_mods = mods;
    }
    if (!status_only) {
        uint8_t layer[LAYER_SIZE] = {zmk_keymap_highest_layer_active()};
        const uint8_t id = zmk_keymap_layer_index_to_id(layer[0]);
        const char *name = id == ZMK_KEYMAP_LAYER_ID_INVAL ? NULL : zmk_keymap_layer_name(id);
        if (name) memcpy(layer + 1, name, strnlen(name, SV_LAYER_CHARS));
        if (!layer_valid || memcmp(layer, last_layer, sizeof(layer))) {
            if (bt_gatt_write_without_response(peer, handle, layer, sizeof(layer), false)) return 50;
            memcpy(last_layer, layer, sizeof(layer));
            layer_valid = true;
        }
    }
    return MAX(1, period - (int)(now - status_sent));
}

static void status_thread(void *unused1, void *unused2, void *unused3) {
    ARG_UNUSED(unused1);
    ARG_UNUSED(unused2);
    ARG_UNUSED(unused3);
    while (true) {
        int wait_ms = transmit();
        k_sem_take(&changed, K_MSEC(wait_ms));
    }
}

K_THREAD_DEFINE(sv_status_link, 2304, status_thread, NULL, NULL, NULL,
                K_PRIO_PREEMPT(10), 0, 250);
#endif
