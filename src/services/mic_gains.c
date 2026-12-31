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
 * OpenDMR, service: the digital modes' microphone gains (mic_gains.h).
 */

#include <string.h>
#include "codeplug.h"
#include "custom_data.h"
#include "power.h"
#include "settings.h"
#include "util.h"
#include "mic_gains.h"
#include "voice_tone.h"

#define MIC_GAINS_VERSION 1

typedef struct {
    uint8_t version;
    mic_gains_t gains;
    uint8_t dstar_tone; // a voice_tone_t; 0, Normal, before it was used
    uint8_t reserved;   // 0
} stored_t;

mic_gains_t mic_gains;
uint8_t mic_dstar_tone;

static bool read_stored(stored_t *s)
{
    return custom_data_read(CUSTOM_DATA_TYPE_MIC_GAINS, (uint8_t *)s, sizeof(*s)) && (s->version == MIC_GAINS_VERSION);
}

// A stored value out of range (a damaged block): the DMR one
static uint8_t valid(uint8_t gain)
{
    return (gain <= MIC_GAIN_DIGITAL_MAX) ? gain : settings.mic_gain_dmr;
}

void mic_gains_load(void)
{
    stored_t s;

    if (!read_stored(&s)) {
        memset(&mic_gains, settings.mic_gain_dmr, sizeof(mic_gains));
        mic_dstar_tone = VOICE_TONE_NORMAL;
        return;
    }
    mic_gains.p25 = valid(s.gains.p25);
    mic_gains.nxdn = valid(s.gains.nxdn);
    mic_gains.ysf = valid(s.gains.ysf);
    mic_gains.dstar = valid(s.gains.dstar);
    mic_gains.m17 = valid(s.gains.m17);
    mic_dstar_tone = (s.dstar_tone < VOICE_TONES) ? s.dstar_tone : (uint8_t)VOICE_TONE_NORMAL;
}

void mic_gains_save(void)
{
    stored_t now = {.version = MIC_GAINS_VERSION, .gains = mic_gains, .dstar_tone = mic_dstar_tone};
    stored_t before;

    if (!read_stored(&before) || (memcmp(&before, &now, sizeof(now)) != 0)) {
        (void)custom_data_write(CUSTOM_DATA_TYPE_MIC_GAINS, (const uint8_t *)&now, sizeof(now));
    }
}

void mic_gains_changed(void)
{
    power_off_save_register(mic_gains_save);
}

uint8_t mic_gain_of(uint8_t mode)
{
    uint8_t gain = settings.mic_gain_dmr;

    if (mode == CODEPLUG_MODE_P25) {
        gain = mic_gains.p25;
    } else if (mode == CODEPLUG_MODE_NXDN) {
        gain = mic_gains.nxdn;
    } else if (mode == CODEPLUG_MODE_YSF) {
        gain = mic_gains.ysf;
    } else if (mode == CODEPLUG_MODE_DSTAR) {
        gain = mic_gains.dstar;
    } else if (mode == CODEPLUG_MODE_M17) {
        gain = mic_gains.m17;
    }
    return MIN(gain, MIC_GAIN_DIGITAL_MAX);
}
