/*
 * Copyright (C) 2026 Junqiang Shi, VA3BPF / BG8AM
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
 * following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
 *    disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the
 *    following disclaimer in the documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote
 *    products derived from this software without specific prior written permission.
 *
 * 4. Use of this source code or binary releases for commercial purposes is strictly forbidden without the written
 *    permission of the copyright holder. This includes, without limitation, incorporation in a commercial product or
 *    incorporation into a product or project which allows commercial use.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <string.h>

#include "p25_crypt.h"

/* ---- AES-256 (FIPS 197), encryption only: output feedback needs no other ---- */

static const uint8_t sbox[256] = {
    0x63, 0x7C, 0x77, 0x7B, 0xF2, 0x6B, 0x6F, 0xC5, 0x30, 0x01, 0x67, 0x2B, 0xFE, 0xD7, 0xAB, 0x76, 0xCA, 0x82, 0xC9,
    0x7D, 0xFA, 0x59, 0x47, 0xF0, 0xAD, 0xD4, 0xA2, 0xAF, 0x9C, 0xA4, 0x72, 0xC0, 0xB7, 0xFD, 0x93, 0x26, 0x36, 0x3F,
    0xF7, 0xCC, 0x34, 0xA5, 0xE5, 0xF1, 0x71, 0xD8, 0x31, 0x15, 0x04, 0xC7, 0x23, 0xC3, 0x18, 0x96, 0x05, 0x9A, 0x07,
    0x12, 0x80, 0xE2, 0xEB, 0x27, 0xB2, 0x75, 0x09, 0x83, 0x2C, 0x1A, 0x1B, 0x6E, 0x5A, 0xA0, 0x52, 0x3B, 0xD6, 0xB3,
    0x29, 0xE3, 0x2F, 0x84, 0x53, 0xD1, 0x00, 0xED, 0x20, 0xFC, 0xB1, 0x5B, 0x6A, 0xCB, 0xBE, 0x39, 0x4A, 0x4C, 0x58,
    0xCF, 0xD0, 0xEF, 0xAA, 0xFB, 0x43, 0x4D, 0x33, 0x85, 0x45, 0xF9, 0x02, 0x7F, 0x50, 0x3C, 0x9F, 0xA8, 0x51, 0xA3,
    0x40, 0x8F, 0x92, 0x9D, 0x38, 0xF5, 0xBC, 0xB6, 0xDA, 0x21, 0x10, 0xFF, 0xF3, 0xD2, 0xCD, 0x0C, 0x13, 0xEC, 0x5F,
    0x97, 0x44, 0x17, 0xC4, 0xA7, 0x7E, 0x3D, 0x64, 0x5D, 0x19, 0x73, 0x60, 0x81, 0x4F, 0xDC, 0x22, 0x2A, 0x90, 0x88,
    0x46, 0xEE, 0xB8, 0x14, 0xDE, 0x5E, 0x0B, 0xDB, 0xE0, 0x32, 0x3A, 0x0A, 0x49, 0x06, 0x24, 0x5C, 0xC2, 0xD3, 0xAC,
    0x62, 0x91, 0x95, 0xE4, 0x79, 0xE7, 0xC8, 0x37, 0x6D, 0x8D, 0xD5, 0x4E, 0xA9, 0x6C, 0x56, 0xF4, 0xEA, 0x65, 0x7A,
    0xAE, 0x08, 0xBA, 0x78, 0x25, 0x2E, 0x1C, 0xA6, 0xB4, 0xC6, 0xE8, 0xDD, 0x74, 0x1F, 0x4B, 0xBD, 0x8B, 0x8A, 0x70,
    0x3E, 0xB5, 0x66, 0x48, 0x03, 0xF6, 0x0E, 0x61, 0x35, 0x57, 0xB9, 0x86, 0xC1, 0x1D, 0x9E, 0xE1, 0xF8, 0x98, 0x11,
    0x69, 0xD9, 0x8E, 0x94, 0x9B, 0x1E, 0x87, 0xE9, 0xCE, 0x55, 0x28, 0xDF, 0x8C, 0xA1, 0x89, 0x0D, 0xBF, 0xE6, 0x42,
    0x68, 0x41, 0x99, 0x2D, 0x0F, 0xB0, 0x54, 0xBB, 0x16,
};

