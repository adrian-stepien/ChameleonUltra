/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <string.h>

#include "support.h"

static void test_chained_command(void) {
    const uint8_t first[] = {0x12, 0x80, 0x20};
    const uint8_t last[] = {0x03, 0x00, 0x00};
    const uint8_t command[] = {0x80, 0x20, 0x00, 0x00};
    const uint8_t next[] = {0x02, 0x80, 0x21, 0x00, 0x00};
    const uint8_t mismatched_nak[] = {0xb2};
    const uint8_t nak[] = {0xb3};
    const uint8_t response[] = {0x53, 0x90, 0x00};
    const uint8_t ack[] = {0xa2};
    const uint8_t final_reply[] = {0x03, 0x53, 0x90, 0x00};
    const uint8_t next_reply[] = {0x02, 0x53, 0x90, 0x00};

    test_start_session();
    nfc_tag_14a_4_add_static_response(command, sizeof(command), response, sizeof(response));
    nfc_tag_14a_4_add_static_response(next + 1, sizeof(next) - 1, response, sizeof(response));

    test_receive(first, sizeof(first));
    test_expect_no_apdu();
    assert(test_tx_count == 1);
    test_expect_tx(ack, sizeof(ack));

    test_receive(last, sizeof(last));
    test_expect_apdu(command, sizeof(command));
    test_expect_no_apdu();
    assert(test_tx_count == 2);
    test_expect_tx(final_reply, sizeof(final_reply));

    test_receive(mismatched_nak, sizeof(mismatched_nak));
    test_expect_no_apdu();
    assert(test_tx_count == 3);
    test_expect_tx(ack, sizeof(ack));

    test_receive(nak, sizeof(nak));
    test_expect_no_apdu();
    assert(test_tx_count == 4);
    test_expect_tx(final_reply, sizeof(final_reply));

    test_receive(next, sizeof(next));
    test_expect_apdu(next + 1, sizeof(next) - 1);
    assert(test_tx_count == 5);
    test_expect_tx(next_reply, sizeof(next_reply));
}

static void test_chained_cid(void) {
    const uint8_t first[] = {0x1a, 0x03, 0x80, 0x28};
    const uint8_t last[] = {0x0b, 0x03, 0x00, 0x00};
    const uint8_t command[] = {0x80, 0x28, 0x00, 0x00};
    const uint8_t response[] = {0x90, 0x00};
    const uint8_t ack[] = {0xaa, 0x03};
    const uint8_t reply[] = {0x0b, 0x03, 0x90, 0x00};

    test_start_session();
    nfc_tag_14a_4_add_static_response(command, sizeof(command), response, sizeof(response));
    test_receive(first, sizeof(first));
    test_expect_no_apdu();
    test_expect_tx(ack, sizeof(ack));
    test_receive(last, sizeof(last));
    test_expect_apdu(command, sizeof(command));
    test_expect_tx(reply, sizeof(reply));
}

static void test_three_fragments(void) {
    const uint8_t first[] = {0x12, 0x80, 0x29};
    const uint8_t middle[] = {0x13, 0x00};
    const uint8_t last[] = {0x02, 0x00};
    const uint8_t command[] = {0x80, 0x29, 0x00, 0x00};
    const uint8_t response[] = {0x90, 0x00};
    const uint8_t ack0[] = {0xa2};
    const uint8_t ack1[] = {0xa3};
    const uint8_t reply[] = {0x02, 0x90, 0x00};

    test_start_session();
    nfc_tag_14a_4_add_static_response(command, sizeof(command), response, sizeof(response));
    test_receive(first, sizeof(first));
    test_expect_no_apdu();
    test_expect_tx(ack0, sizeof(ack0));
    test_receive(middle, sizeof(middle));
    test_expect_no_apdu();
    test_expect_tx(ack1, sizeof(ack1));
    test_receive(last, sizeof(last));
    test_expect_apdu(command, sizeof(command));
    test_expect_tx(reply, sizeof(reply));
}

