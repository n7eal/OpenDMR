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
 * PC test of the encrypted calls of P25's receiver and transmitter: src/services/p25_radio.c itself (included, with
 * p25-core and a radio of stubs around it) and p25_keys.c. A transmission's dibits, as they go into the transmit FIFO,
 * are given to the receiver: the voice played is the one sent, or nothing is.
 */

#include <stdio.h>
#include <stdlib.h>

#include "../../src/services/p25_radio.c"

static int failures;

#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            printf("FAIL line %d: %s\n", __LINE__, #x);                                                                \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

/* ---- the radio around it ---- */

#define LDUS 8
static uint8_t air[(LDUS + 4) * P25_FRAME_MAX];
static int air_n;
static uint32_t clock_ms;
static bool keyed;         // the RF on
static int ptt_polls;      // afrx_ptt_held() true so many times yet
static codeplug_channel_t tuned;
static int16_t played[IMBE_N];
static int frames_played;
static uint32_t rtc = 1767225600u;

settings_t settings;

TickType_t xTaskGetTickCount(void) { return pdMS_TO_TICKS(clock_ms); }
void vTaskDelay(TickType_t t) { (void)t; }
void vPortEnterCritical(void) {}
void vPortExitCritical(void) {}
uint32_t datetime_now(void) { return rtc; }
uint32_t systime_get_us(void) { return clock_ms * 1000u; }
uint32_t codeplug_get_dmr_id(void) { return 1234567; }
bool codeplug_get_contact(int i, codeplug_contact_t *c) { (void)i; (void)c; return false; }
int codeplug_rx_group_contact(int g, int i) { (void)g; (void)i; return 0; }
bool codeplug_frequency_is_valid(uint32_t f) { return f != 0; }
bool radio_get_channel(codeplug_channel_t *c) { *c = tuned; return true; }
uint32_t radio_rx_frequency(void) { return 44000000; }
bool radio_p25_follow_allowed(void) { return false; }
bool radio_p25_follow_frequency(uint32_t f) { (void)f; return false; }
void radio_eco_activity(void) {}
bool ui_post(const ui_event_t *e) { (void)e; return true; }
void last_heard_add(uint32_t id, uint32_t tg, uint8_t ts, const char *t) { (void)id; (void)tg; (void)ts; (void)t; }
bool dmr_ids_lookup_for(uint8_t mode) { (void)mode; return false; }
void dmr_ids_caller_text(uint32_t id, char *t, size_t n) { (void)id; (void)t; (void)n; }
bool p25_lockouts_has(uint16_t tg) { (void)tg; return false; }
uint32_t extra_options_p25_hang_ms(void) { return 0; }
void p25_demod_init(p25_demod *d, p25_demod_cb cb, void *ctx) { (void)d; (void)cb; (void)ctx; }
void p25_demod_samples(p25_demod *d, const int16_t *x, int n) { (void)d; (void)x; (void)n; }
void voice_play_prepare(void) {}
void voice_play_end(void) {}
int16_t *voice_play_frame(void) { return played; }
void voice_play_put(void) { frames_played++; }
bool afrx_start(const afrx_ops_t *o) { o->rx_init(); return true; }
void afrx_stop(void) {}
bool afrx_running(const afrx_ops_t *o) { (void)o; return true; }
void afrx_ptt(bool on) { (void)on; }
bool afrx_ptt_held(void) { return ptt_polls-- > 0; }
bool afrx_transmitting(void) { return false; }
void afrx_fifo_prepare(uint32_t scale) { (void)scale; }
bool afrx_fifo_key(bool low) { (void)low; keyed = true; return true; }
uint32_t afrx_fifo_finish(bool k) { (void)k; return 0; }
bool sound_voice_take(int16_t x[80]) { memset(x, 0, 80 * sizeof(x[0])); return true; }
uint32_t p25_phy_tx_room(void) { return 100000; }
void p25_phy_tx_put(const uint8_t *d, int n)
{
    CHECK(air_n + n <= (int)sizeof(air));
    memcpy(&air[air_n], d, (size_t)n);
    air_n += n;
}
void p25_phy_tx_frame(uint32_t fn, uint8_t u88[88]) // a voice frame of its own for each number
{
    for (int i = 0; i < 88; i++) {
        u88[i] = (uint8_t)(((fn * 2654435761u) >> (i % 29)) & 1);
    }
    u88[0] = 0; // a pitch that speech has (p25_key_check_frame())
}

