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

#ifndef DM32_MIC_GAINS_H
#define DM32_MIC_GAINS_H

#include <stdint.h>

// The digital modes' transmit levels, each its own, 0 .. MIC_GAIN_DIGITAL_MAX dB, MIC_LEVEL_NORMAL (16) the usual one
// (mic_level.h). DMR's is settings.mic_gain_dmr (SSB's microphone gain too); the others in OpenDMR's custom data block "DT" 0x12 (0x44540012: a version byte, then mic_gains_t).
// Until that block is written they are the DMR one as it was at the start, the gain of all the digital modes before.
#define MIC_GAIN_DIGITAL_MAX 20

typedef struct {
    uint8_t p25;
    uint8_t nxdn;
    uint8_t ysf;
    uint8_t dstar;
    uint8_t m17;
} mic_gains_t;

extern uint8_t mic_dstar_tone;      // D-STAR's voice_tone_t (voice_tone.h), in the same block after them
extern mic_gains_t mic_gains; // changed by the Sound options, taken at each transmission

void mic_gains_load(void);         // after settings_load() and the flash
void mic_gains_changed(void);      // a gain changed in the menu: also saved at a power off in it
void mic_gains_save(void);         // written when it differs from the stored one
uint8_t mic_gain_of(uint8_t mode); // of a codeplug_mode_t; the DMR one for a mode without its own

#endif
