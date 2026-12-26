// What Karen knows. By Jay Chugstein. MIT License.
#include "brain.h"
#include "lines.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
brain_t *Kp; bool brain_init(void) { if (!Kp) Kp = calloc(1, sizeof *Kp); if (Kp) K.pairA = K.pairB = K.joined = -1; return Kp != NULL; }
static uint32_t R_ = 0x9E3779B9;
const char *const PERSONA[PERSONAS] = {"TOO NORMAL","RETIREE","BIG FAMILY","GAMER TEENS","GAMER","COUCH POTATO","TECH NERD","APPLE SNOB","YOUNG COUPLE","CAT PERSON","PARTY ANIMAL","\"WORKS\" AT HOME","CHEAPSKATE","HAS SECRETS","LIVES ALONE","LOADED"};
static const char *const MEN[] = {"Gary","Trevor","Craig","Keith","Randy","Wayne","Todd","Lloyd","Chad","Brad","Gord","Dale","Kevin","Terry","Glen","Carl","Darren","Scott","Phil","Vern","Barry","Neil","Bruce","Greg","Dwayne","Norm","Stan","Lyle"};
static const char *const WOMEN[] = {"Linda","Brenda","Debbie","Sheila","Donna","Cheryl","Pam","Barb","Lorraine","Marge","Rhonda","Nancy","Janet","Judy","Shelley","Tammy","Diane","Connie","Bev","Doreen","Wendy","Gail","Joanne","Sherry","Peggy","Darlene","Colleen","Trish"};
#define N_(a) (int)(sizeof(a) / sizeof *(a))
// names people really put on their Wi-Fi. she only reads what's written there
static const char SURS[] = " smith jones brown johnson williams miller davis wilson anderson taylor thomas moore martin jackson thompson white harris clark lewis robinson walker young allen king wright scott hill green adams baker nelson carter mitchell roberts turner phillips campbell parker evans edwards collins stewart morris murphy cook rogers morgan cooper peterson reed bailey bell kelly howard ward cox richardson wood watson brooks bennett gray james hughes price myers long foster sanders ross morales powell sullivan russell ortiz jenkins perry butler barnes fisher henderson coleman simmons patterson jordan reynolds hamilton graham wallace west cole hayes gibson ellis stevens murray ford marshall owens mcdonald harrison kennedy wells tremblay gagnon roy cote bouchard gauthier morin lavoie fortin gagne singh patel wong chan lee nguyen kim tran garcia martinez rodriguez lopez hernandez gonzalez perez sanchez ramirez torres flores rivera gomez diaz macdonald fraser leblanc poirier levesque ";
static const char FIRSTS[] = " mike michael john dave david steve steven chris matt mark paul jim james bob robert bill tom tim joe dan daniel brian kevin jeff jason ryan eric adam andrew josh justin nick tony peter george frank greg gary larry jerry ron ken doug rick randy sean kyle tyler jake luke ben sam alex max jack lisa mary linda susan karen nancy sarah sara jen jenny jennifer amy angela michelle kim laura emily emma anna anne kate katie heather nicole jessica ashley amanda melissa stephanie rachel megan olivia sophie chloe julie donna carol sandy debbie barb cathy tina tara dana wendy tracy sue pat ";
uint32_t rnd(uint32_t n) { R_ ^= R_ << 13; R_ ^= R_ >> 17; R_ ^= R_ << 5; return n ? (uint32_t)(((uint64_t)R_ * n) >> 32) : 0; }
uint32_t hash_(const void *p, int n) { const uint8_t *b = p; uint32_t h = 2166136261u; while (n--) { h ^= *b++; h *= 16777619u; } h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; return h ? h : 1; }
void brain_reset(uint32_t seed)
{
    static past_t p[PASTS]; const uint32_t m = K.mine; const bool na = K.noask; const int n = K.nwas; memcpy(p, K.was, sizeof p); memset(&K, 0, sizeof K); K.mine = m; K.noask = na; K.pairA = K.pairB = K.joined = -1; K.nwas = K.nkeep = n; memcpy(K.was, p, sizeof p); memcpy(K.keep, p, sizeof p); R_ = seed ? seed : 1; for (int i = 0; i < 8; i++) rnd(1);
}
static int oui_(const uint8_t *m) { const uint32_t o = (uint32_t)m[0] << 16 | m[1] << 8 | m[2]; int a = 0, b = OUIS - 1; while (a <= b) { const int c = (a + b) / 2; const uint32_t v = OUI[c] >> 8; if (v == o) return OUI[c] & 255; if (v < o) a = c + 1; else b = c - 1; } return M_NONE; }

