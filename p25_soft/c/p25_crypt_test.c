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

/*
 * PC test of P25's AES-256 (src/services/p25_crypt.c): the block cipher (FIPS 197), the MI's shift register and the key
 * stream (openssl's -aes-256-ofb), where each voice frame's part is, and the receiver's place in the superframes.
 */

#include <stdio.h>
#include <string.h>

#include "p25_crypt.h"

static int failures;

#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            printf("FAIL line %d: %s\n", __LINE__, #x);                                                                \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static p25_crypt_t c;

static void unhex(const char *hex, uint8_t *out)
{
    unsigned v;

    for (int i = 0; sscanf(&hex[2 * i], "%2x", &v) == 1; i++) {
        out[i] = (uint8_t)v;
        if (!hex[2 * i + 2]) {
            break;
        }
    }
}

// Voice frame k's 11 octets of key stream
static void mask(bool ldu2, int k, uint8_t out[11])
{
    uint8_t u[88] = {0};

    CHECK(p25_crypt_voice(&c, ldu2, k, u));
    memset(out, 0, 11);
    for (int i = 0; i < 88; i++) {
        out[i >> 3] |= (uint8_t)(u[i] << (7 - (i & 7)));
    }
}

static void check_mask(bool ldu2, int k, const char *hex)
{
    uint8_t want[11], got[11];

    unhex(hex, want);
    mask(ldu2, k, got);
    CHECK(memcmp(want, got, sizeof(got)) == 0);
}

static void set_key(void)
{
    uint8_t key[32];

    for (int i = 0; i < 32; i++) {
        key[i] = (uint8_t)i;
    }
    p25_crypt_set_key(&c, key);
}

static void step(uint8_t mi[9], int n)
{
    for (int i = 0; i < n; i++) {
        p25_crypt_mi_next(mi);
    }
}

// An LDU's first voice frame heard at ms: the MI n superframes after start then?
static void ldu_at(bool ldu2, uint32_t ms, const uint8_t start[9], int n)
{
    uint8_t want[9];

    memcpy(want, start, 9);
    step(want, n);
    p25_crypt_rx_ldu(&c, ldu2, ms);
    CHECK(memcmp(c.mi, want, 9) == 0);
}

int main(void)
{
    uint8_t in[16], out[16], want[16], mi[9], u[88], was[88];

    // FIPS 197, C.3
    set_key();
    unhex("00112233445566778899aabbccddeeff", in);
    unhex("8ea2b7ca516745bfeafc49904b496089", want);
    p25_crypt_block(&c, in, out);
    CHECK(memcmp(out, want, 16) == 0);

    // the MI: 64 steps, twice
    unhex("1234567890abcdef00", mi);
    p25_crypt_set_mi(&c, mi);
    unhex("6fe2802aa403828b00", want);
    p25_crypt_mi_next(mi);
    CHECK(memcmp(mi, want, 9) == 0);
    unhex("ff35b1909449b83500", want);
    p25_crypt_mi_next(mi);
    CHECK(memcmp(mi, want, 9) == 0);

    // the key stream: openssl enc -aes-256-ofb -K 000102..1f -iv 1234567890abcdef6fe2802aa403828b of 240 octets 0
    check_mask(false, 0, "b211c416bad58d14025a5a");
    check_mask(false, 7, "79f44aed2c0a11d8d27108");
    check_mask(false, 8, "c47159a6e69824ee8ef72c");
    check_mask(true, 0, "8c86ec2be0fe20cdadf69f");
    check_mask(true, 7, "53630c936d68970bf64443");
    check_mask(true, 8, "d9dd05c96cdbf3e7e53039");

    // there and back; nothing without a key or an MI, or past the ninth frame
    for (int i = 0; i < 88; i++) {
        u[i] = was[i] = (uint8_t)((i * 7 / 3) & 1);
    }
    CHECK(p25_crypt_voice(&c, true, 4, u) && (memcmp(u, was, 88) != 0));
    CHECK(p25_crypt_voice(&c, true, 4, u) && (memcmp(u, was, 88) == 0));
    CHECK(!p25_crypt_voice(&c, false, 9, u) && !p25_crypt_voice(&c, false, -1, u));
    p25_crypt_rx_lost(&c);
    CHECK(!p25_crypt_voice(&c, false, 0, u));
    p25_crypt_wipe(&c);
    unhex("1234567890abcdef00", mi);
    p25_crypt_set_mi(&c, mi);
    CHECK(!p25_crypt_voice(&c, false, 0, u) && (memcmp(u, was, 88) == 0));
    for (unsigned i = 0; i < sizeof(c.round); i++) {
        CHECK(c.round[i] == 0);
    }

    // the superframes by the clock, whatever is lost; the first voice frame is in 27 ms after its LDU's start, some
    // jitter either way
    set_key();
    for (int late = -80; late <= 80; late += 40) {
        uint32_t t = 0xFFFFFF00u; // the milliseconds wrapping

        p25_crypt_rx_mi(&c, mi, t);
        ldu_at(false, t + 27 + (uint32_t)late, mi, 0);
        ldu_at(true, t + 207, mi, 0);
        ldu_at(false, t + 387, mi, 1); // no MI from that LDU2
        ldu_at(false, t + 747 + (uint32_t)late, mi, 2); // an LDU2 lost
        ldu_at(true, t + 1287, mi, 3); // two LDUs lost
        p25_crypt_rx_mi(&c, mi, t);
        ldu_at(true, t + 207 + (uint32_t)late, mi, 0); // the LDU1 lost
        p25_crypt_rx_mi(&c, mi, t);
        ldu_at(false, t + 387 + (uint32_t)late, mi, 1); // both
    }

    // the MI a transmission starts with: another for each seed and key, never 0, the ninth octet 0
    uint8_t seed[40] = {0}, a[9], b[9];

    p25_crypt_new_mi(&c, seed, sizeof(seed), a);
    seed[39] = 1;
    p25_crypt_new_mi(&c, seed, sizeof(seed), b);
    CHECK((memcmp(a, b, 8) != 0) && (a[8] == 0) && (b[8] == 0));
    seed[39] = 0;
    seed[0] = 1;
    p25_crypt_new_mi(&c, seed, sizeof(seed), b);
    CHECK(memcmp(a, b, 8) != 0);

    if (failures == 0) {
        printf("OK\n");
    }
    return failures ? 1 : 0;
}