static uint8_t xtime(uint8_t x)
{
    return (uint8_t)((x << 1) ^ ((x & 0x80) ? 0x1B : 0));
}

void p25_crypt_wipe(p25_crypt_t *c)
{
    volatile uint8_t *p = (volatile uint8_t *)c;

    for (uint32_t i = 0; i < sizeof(*c); i++) { // not left out as a memset() of data no longer used may be
        p[i] = 0;
    }
    c->last = -1;
}

void p25_crypt_set_key(p25_crypt_t *c, const uint8_t key[P25_CRYPT_KEY_SIZE])
{
    uint8_t rcon = 1;

    p25_crypt_wipe(c);
    memcpy(c->round, key, P25_CRYPT_KEY_SIZE);
    for (int i = P25_CRYPT_KEY_SIZE; i < (int)sizeof(c->round); i += 4) {
        uint8_t t[4];

        memcpy(t, &c->round[i - 4], sizeof(t));
        if ((i % 32) == 0) {
            uint8_t first = t[0];

            t[0] = (uint8_t)(sbox[t[1]] ^ rcon);
            t[1] = sbox[t[2]];
            t[2] = sbox[t[3]];
            t[3] = sbox[first];
            rcon = xtime(rcon);
        } else if ((i % 32) == 16) {
            for (int j = 0; j < 4; j++) {
                t[j] = sbox[t[j]];
            }
        }
        for (int j = 0; j < 4; j++) {
            c->round[i + j] = c->round[i - 32 + j] ^ t[j];
        }
    }
    c->have_key = true;
}

void p25_crypt_block(const p25_crypt_t *c, const uint8_t in[16], uint8_t out[16])
{
    uint8_t s[16];

    for (int i = 0; i < 16; i++) {
        s[i] = in[i] ^ c->round[i];
    }
    for (int round = 1; round <= 14; round++) {
        const uint8_t *k = &c->round[16 * round];
        uint8_t t[16];

        for (int i = 0; i < 16; i++) { // SubBytes and ShiftRows (the state by columns)
            t[i] = sbox[s[(i + 4 * (i & 3)) & 15]];
        }
        for (int col = 0; col < 16; col += 4) {
            uint8_t *a = &t[col];
            uint8_t all = a[0] ^ a[1] ^ a[2] ^ a[3];
            uint8_t first = a[0];

            for (int i = 0; i < 4; i++) {
                uint8_t mixed = a[i];

                if (round < 14) { // MixColumns: not in the last round
                    mixed ^= all ^ xtime((uint8_t)(a[i] ^ ((i < 3) ? a[i + 1] : first)));
                }
                s[col + i] = mixed ^ k[col + i];
            }
        }
    }
    memcpy(out, s, sizeof(s));
}

/* ---- the MI and the key stream ---- */

// 64 steps of the shift register x^64 + x^62 + x^46 + x^38 + x^27 + x^15 + 1
void p25_crypt_mi_next(uint8_t mi[P25_CRYPT_MI_SIZE])
{
    uint64_t r = 0;

    for (int i = 0; i < 8; i++) {
        r = (r << 8) | mi[i];
    }
    for (int i = 0; i < 64; i++) {
        uint64_t bit = (r >> 63) ^ (r >> 61) ^ (r >> 45) ^ (r >> 37) ^ (r >> 26) ^ (r >> 14);

        r = (r << 1) | (bit & 1);
    }
    for (int i = 7; i >= 0; i--) {
        mi[i] = (uint8_t)r;
        r >>= 8;
    }
    mi[8] = 0;
}

void p25_crypt_set_mi(p25_crypt_t *c, const uint8_t mi[P25_CRYPT_MI_SIZE])
{
    memcpy(c->mi, mi, sizeof(c->mi));
    c->have_mi = true;
    c->have_stream = false;
}

void p25_crypt_new_mi(const p25_crypt_t *c, const void *seed, uint32_t length, uint8_t mi[P25_CRYPT_MI_SIZE])
{
    const uint8_t *in = seed;
    uint8_t block[16] = {0};
    uint8_t any = 0;

    for (uint32_t i = 0; i < length; i++) {
        block[i & 15] ^= in[i];
        if (((i & 15) == 15) || (i == (length - 1))) {
            p25_crypt_block(c, block, block);
        }
    }
    for (int i = 0; i < 8; i++) {
        mi[i] = block[i];
        any |= block[i];
    }
    if (any == 0) { // the shift register would stay there
        mi[7] = 1;
    }
    mi[8] = 0;
}