// ---------------------------------------------------------------- reading a network's name
// splits a name into small words: "ZombieKittens_5G" becomes " zombie kittens 5 g "
static void words_(const char *s, char *o, int max)
{
    int n = 0; char p = ' '; o[n++] = ' '; for (; *s && n < max - 3; s++) { const char c = *s; const bool al = isalpha((unsigned char)c), dg = isdigit((unsigned char)c);
        if (!al && !dg) { if (c == '\'') continue; if (o[n - 1] != ' ') o[n++] = ' '; p = ' '; continue; }
        if (o[n - 1] != ' ' && ((isdigit((unsigned char)p) != 0) != dg || (isupper((unsigned char)c) && islower((unsigned char)p)))) o[n++] = ' ';
        o[n++] = tolower((unsigned char)c); p = c; }
    if (o[n - 1] != ' ') o[n++] = ' '; o[n] = 0;
}
static void squash_(const char *s, char *o) { for (; *s; s++) if (isalnum((unsigned char)*s)) *o++ = tolower((unsigned char)*s); *o = 0; }
static bool has_(const char *w, const char *sq, const char *pat, int pl)
{
    char p[40], ps[40], pw[44]; const bool whole = *pat == '='; if (whole) pat++, pl--; if (pl > 36) return false; memcpy(p, pat, pl); p[pl] = 0; words_(p, pw, sizeof pw); squash_(p, ps); const int l = strlen(pw), q = strlen(ps); if (q < 1) return false;
    if (strstr(w, pw)) return true; if (whole) return q >= 7 && strstr(sq, ps);
    pw[l - 1] = 0; const char *f = strstr(w, pw); if (f && q <= 3) { const char *e = f + l - 1; return *e == ' ' || (*e == 's' && e[1] == ' '); } if (f && !isdigit((unsigned char)ps[q - 1])) return true;
    return q >= 6 && strstr(sq, ps);
}
static bool any_(const char *w, const char *sq, const char *list) { for (;;) { const char *e = strchr(list, '|'); const int l = e ? (int)(e - list) : (int)strlen(list); if (has_(w, sq, list, l)) return true; if (!e) return false; list = e + 1; } }
static bool inlist_(const char *list, const char *w) { char t[24]; if (strlen(w) > 18 || strlen(w) < 2) return false; snprintf(t, sizeof t, " %s ", w); return strstr(list, t) != NULL; }
static bool word_(house_t *h, int c) { return c < WORDS && (h->words >> c & 1); }
static void cap_(char *o, const char *s, int max) { snprintf(o, max, "%s", s); o[0] = toupper((unsigned char)o[0]); }
static void read_name_(house_t *h)
{
    char w[80], sq[40]; words_(h->name, w, sizeof w); squash_(h->name, sq); h->words = 0; for (int i = 0; i < WORDS; i++) if (any_(w, sq, WORD[i].w)) h->words |= 1ull << i;
    h->num = -1; for (const char *p = h->name; *p; p++) if (isdigit((unsigned char)*p)) { const int v = atoi(p); int n = 0; while (isdigit((unsigned char)p[n])) n++; if (n < 5 && v > 1 && !(v == 5 && toupper((unsigned char)p[n]) == 'G') && !(v == 2 && (p[n] == '.' || toupper((unsigned char)p[n]) == 'G'))) h->num = v; break; }
    h->hotspot = word_(h, C_K_HOTSPOT) || any_(w, sq, "iphone|androidap|=galaxy s|=pixel"); h->guest = word_(h, C_K_GUEST); h->ext = any_(w, sq, "=ext|extender|repeater");
    // the factory name: a company's name and then only a code
    static const char BR[] = "bell|hitron|rogers|telus|cogeco|shaw|fizz|virgin|teksavvy|eastlink|videotron|netgear|linksys|tp link|tplink|asus|dlink|d link|belkin|eero|orbi|arris|sagemcom|huawei|tenda|xfinity|spectrum|spectrumsetup|myspectrumwifi|optimum|verizon|fios|centurylink|frontier|att|vodafone|bthub|sky|starlink|koodo|sasktel|motorola|zte|cisco|ubiquiti|unifi|mywifi|default|wireless|wlan|dir|archer|deco|nighthawk|setup";
    char r[80]; snprintf(r, sizeof r, "%s", w); bool brand = false; for (const char *l = BR;;) { const char *e = strchr(l, '|'); const int n = e ? (int)(e - l) : (int)strlen(l); char t[24]; snprintf(t, sizeof t, " %.*s ", n, l); char *f = strstr(r, t); if (f) { brand = true; memset(f, ' ', strlen(t)); } if (!e) break; l = e + 1; }
    if (brand) { bool plain = true; char *sv, *t = strtok_r(r, " ", &sv); int left = 0; for (; t; t = strtok_r(NULL, " ", &sv)) { bool hex = true, dig = false; for (char *q = t; *q; q++) { if (isdigit((unsigned char)*q)) dig = true; else if (*q > 'f') hex = false; } if (dig || (hex && strlen(t) <= 4) || strlen(t) <= 2 || !strcmp(t, "wifi") || !strcmp(t, "guest") || !strcmp(t, "ext") || !strcmp(t, "ghz") || !strcmp(t, "home")) continue; if (++left > 0) plain = false; } h->dflt = plain; }
    h->isp = any_(w, sq, "=bell") ? 1 : any_(w, sq, "=rogers|=hitron|=shaw") ? 2 : any_(w, sq, "starlink") ? 3 : word_(h, C_K_ISP) ? 4 : h->isp;
    // pretending to be something that isn't a router
    h->fake = any_(w, sq, "=printer|=virus|=trojan|=malware|surveillance|=toaster|=microwave|=fridge|=fbi|=cia|=police|=csis|=rcmp|=nsa|hp print|=404|network error|connection failed|not found");
    // people who write their own name on it
    char t[80]; snprintf(t, sizeof t, "%s", w); char *tk[12], *sv; int n = 0; for (char *q = strtok_r(t, " ", &sv); q && n < 12; q = strtok_r(NULL, " ", &sv)) tk[n++] = q; h->sur[0] = 0; h->firstname = false;
    const bool fam = any_(w, sq, "=family|=household|=residence|=house|=home|=clan|=the"); if (!h->dflt && !h->isp) for (int i = 0; i < n && !h->sur[0]; i++) { char x[24]; snprintf(x, sizeof x, "%s", tk[i]); if (inlist_(SURS, x) && (fam || n <= 2)) cap_(h->sur, x, sizeof h->sur); else { const int l = strlen(x); if (l > 3 && x[l - 1] == 's') { x[l - 1] = 0; if (inlist_(SURS, x) && fam) cap_(h->sur, x, sizeof h->sur); } } }
    if (!h->sur[0] && !h->dflt && !h->hotspot) for (int i = 0; i < n; i++) { char x[24]; snprintf(x, sizeof x, "%s", tk[i]); int l = strlen(x); if (!inlist_(FIRSTS, x) && l > 3 && x[l - 1] == 's') x[l - 1] = 0; if (inlist_(FIRSTS, x)) { cap_(h->sur, x, sizeof h->sur); h->firstname = true; break; } }
}
// the part of a name that two boxes in one house share
static void stem_(const char *s, char *o)
{
    char w[80]; words_(s, w, sizeof w); char *sv; *o = 0; for (char *t = strtok_r(w, " ", &sv); t; t = strtok_r(NULL, " ", &sv)) { static const char *const X[] = {"g","ghz","ext","guest","fast","plus","extender","wifi","mesh","iot"}; bool skip = false; if (*o) for (int i = 0; i < N_(X); i++) if (!strcmp(t, X[i])) skip = true; if (!strcmp(t, "5") || !strcmp(t, "2") || !strcmp(t, "24") || !strcmp(t, "4") || !strcmp(t, "6")) skip = true; if (!skip && strlen(o) + strlen(t) < 38) strcat(o, t); }
    if (!*o) squash_(s, o);
}
bool brain_moved_lately(void) { return K.walking || (K.spotat && K.now - K.spotat < 300000); }
static bool samebox_(const uint8_t *a, const uint8_t *b) { return a[1] == b[1] && a[2] == b[2] && a[3] == b[3] && a[4] == b[4] && abs(a[5] - b[5]) < 17 && ((a[0] ^ b[0]) & ~0xFE) == 0; }
static int whose_(const uint8_t *bssid) { for (int i = 0; i < K.nh; i++) for (int j = 0; j < K.h[i].nap; j++) if (!memcmp(K.h[i].bssid[j], bssid, 6)) return i; return -1; }

