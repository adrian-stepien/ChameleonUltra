/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "crc_utils.h"
#include "support.h"
#include "fds_util.h"
#include "tag_persistence.h"

static nfc_tag_14a_handler_t tag_handler;
static nfc_tag_14a_4_information_t tag_slot;
static uint8_t tx_data[MAX_NFC_TX_BUFFER_SIZE];
static uint32_t tx_length;
unsigned test_tx_count;

void nfc_tag_14a_set_handler(nfc_tag_14a_handler_t *handler) {
    tag_handler = *handler;
}

void nfc_tag_14a_tx_bytes(uint8_t *data, uint32_t bytes, bool append_crc) {
    assert(append_crc);
    assert(bytes <= sizeof(tx_data));
    memcpy(tx_data, data, bytes);
    tx_length = bytes;
    test_tx_count++;
}

bool nfc_tag_14a_checks_crc(uint8_t *data, size_t length) {
    assert(length >= NFC_TAG_14A_CRC_LENGTH);
    size_t payload_length = length - NFC_TAG_14A_CRC_LENGTH;
    _Alignas(uint16_t) uint8_t crc[NFC_TAG_14A_CRC_LENGTH];
    calc_14a_crc_lut(data, (int)payload_length, crc);
    return memcmp(data + payload_length, crc, sizeof(crc)) == 0;
}

void get_fds_map_by_slot_sense_type_for_dump(uint8_t slot, tag_sense_type_t sense, fds_slot_record_map_t *map) {
    abort();
}

bool fds_write_sync(uint16_t id, uint16_t key, uint16_t length, void *buffer) {
    abort();
}

void test_start_session(void) {
    memset(&tag_slot, 0, sizeof(tag_slot));
    tag_data_buffer_t slot = {
        .length = sizeof(tag_slot),
        .buffer = (uint8_t *)&tag_slot,
    };
    assert(nfc_tag_14a_4_data_loadcb(TAG_TYPE_HF14A_4, &slot) == sizeof(tag_slot));
    assert(tag_handler.cb_state && tag_handler.cb_reset);
    tag_handler.cb_reset();
    test_tx_count = 0;
    tx_length = 0;
}

uint16_t test_make_frame(uint8_t *frame, const uint8_t *data, size_t length) {
    assert(length + NFC_TAG_14A_CRC_LENGTH <= MAX_NFC_RX_BUFFER_SIZE);
    _Alignas(uint16_t) uint8_t crc[NFC_TAG_14A_CRC_LENGTH];
    memcpy(frame, data, length);
    calc_14a_crc_lut(frame, (int)length, crc);
    memcpy(frame + length, crc, sizeof(crc));
    return (uint16_t)((length + sizeof(crc)) * 8);
}

void test_receive_bits(uint8_t *frame, uint16_t bits) {
    tag_handler.cb_state(frame, bits);
}

void test_receive(const uint8_t *data, size_t length) {
    // Padding lets the older callback's byte-count bug fail an assertion deterministically.
    uint8_t frame[MAX_NFC_RX_BUFFER_SIZE + NFC_14A_4_MAX_APDU] = {0};
    uint16_t bits = test_make_frame(frame, data, length);
    test_receive_bits(frame, bits);
}

void test_expect_tx(const uint8_t *expected, size_t length) {
    assert(tx_length == length);
    assert(memcmp(tx_data, expected, length) == 0);
}

void test_expect_apdu(const uint8_t *expected, size_t length) {
    uint8_t apdu[NFC_14A_4_MAX_APDU];
    uint16_t apdu_length;
    assert(nfc_tag_14a_4_get_pending_apdu(apdu, &apdu_length));
    assert(apdu_length == length);
    assert(memcmp(apdu, expected, length) == 0);
}

void test_expect_no_apdu(void) {
    uint8_t apdu[NFC_14A_4_MAX_APDU];
    uint16_t length;
    assert(!nfc_tag_14a_4_get_pending_apdu(apdu, &length));
}
