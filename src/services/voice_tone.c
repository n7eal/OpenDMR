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
 * OpenDMR: the tone of the voice transmitted (voice_tone.h): one or two second-order filters on the mic.
 */

#include "voice_tone.h"

#define SECTIONS   2
#define COEF_SHIFT 14
#define FINE       4 // the samples between and in the filters in 1 / 16

// RBJ filters (Butterworth, shelves S = 1) at 8 kHz: b0, b1, b2, a1, a2 in 1 / 16384 (a0 = 1); all 0: none
static const int32_t TONES[VOICE_TONES][SECTIONS][5] = {
    [VOICE_TONE_LOW_CUT] = {{13117, -26234, 13117, -25576, 10508}},                                 // high-pass 400 Hz
    [VOICE_TONE_BRIGHT] = {{23888, -9122, 4717, 287, 2812}},                                  // +6 dB over 1.8 kHz
    [VOICE_TONE_TREBLE] = {{13488, -26976, 13488, -26459, 11107},
                           {30981, -22796, 8333, -2760, 2893}}, // high-pass 350 Hz, +9 dB over 1.5 kHz
};

static int32_t state[SECTIONS][4]; // x1, x2, y1, y2: they go on from the last transmission, 10 ms of nothing heard

void voice_tone_block(int16_t *x, int n, uint8_t tone)
{
    if ((tone == VOICE_TONE_NORMAL) || (tone >= VOICE_TONES)) {
        return;
    }
    for (int i = 0; i < n; i++) {
        int32_t v = (int32_t)x[i] * (1 << FINE);

        for (int s = 0; s < SECTIONS; s++) {
            const int32_t *c = TONES[tone][s];
            int32_t *z = state[s];

            if (c[0] == 0) {
                break;
            }
            int32_t y = (int32_t)((((int64_t)c[0] * v) + ((int64_t)c[1] * z[0]) + ((int64_t)c[2] * z[1]) -
                                   ((int64_t)c[3] * z[2]) - ((int64_t)c[4] * z[3])) >>
                                  COEF_SHIFT);

            z[1] = z[0];
            z[0] = v;
            z[3] = z[2];
            z[2] = y;
            v = y;
        }
        v >>= FINE;
        x[i] = (int16_t)((v > 32767) ? 32767 : ((v < -32768) ? -32768 : v));
    }
}