/* the codec: the frame's number found in what would be played, to compare */
static int heard_fn[LDUS * 9 + 1];
static int heard_n;
static int garbage;
void imbe_dec_init(imbe_decoder *d) { (void)d; }
int imbe_dec_parms_frame(imbe_decoder *d, const uint8_t u88[88], const imbe_errors *e, int16_t out[IMBE_N])
{
    (void)d;
    (void)e;
    (void)out;
    for (uint32_t fn = 0; fn < LDUS * 9; fn++) {
        uint8_t want[88];

        p25_phy_tx_frame(fn, want);
        if (memcmp(want, u88, 88) == 0) {
            heard_fn[heard_n++] = (int)fn;
            return 'V';
        }
    }
    garbage++;
    return 'V';
}
void imbe_enc_init(imbe_encoder *e) { (void)e; }
int imbe_enc_frame(imbe_encoder *e, const int16_t x[IMBE_N], uint8_t u[88]) { (void)e; (void)x; (void)u; return 0; }

/* the flash with the CPS's block of keys */
static uint8_t block[1154];
static uint32_t block_length = sizeof(block);
uint32_t custom_data_find(uint32_t type, uint32_t *length)
{
    CHECK(type == 0x4454000C);
    *length = block_length;
    return block_length ? 0x1000 : 0;
}
bool flash_read(uint32_t address, uint8_t *data, uint32_t length)
{
    CHECK((address >= 0x1000) && (address + length <= 0x1000 + sizeof(block)));
    memcpy(data, &block[address - 0x1000], length);
    return true;
}

static void add_key(int place, uint16_t kid, uint8_t first)
{
    uint8_t *r = &block[2 + 36 * place];

    block[0] = 1;
    block[1] = (uint8_t)(place + 1);
    r[0] = (uint8_t)(kid >> 8);
    r[1] = (uint8_t)kid;
    r[2] = 0x84;
    r[3] = 32;
    for (int i = 0; i < 32; i++) {
        r[4 + i] = (uint8_t)(first + i);
    }
    p25_keys_load();
}

/* ---- a call sent and heard ---- */

static void send(uint16_t kid, int ldus)
{
    air_n = 0;
    keyed = false;
    p25_tx_source = 1;
    p25_radio_set_target(0x293, 100);
    p25_radio_set_key(kid);
    ptt_polls = ldus * 18 - 1; // two of the mic's buffers a voice frame
    transmit();
    clock_ms += 5000;
}

static int syncs_bad; // LDU2s whose encryption sync could not be read

static void listen_from(uint16_t channel_kid) // the channel tuned
{
    memset(&tuned, 0, sizeof(tuned));
    tuned.mode = CODEPLUG_MODE_P25;
    codeplug_set_p25_key(&tuned, channel_kid);
    p25_radio_start();
    heard_n = garbage = frames_played = syncs_bad = 0;
}

static p25_call_t seen; // the call before its end

// The dibits [from, to) of the air into the receiver at their time
static void hear(int from, int to)
{
    static uint32_t part;

    for (int i = from; i < to; i++) {
        if (++part == 24) { // 4800 a second
            part = 0;
            clock_ms += 5;
        }
        uint32_t ldus = p25_radio_stats.ldus;
        receive(air[i]);
        if ((p25_radio_stats.ldus != ldus) && (rx.frame.duid == P25_DUID_LDU2) && !rx.frame.es.ok) {
            syncs_bad++;
        }
        if (call.active) {
            seen = call;
        }
        poll();
    }
}

static void lose(int dibits)
{
    clock_ms += (uint32_t)dibits * 5 / 24;
    p25_rx_init(&rx, P25_NAC_ANY); // as on_dibit() when the signal is lost
    ldu_voiced = 0;
}

