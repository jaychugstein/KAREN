// a random street for the audit: random names, routers, locks, gadgets, signals and uptimes. every name is made up
#include "../main/brain.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
static uint32_t oui_of(int mk) { for (int i = 0; i < OUIS; i++) if ((int)(OUI[i] & 255) == mk && !(OUI[i] >> 24 & 3)) return OUI[i] >> 8; return 0x001122; }
static void mac_(uint8_t *m, uint32_t o, uint32_t id) { m[0] = o >> 16; m[1] = o >> 8; m[2] = o; m[3] = id >> 16; m[4] = id >> 8; m[5] = id; }
static uint32_t rs_ = 1; static int R_(int n) { rs_ = rs_ * 1103515245u + 12345u; return (int)((rs_ >> 8) % (unsigned)n); }
static const char *const NAMES[] = { "The Smiths", "BELL271", "Rogers5512", "NETGEAR42", "TP-Link_4C2A", "linksys", "Pretty Fly for a WiFi", "Bill Wi the Science Fi", "Mom's House", "Garage", "FBI Van 3", "Get Off My LAN", "xfinitywifi", "SHAW-7A21", "Virgin Media 44", "SKY12345", "Telstra4A1B", "Optus_77", "Spark-2G", "The Patels", "Kevin's iPhone", "Karen's Wi-Fi", "DIRECT-HP-Laser", "5 Little Monkeys", "Hot Tub Time Machine", "Lord of the Pings", "Abraham Linksys", "Tell My WiFi Love Her", "The Lan Before Time", "House Of Pain", "Cats Rule", "Dave", "A", "The Extremely Long Family Name Network", "Apt 4B", "Unit 302", "Wu-Tang LAN", "Starlink", "eero", "Nacho Wifi", "Basement", "OMG", "Pineapple Express", "Virus Detected", "Password is Password", "The Joneses_EXT", "Drop It Like Its Hotspot", "" };
static const int RTR_[] = { M_TPLINK, M_NETGEAR, M_ASUS, M_LINKSYS, M_DLINK, M_EERO, M_UBNT, M_GOOGLE, M_BELL, M_HITRON, M_ISPBOX, M_TENDA, M_HUAWEI, M_SKYUK, M_TELSTRA, M_PLUME, M_BELKIN, M_CISCO, M_STARLINK };
static const int GAD[] = { M_SAMSUNG, M_LG, M_ROKU, M_VIZIO, M_TCL, M_HISENSE, M_SONY, M_NINTENDO, M_MICROSOFT, M_AMAZON, M_GOOGLE, M_SONOS, M_RING, M_WYZE, M_TUYA, M_PHILIPS, M_HP, M_CANON, M_TESLA, M_APPLE, M_INTEL, M_IROBOT, M_DYSON, M_PELOTON, M_ECOBEE, M_BALBOA, M_ENPHASE, M_META, M_RPI, M_GOVEE, M_CCTV };
static const char *const BLE[] = { "[TV] Samsung 7 Series (55)", "[LG] webOS TV OLED77C3PUA", "BRAVIA KD-65X85K", "Galaxy Watch5 (1A2B)", "Nintendo Switch", "Oral-B Toothbrush", "Sarah's AirPods", "Steam Deck", "Hisense 65U8", "TCL 75QM8", "JBL Flip 5", "Pixel Watch", "" };
static int NH_;
static void rstreet(uint32_t seed, int n) { rs_ = seed * 7919 + 17; NH_ = n; for (int i = 0; i < n; i++) { uint8_t b[6]; const int mk = RTR_[R_(sizeof RTR_ / sizeof *RTR_)]; mac_(b, oui_of(mk), 0x100000 + i * 0x3000 + (seed & 0xff));
    const char *nm = NAMES[R_(sizeof NAMES / sizeof *NAMES)]; char nb[34]; snprintf(nb, sizeof nb, "%s", nm); if (R_(4) == 0 && nb[0]) { int l = strlen(nb); if (l < 30) snprintf(nb + l, sizeof nb - l, "%d", i); }
    const int gen = 4 + R_(4), sec = R_(10) == 0 ? SEC_OPEN : R_(14) == 0 ? SEC_WEP : R_(6) == 0 ? SEC_WPA3 : SEC_WPA2; static const int CH[] = { 1, 6, 11, 6, 1, 11, 3, 9 };
    const uint32_t up = R_(3) == 0 ? 900 + R_(7200) : 86400u * (1 + R_(400)); const int rssi = -40 - R_(52);
    ap_t a = { b, (const uint8_t *)nb, (uint8_t)strlen(nb), (uint8_t)CH[R_(8)], (uint8_t)gen, (uint8_t)(gen >= 5 ? 80 : 20), (uint8_t)sec, (uint8_t)R_(200), 0, (int8_t)rssi, false, gen == 6 && R_(2), "", { 'C', 'A' }, (uint8_t)(R_(3) ? 0 : R_(30)), (uint8_t)(1 + R_(4)), sec == SEC_WPA2 && R_(12) == 0, up }; brain_ap(&a);
    if (gen >= 5 && R_(4)) { b[5] += 1; a.ch = 36 + 4 * R_(4); a.g5 = true; a.rssi -= 6; brain_ap(&a); } b[5] = 0;
    const int g = R_(3) == 0 ? 0 : R_(14); int id = 1; for (int q = 0; q < g; q++) { uint8_t m[6]; mac_(m, oui_of(GAD[R_(sizeof GAD / sizeof *GAD)]), 0x200000 + i * 0x4000 + id++); brain_sta(b, m, rssi, 0); }
    const int ph = R_(6); for (int q = 0; q < ph; q++) { uint8_t m[6]; mac_(m, 0x020000 | (i * 31 + q * 7), 0x300000 + i * 777 + q); brain_sta(b, m, rssi, R_(3) ? 0 : 5 + R_(3)); }
    if (R_(3) == 0) { uint8_t v[6]; mac_(v, oui_of(GAD[R_(sizeof GAD / sizeof *GAD)]), 0x200000 + i * 0x4000 + 1); v[5] += 1; brain_ble(v, false, BLE[R_(sizeof BLE / sizeof *BLE)], -1, NULL, 0, 0, 0, rssi); } } }
