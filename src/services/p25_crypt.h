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

#ifndef DM32_P25_CRYPT_H
#define DM32_P25_CRYPT_H

#include <stdbool.h>
#include <stdint.h>

// P25 Phase 1 voice encryption, AES-256 in output feedback (TIA-102.AAAD, ALGID 0x84): no hardware, no RTOS, tested on
// the PC (p25_soft/c/p25_crypt_test.c).
//
// The message indicator (MI, 72 bits, the last 8 zero) of a superframe (LDU1 + LDU2) comes before it: in the HDU for
// the first one, in each LDU2 for the next one, which is the last one stepped 64 times through a shift register. So a
// receiver that missed one goes on by itself. The key and the MI give 240 octets of key stream for a superframe, each
// voice frame's 88 bits taking 11 of them. The link control and the low speed data are sent in clear.
#define P25_ALGID_AES256   0x84
#define P25_CRYPT_KEY_SIZE 32
#define P25_CRYPT_MI_SIZE  9
#define P25_CRYPT_STREAM   240
#define P25_CRYPT_LDU_MS   180

typedef struct {
    uint8_t round[240];               // AES-256's 15 round keys
    uint8_t stream[P25_CRYPT_STREAM]; // of the superframe whose MI is mi
    uint8_t mi[P25_CRYPT_MI_SIZE];
    bool have_key;
    bool have_mi;     // mi is known
    bool have_stream; // stream belongs to it
    // receiving: where the superframe is, by the clock, so an LDU lost doesn't put the key stream out of step
    int8_t last;      // the last LDU: 0 LDU1, 1 LDU2 of mi's superframe; -1: none of it yet
    uint32_t last_ms; // when its first voice frame came
} p25_crypt_t;

void p25_crypt_wipe(p25_crypt_t *c); // no key, nothing of it left
void p25_crypt_set_key(p25_crypt_t *c, const uint8_t key[P25_CRYPT_KEY_SIZE]);
void p25_crypt_block(const p25_crypt_t *c, const uint8_t in[16], uint8_t out[16]); // AES-256, one block

void p25_crypt_mi_next(uint8_t mi[P25_CRYPT_MI_SIZE]); // the next superframe's
// The superframe with this MI from now on (transmitting; receiving p25_crypt_rx_mi())
void p25_crypt_set_mi(p25_crypt_t *c, const uint8_t mi[P25_CRYPT_MI_SIZE]);
// An MI to start a transmission with, never 0, from a seed that no other transmission with this key has had, on this
// radio or another one (a key stream used twice gives both voices away): a MAC of it with the key
void p25_crypt_new_mi(const p25_crypt_t *c, const void *seed, uint32_t length, uint8_t mi[P25_CRYPT_MI_SIZE]);
// Voice frame k (0 - 8) of an LDU1 / LDU2, one bit an octet as c/imbe has them, encrypted or decrypted in place.
// False: no key or no MI, u88 as it was
bool p25_crypt_voice(p25_crypt_t *c, bool ldu2, int k, uint8_t u88[88]);

// Receiving. An MI from an HDU or an LDU2 just complete (after that LDU2's voice): the next LDU starts its superframe
void p25_crypt_rx_mi(p25_crypt_t *c, const uint8_t mi[P25_CRYPT_MI_SIZE], uint32_t now_ms);
// The first voice frame of an LDU is in: the MI moved on to its superframe, by what was missed since
void p25_crypt_rx_ldu(p25_crypt_t *c, bool ldu2, uint32_t now_ms);
void p25_crypt_rx_lost(p25_crypt_t *c); // the call ended: no MI until the next one received

// Another key under the same key ID: P25 has nothing to tell it by, but speech has. A frame's pitch (b0) is 0 - 207 (216 -
// 219 silence); with the wrong key one frame in six has another value, which is seen after about 0.4 s.
typedef struct {
    uint16_t kid;
    int8_t score; // over 0: the frames looked like speech, under 0: like noise
    bool wrong;
} p25_key_check_t;

void p25_key_check_call(p25_key_check_t *c); // a call begins: a key found wrong stays so until its frames are speech
// A frame decrypted with the key kid, received without bit errors in its pitch: true when the key is the wrong one
bool p25_key_check_frame(p25_key_check_t *c, uint16_t kid, const uint8_t u88[88]);

#endif
