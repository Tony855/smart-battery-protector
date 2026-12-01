#ifndef SBP_UART_FRAME_H
#define SBP_UART_FRAME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SBP_UART_FRAME_MAX_PAYLOAD 256U
#define SBP_UART_FRAME_OVERHEAD 10U
#define SBP_UART_FRAME_MAX_SIZE (SBP_UART_FRAME_MAX_PAYLOAD + SBP_UART_FRAME_OVERHEAD)
#define SBP_UART_FRAME_VERSION 1U
#define SBP_UART_FRAME_TYPE_TELEMETRY 1U

typedef struct {
    uint8_t bytes[SBP_UART_FRAME_MAX_SIZE];
    size_t used;
    size_t expected;
} sbp_uart_frame_decoder_t;

typedef void (*sbp_uart_frame_callback_t)(uint8_t type, uint16_t sequence,
                                          const uint8_t *payload, size_t length,
                                          void *context);

void sbp_uart_frame_decoder_init(sbp_uart_frame_decoder_t *decoder);
void sbp_uart_frame_decoder_feed(sbp_uart_frame_decoder_t *decoder,
                                 const uint8_t *data, size_t length,
                                 sbp_uart_frame_callback_t callback,
                                 void *context);
uint16_t sbp_uart_crc16_ccitt(const uint8_t *data, size_t length);
/* True when candidate is forward of previous in modulo-16-bit sequence space. */
bool sbp_uart_sequence_is_newer(uint16_t candidate, uint16_t previous);
/* Wrap-safe stale-partial-frame timeout; receive tick zero is a valid timestamp. */
bool sbp_uart_partial_frame_expired(bool have_rx, bool has_partial_frame,
                                    uint32_t now_tick, uint32_t last_rx_tick,
                                    uint32_t timeout_ticks);

#endif