// a name straight off the shelf ("linksys", "NETGEAR"): two houses can both have it, so the name alone proves nothing
static bool plain_(const char *s) { static const char *const P[] = { "linksys", "netgear", "dlink", "default", "belkin", "asus", "wireless", "tp-link", "wifi", "home", "smc", "actiontec", "setup" }; for (int i = 0; i < N_(P); i++) if (!strcasecmp(s, P[i])) return true; return false; }
void (*brain_moved)(int from, int to);
static void moved_(int from, int to) { if (K.pairA == from) K.pairA = to; if (K.pairB == from) K.pairB = to; if (K.pairA == K.pairB) K.pairA = K.pairB = -1; if (K.joined == from) K.joined = to; for (int i = 0; i < K.ns; i++) if (K.s[i].house == from) K.s[i].house = to; for (int i = 0; i < K.nb; i++) if (K.b[i].house == from) K.b[i].house = to; for (int i = 0; i < K.nz; i++) if (K.z[i].house == from) K.z[i].house = to; if (brain_moved) brain_moved(from, to); }
void brain_join(int a, int b)
{
    if (a == b || a < 0 || b < 0 || a >= K.nh || b >= K.nh) return; house_t *o = &K.h[a]; const house_t q = K.h[b];
    if (o->hidden && !q.hidden) { brain_join(b, a); return; } if (!q.hidden) snprintf(o->aka, sizeof o->aka, "%s", q.name); else o->twin = true;
    for (int j = 0; j < q.nap && o->nap < 10; j++) { memcpy(o->bssid[o->nap], q.bssid[j], 6); o->chans[o->nap++] = q.chans[j]; } if (q.first < o->first) o->first = q.first; if (q.seen > o->seen) o->seen = q.seen; if (q.rssi > o->rssi) o->rssi = q.rssi; if (q.peak > o->peak) o->peak = q.peak; if (q.gen > o->gen) o->gen = q.gen; if (q.width > o->width) o->width = q.width; if (q.ss > o->ss) o->ss = q.ss; o->g5 |= q.g5; o->g24 |= q.g24; o->six |= q.six; o->guest |= q.guest; o->ext |= q.ext; o->late |= q.late; if (q.heard > o->heard) o->heard = q.heard; if (q.sec < o->sec && !q.guest && !q.hidden) o->sec = q.sec; if (!o->isp) o->isp = q.isp; if (q.mine) { o->mine = true; if (K.mine == q.hash) { K.mine = o->hash; K.dirty = true; } }
    moved_(b, a); const int last = K.nh - 1; if (b != last) { K.h[b] = K.h[last]; moved_(last, b); } K.nh = last; if (a == last) a = b;
    for (int i = 0; i < K.ns; i++) if (K.s[i].house == a) for (int j = K.ns - 1; j > i; j--) if (K.s[j].house == a && K.s[j].id == K.s[i].id) K.s[j] = K.s[--K.ns];      // one TV on both is one TV
    if (!q.hidden) K.joined = a;
}
static bool stays_(int k) { return k == G_TV || k == G_PRINTER || k == G_LIGHT || k == G_CAMERA || k == G_APPLIANCE || k == G_THERMO || k == G_GARAGE || k == G_SMART || k == G_ALARM || k == G_NAS || k == G_VACUUM; }      // things nobody carries over to a friend's
int brain_ap(const ap_t *a)
{
    char nm[33]; int n = 0; bool odd = false, nul = true; for (int i = 0; i < a->len && i < 32; i++) { if (a->ssid[i]) nul = false; if (a->ssid[i] >= 32 && a->ssid[i] < 127) nm[n++] = a->ssid[i]; else if (a->ssid[i] >= 0xC0) { odd = true; if (n && nm[n - 1] != ' ') nm[n++] = ' '; } } while (n && nm[n - 1] == ' ') n--; nm[n] = 0; int z = 0; while (nm[z] == ' ') z++; memmove(nm, nm + z, n - z + 1);
    const bool hid = nul || !a->len; if (!hid && !nm[0]) strcpy(nm, "(EMOJI)");
    if (!strncasecmp(nm, "DIRECT-", 7) || !strncasecmp(nm, "HP-Setup", 8) || !strncasecmp(nm, "[TV]", 4)) {      // not a house: a TV or a printer with its own little network. if we know which router it also talks to, it goes there
        const int q = brain_ble(a->bssid, false, nm, -1, NULL, 0, 0, 0, a->rssi); if (q >= 0) for (int i = 0; i < K.ns; i++) if (K.s[i].id == hash_(a->bssid + 1, 5) || K.s[i].near == hash_(a->bssid + 1, 4)) { K.b[q].house = K.s[i].house; K.b[q].how = SURE; } return -1; }
    int h = whose_(a->bssid); bool fresh = false;
    if (h < 0) {
        char st[40], s2[40]; stem_(nm, st); if (!hid) for (int i = 0; i < K.nh; i++) if (!K.h[i].hidden) { if (plain_(nm)) break; if (!strcmp(K.h[i].name, nm) || (K.h[i].aka[0] && !strcmp(K.h[i].aka, nm))) { h = i; break; } stem_(K.h[i].name, s2); if (strlen(st) > 2 && !strcmp(st, s2)) { h = i; break; } }
        for (int i = 0; i < K.nh && h < 0; i++) for (int j = 0; j < K.h[i].nap; j++) if (samebox_(K.h[i].bssid[j], a->bssid)) { house_t *o = &K.h[i]; h = i;
            if (hid) o->twin = true; else if (o->hidden) { o->hidden = false; o->twin = true; snprintf(o->name, sizeof o->name, "%s", nm); o->hash = hash_(nm, strlen(nm)); o->emoji = odd; read_name_(o); } else { char w[80], sq[40]; words_(nm, w, sizeof w); squash_(nm, sq); if (any_(w, sq, "=guest|guests|=visitor")) o->guest = true; } break; }
        if (h < 0) {
            if (K.nh == HOUSES) { int far = -1; for (int i = 0; i < K.nh; i++) if (far < 0 || brain_near(i) < brain_near(far)) far = i; if (brain_near(far) >= a->rssi - 8 || K.h[far].mine) return -1; h = far; for (int i = K.ns - 1; i >= 0; i--) if (K.s[i].house == far) K.s[i] = K.s[--K.ns]; for (int i = 0; i < K.nz; i++) if (K.z[i].house == far) K.z[i].house = 255; for (int i = 0; i < K.nb; i++) if (K.b[i].house == far) { K.b[i].house = 255; K.b[i].how = 0; } } else h = K.nh++;
            house_t *o = &K.h[h]; memset(o, 0, sizeof *o); o->first = K.now; o->hidden = hid; o->emoji = odd; o->rssi = a->rssi; snprintf(o->name, sizeof o->name, "%s", hid ? "" : nm); o->hash = hid ? hash_(a->bssid, 6) : hash_(nm, strlen(nm)); o->sec = 9; fresh = true; for (int i = 0, f = 255; i < K.nh; i++) if (i != h && !K.h[i].hidden && K.h[i].turns < f) o->turns = f = K.h[i].turns;
            const uint32_t q = o->hash; const char *m = MEN[q % N_(MEN)], *w = WOMEN[(q >> 9) % N_(WOMEN)]; snprintf(o->who, sizeof o->who, "%s", q >> 20 & 1 ? m : w); snprintf(o->mate, sizeof o->mate, "%s", q >> 20 & 1 ? w : m); if (!hid) read_name_(o); if (o->sur[0] && o->firstname) { memcpy(o->who, o->sur, 13); o->who[13] = 0; }
            o->mine = K.mine && K.mine == o->hash; o->past = -1; if (!hid) { const uint32_t bx = hash_(a->bssid, 5); for (int i = 0; i < K.nwas && o->past < 0; i++) if (K.was[i].hash == o->hash) { o->past = i; o->known = true; } for (int i = 0; i < K.nwas && o->past < 0; i++) if (K.was[i].box == bx) { bool here = false; for (int j = 0; j < K.nh; j++) if (j != h && K.h[j].hash == K.was[i].hash) here = true; if (!here) { o->past = i; o->known = o->renamed = true; } } }
        }
        house_t *o = &K.h[h]; if (!hid && !fresh) { char w[80], sq[40]; words_(nm, w, sizeof w); squash_(nm, sq); if (any_(w, sq, "=ext|_ext|extender|repeater")) o->ext = true; } if (o->nap < 10) { memcpy(o->bssid[o->nap], a->bssid, 6); o->chans[o->nap++] = a->ch; }
        uint8_t m[6]; memcpy(m, a->bssid, 6); int mk = oui_(m); if (!mk) { m[0] &= ~2; mk = oui_(m); } if (mk && MAKER[mk].router && (!o->maker || MAKER[o->maker].kind != G_ROUTER)) o->maker = mk; if (o->maker == M_BELL && !o->isp && o->dflt) o->isp = 1;
    }
    house_t *o = &K.h[h]; if (o->away) { o->away = false; o->back = K.now ? K.now : 1; o->back0 = o->heard; } o->seen = K.now; o->rssi = fresh ? a->rssi : (o->rssi * 3 + a->rssi) / 4 > a->rssi ? (o->rssi * 7 + a->rssi) / 8 : (o->rssi + a->rssi) / 2; if (fresh || !o->peak || o->rssi > o->peak) o->peak = o->rssi; if (a->gen > o->gen) o->gen = a->gen; if (a->width > o->width) o->width = a->width; if (a->g5) o->g5 = true; else o->g24 = true; if (a->util) o->util = a->util; if (a->six) o->six = true; if (a->up && (!o->up || a->up + 5 > o->up + (K.now - o->upat) / 1000 || a->up < 600)) { o->up = a->up; o->upat = K.now; } if (isupper((unsigned char)a->cc[0])) { o->cc[0] = a->cc[0]; o->cc[1] = a->cc[1]; } if (a->stas > o->stas) o->stas = a->stas; if (a->ss > o->ss && a->ss < 9) o->ss = a->ss; if (a->tkip) o->tkip = true; if (a->model && a->model[0]) snprintf(o->model, sizeof o->model, "%s", a->model); if (a->sec < o->sec && !o->guest) o->sec = a->sec; for (int j = 0; j < o->nap; j++) if (!memcmp(o->bssid[j], a->bssid, 6)) o->chans[j] = a->ch; if (a->isp && !o->isp) o->isp = a->isp; return h;
}
void brain_sta(const uint8_t *bssid, const uint8_t *mac, int8_t rssi, uint8_t gen)
{
    const int h = whose_(bssid); if (h < 0 || (mac[0] & 1)) return; static const uint8_t Z[6]; if (!memcmp(mac, Z, 6)) return; house_t *o = &K.h[h]; o->listened = K.now; for (int j = 0; j < o->nap; j++) if (samebox_(o->bssid[j], mac)) return; 
    for (int i = 0; i < K.nh; i++) if (i != h) for (int j = 0; j < K.h[i].nap; j++) if (samebox_(K.h[i].bssid[j], mac)) { if (!K.h[i].hotspot && !o->hotspot) brain_join(h, i); return; }      // one router is plugged into the other one. that's an extender, or a second router: one house
    const uint32_t id = hash_(mac + 1, 5); for (int i = 0; i < K.ns; i++) if (K.s[i].id == id && K.s[i].house == h) { K.s[i].seen = K.now; if (K.s[i].hits < 200) K.s[i].hits++; if (rssi > -100) K.s[i].rssi = rssi; if (gen > K.s[i].gen) K.s[i].gen = gen; return; }
    if (K.ns == STAS) { int old = 0; for (int i = 1; i < K.ns; i++) if (K.s[i].seen < K.s[old].seen) old = i; if (K.now - K.s[old].seen < 1800000) return; K.s[old] = K.s[--K.ns]; }      // full after a very long day: whatever has been quiet the longest makes room
    int mk = 0, kind = G_PHONE; if (!(mac[0] & 2)) { mk = oui_(mac); kind = MAKER[mk].kind; if (kind == G_ROUTER || kind == G_UNKNOWN) { if (kind == G_ROUTER) o->ext = o->ext || MAKER[mk].router > 1; kind = G_UNKNOWN; mk = 0; } }
    const bool late = K.now > o->first + 240000 && !brain_moved_lately(); K.s[K.ns++] = (sta_t){ id, hash_(mac + 1, 4), h, kind, mk, gen, rssi, late && kind != G_PHONE && kind != G_UNKNOWN, K.now, false, 1 };
    if (!(mac[0] & 2) && kind != G_PHONE && kind != G_UNKNOWN && !o->hotspot) for (int i = 0; i < K.ns - 1; i++) if (K.s[i].id == id && K.s[i].house != h) { const int q = K.s[i].house; if (K.h[q].hotspot) continue; int both = 0; for (int x = 0; x < K.ns; x++) if (K.s[x].house == h && stays_(K.s[x].kind)) for (int y = 0; y < K.ns; y++) if (K.s[y].house == q && K.s[y].id == K.s[x].id) both++; if (both >= 2) { brain_join(q, h); return; } if (!K.h[q].hidden && !o->hidden) { K.pairA = q; K.pairB = h; K.pairK = kind; K.pairM = mk; } }      // two things that never leave the house, on both: one house, two names
    // company: nobody new for a while, and then a few phones at once
    if (kind == G_PHONE) { if (o->burst && K.now - o->burst0 < 200000) o->burst++; else if (late && K.now - o->lastph > 150000) { o->burst = 1; o->burst0 = K.now; o->told = 0; } else o->burst = 0; o->lastph = K.now; }
}
static bool in_(const char *s, const char *w) { const int n = strlen(w); for (; *s; s++) if (!strncasecmp(s, w, n)) return true; return false; }
// Apple gadgets describe themselves in little numbered notes, one after another
static int apple_(const uint8_t *m, int ml, gear_t *g)
{
    int kind = G_APPLE; for (int p = 2; p + 2 <= ml;) { const int t = m[p], l = m[p + 1]; const uint8_t *v = m + p + 2; const int have = ml - p - 2 < l ? ml - p - 2 : l; p += 2 + l;
        if (t == 0x07 && have >= 3) { kind = BUDS; gear_pods(v[0] ? v[1] << 8 | v[2] : v[1] << 8 | v[2], g); } else if (t == 0x10 && have >= 1 && (v[0] & 15) == 0x0A) { kind = G_WATCH; snprintf(g->name, sizeof g->name, "Apple Watch"); } else if (t == 0x12) kind = have >= 1 && (v[0] >> 4 & 3) == 1 ? TAG_ : kind; else if (t == 0x09) { kind = G_TV; snprintf(g->name, sizeof g->name, "AirPlay box"); g->maker = M_APPLE; kind = G_APPLE; }
        else if (t == 0x06 && have >= 9) { static const uint8_t C[33] = { [2] = G_LIGHT, [3] = G_SMART, [4] = G_GARAGE, [5] = G_LIGHT, [6] = G_SMART, [7] = G_SMART, [8] = G_SMART, [9] = G_THERMO, [10] = G_SMART, [11] = G_CAMERA, [17] = G_CAMERA, [18] = G_CAMERA, [31] = G_TV }; static const char *const N[33] = { [2] = "HomeKit hub", [3] = "smart fan", [4] = "smart garage door", [5] = "smart light", [6] = "smart lock", [7] = "smart plug", [8] = "smart switch", [9] = "smart thermostat", [10] = "home sensor", [11] = "alarm system", [17] = "security camera", [18] = "video doorbell", [28] = "smart sprinkler", [29] = "smart faucet", [30] = "smart shower", [31] = "smart TV" }; const int c = v[7]; if (c < 33 && N[c]) { kind = C[c] ? C[c] : G_SMART; snprintf(g->name, sizeof g->name, "%s", N[c]); } } } return kind;
}
int brain_ble(const uint8_t *addr, bool random, const char *name, int co, const uint8_t *m, int ml, int ap, uint16_t svc, int8_t rssi)
{
    int kind = 0, mk = 0; gear_t g; memset(&g, 0, sizeof g); if (!random && addr) { mk = oui_(addr); kind = MAKER[mk].kind; if (kind == G_ROUTER) kind = mk = 0; }
    if (co == 0x4C) { mk = M_APPLE; kind = m ? apple_(m, ml, &g) : G_APPLE; } else if (co == 0x75) { mk = M_SAMSUNG; kind = G_UNKNOWN; } else if (co == 0x06) { mk = M_INTEL; kind = G_LAPTOP; if (m && ml > 3 && m[2] == 1) { static const char *const D[17] = { [1] = "Xbox One", [6] = "iPhone", [7] = "iPad", [8] = "Android phone", [9] = "Windows desktop", [14] = "Surface Hub", [15] = "Windows laptop", [16] = "Windows tablet" }; const int d = m[3] & 31; if (d < 17 && D[d]) { snprintf(g.name, sizeof g.name, "%s", D[d]); kind = d == 1 ? G_CONSOLE : d == 6 || d == 8 ? G_PHONE : d == 7 ? G_APPLE : G_LAPTOP; if (d == 1) mk = M_MICROSOFT; else if (d == 6 || d == 7) mk = M_APPLE; else if (d == 8) mk = 0; } } } else if (co == 0x9E) { mk = M_BOSE; kind = G_SPEAKER; } else if (co == 0x87) { mk = M_GARMIN; kind = G_WATCH; } else if (co == 0xDC) { mk = 0; kind = BRUSH; } else if (co == 0xC4) { mk = M_LG; kind = G_TV; }
    if (svc == 0xFEED || svc == 0xFD5A || svc == 0xFD44) kind = TAG_; if (svc == 0xFE07) { mk = M_SONOS; kind = G_SPEAKER; }
    static const struct { const char *w; uint8_t k, m; } T[] = { {"[TV] Samsung", G_TV, M_SAMSUNG}, {"[TV]", G_TV, M_SAMSUNG}, {"[LG]", G_TV, M_LG}, {"webOS", G_TV, M_LG}, {"BRAVIA", G_TV, M_SONYTV}, {"roku", G_TV, M_ROKU}, {"Vizio", G_TV, M_VIZIO}, {"Hisense", G_TV, M_HISENSE}, {"TCL", G_TV, M_TCL}, {"FireTV", G_TV, M_AMAZON}, {"Oral-B", BRUSH, 0}, {"Sonicare", BRUSH, 0}, {"Sonos", G_SPEAKER, M_SONOS}, {"Peloton", G_BIKE, M_PELOTON}, {"Fitbit", G_WATCH, M_FITBIT}, {"Garmin", G_WATCH, M_GARMIN}, {"Tesla", G_CAR, M_TESLA}, {"HP ", G_PRINTER, M_HP}, {"-HP", G_PRINTER, M_HP}, {"HP-", G_PRINTER, M_HP}, {"EPSON", G_PRINTER, M_EPSON}, {"Canon", G_PRINTER, M_CANON}, {"Brother", G_PRINTER, M_BROTHER}, {"Bose", G_SPEAKER, M_BOSE}, {"JBL", G_SPEAKER, M_DENON}, {"AirPods", BUDS, M_APPLE}, {"Buds", BUDS, 0}, {"Govee", G_LIGHT, 0}, {"Hue", G_LIGHT, M_PHILIPS}, {"iPhone", G_PHONE, M_APPLE}, {"iPad", G_APPLE, M_APPLE}, {"MacBook", G_LAPTOP, M_APPLE}, {"Galaxy", G_PHONE, M_SAMSUNG}, {"Pixel", G_PHONE, M_GOOGLE}, {"Roomba", G_VACUUM, M_IROBOT}, {"Uconnect", G_CAR, 0}, {"MyLink", G_CAR, 0}, {"Toyota", G_CAR, 0}, {"Honda", G_CAR, 0}, {"BMW", G_CAR, 0} };
    if (name && *name) { for (int i = 0; i < N_(T); i++) if (in_(name, T[i].w)) { kind = T[i].k; if (T[i].m) mk = T[i].m; break; } const int l = strlen(name); if (l == 18 && name[0] == 'S' && name[17] == 'C') { bool hex = true; for (int i = 1; i < 17; i++) if (!isxdigit((unsigned char)name[i])) hex = false; if (hex) { kind = G_CAR; mk = M_TESLA; snprintf(g.name, sizeof g.name, "Tesla"); } } if (gear_name(name, &g)) { kind = g.kind; if (g.maker) mk = g.maker; } }
    if (ap >> 6 == 5 && kind != G_TV) kind = G_TV; if (ap >> 6 == 3 && kind != G_WATCH) kind = G_WATCH;
    if (!kind && (!name || !*name)) return -1; const uint32_t id = name && *name && strlen(name) > 5 ? hash_(name, strlen(name)) : g.year && random ? hash_(g.name, strlen(g.name)) : addr ? hash_(addr, 6) : 1; ble_t *b = NULL; for (int i = 0; i < K.nb; i++) if (K.b[i].id == id) b = &K.b[i];
    if (!b) { if (K.nb < BLES) b = &K.b[K.nb++]; else { b = &K.b[0]; for (int i = 1; i < K.nb; i++) if (K.b[i].seen < b->seen) b = &K.b[i]; } memset(b, 0, sizeof *b); b->id = id; b->house = 255; if (!random && addr) b->near = hash_(addr + 1, 4); }
    b->kind = kind; b->maker = mk; b->rssi = rssi; b->seen = K.now; if (g.name[0]) { memcpy(b->model, g.name, sizeof b->model); b->year = g.year; b->price = g.price; b->inch = g.inch; } if (name && *name) { int n = 0; for (const char *s = name; *s && n < 24; s++) if (*s >= 32 && *s < 127) b->name[n++] = *s; b->name[n] = 0; } return (int)(b - K.b);
}
uint32_t brain_up(int i) { return K.h[i].up ? K.h[i].up + (K.now - K.h[i].upat) / 1000 : 0; }
int brain_outage(uint32_t *ago)      // three or more houses whose routers all woke up inside the same three minutes
{
    int best = 0; for (int i = 0; i < K.nh; i++) { const uint32_t u = brain_up(i); if (u < 900 || K.h[i].hotspot) continue; int n = 0; for (int j = 0; j < K.nh; j++) { const uint32_t v = brain_up(j); if (v && !K.h[j].hotspot && !K.h[j].hidden && v + 5 >= u && v < u + 180) n++; } if (n > best) { best = n; *ago = u; } } return best >= 3 && best * 5 >= K.nh ? best : 0;
}
int brain_24(int i) { for (int j = 0; j < K.h[i].nap; j++) if (K.h[i].chans[j] > 0 && K.h[i].chans[j] < 15) return K.h[i].chans[j]; return 0; }
int brain_crowd(int ch) { int n = 0; for (int i = 0; i < K.nh; i++) { const int c = brain_24(i); if (c && abs(c - ch) < 4 && K.h[i].rssi > -84) n++; } return n; }
int brain_top(int i) { const house_t *h = &K.h[i]; const int s = h->ss ? h->ss : 1, w = h->width; if (!h->g5) return s * (h->gen >= 6 ? 143 : h->gen >= 4 ? 72 : 54); const int q = w >= 160 ? 2 : w >= 80 ? 1 : 0; static const int R[3][3] = { {200, 433, 867}, {287, 600, 1201}, {344, 720, 1441} }; return h->gen < 5 ? s * 150 : s * R[h->gen - 5 > 2 ? 2 : h->gen - 5][q]; }
void brain_sat(uint8_t ch, uint16_t ms) { for (int i = 0; i < K.nh; i++) for (int j = 0; j < K.h[i].nap; j++) if (K.h[i].chans[j] == ch) { K.h[i].heard += ms; break; } }
int brain_sure(int i) { const uint32_t t = K.h[i].heard; const int q = K.h[i].known ? 2 : 0; return t < 1500 ? q : t < 8000 ? q ? q : 1 : t < 25000 ? 2 : t < 70000 ? 3 : 4; }
// Zigbee and Thread: the outside of the envelope only. who's in which network, and whether they're awake (bulbs, plugs) or sleepy (battery sensors)
void brain_zb(const uint8_t *f, int n, uint8_t ch, int8_t rssi)
{
    if (n < 9) return; const uint16_t fc = f[0] | f[1] << 8; const int type = fc & 7, da = fc >> 10 & 3, sa = fc >> 14 & 3; const bool sec = fc >> 3 & 1, comp = fc >> 6 & 1; if ((type != 1 && type != 3 && type != 0) || (fc >> 12 & 3) == 2 || da == 1 || sa == 1) return;
    int p = 3; uint16_t pan = 0xFFFF; if (da) { pan = f[p] | f[p + 1] << 8; p += 2 + (da == 3 ? 8 : 2); } if (!sa) return; if (!comp || !da) { if (p + 2 > n) return; pan = f[p] | f[p + 1] << 8; p += 2; } if (p + (sa == 3 ? 8 : 2) > n || pan == 0xFFFF) return;
    const uint16_t src = sa == 2 ? f[p] | f[p + 1] << 8 : (uint16_t)hash_(f + p, 8); p += sa == 3 ? 8 : 2;
    znet_t *z = NULL; for (int i = 0; i < K.nz; i++) if (K.z[i].pan == pan && K.z[i].ch == ch) z = &K.z[i]; if (!z) { if (K.nz == ZNETS) return; z = &K.z[K.nz++]; memset(z, 0, sizeof *z); z->pan = pan; z->ch = ch; z->rssi = rssi; z->house = 255; } if (rssi > z->rssi) z->rssi = rssi; if (sec) z->thread = true;
    bool isnew = true; for (int i = 0; i < z->n; i++) if (z->node[i] == src) isnew = false; if (isnew && z->n < ZNODES) z->node[z->n++] = src; if (isnew && type == 3 && !sec && p < n && f[p] == 4) z->sleepy++;
    if (type == 1 && !sec && p + 8 < n) { const uint16_t nf = f[p] | f[p + 1] << 8; if ((nf >> 2 & 15) == 2 && (nf >> 12 & 1)) { int q = p + 8 + (nf >> 11 & 1 ? 8 : 0); if (q + 8 <= n && f[q + 7] == 0x00 && f[q + 6] == 0x17 && f[q + 5] == 0x88) { if (z->hue < 99 && isnew) z->hue++; if (!z->hue) z->hue = 1; } } }
}

