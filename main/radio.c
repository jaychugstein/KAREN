// Her three ears take turns, because the POOM has one radio: Wi-Fi, then Bluetooth, then Zigbee. By Jay Chugstein. MIT License.
#include "radio.h"
#include "brain.h"
#include "parse.h"
#include "ui.h"
#include <string.h>
#include "esp_coexist.h"
#include "esp_event.h"
#include "esp_ieee802154.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
static QueueHandle_t s_q; static volatile bool s_fresh, s_rest, s_stop, s_gone, s_synced, s_zon; static volatile uint8_t s_ch, s_want[8], s_nw; static uint32_t s_lost;
void radio_want(const uint8_t *ch, int n) { if (n > 8) n = 8; for (int i = 0; i < n; i++) s_want[i] = ch[i]; s_nw = n; }
static void put_(const ev_t *e) { if (xQueueSend(s_q, e, 0) != pdTRUE) s_lost++; }
void radio_drain(void)
{
    static ev_t e; for (int i = 0; i < 60 && xQueueReceive(s_q, &e, 0) == pdTRUE; i++) switch (e.kind) {
        case EV_AP: { ap_t a = { e.ap.bssid, (const uint8_t *)e.ap.ssid, e.ap.len, e.ap.ch, e.ap.gen, e.ap.width, e.ap.sec, e.ap.util, 0, e.rssi, e.ap.ch > 14, e.ap.six, e.ap.model, { e.ap.cc[0], e.ap.cc[1] }, e.ap.stas, e.ap.ss, e.ap.tkip, e.ap.up }; brain_ap(&a); break; }
        case EV_STA: brain_sta(e.sta.bssid, e.sta.mac, e.rssi, e.sta.gen); break; case EV_SAT: brain_sat(e.sat.ch, e.sat.ms); break; case EV_BLE: brain_ble(e.ble.addr, e.ble.rnd, e.ble.name, e.ble.co, e.ble.mfg, e.ble.ml, e.ble.app, e.ble.svc, e.rssi); break; case EV_ZB: brain_zb(e.zb.f, e.zb.n, e.zb.ch, e.rssi); break; }
}

// ---------------------------------------------------------------- Wi-Fi
// the same router says its name ten times a second, and the same gadget never stops. once per visit is plenty
static uint32_t s_heard[256]; static bool again_(const void *p, int n) { const uint32_t h = hash_(p, n); uint32_t *s = &s_heard[h & 255]; if (*s == h) return true; *s = h; return false; }
static void wifi_cb_(void *buf, wifi_promiscuous_pkt_type_t type)
{
    if (type != WIFI_PKT_MGMT && type != WIFI_PKT_DATA) return; const wifi_promiscuous_pkt_t *p = buf; if (p->rx_ctrl.rx_state) return; const int n = (int)p->rx_ctrl.sig_len - 4; ev_t e; if (!parse_wifi(p->payload, n, s_ch, p->rx_ctrl.rssi, &e)) return;
    if (e.kind == EV_AP ? again_(e.ap.bssid, 6) : e.sta.gen ? false : again_(&e.sta, 12)) return; put_(&e);
}
static bool wifi_on_(void)
{
    static bool ready; if (!ready) { wifi_init_config_t c = WIFI_INIT_CONFIG_DEFAULT(); c.nvs_enable = 0; esp_err_t e = esp_wifi_init(&c); if (e != ESP_OK) { ESP_LOGE("karen", "wifi %s", esp_err_to_name(e)); return false; } esp_wifi_set_storage(WIFI_STORAGE_RAM); esp_wifi_set_mode(WIFI_MODE_STA); ready = true; }
    if (esp_wifi_start() != ESP_OK) return false; esp_wifi_set_ps(WIFI_PS_NONE); esp_wifi_set_band_mode(WIFI_BAND_MODE_AUTO); const wifi_promiscuous_filter_t f = { .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_DATA }; esp_wifi_set_promiscuous_filter(&f); esp_wifi_set_promiscuous_rx_cb(wifi_cb_); return esp_wifi_set_promiscuous(true) == ESP_OK;
}
static void wifi_off_(void) { esp_wifi_set_promiscuous(false); esp_wifi_stop(); }
static void sit_(int ch, int ms) { if (s_stop) return; memset(s_heard, 0, sizeof s_heard); s_ch = ch; if (esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE) != ESP_OK) return; vTaskDelay(pdMS_TO_TICKS(ms)); ev_t e = { .kind = EV_SAT }; e.sat.ch = ch; e.sat.ms = ms; put_(&e); }
static const uint8_t CH[] = { 1, 6, 11, 36, 44, 149, 157, 40, 48, 153, 161, 2, 3, 4, 5, 7, 8, 9, 10, 12, 13, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 165 };

