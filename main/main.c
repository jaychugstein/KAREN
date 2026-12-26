// KAREN, the nosey neighbour, for the POOM. By Jay Chugstein. MIT License.
#include <string.h>
#include "brain.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gfx.h"
#include "hw.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "radio.h"
#include "ui.h"
// what she keeps when she's switched off, on this POOM only: the sound setting, which house is yours, and her notes on the houses (past_t in brain.h)
// (dark: 0xA0, +5 lights off, +10 stays up)
typedef struct { uint8_t ver, sound, noask, dark; uint32_t mine; } keep_t; static bool s_nvs; typedef struct { uint32_t ver, size, n, sum; past_t p[PASTS]; } notes_t; static notes_t s_n;
static void load_(void)
{
    s_nvs = nvs_flash_init() == ESP_OK; nvs_handle_t h; if (!s_nvs || nvs_open("karen", NVS_READONLY, &h) != ESP_OK) return; keep_t k; size_t n = sizeof k; if (nvs_get_blob(h, "set", &k, &n) == ESP_OK && n == sizeof k && k.ver == 1) { SET.sound = k.sound; if ((k.dark & 0xF0) == 0xA0) { SET.dark = k.dark & 5; SET.up = k.dark & 10; } K.mine = k.mine; K.noask = k.noask == 0xA5; }
    n = sizeof s_n; if (nvs_get_blob(h, "notes", &s_n, &n) == ESP_OK && n == sizeof s_n && s_n.ver == 1 && s_n.size == sizeof(past_t) && s_n.n <= PASTS && s_n.sum == hash_(s_n.p, sizeof s_n.p)) { K.nwas = s_n.n; for (int i = 0; i < K.nwas; i++) { K.was[i] = s_n.p[i]; K.was[i].name[32] = 0; if (K.was[i].order < 250) K.was[i].order++; } } nvs_close(h);
}
static bool save_(bool notes)
{
    nvs_handle_t h; if (!s_nvs || nvs_open("karen", NVS_READWRITE, &h) != ESP_OK) return false; const keep_t k = { .ver = 1, .sound = SET.sound, .noask = K.noask ? 0xA5 : 0, .dark = 0xA0 | (SET.dark ? 5 : 0) | (SET.up ? 10 : 0), .mine = K.mine }; bool ok = nvs_set_blob(h, "set", &k, sizeof k) == ESP_OK; if (notes) { memset(&s_n, 0, sizeof s_n); s_n.ver = 1; s_n.size = sizeof(past_t); s_n.n = K.nkeep; memcpy(s_n.p, K.keep, sizeof s_n.p); s_n.sum = hash_(s_n.p, sizeof s_n.p); bool w = nvs_set_blob(h, "notes", &s_n, sizeof s_n) == ESP_OK; if (!w) { nvs_erase_key(h, "notes"); w = nvs_set_blob(h, "notes", &s_n, sizeof s_n) == ESP_OK; } ok = w && ok; } nvs_commit(h); nvs_close(h); return ok;
}
static void want_(void)      // linger on the channels of the closest houses, two or three at a time, so everybody gets a turn
{
    static int at; uint8_t c[8], l[14]; int n = 0, lim = 0; for (int i = 0; i < K.nh && lim < 14; i++) { const int h = brain_rank(i); if (brain_hears(h)) l[lim++] = h; } for (int t = 0; t < lim * 2 && n < 6; t++) { const int h = l[at++ % lim]; const house_t *o = &K.h[h]; for (int j = 0; j < o->nap && n < 6; j++) { bool dup = false; for (int q = 0; q < n; q++) if (c[q] == o->chans[j]) dup = true; if (!dup && o->chans[j]) c[n++] = o->chans[j]; } } radio_want(c, n);
}
void app_main(void)
{
    const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, NULL), *b = esp_ota_get_boot_partition(); if (p && (!b || b->address != p->address)) esp_ota_set_boot_partition(p);      // whatever happens, a restart goes back to the POOM's menu
    hw_init(); if (!brain_init()) { cls(); Tm("No memory left.", 64, 28, 1); hw_screen(fb); vTaskDelay(pdMS_TO_TICKS(3000)); hw_menu(); } load_(); brain_reset(esp_random()); ui_begin(); radio_begin(); uint32_t think = 0, want = 0, save = 0, notes = 0; bool dirty = false, fresh = false, wiped = false;      // once she's told to forget, she writes nothing down till she's next switched on
    for (;;) {
        const uint32_t t = (uint32_t)(esp_timer_get_time() / 1000); K.now = t; radio_drain(); if (t - think > 1000) { think = t; brain_think(t); } if (t - want > 9000 || (K.nh && t < 9000 && t - want > 1000)) { want = t; want_(); }
        const bool sh = hw_shaken(); const uint8_t hit = hw_hits(NULL); if (hit) hw_unstep(); { const bool wk = hw_walking(); if (K.walking && !wk) radio_fresh(); brain_move(wk); } ui_frame(t, hit, sh); if (ui_save) { ui_save = false; dirty = true; } if (ui_wipe) { ui_wipe = false; fresh = dirty = false; save_(true); wiped = true; } if (!wiped && t - notes > (notes ? 90000 : 40000)) { notes = t; if (brain_notes()) fresh = true; if (fresh && save_(true)) fresh = dirty = false; } if (dirty && t - save > 8000) { dirty = false; save = t; save_(false); }
        // she's meant to be left on for hours. if her ears ever seize up, she writes everything down and starts herself again
        { static uint32_t last, at; if (EARS.sweeps != last || !at) { last = EARS.sweeps; at = t; } else if (t - at > 300000) { if (!wiped && brain_notes()) save_(true); ESP_LOGE("karen", "stuck, starting again"); hw_quiet(); esp_ota_set_boot_partition(esp_ota_get_running_partition()); esp_restart(); } }
        if (ui_leave) { hw_quiet(); if (!wiped && brain_notes()) fresh = true; if (dirty || fresh) save_(fresh); cls(); Tm("Fine. Leave.", 64, 22, 1); Tm("They ALL do.", 64, 34, 1); hw_screen(fb); static const uint8_t off[27]; hw_leds(off); radio_stop(); hw_menu(); }
        radio_rest(ui_dim == 2); hw_dim(ui_dim); hw_screen(fb); hw_leds((const uint8_t *)LED); const uint32_t used = (uint32_t)(esp_timer_get_time() / 1000) - t; vTaskDelay(pdMS_TO_TICKS(used < 30 ? 32 - used : 2));
    }
}
