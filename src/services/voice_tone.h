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

#ifndef DM32_VOICE_TONE_H
#define DM32_VOICE_TONE_H

#include <stdint.h>

// The tone of our voice in D-STAR (mic_gains.h mic_dstar_tone); the other modes' is always Normal. The encoder gets the
// voice with its bass (mic_level_block()), for the pitch, and shapes the spectrum it sends with this (the encoders'
// `shape`: vocoder/c/ambe/ambe.h, p25/c/imbe/imbe.h). M17's Codec 2 has no shape: mic_level.c takes its bass off
typedef enum {
    VOICE_TONE_NORMAL,  // what is under 250 Hz off, as mic_level.c does for M17
    VOICE_TONE_LOW_CUT, // less bass
    VOICE_TONE_BRIGHT,  // more treble
    VOICE_TONE_TREBLE,  // less bass and still more treble
    VOICE_TONES,
} voice_tone_t;

const int16_t *voice_tone_shape(uint8_t tone); // log2 of the gain in Q12 at 0, 125 .. 4000 Hz; out of range: Normal's

#endif