// The dibits of the LDU2 at `at` that carry its encryption sync, and no others, changed
static void spoil_sync(int at)
{
    static const uint8_t imbe[9][18];
    static uint8_t a[P25_FRAME_MAX], b[P25_FRAME_MAX];
    p25_es es = {.algid = 0x80};
    int n = 0;

    p25_tx_ldu(a, 0x293, P25_DUID_LDU2, imbe, NULL, &es, NULL, TX_STATUS);
    memset(&es, 0xA5, sizeof(es));
    p25_tx_ldu(b, 0x293, P25_DUID_LDU2, imbe, NULL, &es, NULL, TX_STATUS);
    for (int i = 0; i < P25_FRAME_MAX; i++) {
        if (a[i] != b[i]) {
            air[at + i] ^= 3;
            n++;
        }
    }
    CHECK(n > 40);
}

static bool heard_run(int from, int to) // just the frames [from, to), in order
{
    bool ok = (heard_n == (to - from)) && (garbage == 0) && (frames_played == heard_n);

    for (int i = 0; ok && (i < heard_n); i++) {
        ok = heard_fn[i] == from + i;
    }
    if (!ok) {
        printf("  heard %d (%d - %d), garbage %d\n", heard_n, heard_n ? heard_fn[0] : -1,
               heard_n ? heard_fn[heard_n - 1] : -1, garbage);
    }
    return ok;
}

#define HDU 396
#define LDU P25_FRAME_MAX
#define AT(ldu) (HDU + (ldu) * LDU)
#define ALL (LDUS * 9)

