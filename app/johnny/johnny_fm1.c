/* CARRIED AWAY (formerly NEURAL JOHNNY) - M-VAVE FM-1 adapter (fm1_open SDK).
 * Connects the platform-independent app to the FM-1 panel, LCD and LEDs.
 * Not part of the PC test or the browser version.
 *
 * Hook-up (NEURAL_JOHNNY in johnny_fm1.h), the same places Echo Ludwig uses:
 *   app/screen.c        groove_screen_init()    -> johnny_fm1_init()
 *   app/screen.c        groove_screen_control() -> johnny_fm1_control()
 *   app/audio_output.c  fm1_output_mix() starts with johnny_audio_render(output, FM1_BLOCK_FRAMES) */
#include "fm1.h"
#include "fm1_engine_control.h"
#include "johnny_app.h"
#include "johnny_screen.h"
#include "johnny_fm1.h"
#include <string.h>

#include "../instrument.h"

int groove_master_update(unsigned adc); /* engine: MASTER knob -> output level */

/* The app replaces the base firmware's UI, so the linker would drop the
 * runtime pieces only that UI used. sdk/Build.ps1 requires them in every
 * image (Bluetooth, tuning, project edits): keep them referenced. */
static const void *const johnny_keep_linked[] __attribute__((used)) = {
    (const void *)fm1_ble_set_role, (const void *)fm1_ble_scan, (const void *)fm1_ble_connect,
    (const void *)fm1_ble_disconnect, (const void *)fm1_ble_get_status, (const void *)fm1_ble_get_device,
    (const void *)fm1_bluetooth_configure, (const void *)fm1_bluetooth_get_status,
    (const void *)groove_tuning_capture, (const void *)groove_tuning_apply, (const void *)groove_project_apply_edit,
};
const void *const *johnny_keep_linked_table(void) { return johnny_keep_linked; }

volatile uint8_t johnny_active = 1;

/* The picture goes out in strips of 12 rows, a few per control poll so keys and
 * pads never wait for the LCD. A strip that looks the same is not sent. */
enum { BAND_ROWS = 12, BANDS = FM1_SCREEN_HEIGHT / BAND_ROWS, BANDS_PER_POLL = 4 };
static uint16_t band[FM1_SCREEN_WIDTH * BAND_ROWS];
static uint32_t shown[BANDS];
static unsigned shown_serial = ~0u, next_band = BANDS;

void johnny_hal_led(unsigned index, int on) { fm1_led_set(index, on); }

static void redraw(unsigned strips)
{
    if (next_band >= BANDS) {
        unsigned serial = johnny_screen_serial();
        if (serial == shown_serial) return;
        shown_serial = serial;
        next_band = 0;
    }
    for (; strips && next_band < BANDS; --strips, ++next_band) {
        johnny_screen_band(next_band * BAND_ROWS, BAND_ROWS, band);
        uint32_t sum = 2166136261u;
        for (unsigned i = 0; i < FM1_SCREEN_WIDTH * BAND_ROWS; ++i) sum = (sum ^ band[i]) * 16777619u;
        if (sum == shown[next_band]) continue;
        shown[next_band] = sum;
        fm1_screen_blit(0, next_band * BAND_ROWS, FM1_SCREEN_WIDTH, BAND_ROWS, band, FM1_SCREEN_WIDTH * BAND_ROWS);
    }
    johnny_screen_busy = next_band < BANDS;
}

void johnny_fm1_init(void)
{
    fm1_controls_init();
    fm1_screen_init();
    fm1_engine_pause(); fm1_engine_stop(); fm1_engine_resume(); /* the FM instrument stays silent */
    for (unsigned i = 0; i < 41; ++i) fm1_led_set(i, 0);
    shown_serial = ~0u; next_band = BANDS;
    memset(shown, 0, sizeof shown);
    johnny_init(fm1_millis());
    redraw(BANDS);
}

void johnny_fm1_control(void)
{
    struct fm1_controls c;
    fm1_controls_read(&c);
    groove_master_update(c.knob);              /* MASTER knob keeps working as volume */
    uint32_t now = fm1_millis();
    johnny_tick(now, c.keys & 0x07ffffffu, c.buttons & 0x3fffu, c.encoders);
    redraw(BANDS_PER_POLL);
}