// ---------------------------------------------------------------- Bluetooth: passive, so she never asks a gadget for more than it's already saying
static uint32_t s_bheard[128];
static int ble_cb_(struct ble_gap_event *ev, void *arg)
{
    if (ev->type != BLE_GAP_EVENT_DISC) return 0; const struct ble_gap_disc_desc *d = &ev->disc; ev_t e; const uint32_t h = hash_(d->addr.val, 6) ^ d->length_data; if (s_bheard[h & 127] == h) return 0; uint8_t a[6]; for (int i = 0; i < 6; i++) a[i] = d->addr.val[5 - i]; if (!parse_ble(a, d->addr.type != BLE_ADDR_PUBLIC, d->data, d->length_data, d->rssi, &e)) return 0; s_bheard[h & 127] = h; put_(&e); return 0;
}
static void sync_(void) { s_synced = true; }
static void host_(void *a) { nimble_port_run(); nimble_port_freertos_deinit(); }
static void ble_listen_(int ms)
{
    if (!s_synced || s_stop) return; memset(s_bheard, 0, sizeof s_bheard); const struct ble_gap_disc_params p = { .passive = 1, .itvl = 160, .window = 158, .filter_duplicates = 0 }; if (ble_gap_disc(BLE_OWN_ADDR_PUBLIC, ms, &p, ble_cb_, NULL)) return; vTaskDelay(pdMS_TO_TICKS(ms)); ble_gap_disc_cancel(); vTaskDelay(pdMS_TO_TICKS(30));
}

// ---------------------------------------------------------------- Zigbee
static void IRAM_ATTR zb_rx_(uint8_t *f, esp_ieee802154_frame_info_t *info)
{
    if (!f) return; BaseType_t w = pdFALSE; const int n = f[0]; if (n > 2 && n < 128 && s_zon) { static ev_t e; e.kind = EV_ZB; e.zb.ch = info ? info->channel : s_ch; e.rssi = info ? info->rssi : -80; e.zb.n = n - 2 < (int)sizeof e.zb.f ? n - 2 : (int)sizeof e.zb.f; for (int i = 0; i < e.zb.n; i++) e.zb.f[i] = f[1 + i]; xQueueSendFromISR(s_q, &e, &w); }
    esp_ieee802154_receive_handle_done(f); if (s_zon) esp_ieee802154_receive(); if (w) portYIELD_FROM_ISR();
}
static void zb_listen_(int ms)
{
    if (s_stop) return; static esp_ieee802154_event_cb_list_t cb = { .rx_done_cb = zb_rx_ }; esp_coex_wifi_i154_enable(); if (esp_ieee802154_event_callback_list_register(cb) != ESP_OK) { } if (esp_ieee802154_enable() != ESP_OK) { esp_ieee802154_event_callback_list_unregister(); return; }
    esp_ieee802154_set_coordinator(false); esp_ieee802154_set_promiscuous(true); esp_ieee802154_set_rx_when_idle(true); s_zon = true; for (int c = 11; c <= 26 && !s_stop; c++) { s_ch = c; esp_ieee802154_set_channel(c); esp_ieee802154_receive(); vTaskDelay(pdMS_TO_TICKS(ms)); }
    s_zon = false; esp_ieee802154_sleep(); esp_ieee802154_set_rx_when_idle(false); esp_ieee802154_set_promiscuous(false); esp_coex_ieee802154_status_disable(); esp_ieee802154_disable(); esp_ieee802154_event_callback_list_unregister();
}

// ---------------------------------------------------------------- whose turn it is
static void ears_(void *a)
{
    for (int round = 0; !s_stop; round++) {
        if (s_rest && round) for (int i = 0; i < 150 && s_rest && !s_stop && !s_fresh; i++) vTaskDelay(pdMS_TO_TICKS(200));      // screen's dark: she still listens, with a half minute nap between looks to save the battery
        if (s_fresh) { s_fresh = false; round = 0; }
        EARS.wifi = true; if (wifi_on_()) { for (int i = 0; i < (int)sizeof CH && !s_stop; i++) sit_(CH[i], CH[i] < 14 ? 115 : 110); for (int k = 0; k < (round ? 3 : 1); k++) for (int i = 0; i < s_nw && !s_stop; i++) sit_(s_want[i], round ? 1100 : 850); wifi_off_(); EARS.sweeps++; } EARS.wifi = false;
        EARS.ble = true; ble_listen_(round ? 4500 : 3500); EARS.bles++; EARS.ble = false; EARS.zig = true; zb_listen_(round ? 260 : 170); EARS.zigs++; EARS.zig = false; if (round < 2 || round % 8 == 0) ESP_LOGW("karen", "round %d: %d houses, %d gadgets, %d bluetooth, %d zigbee, lost %u, free %u", round, K.nh, K.ns, K.nb, K.nz, (unsigned)s_lost, (unsigned)esp_get_free_heap_size());
    }
    s_gone = true; vTaskDelete(NULL);
}
void radio_begin(void)
{
    s_q = xQueueCreate(160, sizeof(ev_t)); esp_event_loop_create_default(); if (nimble_port_init() == ESP_OK) { ble_hs_cfg.sync_cb = sync_; nimble_port_freertos_init(host_); } else ESP_LOGE("karen", "no bluetooth"); xTaskCreate(ears_, "ears", 6144, NULL, 4, NULL);
}
void radio_stop(void) { s_stop = true; for (int i = 0; i < 40 && !s_gone; i++) vTaskDelay(pdMS_TO_TICKS(50)); }
void radio_fresh(void) { s_fresh = true; }
void radio_rest(bool on) { s_rest = on; }
