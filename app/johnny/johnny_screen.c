/* CARRIED AWAY - the screen in the Fala 240 style: a start picture, then one
 * layer of liquid per sound. Rendered in horizontal strips, no frame buffer. */
#include "johnny_screen.h"
#include "johnny_app.h"
#include "johnny_synth.h"
#define FA_MARKING 0
#define FA_MARK(x, y, w, h) ((void)(x), (void)(y), (void)(w), (void)(h))
#include "../fala/fala.h"

static void start_picture(void)
{
    fa_box(0, 0, 240, 240, 0, FA_LIME);
    fa_icon('o', 65, 4, 110, FA_INK);
    fa_text(&fa_name, 34, 120, 142, "Carried Away", FA_INK, 1);
    fa_text(&fa_label, 20, 120, 170, "Play me 1 to 16 notes.", FA_INK, 1);
    fa_text(&fa_label, 20, 120, 194, "I get carried away.", FA_INK, 1);
    fa_text(&fa_label, 18, 120, 226, "Beyond Presets " JOHNNY_VERSION, FA_INK, 1);
}
/* Layers from the back (melody, lime) to the front, each with an ink surface. */
static void liquid(void)
{
    static const uint16_t colors[L_COUNT] = { FA_LIME, FA_CORAL, FA_YELLOW, FA_CREAM, FA_ORANGE,
                                              FA_CORAL, FA_YELLOW, FA_CREAM, FA_ORANGE };
    enum { LINE = 20 };                                  /* half the ink line, 1/8 pixel */
    fa_box(0, 0, 240, 240, 0, FA_INK);
    int y0 = fa_target.y0, y1 = fa_target.y1, last[L_COUNT];
    for (int x = 0; x < 240; ++x) {
        int before = 0;
        for (unsigned l = 0; l < L_COUNT; ++l) {
            const int16_t *s = johnny_surface(l) + x / 3;
            int at = (s[0] * (3 - x % 3) + s[1] * (x % 3)) / 3;
            if (at - LINE >= 240 * 8) { last[l] = at; continue; } /* this sound rests */
            if (at < before + 48) at = before + 48;      /* a layer never hides the one behind */
            before = at;
            int up = x ? fa_min(at, last[l]) : at, down = x ? fa_max(at, last[l]) : at;
            last[l] = at;                                /* steep walls keep the full line width */
            for (int y = fa_max(y0, (up - LINE) >> 3); y < y1; ++y) {
                uint16_t *p = fa_row(y) + x;
                int d = y * 8 + 4;
                if (d < down + LINE - 4) *p = fa_mix(*p, FA_INK, (unsigned)fa_max(0, fa_min(32, (d - up + LINE + 4) * 4)));
                else *p = fa_mix(FA_INK, colors[l], (unsigned)fa_max(0, fa_min(32, (d - down - LINE + 4) * 4)));
            }
        }
    }
}
void johnny_screen_band(unsigned y0, unsigned rows, uint16_t *pixels)
{
    fa_target.px = pixels;
    fa_target.x0 = 0; fa_target.x1 = JOHNNY_SCREEN_W;
    fa_target.y0 = (int)y0; fa_target.y1 = (int)(y0 + rows);
    if (johnny_view() == MM_VIEW_START) { start_picture(); return; }
    liquid();
    const char *a = johnny_message(0), *b = johnny_message(1);
    if (!a[0]) return;
    int h = b[0] ? 70 : 44;
    char line[16];
    fa_box(0, 0, 240, h + 8, 18, FA_INK);
    fa_box(4, 4, 232, h, 14, FA_YELLOW);
    fa_nice(line, a, sizeof line);
    fa_text(&fa_name, 28, 120, 36, line, FA_INK, 1);
    fa_nice(line, b, sizeof line);
    fa_text(&fa_label, 20, 120, 62, line, FA_INK, 1);
}
