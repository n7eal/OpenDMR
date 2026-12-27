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

#include <stddef.h>

#include "custom_data.h"
#include "flash.h"
#include "p25_crypt.h"
#include "p25_keys.h"

#define VERSION 1

typedef struct {
    uint8_t kid[2]; // big endian
    uint8_t algid;
    uint8_t length;
    uint8_t key[P25_KEY_SIZE];
} record_t;

typedef struct {
    uint8_t version;
    uint8_t count;
    record_t records[P25_KEYS_MAX];
} table_t; // as stored: octets only, no padding

_Static_assert(sizeof(table_t) == 1154, "the block the CPS writes");

static uint16_t kids[P25_KEYS_MAX]; // by the place in the table; 0: none, or a record not of this kind
static int count;                   // places in use

static uint16_t kid_of(const uint8_t header[4])
{
    return ((header[2] == P25_ALGID_AES256) && (header[3] == P25_KEY_SIZE)) ? (uint16_t)((header[0] << 8) | header[1])
                                                                            : 0;
}

// The block's address for flash_read(); 0: none
static uint32_t find_table(void)
{
    uint32_t length = 0;
    uint32_t address = custom_data_find(CUSTOM_DATA_TYPE_P25_KEYS, &length);

    return (length == sizeof(table_t)) ? address : 0;
}

static uint32_t record_address(uint32_t table, int place)
{
    return table + offsetof(table_t, records) + (uint32_t)place * sizeof(record_t);
}

static int place_of(uint16_t kid)
{
    for (int i = 0; (kid != 0) && (i < count); i++) {
        if (kids[i] == kid) {
            return i;
        }
    }
    return -1;
}

void p25_keys_load(void)
{
    uint32_t table = find_table();
    uint8_t head[2];

    count = 0;
    if ((table == 0) || !flash_read(table, head, sizeof(head)) || (head[0] != VERSION)) {
        return;
    }
    int stored = (head[1] > P25_KEYS_MAX) ? P25_KEYS_MAX : head[1];

    for (int i = 0; i < stored; i++) {
        uint8_t header[4];

        kids[i] = flash_read(record_address(table, i), header, sizeof(header)) ? kid_of(header) : 0;
    }
    count = stored;
}

bool p25_keys_has(uint16_t kid)
{
    return place_of(kid) >= 0;
}

bool p25_keys_get(uint16_t kid, uint8_t key[P25_KEY_SIZE])
{
    int place = place_of(kid);
    uint32_t table = (place >= 0) ? find_table() : 0;
    uint8_t header[4];

    // the ID again: the CPS may have written another table since the power on
    return (table != 0) && flash_read(record_address(table, place), header, sizeof(header)) &&
           (kid_of(header) == kid) &&
           flash_read(record_address(table, place) + offsetof(record_t, key), key, P25_KEY_SIZE);
}

uint16_t p25_keys_step(uint16_t kid, int direction)
{
    for (int i = place_of(kid) + direction; (i >= 0) && (i < count); i += direction) {
        if (kids[i] != 0) {
            return kids[i];
        }
    }
    return (direction > 0) ? kid : 0;
}