static void test_repeated_final_while_waiting(void) {
    const uint8_t first[] = {0x12, 0x80, 0x2a};
    const uint8_t last[] = {0x03, 0x00, 0x00};
    const uint8_t command[] = {0x80, 0x2a, 0x00, 0x00};
    const uint8_t wtx[] = {0xf2, 0x3b};
    const uint8_t response[] = {0x90, 0x00};
    const uint8_t reply[] = {0x03, 0x90, 0x00};

    test_start_session();
    test_receive(first, sizeof(first));
    test_receive(last, sizeof(last));
    test_expect_apdu(command, sizeof(command));
    test_expect_tx(wtx, sizeof(wtx));
    assert(test_tx_count == 2);

    test_receive(last, sizeof(last));
    test_expect_no_apdu();
    assert(test_tx_count == 3);
    test_expect_tx(wtx, sizeof(wtx));

    nfc_tag_14a_4_set_response(response, sizeof(response));
    test_receive(last, sizeof(last));
    test_expect_no_apdu();
    assert(test_tx_count == 4);
    test_expect_tx(reply, sizeof(reply));
}

static void test_lost_intermediate_ack(void) {
    const uint8_t first[] = {0x12, 0x80, 0x2b};
    const uint8_t middle[] = {0x13, 0x00};
    const uint8_t last[] = {0x02, 0x00};
    const uint8_t command[] = {0x80, 0x2b, 0x00, 0x00};
    const uint8_t nak0[] = {0xb2};
    const uint8_t nak1[] = {0xb3};
    const uint8_t ack0[] = {0xa2};
    const uint8_t ack1[] = {0xa3};

    test_start_session();
    test_receive(first, sizeof(first));
    test_receive(nak1, sizeof(nak1));
    assert(test_tx_count == 2);
    test_expect_tx(ack1, sizeof(ack1));
    test_expect_no_apdu();
    test_receive(nak0, sizeof(nak0));
    assert(test_tx_count == 3);
    test_expect_tx(ack0, sizeof(ack0));
    test_expect_no_apdu();

    test_receive(middle, sizeof(middle));
    test_receive(nak0, sizeof(nak0));
    assert(test_tx_count == 5);
    test_expect_tx(ack0, sizeof(ack0));
    test_expect_no_apdu();
    test_receive(nak1, sizeof(nak1));
    assert(test_tx_count == 6);
    test_expect_tx(ack1, sizeof(ack1));
    test_expect_no_apdu();

    test_receive(last, sizeof(last));
    test_expect_apdu(command, sizeof(command));
}

static void test_repeated_final_preserves_cid(void) {
    const uint8_t first[] = {0x1a, 0x03, 0x80, 0x2c};
    const uint8_t last[] = {0x0b, 0x03, 0x00, 0x00};
    const uint8_t other_cid[] = {0x0b, 0x04, 0x00, 0x00};
    const uint8_t command[] = {0x80, 0x2c, 0x00, 0x00};
    const uint8_t wtx[] = {0xfa, 0x03, 0x3b};
    const uint8_t response[] = {0x90, 0x00};
    const uint8_t reply[] = {0x0b, 0x03, 0x90, 0x00};

    test_start_session();
    test_receive(first, sizeof(first));
    test_receive(last, sizeof(last));
    test_expect_apdu(command, sizeof(command));
    test_expect_tx(wtx, sizeof(wtx));

    test_receive(other_cid, sizeof(other_cid));
    test_expect_no_apdu();
    assert(test_tx_count == 2);
    test_expect_tx(wtx, sizeof(wtx));

    nfc_tag_14a_4_set_response(response, sizeof(response));
    test_receive(last, sizeof(last));
    test_expect_no_apdu();
    assert(test_tx_count == 3);
    test_expect_tx(reply, sizeof(reply));
}

static void test_duplicate_fragment(void) {
    const uint8_t initial[] = {0x02, 0x80, 0x22, 0x00, 0x00};
    const uint8_t first[] = {0x13, 0x80, 0x23};
    const uint8_t last[] = {0x02, 0x00, 0x00};
    const uint8_t command[] = {0x80, 0x23, 0x00, 0x00};
    const uint8_t response[] = {0x90, 0x00};
    const uint8_t ack[] = {0xa3};
    const uint8_t reply[] = {0x02, 0x90, 0x00};

    test_start_session();
    nfc_tag_14a_4_add_static_response(initial + 1, sizeof(initial) - 1, response, sizeof(response));
    nfc_tag_14a_4_add_static_response(command, sizeof(command), response, sizeof(response));

    test_receive(initial, sizeof(initial));
    test_expect_apdu(initial + 1, sizeof(initial) - 1);
    test_expect_tx(reply, sizeof(reply));

    test_receive(first, sizeof(first));
    test_expect_no_apdu();
    assert(test_tx_count == 2);
    test_expect_tx(ack, sizeof(ack));

    test_receive(first, sizeof(first));
    test_expect_no_apdu();
    assert(test_tx_count == 3);
    test_expect_tx(ack, sizeof(ack));

    test_receive(last, sizeof(last));
    test_expect_apdu(command, sizeof(command));
    test_expect_no_apdu();
    assert(test_tx_count == 4);
    test_expect_tx(reply, sizeof(reply));
}

