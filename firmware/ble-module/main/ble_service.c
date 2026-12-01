#include "ble_service.h"
#include "sbp_uart_frame.h"

#include <stdbool.h>
#include <string.h>

#include "esp_err.h"
#include "esp_log.h"
#include "host/ble_hs.h"
#include "host/ble_att.h"
#include "host/ble_uuid.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "store/config/ble_store_config.h"
#include "nvs_flash.h"
#include "os/os_mbuf.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

/* ESP-IDF NimBLE examples expose this helper as a library function. */
void ble_store_config_init(void);

static const char *TAG = "sbp_ble_module";
static uint8_t own_addr_type;
static uint16_t telemetry_handle;
static uint16_t active_conn_handle = BLE_HS_CONN_HANDLE_NONE;
static bool notify_requested;
static bool notify_encrypted;
static bool notify_ready;
static portMUX_TYPE telemetry_mux = portMUX_INITIALIZER_UNLOCKED;
#define SBP_BLE_TELEMETRY_EMPTY_JSON "{\"v\":1,\"n\":0,\"bv\":null,\"vv\":false,\"ba\":null,\"av\":false,\"tc\":null,\"tv\":false,\"e\":0,\"s\":0,\"vc\":0,\"pe\":false}"
static char telemetry_json[SBP_UART_FRAME_MAX_PAYLOAD + 1U] =
    SBP_BLE_TELEMETRY_EMPTY_JSON;

static const ble_uuid128_t service_uuid =
    BLE_UUID128_INIT(0x9a,0x70,0x11,0x01,0x62,0x9b,0x4d,0x83,
                     0x9a,0x2c,0x11,0x22,0x33,0x44,0x55,0x66);
static const ble_uuid128_t telemetry_uuid =
    BLE_UUID128_INIT(0x9a,0x70,0x11,0x02,0x62,0x9b,0x4d,0x83,
                     0x9a,0x2c,0x11,0x22,0x33,0x44,0x55,0x66);

static int telemetry_access(uint16_t conn, uint16_t attr,
                            struct ble_gatt_access_ctxt *ctxt, void *arg) {
    (void)conn;
    (void)arg;
    if (ctxt->op != BLE_GATT_ACCESS_OP_READ_CHR || attr != telemetry_handle)
        return BLE_ATT_ERR_READ_NOT_PERMITTED;
    char snapshot[sizeof(telemetry_json)];
    portENTER_CRITICAL(&telemetry_mux);
    memcpy(snapshot, telemetry_json, sizeof(snapshot));
    portEXIT_CRITICAL(&telemetry_mux);
    snapshot[sizeof(snapshot) - 1U] = '\0';
    return os_mbuf_append(ctxt->om, snapshot, strlen(snapshot)) == 0 ?
        0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

static const struct ble_gatt_svc_def services[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &service_uuid.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = &telemetry_uuid.u,
                .access_cb = telemetry_access,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_READ_ENC |
                         BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &telemetry_handle
            },
            { 0 }
        }
    },
    { 0 }
};

static void notify_telemetry_if_ready(size_t value_length) {
    uint16_t conn_handle;
    bool ready;
    portENTER_CRITICAL(&telemetry_mux);
    conn_handle = active_conn_handle;
    ready = notify_ready;
    portEXIT_CRITICAL(&telemetry_mux);

    if (telemetry_handle == 0U || !ready ||
        conn_handle == BLE_HS_CONN_HANDLE_NONE) return;

    const uint16_t mtu = ble_att_mtu(conn_handle);
    if ((size_t)mtu < value_length + 3U) {
        ESP_LOGD(TAG, "skip telemetry notification: ATT MTU %u is below required %u",
                 (unsigned int)mtu, (unsigned int)(value_length + 3U));
        return;
    }
    const int rc = ble_gatts_chr_updated(telemetry_handle);
    if (rc != 0) ESP_LOGW(TAG, "telemetry notification failed: %d", rc);
}

static int gap_event(struct ble_gap_event *event, void *arg);

static void advertise(void) {
    struct ble_hs_adv_fields fields;
    memset(&fields, 0, sizeof(fields));
    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    const char *name = ble_svc_gap_device_name();
    fields.name = (uint8_t *)name;
    fields.name_len = (uint8_t)strlen(name);
    fields.name_is_complete = 1;
    int rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0) {
        ESP_LOGE(TAG, "advertising fields failed: %d", rc);
        return;
    }
    struct ble_gap_adv_params params;
    memset(&params, 0, sizeof(params));
    params.conn_mode = BLE_GAP_CONN_MODE_UND;
    params.disc_mode = BLE_GAP_DISC_MODE_GEN;
    rc = ble_gap_adv_start(own_addr_type, NULL, BLE_HS_FOREVER,
                           &params, gap_event, NULL);
    if (rc != 0) ESP_LOGE(TAG, "advertising start failed: %d", rc);
}

