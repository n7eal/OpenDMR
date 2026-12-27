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

#ifndef DM32_P25_KEYS_H
#define DM32_P25_KEYS_H

#include <stdbool.h>
#include <stdint.h>

// The P25 AES-256 keys the CPS writes (a custom data block): version 1, how many, then P25_KEYS_MAX places of
// {key ID (16 bits, big endian), algorithm ID (0x84), key length (32), key}. Only the key IDs are kept in the RAM; a
// key is read from the flash when a transmission or a received call needs it. Stored as it is, not protected: whoever
// has the radio, a codeplug file or a flash dump has the keys. No screen and no cable command shows them, but a
// codeplug read over the cable has them in it.
#define P25_KEYS_MAX 32
#define P25_KEY_SIZE 32

void p25_keys_load(void); // at power on
bool p25_keys_has(uint16_t kid);
bool p25_keys_get(uint16_t kid, uint8_t key[P25_KEY_SIZE]); // false: none with that ID, key as it was. Any task
// The next key ID of the table in its order, from kid (0: none), in direction (1, -1); 0: before the first, kid
// itself after the last
uint16_t p25_keys_step(uint16_t kid, int direction);

#endif
