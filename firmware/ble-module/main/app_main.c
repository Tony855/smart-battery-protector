#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ble_service.h"
#include "sbp_uart_frame.h"

#ifndef CONFIG_SBP_LINK_UART_NUM
#define CONFIG_SBP_LINK_UART_NUM 1
#endif
#ifndef CONFIG_SBP_LINK_UART_TX_GPIO
#define CONFIG_SBP_LINK_UART_TX_GPIO 4
#endif
#ifndef CONFIG_SBP_LINK_UART_RX_GPIO
#define CONFIG_SBP_LINK_UART_RX_GPIO 5
#endif
#ifndef CONFIG_SBP_LINK_UART_BAUD
#define CONFIG_SBP_LINK_UART_BAUD 115200
#endif

static const char *TAG = "sbp_ble_link";
static sbp_uart_frame_decoder_t decoder;
static TickType_t last_uart_rx_tick;
static TickType_t last_valid_frame_tick;
static bool uart_rx_seen;
static bool telemetry_seen;
static bool have_sequence;
static uint16_t last_sequence;

static void on_frame(uint8_t type, uint16_t sequence,
                     const uint8_t *payload, size_t length, void *context) {
    (void)context;
    if (type != SBP_UART_FRAME_TYPE_TELEMETRY) return;
    if (have_sequence && !sbp_uart_sequence_is_newer(sequence, last_sequence)) {
        ESP_LOGW(TAG, "discard duplicate or out-of-order telemetry sequence=%u",
                 (unsigned int)sequence);
        return;
    }
    if (!sbp_ble_module_publish(payload, length)) {
        ESP_LOGW(TAG, "discard invalid or oversized controller telemetry frame seq=%u bytes=%u",
                 (unsigned int)sequence, (unsigned int)length);
        return;
    }
    last_sequence = sequence;
    have_sequence = true;
    last_valid_frame_tick = xTaskGetTickCount();
    telemetry_seen = true;
    ESP_LOGD(TAG, "controller telemetry frame accepted seq=%u bytes=%u",
             (unsigned int)sequence, (unsigned int)length);
}

static void uart_reader_task(void *arg) {
    (void)arg;
    uint8_t buffer[64];
    for (;;) {
        const int count = uart_read_bytes((uart_port_t)CONFIG_SBP_LINK_UART_NUM,
                                          buffer, sizeof(buffer),
                                          pdMS_TO_TICKS(250));
        const TickType_t rx_now = xTaskGetTickCount();
        if (sbp_uart_partial_frame_expired(
                uart_rx_seen, decoder.used != 0U, (uint32_t)rx_now,
                (uint32_t)last_uart_rx_tick,
                (uint32_t)pdMS_TO_TICKS(500U))) {
            /* Drop stale partial frames rather than consuming the next packet. */
            sbp_uart_frame_decoder_init(&decoder);
            uart_rx_seen = false;
        }
        if (count > 0) {
            sbp_uart_frame_decoder_feed(&decoder, buffer, (size_t)count,
                                        on_frame, NULL);
            last_uart_rx_tick = rx_now;
            uart_rx_seen = true;
        }

        const TickType_t now = xTaskGetTickCount();
        if (telemetry_seen &&
            (now - last_valid_frame_tick) > pdMS_TO_TICKS(2000U)) {
            /* Never expose an old battery reading as if it were current. */
            sbp_ble_module_clear_telemetry();
            telemetry_seen = false;
            have_sequence = false;
            ESP_LOGW(TAG, "controller telemetry timed out; publishing invalid sentinel");
        }
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "SBP independent BLE module booting; telemetry bridge only");
    sbp_uart_frame_decoder_init(&decoder);
    const uart_config_t uart_config = {
        .baud_rate = CONFIG_SBP_LINK_UART_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT
    };
    ESP_ERROR_CHECK(uart_driver_install((uart_port_t)CONFIG_SBP_LINK_UART_NUM,
                                        1024, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config((uart_port_t)CONFIG_SBP_LINK_UART_NUM,
                                      &uart_config));
    ESP_ERROR_CHECK(uart_set_pin((uart_port_t)CONFIG_SBP_LINK_UART_NUM,
                                 CONFIG_SBP_LINK_UART_TX_GPIO,
                                 CONFIG_SBP_LINK_UART_RX_GPIO,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    sbp_ble_module_start();
    BaseType_t created = xTaskCreate(uart_reader_task, "sbp_uart_rx", 3072,
                                     NULL, 8, NULL);
    if (created != pdPASS) {
        ESP_LOGE(TAG, "UART reader task creation failed; BLE remains without telemetry");
    }
}
