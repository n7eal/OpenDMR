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
 * OpenDMR: the tone of the voice transmitted (voice_tone.h).
 *
 * The filters were on the mic first: with the bass off, the encoder took the ends of a deep voice's words, where little
 * but the bass is left, for noise and they came out raspy (a voice of 55 - 130 Hz, 2026-12-31).
 */

#include "voice_tone.h"

#define POINTS 33 // every 125 Hz

// Second-order filters (Butterworth, shelves S = 1): Normal the 250 Hz high-pass of mic_level.c over its 100 Hz one; the
// others that and their own
static const int16_t SHAPES[VOICE_TONES][POINTS] = {
    [VOICE_TONE_NORMAL] = {
        -10861, -7385, -1974, -510, -168, -68, -32, -16, -9, -5, -3, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
    },
    [VOICE_TONE_LOW_CUT] = { // a high-pass at 400 Hz with it
        -20410, -20410, -8000, -2971, -1166, -506, -244, -128, -72, -42, -26, -16, -11, -7, -5, -3, -2, -1, -1, -1,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    },
    [VOICE_TONE_BRIGHT] = { // +6 dB over 1.8 kHz with it
        -10861, -7385, -1973, -506, -155, -36, 37, 114, 219, 367, 567, 825, 1139, 1499, 1884, 2273, 2642, 2975,
        3258, 3488, 3668, 3803, 3900, 3968, 4014, 4044, 4062, 4073, 4078, 4081, 4082, 4082, 4082,
    },
    [VOICE_TONE_TREBLE] = { // a high-pass at 350 Hz and +9 dB over 1.5 kHz with it
        -20410, -19665, -6660, -2156, -732, -191, 133, 449, 832, 1302, 1850, 2447, 3055, 3638, 4167, 4626, 5006,
        5310, 5545, 5721, 5850, 5943, 6007, 6051, 6081, 6099, 6111, 6117, 6121, 6122, 6123, 6123, 6123,
    },
};

const int16_t *voice_tone_shape(uint8_t tone)
{
    return SHAPES[(tone < VOICE_TONES) ? tone : VOICE_TONE_NORMAL];
}