int main(void)
{
    static uint8_t clear[sizeof(air)], first[sizeof(air)];
    uint8_t key[32];
    int noise = 0, again = 0;

    add_key(0, 0x1234, 0);
    add_key(1, 7, 100);

    /* p25_keys.c */
    CHECK(p25_keys_has(0x1234) && p25_keys_has(7) && !p25_keys_has(0) && !p25_keys_has(0x3412));
    CHECK(p25_keys_get(7, key) && (key[0] == 100) && (key[31] == 131) && !p25_keys_get(8, key));
    CHECK((p25_keys_step(0, 1) == 0x1234) && (p25_keys_step(0x1234, 1) == 7) && (p25_keys_step(7, 1) == 7));
    CHECK((p25_keys_step(7, -1) == 0x1234) && (p25_keys_step(0x1234, -1) == 0) && (p25_keys_step(0, -1) == 0));

    /* codeplug.h */
    memset(&tuned, 0, sizeof(tuned));
    tuned.mode = CODEPLUG_MODE_P25;
    CHECK(codeplug_p25_key(&tuned) == 0);
    tuned.libre_dmr_flag1 = CODEPLUG_FLAG1_OPTIONAL_DMR_ID;
    codeplug_set_p25_key(&tuned, 0xFEDC);
    CHECK((codeplug_p25_key(&tuned) == 0xFEDC) && (codeplug_channel_dmr_id(&tuned) == 0));
    tuned.mode = CODEPLUG_MODE_DMR;
    CHECK((codeplug_p25_key(&tuned) == 0) && (codeplug_channel_dmr_id(&tuned) == 0));
    tuned.mode = CODEPLUG_MODE_P25;
    tuned.libre_dmr_flag1 = CODEPLUG_FLAG1_OPTIONAL_DMR_ID; // a DMR ID that ends in 0x84
    CHECK(codeplug_p25_key(&tuned) == 0);

    /* in clear: heard on any channel */
    send(0, LDUS);
    CHECK(keyed && (air_n == AT(LDUS) + 72));
    memcpy(clear, air, sizeof(clear));
    listen_from(0);
    hear(0, air_n);
    CHECK(heard_run(0, ALL) && !seen.encrypted && !seen.muted && (seen.tgid == 100) && (seen.src == 1234567));
    listen_from(7);
    hear(0, air_n);
    CHECK(heard_run(0, ALL) && !seen.encrypted);

    /* encrypted: heard with the key, on a channel without one too */
    send(0x1234, LDUS);
    CHECK(keyed && (air_n == AT(LDUS) + 72) && (memcmp(clear, air, sizeof(air)) != 0));
    memcpy(first, air, sizeof(first));
    listen_from(0);
    hear(0, air_n);
    CHECK(heard_run(0, ALL) && seen.encrypted && !seen.muted && (seen.algid == 0x84) && (seen.kid == 0x1234));
    CHECK((seen.tgid == 100) && (seen.src == 1234567) && !call.active); // the link control in clear
    listen_from(7);
    hear(0, air_n);
    CHECK(heard_run(0, ALL));

    /* another key stream each time, though the clocks and the noise are the same */
    uint32_t then = clock_ms;
    send(0x1234, LDUS);
    clock_ms = then;
    memcpy(clear, air, sizeof(clear));
    send(0x1234, LDUS);
    CHECK((memcmp(first, air, sizeof(air)) != 0) && (memcmp(clear, air, sizeof(air)) != 0));

    /* heard late: from the superframe after the first encryption sync */
    listen_from(0x1234);
    hear(AT(0), air_n); // no HDU
    CHECK(heard_run(18, ALL));
    listen_from(0x1234);
    hear(AT(1) + 100, air_n);
    CHECK(heard_run(36, ALL));
    listen_from(0); // not known to be encrypted before the first LDU1's link control: noise until then
    hear(AT(0), air_n);
    CHECK((garbage <= 9) && (heard_n == ALL - 18) && (heard_fn[0] == 18));

    /* LDUs lost: the ones after them heard */
    for (int from = 0; from < LDUS - 1; from++) {
        for (int n = 1; (n <= 2) && (from + n < LDUS); n++) {
            listen_from(0);
            hear(0, AT(from));
            lose(n * LDU);
            hear(AT(from + n), air_n);
            CHECK((garbage == 0) && (heard_n == ALL - 9 * n) && (heard_fn[heard_n - 1] == ALL - 1));
        }
    }

    /* an LDU2's encryption sync not readable: the shift register goes on by itself */
    memcpy(clear, air, sizeof(clear));
    spoil_sync(AT(1));
    spoil_sync(AT(5));
    listen_from(0);
    hear(0, air_n);
    CHECK(heard_run(0, ALL) && (syncs_bad == 2));
    memcpy(air, clear, sizeof(air));

    /* without the key, or with another algorithm's: nothing played, and why is known */
    add_key(0, 0x1235, 0);
    listen_from(0);
    hear(0, air_n);
    CHECK((frames_played == 0) && seen.encrypted && seen.muted && (seen.kid == 0x1234) && (seen.algid == 0x84));
    listen_from(7);
    hear(AT(0), air_n);
    CHECK(frames_played == 0);

    /* another key with that ID: noise until its sound tells, then nothing, the calls after it neither */
    for (uint8_t other = 1; other <= 20; other++) {
        memset(&key_check, 0, sizeof(key_check));
        add_key(0, 0x1234, other);
        listen_from(0);
        hear(0, air_n);
        CHECK((heard_n == 0) && (garbage > 0) && (garbage < 60) && seen.wrong_key && !seen.muted);
        noise += garbage;
        hear(0, air_n);
        CHECK((heard_n == 0) && (frames_played == garbage));
        again += garbage;
    }
    printf("noise played, wrong key: %d frames of the first call, %d of the second\n", noise / 20, (again - noise) / 20);
    CHECK((noise / 20 < 25) && (again == noise));

    /* calls in clear are heard all the same, and one with the right key once it sounds like speech */
    send(0, LDUS);
    listen_from(0);
    hear(0, air_n);
    CHECK(heard_run(0, ALL) && !seen.wrong_key);
    add_key(0, 0x1234, 0);
    send(0x1234, LDUS);
    listen_from(0);
    hear(0, air_n);
    CHECK((garbage == 0) && (heard_n >= ALL - 45) && (heard_fn[heard_n - 1] == ALL - 1) && !seen.wrong_key);
    listen_from(0);
    hear(0, air_n);
    CHECK(heard_run(0, ALL));

    /* a channel with a key that isn't in the radio, or no table: never on the air */
    send(0x4444, LDUS);
    CHECK(!keyed && (air_n == 0));
    block_length = 1153;
    p25_keys_load();
    send(0x1234, LDUS);
    CHECK(!keyed && (air_n == 0) && !p25_keys_has(0x1234));
    block_length = 0;
    p25_keys_load();
    CHECK(!p25_keys_has(7));

    /* the table rewritten since the power on: a key isn't taken for another's */
    block_length = sizeof(block);
    add_key(0, 0x1234, 0);
    block[2] = 0x55;
    send(0x1234, LDUS);
    CHECK(!keyed && (air_n == 0));

    if (failures == 0) {
        printf("OK\n");
    }
    return failures ? 1 : 0;
}
