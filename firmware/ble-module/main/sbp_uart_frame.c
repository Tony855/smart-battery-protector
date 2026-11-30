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

void sbp_uart_frame_decoder_init(sbp_uart_frame_decoder_t *decoder) {
    if (decoder != NULL) memset(decoder, 0, sizeof(*decoder));
}

static void decoder_resync(sbp_uart_frame_decoder_t *decoder) {
    const uint8_t last = decoder->used > 0U ?
        decoder->bytes[decoder->used - 1U] : 0U;
    decoder->used = 0U;
    decoder->expected = 0U;
    if (last == SBP_SOF0) {
        decoder->bytes[0] = last;
        decoder->used = 1U;
    }
}

static void consume_frame(sbp_uart_frame_decoder_t *decoder,
                          sbp_uart_frame_callback_t callback, void *context) {
    const uint8_t *b = decoder->bytes;
    const uint16_t payload_len = (uint16_t)b[6] | ((uint16_t)b[7] << 8U);
    const uint16_t received_crc = (uint16_t)b[8U + payload_len] |
        ((uint16_t)b[9U + payload_len] << 8U);
    if (b[2] == SBP_UART_FRAME_VERSION &&
        payload_len <= SBP_UART_FRAME_MAX_PAYLOAD &&
        received_crc == sbp_uart_crc16_ccitt(b + 2U, 6U + payload_len) &&
        callback != NULL) {
        callback(b[3], (uint16_t)b[4] | ((uint16_t)b[5] << 8U),
                 b + SBP_HEADER_SIZE, payload_len, context);
    }
    decoder->used = 0U;
    decoder->expected = 0U;
}

void sbp_uart_frame_decoder_feed(sbp_uart_frame_decoder_t *decoder,
                                 const uint8_t *data, size_t length,
                                 sbp_uart_frame_callback_t callback,
                                 void *context) {
    if (decoder == NULL || (data == NULL && length != 0U)) return;
    for (size_t i = 0U; i < length; ++i) {
        const uint8_t byte = data[i];
        if (decoder->used == 0U) {
            if (byte == SBP_SOF0) decoder->bytes[decoder->used++] = byte;
            continue;
        }
        if (decoder->used == 1U) {
            if (byte == SBP_SOF1) decoder->bytes[decoder->used++] = byte;
            else decoder->used = byte == SBP_SOF0 ? 1U : 0U;
            continue;
        }
        if (decoder->used >= sizeof(decoder->bytes)) {
            decoder_resync(decoder);
            continue;
        }
        decoder->bytes[decoder->used++] = byte;
        if (decoder->used == SBP_HEADER_SIZE) {
            const uint16_t payload_len = (uint16_t)decoder->bytes[6] |
                ((uint16_t)decoder->bytes[7] << 8U);
            if (decoder->bytes[2] != SBP_UART_FRAME_VERSION ||
                payload_len > SBP_UART_FRAME_MAX_PAYLOAD) {
                decoder_resync(decoder);
                continue;
            }
            decoder->expected = SBP_UART_FRAME_OVERHEAD + payload_len;
        }
        if (decoder->expected != 0U && decoder->used == decoder->expected) {
            consume_frame(decoder, callback, context);
        }
    }
}
