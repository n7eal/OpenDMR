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

// PC test of src/services/mic_gains.c on a simulated flash: each digital mode's own gain, kept over a restart. Exit 1: a
// check failed.

#include <stdio.h>
#include <string.h>
#include "codeplug.h"
#include "flashsim.h"
#include "settings.h"
#include "mic_gains.h"

settings_t settings;
static void (*saver)(void);

void power_off_save_register(void (*save)(void))
{
    saver = save;
}

void debug_log(const char *format, ...)
{
    (void)format;
}

static int failed;

#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            printf("FAILED line %d: %s\n", __LINE__, #x);                                                              \
            failed++;                                                                                                  \
        }                                                                                                              \
    } while (0)

static void restart(void)
{
    memset(&mic_gains, 0xEE, sizeof(mic_gains));
    mic_gains_load();
}

static bool all(uint8_t dmr, uint8_t p25, uint8_t nxdn, uint8_t ysf, uint8_t dstar, uint8_t m17)
{
    return (mic_gain_of(CODEPLUG_MODE_DMR) == dmr) && (mic_gain_of(CODEPLUG_MODE_P25) == p25) &&
           (mic_gain_of(CODEPLUG_MODE_NXDN) == nxdn) && (mic_gain_of(CODEPLUG_MODE_YSF) == ysf) &&
           (mic_gain_of(CODEPLUG_MODE_DSTAR) == dstar) && (mic_gain_of(CODEPLUG_MODE_M17) == m17);
}

int main(void)
{
    flashsim_reset();
    settings.mic_gain_dmr = 13; // the one gain of a radio from before
    restart();
    CHECK(all(13, 13, 13, 13, 13, 13));
    CHECK(flashsim_pages == 0); // nothing written until something is changed

    settings.mic_gain_dmr = 16; // DMR changed alone, the list left: the others stay
    mic_gains_save();
    restart();
    CHECK(all(16, 13, 13, 13, 13, 13));

    mic_gains = (mic_gains_t){.p25 = 1, .nxdn = 2, .ysf = 3, .dstar = 0, .m17 = 20};
    mic_gains_changed();
    CHECK(saver != NULL);
    saver(); // switched off in the menu
    restart();
    CHECK(all(16, 1, 2, 3, 0, 20));

    mic_dstar_tone = 3; // the D-STAR TX tone, in the same block
    mic_gains_save();
    mic_dstar_tone = 0;
    restart();
    CHECK((mic_dstar_tone == 3) && all(16, 1, 2, 3, 0, 20));
    mic_dstar_tone = 9; // damaged: Normal
    mic_gains_save();
    restart();
    CHECK(mic_dstar_tone == 0);
    mic_gains_save();

    unsigned pages = flashsim_pages;

    mic_gains_save(); // the same: no write
    CHECK(flashsim_pages == pages);

    mic_gains.ysf = 0xFF; // damaged: the DMR one
    mic_gains_save();
    restart();
    CHECK(all(16, 1, 2, 16, 0, 20));
    printf(failed ? "%d failed\n" : "ok\n", failed);
    return failed ? 1 : 0;
}
