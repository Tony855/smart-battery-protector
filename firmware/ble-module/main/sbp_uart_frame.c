#include "sbp_uart_frame.h"

#include <string.h>

#define SBP_SOF0 0xA5U
#define SBP_SOF1 0x5AU
#define SBP_HEADER_SIZE 8U

uint16_t sbp_uart_crc16_ccitt(const uint8_t *data, size_t length) {
    uint16_t crc = 0xFFFFU;
    if (data == NULL) return 0U;
    for (size_t i = 0U; i < length; ++i) {
        crc ^= (uint16_t)data[i] << 8U;
        for (unsigned bit = 0U; bit < 8U; ++bit) {
            crc = (crc & 0x8000U) != 0U ?
                (uint16_t)((crc << 1U) ^ 0x1021U) : (uint16_t)(crc << 1U);
        }
    }
    return crc;
}

bool sbp_uart_sequence_is_newer(uint16_t candidate, uint16_t previous) {
    const uint16_t delta = (uint16_t)(candidate - previous);
    return delta != 0U && delta < 0x8000U;
}

bool sbp_uart_partial_frame_expired(bool have_rx, bool has_partial_frame,
                                    uint32_t now_tick, uint32_t last_rx_tick,
                                    uint32_t timeout_ticks) {
    if (!have_rx || !has_partial_frame || timeout_ticks == 0U) return false;
    return (uint32_t)(now_tick - last_rx_tick) > timeout_ticks;
}

void sbp_uart_frame_decoder_init(sbp_uart_frame_decoder_t *decoder) {
    if (decoder != NULL) memset(decoder, 0, sizeof(*decoder));
}

static void decoder_drop_prefix(sbp_uart_frame_decoder_t *decoder, size_t count) {
    if (count >= decoder->used) {
        decoder->used = 0U;
        decoder->expected = 0U;
        return;
    }
    memmove(decoder->bytes, decoder->bytes + count, decoder->used - count);
    decoder->used -= count;
    decoder->expected = 0U;
}

/*
 * Parse all complete frames in the buffered stream. On malformed headers or
 * CRC failures, advance one byte and scan again instead of discarding the
 * entire candidate; this recovers when a corrupt length swallowed a later
 * valid frame.
 */
static void decoder_process(sbp_uart_frame_decoder_t *decoder,
                            sbp_uart_frame_callback_t callback, void *context) {
    while (decoder->used > 0U) {
        while (decoder->used >= 2U &&
               (decoder->bytes[0] != SBP_SOF0 || decoder->bytes[1] != SBP_SOF1)) {
            decoder_drop_prefix(decoder, 1U);
        }
        if (decoder->used == 1U) {
            if (decoder->bytes[0] != SBP_SOF0) decoder_drop_prefix(decoder, 1U);
            return;
        }
        if (decoder->used < SBP_HEADER_SIZE) return;

        const uint8_t *b = decoder->bytes;
        const uint16_t payload_len = (uint16_t)b[6] | ((uint16_t)b[7] << 8U);
        if (b[2] != SBP_UART_FRAME_VERSION ||
            payload_len > SBP_UART_FRAME_MAX_PAYLOAD) {
            decoder_drop_prefix(decoder, 1U);
            continue;
        }

        const size_t expected = SBP_UART_FRAME_OVERHEAD + (size_t)payload_len;
        decoder->expected = expected;
        if (decoder->used < expected) return;

        const uint16_t received_crc = (uint16_t)b[8U + payload_len] |
            ((uint16_t)b[9U + payload_len] << 8U);
        const uint16_t calculated_crc = sbp_uart_crc16_ccitt(b + 2U, 6U + payload_len);
        if (received_crc != calculated_crc) {
            decoder_drop_prefix(decoder, 1U);
            continue;
        }

        if (callback != NULL) {
            const uint16_t sequence = (uint16_t)b[4] | ((uint16_t)b[5] << 8U);
            callback(b[3], sequence, b + SBP_HEADER_SIZE, payload_len, context);
        }
        decoder_drop_prefix(decoder, expected);
    }
}

void sbp_uart_frame_decoder_feed(sbp_uart_frame_decoder_t *decoder,
                                 const uint8_t *data, size_t length,
                                 sbp_uart_frame_callback_t callback,
                                 void *context) {
    if (decoder == NULL || (data == NULL && length != 0U)) return;
    if (decoder->used > sizeof(decoder->bytes)) sbp_uart_frame_decoder_init(decoder);
    for (size_t i = 0U; i < length; ++i) {
        if (decoder->used >= sizeof(decoder->bytes)) {
            decoder_drop_prefix(decoder, 1U);
        }
        decoder->bytes[decoder->used++] = data[i];
        decoder_process(decoder, callback, context);
    }
}
