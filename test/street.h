// a pretend street for the tests. every name in here is made up
#include "../main/brain.h"
#include <string.h>
#include <stdio.h>
typedef struct { const char *n; int maker, gen, sec, rssi, util; int k[6][2]; int phones; } sh_t;
static uint32_t oui_of(int mk) { for (int i = 0; i < OUIS; i++) if ((int)(OUI[i] & 255) == mk && !(OUI[i] >> 24 & 3)) return OUI[i] >> 8; return 0x001122; }
static void mac_(uint8_t *m, uint32_t o, uint32_t id) { m[0] = o >> 16; m[1] = o >> 8; m[2] = o; m[3] = id >> 16; m[4] = id >> 8; m[5] = id; }
static const sh_t ST[] = {
 {"Haunted Toaster", M_ASUS, 6, SEC_WPA2, -48, 60, {{M_SAMSUNG,3},{M_LG,2},{M_AMAZON,3},{M_SONY,1},{M_DYSON,1}}, 5},
 {"BELL482", M_BELL, 5, SEC_WPA2, -61, 40, {{M_HP,1},{M_ROKU,1}}, 2},
 {"3 Angry Cats", M_TPLINK, 5, SEC_WPA2, -66, 20, {{M_PET,1},{M_TUYA,3},{M_VIZIO,1}}, 1},
 {"The Hendersons", M_EERO, 7, SEC_WPA3, -55, 90, {{M_TESLA,1},{M_APPLE,6},{M_SONOS,4},{M_RING,3},{M_ENPHASE,1},{M_BALBOA,1}}, 4},
 {"FBI Surveillance Van", M_NETGEAR, 5, SEC_WPA2, -72, 10, {{M_NINTENDO,1},{M_SONY,1}}, 3},
 {"Rogers1938", M_HITRON, 6, SEC_WPA2, -70, 150, {{M_LG,1},{M_INTEL,2}}, 3},
 {"linksys", M_LINKSYS, 4, SEC_OPEN, -78, 10, {{M_CANON,1}}, 1},
 {"Get Your Own Wifi", M_DLINK, 4, SEC_WPA2, -80, 30, {{M_AMAZON,1}}, 2},
 {"Pretty Fly for a WiFi", M_GOOGLE, 6, SEC_WPA2, -64, 30, {{M_GOOGLE,3},{M_IROBOT,1},{M_ECOBEE,1},{M_PHILIPS,1}}, 2},
 {"Wifey and Hubby", M_TPLINK, 6, SEC_WPA2, -75, 30, {{M_META,1},{M_SAMSUNG,1}}, 2},
 {"HP-Print-A2-LaserJet", M_TPLINK, 5, SEC_WPA2, -83, 10, {{0,0}}, 1},
 {"", M_UBNT, 6, SEC_WPA2, -77, 10, {{M_CCTV,4}}, 1},
 {"Sarah's Wifi", M_ISPBOX, 5, SEC_WPA2, -81, 10, {{M_WYZE,2}}, 2},
 {"BarkBark_5G", M_NETGEAR, 6, SEC_WPA2, -69, 20, {{M_TCL,2},{M_MICROSOFT,1}}, 4},
};
#define NST (int)(sizeof ST / sizeof *ST)
static void street(int upto) {
  for (int i = 0; i < NST && i < upto; i++) { const sh_t *s = &ST[i]; uint8_t b[6]; mac_(b, oui_of(s->maker), 0x100000 + i * 0x3000);
    ap_t a = { b, (const uint8_t *)s->n, strlen(s->n), 6, s->gen, s->gen >= 5 ? 80 : 20, s->sec, s->util, 0, s->rssi, false, i == 13, i == 9 ? "Archer AX21" : "", { i == 5 ? 'D' : 'C', i == 5 ? 'E' : 'A' }, i == 3 ? 27 : 0, s->gen > 5 ? 4 : 2, i == 6, i < 5 ? 1036800 + i * 9 : i == 7 ? 26000000 : i == 8 ? 1500 : 777000 * i }; brain_ap(&a);
    if (s->gen >= 5) { b[5] += 1; a.ch = 44; a.g5 = true; a.rssi -= 6; brain_ap(&a); } if (i == 3) { b[5] += 1; a.len = 0; brain_ap(&a); } b[5] = 0;
    int id = 1; for (int j = 0; j < 6; j++) for (int q = 0; q < s->k[j][1]; q++) { uint8_t m[6]; mac_(m, oui_of(s->k[j][0]), 0x200000 + i * 0x4000 + id++); brain_sta(b, m, s->rssi, 0); }
    for (int q = 0; q < s->phones; q++) { uint8_t m[6]; mac_(m, 0x020000 | (i * 31 + q * 7), 0x300000 + i * 777 + q); brain_sta(b, m, s->rssi, i == 0 ? (q ? 5 : 7) : 0); } }
}
static void phones(int i, int n, int base) { uint8_t b[6]; mac_(b, oui_of(ST[i].maker), 0x100000 + i * 0x3000); for (int q = 0; q < n; q++) { uint8_t m[6]; mac_(m, 0x0A0000 | (i * 31 + q * 7), 0x400000 + i * 777 + q + base); brain_sta(b, m, -60, 0); } }
static void bles(void) { { uint8_t v[6]; mac_(v, oui_of(M_LG), 0x200000 + 0 * 0x4000 + 4); v[5] += 1; brain_ble(v, false, "[LG] webOS TV OLED65C2PUA", 0xC4, NULL, 0, 0, 0, -60); const uint8_t w1[] = {0x4C,0,0x10,5,0x4A,0x1C,1,2,3}, p2[] = {0x4C,0,0x07,0x19,1,0x14,0x20,0x55}; uint8_t r[6] = {0xC9,9,9,9,9,1}; brain_ble(r, true, "", 0x4C, w1, 9, 0, 0, -50); r[5]++; brain_ble(r, true, "", 0x4C, p2, 8, 0, 0, -50); r[5]++; brain_ble(r, true, "Galaxy Watch4 (99AA)", 0x75, NULL, 0, 0, 0, -50); r[5]++; brain_ble(r, true, "BRAVIA KD-55X80K", -1, NULL, 0, 0, 0, -50); } uint8_t a[6] = {0xC2,1,2,3,4,5}; const uint8_t ap[] = {0x4C,0,0x07,0x19}, tag[] = {0x4C,0,0x12,0x19,0x10}; brain_ble(a, true, "[TV] Samsung 8 Series (75)", 0x75, NULL, 0, 0, 0, -70); a[5]++; brain_ble(a, true, "Oral-B Toothbrush", 0xDC, NULL, 0, 0, 0, -60); a[5]++; brain_ble(a, true, "", 0x4C, ap, 4, 0, 0, -50); a[5]++; brain_ble(a, true, "", 0x4C, tag, 5, 0, 0, -58); a[5]++; brain_ble(a, true, "Marge's Buds", -1, NULL, 0, 0, 0, -71); a[5]++; brain_ble(a, true, "Thing-12", -1, NULL, 0, 0, 0, -81); }
static void zigs(void) { for (int i = 0; i < 9; i++) { uint8_t f[40] = {0x41,0x88,1,0x34,0x12,0xFF,0xFF,(uint8_t)(i + 1),(uint8_t)(i * 9), 0x08,0x10,0,0,0,0,30,1, 1,2,3,4,0x88,0x17,0,0}; f[21] = 0x88; f[22] = 0x17; f[23] = 0; int n = 30; f[9] = 0x09; f[10] = 0x10; f[17] = 9; f[18] = 9; f[19] = 9; f[20] = 1; f[21] = 9; f[22] = 0x88; f[23] = 0x17; f[24] = 0; brain_zb(f, n, 15, -66); if (i < 3) { uint8_t q[] = {0x63,0x88,1,0x34,0x12,0,0,(uint8_t)(100 + i),7,4,0,0}; brain_zb(q, 12, 15, -70); } } }