static int gap_event(struct ble_gap_event *event, void *arg) {
    (void)arg;
    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status == 0) {
            portENTER_CRITICAL(&telemetry_mux);
            active_conn_handle = event->connect.conn_handle;
            notify_ready = false;
            portEXIT_CRITICAL(&telemetry_mux);
            notify_requested = false;
            notify_encrypted = false;
            (void)ble_gap_security_initiate(event->connect.conn_handle);
        } else {
            advertise();
        }
        return 0;
    case BLE_GAP_EVENT_DISCONNECT:
        portENTER_CRITICAL(&telemetry_mux);
        active_conn_handle = BLE_HS_CONN_HANDLE_NONE;
        notify_ready = false;
        portEXIT_CRITICAL(&telemetry_mux);
        notify_requested = false;
        notify_encrypted = false;
        advertise();
        return 0;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (event->subscribe.attr_handle == telemetry_handle) {
            notify_requested = event->subscribe.cur_notify != 0;
            struct ble_gap_conn_desc desc;
            notify_encrypted = notify_requested &&
                ble_gap_conn_find(event->subscribe.conn_handle, &desc) == 0 &&
                desc.sec_state.encrypted;
            portENTER_CRITICAL(&telemetry_mux);
            notify_ready = notify_encrypted;
            portEXIT_CRITICAL(&telemetry_mux);
            if (notify_requested && !notify_encrypted)
                (void)ble_gap_security_initiate(event->subscribe.conn_handle);
        }
        return 0;
    case BLE_GAP_EVENT_ENC_CHANGE:
        notify_encrypted = false;
        if (event->enc_change.status == 0) {
            struct ble_gap_conn_desc desc;
            notify_encrypted = notify_requested &&
                ble_gap_conn_find(event->enc_change.conn_handle, &desc) == 0 &&
                desc.sec_state.encrypted;
        }
        portENTER_CRITICAL(&telemetry_mux);
        notify_ready = notify_encrypted;
        portEXIT_CRITICAL(&telemetry_mux);
        return 0;
    case BLE_GAP_EVENT_ADV_COMPLETE:
        advertise();
        return 0;
    default:
        return 0;
    }
}

static void on_sync(void) {
    int rc = ble_hs_id_infer_auto(0, &own_addr_type);
    if (rc == 0) advertise();
    else ESP_LOGE(TAG, "BLE address setup failed: %d", rc);
}

static void on_reset(int reason) {
    ESP_LOGE(TAG, "NimBLE reset: %d", reason);
}

static void host_task(void *arg) {
    (void)arg;
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void sbp_ble_module_start(void) {
    /* Bonding keys must survive reboot; never erase NVS automatically here. */
    ESP_ERROR_CHECK(nvs_flash_init());
    ble_att_set_preferred_mtu(128);
    ESP_ERROR_CHECK(nimble_port_init());
    ble_hs_cfg.reset_cb = on_reset;
    ble_hs_cfg.sync_cb = on_sync;
    /* Just Works bonding encrypts the link but does not provide MITM identity.
       Production pairing requires an approved out-of-band/device-identity flow. */
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
    ble_store_config_init();
    ble_hs_cfg.sm_bonding = 1;
    ble_hs_cfg.sm_sc = 1;
    ble_hs_cfg.sm_mitm = 0;
    ble_hs_cfg.sm_io_cap = BLE_HS_IO_NO_INPUT_OUTPUT;
    ble_hs_cfg.sm_our_key_dist |= BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_their_key_dist |= BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ESP_ERROR_CHECK(ble_svc_gap_device_name_set("SBP-BLE"));
    ble_svc_gap_init();
    ble_svc_gatt_init();
    ESP_ERROR_CHECK(ble_gatts_count_cfg(services));
    ESP_ERROR_CHECK(ble_gatts_add_svcs(services));
    nimble_port_freertos_init(host_task);
}

bool sbp_ble_module_publish(const uint8_t *json, size_t length) {
    if (json == NULL || length == 0U || length > 120U ||
        json[0] != (uint8_t)'{' || json[length - 1U] != (uint8_t)'}') return false;
    for (size_t i = 0U; i < length; ++i) {
        if (json[i] == 0U) return false;
    }
    portENTER_CRITICAL(&telemetry_mux);
    memcpy(telemetry_json, json, length);
    telemetry_json[length] = '\0';
    portEXIT_CRITICAL(&telemetry_mux);
    notify_telemetry_if_ready(length);
    return true;
}

void sbp_ble_module_clear_telemetry(void) {
    const size_t length = sizeof(SBP_BLE_TELEMETRY_EMPTY_JSON) - 1U;
    portENTER_CRITICAL(&telemetry_mux);
    memcpy(telemetry_json, SBP_BLE_TELEMETRY_EMPTY_JSON, length + 1U);
    portEXIT_CRITICAL(&telemetry_mux);
    notify_telemetry_if_ready(length);
}