static void test_chain_size_limit(void) {
    const uint8_t ack[] = {0xa2};
    uint8_t command[NFC_14A_4_MAX_APDU] = {0x80, 0x24, 0x00, 0x00, 0xff};
    enum { first_length = NFC_14A_4_MAX_APDU / 2 };
    uint8_t first[1 + first_length] = {0x12};
    uint8_t last[1 + NFC_14A_4_MAX_APDU - first_length + 1] = {0x03};
    const uint8_t fresh[] = {0x02, 0x80, 0x25, 0x00, 0x00};
    const uint8_t deselect[] = {0xc2};

    for (size_t i = 5; i < sizeof(command); i++) {
        command[i] = (uint8_t)i;
    }
    memcpy(first + 1, command, first_length);
    memcpy(last + 1, command + first_length, sizeof(command) - first_length);

    test_start_session();
    test_receive(first, sizeof(first));
    test_expect_no_apdu();
    test_expect_tx(ack, sizeof(ack));
    test_receive(last, sizeof(last) - 1);
    test_expect_apdu(command, sizeof(command));
    test_expect_no_apdu();

    test_start_session();
    test_receive(first, sizeof(first));
    test_expect_no_apdu();
    test_expect_tx(ack, sizeof(ack));
    test_receive(last, sizeof(last));
    test_expect_no_apdu();

    test_receive(last, sizeof(last) - 1);
    test_expect_no_apdu();
    test_receive(fresh, sizeof(fresh));
    test_expect_no_apdu();
    assert(test_tx_count == 1);

    test_receive(deselect, sizeof(deselect));
    test_expect_tx(deselect, sizeof(deselect));
    test_receive(fresh, sizeof(fresh));
    test_expect_apdu(fresh + 1, sizeof(fresh) - 1);

    test_start_session();
    test_receive(first, sizeof(first));
    test_receive(last, sizeof(last));
    test_expect_no_apdu();
    nfc_tag_14a_4_reset_handler();
    test_receive(fresh, sizeof(fresh));
    test_expect_apdu(fresh + 1, sizeof(fresh) - 1);
}

static void test_repeated_complete_command(void) {
    const uint8_t first[] = {0x02, 0x80, 0x26, 0x00, 0x00};
    const uint8_t next[] = {0x03, 0x80, 0x27, 0x00, 0x00};
    const uint8_t response[] = {0x90, 0x00};
    const uint8_t first_reply[] = {0x02, 0x90, 0x00};
    const uint8_t next_reply[] = {0x03, 0x90, 0x00};

    test_start_session();
    nfc_tag_14a_4_add_static_response(first + 1, sizeof(first) - 1, response, sizeof(response));
    nfc_tag_14a_4_add_static_response(next + 1, sizeof(next) - 1, response, sizeof(response));

    test_receive(first, sizeof(first));
    test_expect_apdu(first + 1, sizeof(first) - 1);
    test_expect_tx(first_reply, sizeof(first_reply));

    test_receive(first, sizeof(first));
    test_expect_no_apdu();
    assert(test_tx_count == 2);
    test_expect_tx(first_reply, sizeof(first_reply));

    test_receive(next, sizeof(next));
    test_expect_apdu(next + 1, sizeof(next) - 1);
    assert(test_tx_count == 3);
    test_expect_tx(next_reply, sizeof(next_reply));
}

int main(void) {
    test_chained_command();
    test_chained_cid();
    test_three_fragments();
    test_repeated_final_while_waiting();
    test_lost_intermediate_ack();
    test_repeated_final_preserves_cid();
    test_duplicate_fragment();
    test_chain_size_limit();
    test_repeated_complete_command();
    puts("ISO 14443-4 chaining tests passed");
    return 0;
}
