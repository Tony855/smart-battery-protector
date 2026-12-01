#include "sbp_uart_frame.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    unsigned calls;
    uint8_t type;
    uint16_t sequence;
    size_t length;
    uint8_t payload[SBP_UART_FRAME_MAX_PAYLOAD];
} capture_t;

static void capture_frame(uint8_t type, uint16_t sequence,
                          const uint8_t *payload, size_t length, void *context) {
    capture_t *capture = context;
    assert(capture != NULL);
    capture->calls++;
    capture->type = type;
    capture->sequence = sequence;
    capture->length = length;
    memcpy(capture->payload, payload, length);
}

static size_t make_frame(uint8_t *out, uint8_t type, uint16_t sequence,
                         const uint8_t *payload, size_t length) {
    assert(length <= SBP_UART_FRAME_MAX_PAYLOAD);
    out[0] = 0xA5U; out[1] = 0x5AU;
    out[2] = SBP_UART_FRAME_VERSION; out[3] = type;
    out[4] = (uint8_t)sequence; out[5] = (uint8_t)(sequence >> 8U);
    out[6] = (uint8_t)length; out[7] = (uint8_t)(length >> 8U);
    if (length > 0U) memcpy(out + 8U, payload, length);
    const uint16_t crc = sbp_uart_crc16_ccitt(out + 2U, 6U + length);
    out[8U + length] = (uint8_t)crc;
    out[9U + length] = (uint8_t)(crc >> 8U);
    return 10U + length;
}

static void test_partial_frame_timeout_handles_zero_tick_and_wraparound(void) {
    assert(!sbp_uart_partial_frame_expired(false, true, 501U, 0U, 500U));
    assert(!sbp_uart_partial_frame_expired(true, false, 501U, 0U, 500U));
    assert(!sbp_uart_partial_frame_expired(true, true, 500U, 0U, 500U));
    assert(sbp_uart_partial_frame_expired(true, true, 501U, 0U, 500U));
    assert(!sbp_uart_partial_frame_expired(true, true, 99U,
                                            UINT32_MAX - 400U, 500U));
    assert(sbp_uart_partial_frame_expired(true, true, 100U,
                                           UINT32_MAX - 400U, 500U));
    assert(!sbp_uart_partial_frame_expired(true, true, 1000U, 0U, 0U));
}

int main(void) {
    static const uint8_t crc_vector[] = "123456789";
    assert(sbp_uart_crc16_ccitt(crc_vector, sizeof(crc_vector) - 1U) == 0x29B1U);
    assert(sbp_uart_sequence_is_newer(1U, 0U));
    assert(sbp_uart_sequence_is_newer(0U, 0xFFFFU));
    assert(!sbp_uart_sequence_is_newer(7U, 7U));
    assert(!sbp_uart_sequence_is_newer(0xFFFFU, 0U));
    assert(!sbp_uart_sequence_is_newer(0x8000U, 0U));
    test_partial_frame_timeout_handles_zero_tick_and_wraparound();

    sbp_uart_frame_decoder_t decoder;
    capture_t capture = {0};
    uint8_t frame[SBP_UART_FRAME_MAX_SIZE];
    const uint8_t json[] = "{\"v\":1,\"bv\":12.4}";
    const size_t frame_len = make_frame(frame, SBP_UART_FRAME_TYPE_TELEMETRY,
                                        0x1234U, json, sizeof(json) - 1U);

    sbp_uart_frame_decoder_init(&decoder);
    for (size_t i = 0U; i < frame_len; ++i)
        sbp_uart_frame_decoder_feed(&decoder, frame + i, 1U, capture_frame, &capture);
    assert(capture.calls == 1U);
    assert(capture.type == SBP_UART_FRAME_TYPE_TELEMETRY);
    assert(capture.sequence == 0x1234U);
    assert(capture.length == sizeof(json) - 1U);
    assert(memcmp(capture.payload, json, capture.length) == 0);

    /* A corrupt CRC must not reach the application callback. */
    capture.calls = 0U;
    frame[frame_len - 1U] ^= 0x80U;
    sbp_uart_frame_decoder_feed(&decoder, frame, frame_len, capture_frame, &capture);
    assert(capture.calls == 0U);

    /* Unsupported protocol versions are rejected. */
    const size_t good_len = make_frame(frame, SBP_UART_FRAME_TYPE_TELEMETRY,
                                       7U, json, sizeof(json) - 1U);
    frame[2] = 2U;
    const uint16_t crc = sbp_uart_crc16_ccitt(frame + 2U, 6U + sizeof(json) - 1U);
    frame[8U + sizeof(json) - 1U] = (uint8_t)crc;
    frame[9U + sizeof(json) - 1U] = (uint8_t)(crc >> 8U);
    capture.calls = 0U;
    sbp_uart_frame_decoder_feed(&decoder, frame, good_len, capture_frame, &capture);
    assert(capture.calls == 0U);

    /* Oversized payload declarations are rejected without buffering payload bytes. */
    const uint8_t oversized_header[] = {0xA5U, 0x5AU, 1U, 1U, 0U, 0U, 1U, 1U};
    sbp_uart_frame_decoder_init(&decoder);
    capture.calls = 0U;
    sbp_uart_frame_decoder_feed(&decoder, oversized_header,
                                sizeof(oversized_header), capture_frame, &capture);
    assert(capture.calls == 0U);

    /* Decoder must recover and accept a valid frame after garbage. */
    const size_t recovered_len = make_frame(frame, SBP_UART_FRAME_TYPE_TELEMETRY,
                                            8U, json, sizeof(json) - 1U);
    const uint8_t garbage[] = {0x00U, 0xFFU, 0xA5U, 0x00U};
    sbp_uart_frame_decoder_feed(&decoder, garbage, sizeof(garbage), capture_frame, &capture);
    sbp_uart_frame_decoder_feed(&decoder, frame, recovered_len, capture_frame, &capture);
    assert(capture.calls == 1U);
    assert(capture.sequence == 8U);

    /* A corrupt length must not swallow the next complete valid frame. */
    const uint8_t bad_payload[] = {0x11U, 0x22U, 0x33U};
    uint8_t bad_frame[SBP_UART_FRAME_MAX_SIZE];
    uint8_t next_frame[SBP_UART_FRAME_MAX_SIZE];
    uint8_t combined[2U * SBP_UART_FRAME_MAX_SIZE];
    const size_t bad_len = make_frame(bad_frame, SBP_UART_FRAME_TYPE_TELEMETRY,
                                      9U, bad_payload, sizeof(bad_payload));
    const size_t next_len = make_frame(next_frame, SBP_UART_FRAME_TYPE_TELEMETRY,
                                       10U, json, sizeof(json) - 1U);
    const uint16_t declared_len = (uint16_t)(sizeof(bad_payload) + next_len);
    bad_frame[6] = (uint8_t)declared_len;
    bad_frame[7] = (uint8_t)(declared_len >> 8U);
    memcpy(combined, bad_frame, bad_len);
    memcpy(combined + bad_len, next_frame, next_len);
    sbp_uart_frame_decoder_init(&decoder);
    capture.calls = 0U;
    sbp_uart_frame_decoder_feed(&decoder, combined, bad_len + next_len,
                                capture_frame, &capture);
    assert(capture.calls == 1U);
    assert(capture.sequence == 10U);

    puts("UART frame decoder tests passed");
    return 0;
}