// ---------------------------------------------------------------- thinking
int brain_near(int i) { return K.h[i].peak ? K.h[i].peak : -99; }
bool brain_hears(int i) { const house_t *h = &K.h[i]; if (h->mine) return true; if (K.now - h->seen > 200000) return false; return !(K.spotat && !K.walking && K.now - K.spotat > 45000 && h->seen < K.spotat); }
int brain_count(int *g) { int n = 0; if (g) { *g = K.nb; for (int i = 0; i < K.ns; i++) *g += 1; } for (int i = 0; i < K.nh; i++) n++; return n; }
void brain_move(bool on) { if (on == K.walking) return; if (on) for (int i = 0; i < K.nh; i++) { K.h[i].washere = brain_hears(i); if (K.h[i].washere) for (int j = 0; j < K.ns; j++) if (K.s[j].house == i) K.s[j].was = K.now - K.s[j].seen < 90000; } K.walking = on; if (on) K.walkat = K.now > 8000 ? K.now - 8000 : 1; else K.spotat = K.now ? K.now : 1; }
int brain_rank(int i) { static uint8_t o[HOUSES]; static uint32_t at = 1; static int n; if (at != K.now || n != K.nh) { n = K.nh; at = K.now; for (int a = 0; a < n; a++) o[a] = a; for (int a = 1; a < n; a++) for (int b = a; b > 0 && brain_near(o[b]) > brain_near(o[b - 1]); b--) { const uint8_t t = o[b]; o[b] = o[b - 1]; o[b - 1] = t; } } return i >= 0 && i < n ? o[i] : -1; }
int loudest(int k) { int w = -1; for (int i = 0; i < K.nh; i++) { const int v = k < 0 ? K.h[i].devs : K.h[i].n[k]; if (v && !K.h[i].mine && (w < 0 || v > (k < 0 ? K.h[w].devs : K.h[w].n[k]))) w = i; } return w; }
void brain_mine(int h) { for (int i = 0; i < K.nh; i++) K.h[i].mine = false; if (h >= 0 && !K.h[h].hidden) { K.h[h].mine = true; K.mine = K.h[h].hash; } else K.mine = 0; K.dirty = true; }
// after each look she updates her notes. a house keeps the most she has ever seen in it, so a TV that's asleep today isn't "new" tomorrow
bool brain_notes(void)
{
    bool ch = false; for (int i = 0; i < K.nh; i++) {
        const house_t *h = &K.h[i]; if (h->hidden || h->hotspot || !h->name[0] || K.now - h->first < 20000) continue; past_t *p = NULL; for (int j = 0; j < K.nkeep; j++) if (K.keep[j].hash == h->hash) p = &K.keep[j]; const uint32_t bx = hash_(h->bssid[0], 5);
        if (!p && h->renamed && h->past >= 0) for (int j = 0; j < K.nkeep; j++) if (K.keep[j].hash == K.was[h->past].hash) p = &K.keep[j];
        if (!p) { if (K.nkeep < PASTS) p = &K.keep[K.nkeep++]; else { p = &K.keep[0]; for (int j = 1; j < PASTS; j++) if (K.keep[j].order > p->order) p = &K.keep[j]; if (!p->order) continue; } memset(p, 0, sizeof *p); ch = true; }
        if (p->hash != h->hash) { p->hash = h->hash; snprintf(p->name, sizeof p->name, "%s", h->name); ch = true; } if (!p->box) { p->box = bx; ch = true; } if (h->gen > p->gen) { p->gen = h->gen; ch = true; } if (h->sec < 9 && h->sec != p->sec) { p->sec = h->sec; ch = true; } p->order = 0;
        for (int k = 0; k < KINDS; k++) if (k != G_PHONE && k != G_UNKNOWN && k != G_ROUTER && h->n[k] > p->n[k]) { p->n[k] = h->n[k]; ch = true; } }
    return ch;
}
void brain_forget(void) { memset(K.was, 0, sizeof K.was); memset(K.keep, 0, sizeof K.keep); K.nwas = K.nkeep = 0; for (int i = 0; i < K.nh; i++) { K.h[i].past = -1; K.h[i].known = K.h[i].renamed = false; } K.dirty = true; }
void brain_think(uint32_t ms)
{
    K.now = ms; for (int i = 0; i < K.nh; i++) { house_t *h = &K.h[i]; memset(h->n, 0, sizeof h->n); h->devs = 0; h->zb = h->zbs = h->hue = 0; h->thread = false; h->ph7 = h->ph6 = h->ph5 = 0; int y, p; h->boxsure = gear_router(h->model, h->isp, h->maker && MAKER[h->maker].kind == G_ROUTER ? h->maker : h->maker == M_GOOGLE || h->maker == M_APPLE ? h->maker : 0, h->gen, h->six, h->maker == M_BELL || h->maker == M_ISPBOX || h->maker == M_HITRON || h->maker == M_STARLINK, h->box, sizeof h->box, &y, &p); h->year = y; h->price = p; h->boxes = 0; for (int j = 0; j < h->nap; j++) if (h->chans[j] && h->chans[j] < 15) { bool dup = false; for (int q = 0; q < j; q++) if (h->chans[q] && h->chans[q] < 15 && (h->chans[q] == h->chans[j] || samebox_(h->bssid[q], h->bssid[j]))) dup = true; if (!dup) h->boxes++; } }
    // phones wear a new disguise now and then, and some are only passing. ones that have gone quiet stop counting, or by suppertime everybody would have forty
    for (int i = K.ns - 1; i >= 0; i--) if (K.s[i].kind == G_PHONE && K.now - K.s[i].seen > (K.s[i].hits < 3 ? 600000u : 2700000u)) K.s[i] = K.s[--K.ns];
    for (int i = 0; i < K.ns; i++) { house_t *h = &K.h[K.s[i].house]; const int k = K.s[i].kind; if (h->n[k] < 99) h->n[k]++; if (K.s[i].maker) h->topmaker[k] = K.s[i].maker; if (h->devs < 99) h->devs++; }
    // plus what's in her notes: a TV she heard from the kitchen last week is still theirs when she's in the bedroom tonight
    for (int i = 0; i < K.nh; i++) { house_t *h = &K.h[i]; if (h->past < 0 || h->past >= K.nwas) continue; const past_t *p = &K.was[h->past]; for (int k = 0; k < KINDS; k++) if (k != G_PHONE && k != G_UNKNOWN && k != G_ROUTER && p->n[k] > h->n[k] && p->n[k] < 99) { const int d = p->n[k] - h->n[k]; h->n[k] = p->n[k]; h->devs = h->devs + d > 99 ? 99 : h->devs + d; } }
    for (int i = 0; i < K.ns; i++) if (K.s[i].kind == G_PHONE && K.s[i].gen) { house_t *h = &K.h[K.s[i].house]; if (K.s[i].gen >= 7) h->ph7++; else if (K.s[i].gen == 6) h->ph6++; else h->ph5++; }
    // whose TV is that? if its Bluetooth and Wi-Fi numbers sit side by side it's the same TV. or if only one house has that make, it's theirs. otherwise she doesn't pin it on anybody
    for (int i = 0; i < K.nb; i++) { ble_t *b = &K.b[i]; if (b->how == SURE && b->house < K.nh) continue; b->house = 255; b->how = 0; if (b->kind >= 100 || b->kind == G_WATCH || b->kind == G_PHONE || b->kind == G_LAPTOP || b->kind == G_CAR || !b->maker) continue; int only = -1, many = 0; for (int j = 0; j < K.ns; j++) if (K.s[j].maker == b->maker && K.s[j].kind == MAKER[b->maker].kind) { if (b->near && K.s[j].near == b->near) { b->house = K.s[j].house; b->how = SURE; break; } if (K.s[j].house != only) { only = K.s[j].house; many++; } } if (!b->how && many == 1 && b->maker != M_APPLE && K.now > 30000) { b->house = only; b->how = LIKELY; } }
    for (int i = 0; i < K.nz; i++) if (K.z[i].hue) { int only = -1, many = 0; for (int j = 0; j < K.ns; j++) if (K.s[j].maker == M_PHILIPS && K.s[j].house != only) { only = K.s[j].house; many++; } if (many == 1) K.z[i].house = only; }      // the only house with a Hue hub owns the Hue bulbs
    // a smart home network has no name on it, so she decides whose it is: whoever already has the most smart things, or whoever is closest. she'd swear to it in court
    for (int i = 0; i < K.nz; i++) { znet_t *z = &K.z[i]; if (z->house == 255 || z->house >= K.nh) { int w = -1, best = -999; for (int j = 0; j < K.nh; j++) { const house_t *h = &K.h[j]; const int v = 100 - abs(h->rssi - z->rssi) + 9 * (h->n[G_LIGHT] + h->n[G_SMART] + h->n[G_AMAZON]) + (h->n[G_LIGHT] ? 15 : 0); if (!h->hotspot && !h->hidden && v > best) { best = v; w = j; } } if (w >= 0 && K.now > 20000) z->house = w; }
        if (z->house < K.nh) { house_t *h = &K.h[z->house]; h->zb += z->n; h->zbs += z->sleepy; h->hue += z->hue; h->thread |= z->thread; } }
    for (int i = 0; i < K.nh; i++) {
        house_t *h = &K.h[i]; const uint8_t *n = h->n; int m = h->maker ? MAKER[h->maker].money : 0; static const uint8_t EACH[KINDS] = { [G_TV] = 2, [G_APPLE] = 3, [G_LAPTOP] = 2, [G_CONSOLE] = 3, [G_AMAZON] = 1, [G_GOOGLE] = 1, [G_SPEAKER] = 4, [G_CAMERA] = 2, [G_SMART] = 1, [G_LIGHT] = 3, [G_PRINTER] = 1, [G_CAR] = 14, [G_VACUUM] = 5, [G_DYSON] = 7, [G_BIKE] = 9, [G_APPLIANCE] = 6, [G_BED] = 10, [G_TOILET] = 10, [G_THERMO] = 3, [G_GARAGE] = 2, [G_BBQ] = 6, [G_PET] = 3, [G_WATCH] = 3, [G_VR] = 5, [G_SOLAR] = 12, [G_POOL] = 12, [G_MAKER3D] = 5, [G_NAS] = 5, [G_PI] = 1, [G_CONTROL] = 18, [G_ALARM] = 4, [G_SPRINKLER] = 3, [G_AIRCON] = 6, [G_FANCYKITCHEN] = 14, [G_DESKPHONE] = 2, [G_ROWER] = 6 };
        for (int k = 0; k < KINDS; k++) m += n[k] * EACH[k]; m += (h->hue > 4 ? 8 : h->hue * 2) + h->zb / 2 + (h->gen >= 7 ? 5 : h->gen == 6 ? 2 : 0) + (h->nap > 3 ? 2 : 0); h->money = m; { static const uint8_t AT[] = { 2, 4, 8, 12, 17, 22, 28, 38, 52 }; h->wealth = 1; for (int q = 0; q < 9; q++) if (m >= AT[q]) h->wealth++; } h->tier = m >= 26 ? 4 : m >= 12 ? 3 : m >= 4 ? 2 : 1;
        int s = h->gen >= 7 ? 90 : h->gen == 6 ? 74 : h->gen == 5 ? 55 : h->gen == 4 ? 32 : 10; if (h->g5) s += 8; if (h->width >= 80) s += 4; if (h->width >= 160) s += 4; s -= h->util * 25 / 255; if (h->isp == 1) s -= 14; if (h->ss >= 4) s += 3; else if (h->ss == 1) s -= 8; if (h->maker && MAKER[h->maker].router == 4) s += 5; h->speed = s < 3 ? 3 : s > 99 ? 99 : s;
        int sc[PERSONAS] = {0}; sc[P_NORMAL] = 2; sc[P_RETIREE] = (h->dflt ? 2 : 0) + (h->gen && h->gen < 5 ? 3 : 0) + (n[G_PRINTER] ? 1 : 0) + (h->isp == 1 ? 1 : 0) - n[G_CONSOLE] * 3; sc[P_FAMILY] = (n[G_PHONE] >= 4 ? 3 : 0) + (h->devs >= 12 ? 2 : 0) + (word_(h, C_K_FAMILY) ? 4 : 0) + (h->sur[0] && !h->firstname ? 1 : 0); sc[P_TEENS] = n[G_CONSOLE] && n[G_PHONE] >= 3 ? 5 : 0; sc[P_GAMER] = n[G_CONSOLE] * 3 + (word_(h, C_K_CONSOLE) ? 4 : 0) + n[G_VR] * 2; sc[P_TV] = n[G_TV] >= 3 ? 3 + n[G_TV] : 0; sc[P_NERD] = (n[G_SMART] + n[G_LIGHT]) + h->zb / 3 + (h->maker == M_UBNT || h->maker == M_MIKRO ? 5 : 0) + n[G_NAS] * 4 + n[G_PI] * 4 + n[G_MAKER3D] * 4 + (word_(h, C_K_NERD) ? 3 : 0); sc[P_APPLE] = n[G_APPLE] >= 2 ? 2 + n[G_APPLE] : 0; sc[P_COUPLE] = (word_(h, C_K_COUPLE) ? 5 : 0) + (n[G_PHONE] == 2 ? 3 : 0); sc[P_CAT] = h->words & (1ull << C_K_CATS | 1ull << C_K_ZKITTEN) ? 12 : 0; sc[P_PARTY] = (word_(h, C_K_BEER) ? 5 : 0) + (n[G_PHONE] >= 7 ? 4 : 0) + (h->burst >= 2 ? 3 : 0); sc[P_WORK] = n[G_LAPTOP] * 2 + (word_(h, C_K_WORK) ? 4 : 0) + n[G_PRINTER] + n[G_DESKPHONE] * 4; sc[P_CHEAP] = (h->maker && MAKER[h->maker].router == 2 ? 3 : 0) + (h->tier == 1 && h->devs > 1 ? 2 : 0) + (h->dflt ? 1 : 0); sc[P_SECRET] = (h->hidden || h->twin ? 5 : 0) + (h->fake ? 5 : 0); sc[P_ALONE] = n[G_PHONE] == 1 && h->devs <= 4 ? 4 : 0; sc[P_LOADED] = h->tier == 4 ? 7 : 0;
        int b = P_NORMAL; for (int k = 1; k < PERSONAS; k++) if (sc[k] > sc[b]) b = k; h->persona = b; h->interest = 10 + (h->words ? 14 : 0) + h->devs * 2 + (h->tier - 1) * 6 + (brain_near(i) + 95) / 3 + (h->twin ? 8 : 0) + (h->hidden ? 0 : 6);
    }
}