// Output feedback from the IV: the MI's 64 bits, then the 64 the shift register makes of them. The first block is
// thrown away (p25_crypt_voice() takes the octets from 16 on)
static void make_stream(p25_crypt_t *c)
{
    uint8_t next[P25_CRYPT_MI_SIZE];
    uint8_t iv[16];

    memcpy(next, c->mi, sizeof(next));
    p25_crypt_mi_next(next);
    memcpy(iv, c->mi, 8);
    memcpy(&iv[8], next, 8);
    for (int i = 0; i < P25_CRYPT_STREAM; i += 16) {
        p25_crypt_block(c, (i == 0) ? iv : &c->stream[i - 16], &c->stream[i]);
    }
    c->have_stream = true;
}

bool p25_crypt_voice(p25_crypt_t *c, bool ldu2, int k, uint8_t u88[88])
{
    if (!c->have_key || !c->have_mi || (k < 0) || (k > 8)) {
        return false;
    }
    if (!c->have_stream) {
        make_stream(c);
    }
    // 11 octets of an LDU's 101 for its link control / encryption sync, 11 a voice frame, 2 before the ninth for the
    // low speed data
    const uint8_t *key = &c->stream[16 + (ldu2 ? 101 : 0) + 11 + 11 * k + ((k == 8) ? 2 : 0)];

    for (int i = 0; i < 88; i++) {
        u88[i] ^= (key[i >> 3] >> (7 - (i & 7))) & 1;
    }
    return true;
}

/* ---- receiving ---- */

#define FIRST_FRAME_MS 27 // from an LDU's start to its first voice frame

void p25_crypt_rx_mi(p25_crypt_t *c, const uint8_t mi[P25_CRYPT_MI_SIZE], uint32_t now_ms)
{
    p25_crypt_set_mi(c, mi);
    c->last = -1;
    c->last_ms = now_ms + FIRST_FRAME_MS - P25_CRYPT_LDU_MS; // one LDU before the one that starts now
}

void p25_crypt_rx_ldu(p25_crypt_t *c, bool ldu2, uint32_t now_ms)
{
    int half = ldu2 ? 1 : 0;

    if (!c->have_mi) {
        return;
    }
    // LDUs since the last one: by the clock, rounded to the nearest that is an LDU1 (even) or an LDU2 (odd) as this
    // one is, so the clock may be off by almost an LDU
    int32_t ms = (int32_t)(now_ms - c->last_ms) + (c->last - half) * P25_CRYPT_LDU_MS;
    int superframes = (ms + P25_CRYPT_LDU_MS) / (2 * P25_CRYPT_LDU_MS);

    if (superframes < 0) {
        superframes = 0;
    }
    for (int i = 0; i < superframes; i++) {
        p25_crypt_mi_next(c->mi);
        c->have_stream = false;
    }
    c->last = (int8_t)half;
    c->last_ms = now_ms;
}

void p25_crypt_rx_lost(p25_crypt_t *c)
{
    c->have_mi = false;
    c->have_stream = false;
    c->last = -1;
}

#define CHECK_BAD   15 // against 1 for a good frame: about their likelihoods, wrong key to right key
#define CHECK_WRONG (-30)
#define CHECK_MIN   (-45) // 0.9 s of speech until the key is trusted again
#define CHECK_MAX   30

void p25_key_check_call(p25_key_check_t *c)
{
    if (c->score > 0) {
        c->score = 0;
    }
}

bool p25_key_check_frame(p25_key_check_t *c, uint16_t kid, const uint8_t u88[88])
{
    if (c->kid != kid) {
        c->kid = kid;
        c->score = 0;
        c->wrong = false;
    }
    int pitch = 0; // b0's top 6 bits
    for (int i = 0; i < 6; i++) {
        pitch = (pitch << 1) | (u88[i] & 1);
    }
    int score = c->score + (((pitch >= (208 >> 2)) && (pitch != (216 >> 2))) ? -CHECK_BAD : 1);
    c->score = (int8_t)((score < CHECK_MIN) ? CHECK_MIN : (score > CHECK_MAX) ? CHECK_MAX : score);
    if (c->score <= CHECK_WRONG) {
        c->wrong = true;
    } else if (c->score >= 0) {
        c->wrong = false;
    }
    return c->wrong;
}
