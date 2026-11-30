/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef TEST_NFC_14A_4_SUPPORT_H
#define TEST_NFC_14A_4_SUPPORT_H

#include "nfc_14a_4.h"

extern unsigned test_tx_count;

void test_start_session(void);
void test_receive(const uint8_t *data, size_t length);
void test_receive_bits(uint8_t *frame, uint16_t bits);
uint16_t test_make_frame(uint8_t *frame, const uint8_t *data, size_t length);
void test_expect_tx(const uint8_t *expected, size_t length);
void test_expect_apdu(const uint8_t *expected, size_t length);
void test_expect_no_apdu(void);

#endif
