// "Send beacon now" (src/services/aprs.c) with a GPS fix: it is sent, or the notice says what is missing (not "No fix"
// for an APRS mode Off, the beaconing paused or a channel without an APRS configuration)
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "settings.h"
#include "systime.h"
#include "codeplug.h"
#include "radio.h"
#include "gps.h"
#include "sound.h"
#include "ui.h"
#include "dmr.h"
#include "p25_radio.h"
#include "nxdn_radio.h"
#include "ysf_radio.h"
#include "hotspot.h"
#include "extra_options.h"
#include "aprs.h"

enum { OFF, MANUAL, PTT, AUTO, SMART };
#define FROM_GPS 0x04

settings_t settings;
const int16_t SOUND_ACK[1], SOUND_NACK[1], SOUND_ERROR[1];

static uint32_t now = 1000;
static codeplug_channel_t channel;
static gps_data_t gps;
static int frames;
static int shown; // the last notice's text, -1: none

uint32_t systime_get_ms(void) { return now; }
bool settings_valid(void) { return true; }
void sound_play(const int16_t *melody) { (void)melody; }
bool ui_post(const ui_event_t *ev) { (void)ev; return true; }
bool ui_notify(text_id_t line1, text_id_t line2, ui_notice_kind_t kind, uint32_t ms)
{
    (void)line1; (void)kind; (void)ms;
    shown = (int)line2;
    return true;
}
bool gps_has_fix(void) { return gps.fix; }
void gps_read(gps_data_t *data) { *data = gps; }
bool radio_get_channel(codeplug_channel_t *c) { *c = channel; return true; }
bool radio_is_transmitting(void) { return false; }
bool radio_is_receiving(void) { return false; }
bool radio_is_scanning(void) { return false; }
bool radio_is_dual_watch(void) { return false; }
bool radio_dual_watch_on_selected(void) { return true; }
void radio_dual_watch_hold_selected(bool hold) { (void)hold; }
radio_request_t radio_aprs_send(const uint8_t *bits, uint16_t bit_count, bool baud300, uint32_t frequency)
{
    (void)bits; (void)bit_count; (void)baud300; (void)frequency;
    return (radio_request_t)++frames;
}
radio_request_t radio_data_send(const radio_data_t *burst) { (void)burst; return 0; }
radio_result_t radio_result(radio_request_t request) { (void)request; return RADIO_SENT; }
bool hotspot_active(void) { return false; }
bool dmr_call(dmr_call_t *call) { (void)call; return false; }
bool p25_radio_call(p25_call_t *out) { (void)out; return false; }
bool nxdn_radio_call(nxdn_call_t *out) { (void)out; return false; }
bool ysf_radio_call(ysf_call_t *out) { (void)out; return false; }
bool ysf_radio_gps_busy(void) { return false; }
bool ysf_radio_gps_ok(void) { return false; }
bool ysf_radio_send_gps_position(int32_t lat, int32_t lon) { (void)lat; (void)lon; return false; }
bool dmr_aprs_busy(void) { return false; }
bool dmr_aprs_failed(void) { return false; }
void dmr_aprs_cancel(void) {}
bool dmr_repeater_failed(void) { return false; }
bool dmr_aprs_send_position(int32_t latitude_e7, int32_t longitude_e7, uint16_t speed_knots, uint16_t course,
                            int16_t height_m, uint32_t gateway, uint32_t own_id)
{
    (void)latitude_e7; (void)longitude_e7; (void)speed_knots; (void)course; (void)height_m; (void)gateway; (void)own_id;
    return false;
}
uint8_t extra_options_aprs_via(void) { return APRS_VIA_AFSK; }
uint32_t extra_options_aprs_dmr_gateway(void) { return 222999; }
uint32_t codeplug_get_dmr_id(void) { return 1234567; }
void codeplug_get_radio_name(char *out) { strcpy(out, "N0CALL"); }
bool codeplug_get_aprs_config(int index, codeplug_aprs_config_t *config)
{
    memset(config, 0, sizeof(*config));
    memcpy(config->name, "APRS\xFF\xFF\xFF\xFF", 8);
    return index == 1;
}

static void run(int seconds)
{
    for (int i = 0; i < (seconds * 10); i++) {
        now += 100;
        aprs_tick();
    }
}

static int failed;
static bool no_speed;

static void press(const char *what, int mode, int config, bool fix, int want, bool want_frame)
{
    settings.aprs_beaconing_settings_part1[0] = (uint32_t)mode << 29;
    settings.aprs_beaconing_settings_part2 = FROM_GPS << 4;
    channel.aprs_config_index = (uint8_t)config;
    gps.fix = gps.has_position = fix;
    gps.has_speed = fix && !no_speed;
    run(5);

    int before = frames;

    shown = -1;
    aprs_send();
    aprs_tick();

    bool ok = (shown == want) && ((frames > before) == want_frame);

    printf("%-44s %-24s %s %s\n", what, (shown < 0) ? "-" : text_en[shown], (frames > before) ? "frame" : "no frame",
           ok ? "ok" : "WRONG");
    failed += !ok;
    run(5);
}

int main(void)
{
    channel.mode = CODEPLUG_MODE_FM;
    channel.rx_freq = channel.tx_freq = 14439000;
    settings.location_lat = (40UL << 23) + 12345; // as gps.c keeps it with a fix
    settings.location_lon = (100UL << 23) + 12345;
    settings.gps = GPS_MODE_ON;
    gps.latitude = 400000;
    gps.longitude = 1000000;

    // before any beacon, as after switching the radio on
    press("GPS fix, mode Off", OFF, 1, true, TEXT_NOTICE_APRS_OFF, false);
    press("GPS fix, no configuration on the channel", MANUAL, 0, true, TEXT_NOTICE_APRS_NO_CONFIG, false);
    press("no GPS fix, all set", MANUAL, 1, false, TEXT_UI_NO_FIX, false);
    aprs_toggle(); // SK1 + 1
    press("GPS fix, paused", MANUAL, 1, true, TEXT_NOTICE_APRS_PAUSED, false);
    aprs_toggle();
    no_speed = true;
    press("GPS fix, the speed left empty", MANUAL, 1, true, TEXT_NOTICE_SENDING, true);
    no_speed = false;
    press("GPS fix, all set", MANUAL, 1, true, TEXT_NOTICE_SENDING, true);
    channel.flag4 = 0x04; // receive only
    press("GPS fix, a receive-only channel", MANUAL, 1, true, TEXT_NOTICE_NOT_SENT, false);
    return failed ? 1 : 0;
}
