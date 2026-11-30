/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <string.h>

#include "support.h"

static void test_complete_frame(void) {
    const uint8_t frame[] = {0x02, 0x80, 0x10, 0x00, 0x00};
    const uint8_t wtx[] = {0xf2, 0x3b};

    test_start_session();
    test_receive(frame, sizeof(frame));
    test_expect_apdu(frame + 1, sizeof(frame) - 1);
    test_expect_no_apdu();
    assert(test_tx_count == 1);
    test_expect_tx(wtx, sizeof(wtx));
}

static void test_optional_header(void) {
    const uint8_t with_cid[] = {0x0a, 0x03, 0x80, 0x11, 0x00, 0x00};
    const uint8_t with_nad[] = {0x06, 0x01, 0x80, 0x12, 0x00, 0x00};
    const uint8_t with_both[] = {0x0e, 0x03, 0x01, 0x80, 0x13, 0x00, 0x00};

    test_start_session();
    test_receive(with_cid, sizeof(with_cid));
    test_expect_apdu(with_cid + 2, sizeof(with_cid) - 2);

    test_start_session();
    test_receive(with_nad, sizeof(with_nad));
    test_expect_apdu(with_nad + 2, sizeof(with_nad) - 2);

    test_start_session();
    test_receive(with_both, sizeof(with_both));
    test_expect_apdu(with_both + 3, sizeof(with_both) - 3);
}

static void test_static_response(void) {
    const uint8_t command[] = {0x80, 0x14, 0x00, 0x00};
    const uint8_t frame[] = {0x02, 0x80, 0x14, 0x00, 0x00};
    const uint8_t response[] = {0x53, 0x90, 0x00};
    const uint8_t expected[] = {0x02, 0x53, 0x90, 0x00};

    test_start_session();
    nfc_tag_14a_4_add_static_response(command, sizeof(command), response, sizeof(response));
    test_receive(frame, sizeof(frame));
    assert(test_tx_count == 1);
    test_expect_tx(expected, sizeof(expected));
}

static void test_incomplete_frame(void) {
    uint8_t frame[MAX_NFC_RX_BUFFER_SIZE + NFC_14A_4_MAX_APDU] = {0x02};
    const uint16_t invalid_sizes[] = {0, 7, 8, 16, 25};

    test_start_session();
    for (size_t i = 0; i < sizeof(invalid_sizes) / sizeof(invalid_sizes[0]); i++) {
        test_receive_bits(frame, invalid_sizes[i]);
        test_expect_no_apdu();
        assert(test_tx_count == 0);
    }

    uint8_t oversized_header[] = {0x02};
    test_receive_bits(oversized_header, MAX_NFC_RX_BUFFER_SIZE * 8 + 8);
    test_expect_no_apdu();
    assert(test_tx_count == 0);

    const uint8_t no_payload[] = {0x02};
    const uint8_t no_cid[] = {0x0a};
    const uint8_t no_nad[] = {0x0e, 0x03};
    test_receive(no_payload, sizeof(no_payload));
    test_expect_no_apdu();
    test_receive(no_cid, sizeof(no_cid));
    test_expect_no_apdu();
    test_receive(no_nad, sizeof(no_nad));
    test_expect_no_apdu();
}

static void test_bad_crc_preserves_session(void) {
    const uint8_t initial[] = {0x02, 0x80, 0x15, 0x00, 0x00};
    const uint8_t next[] = {0x0e, 0x03, 0x01, 0x80, 0x16, 0x00, 0x00};
    uint8_t frame[MAX_NFC_RX_BUFFER_SIZE + NFC_14A_4_MAX_APDU] = {0};
    nfc_tag_14a_4_tcl_state_t state = {0};

    test_start_session();
    uint16_t bits = test_make_frame(frame, initial, sizeof(initial));
    assert(nfc_tag_14a_4_base_handler(&state, frame, bits));
    nfc_tag_14a_4_tcl_state_t copy = state;

    bits = test_make_frame(frame, next, sizeof(next));
    frame[bits / 8 - 1] ^= 0x01;
    assert(!nfc_tag_14a_4_base_handler(&state, frame, bits));
    assert(memcmp(&state, &copy, sizeof(state)) == 0);
    assert(test_tx_count == 0);

    test_receive(initial, sizeof(initial));
    test_receive_bits(frame, bits);
    assert(test_tx_count == 1);
    test_expect_apdu(initial + 1, sizeof(initial) - 1);
}

int main(void) {
    test_complete_frame();
    test_optional_header();
    test_static_response();
    test_incomplete_frame();
    test_bad_crc_preserves_session();
    puts("ISO 14443-4 frame tests passed");
    return 0;
}
