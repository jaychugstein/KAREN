// Karen's mouth. Picks who to talk about, what she has on them, and how to put it. By Jay Chugstein. MIT License.
#include "brain.h"
#include "lines.h"
#include "isps.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
static uint8_t s_used[LINES]; static uint16_t s_when[LINES], s_gn; /* when each line was last said, counted in lines */ static int s_last = -1, s_lastcat = -1, s_beat, s_turn, s_sa = -1, s_sb = -1, s_saga = -1; static int s_opened; static bool s_pair, s_judge; static uint32_t s_spot, s_askat, s_askd; static int s_best, s_asks; static uint32_t s_awat, s_awnew[AWARDS], s_awold[AWARDS]; static uint8_t s_awn[AWARDS]; static bool s_hello, s_cut; static uint32_t s_since; static uint32_t s_sagas, s_sah, s_sbh; static uint8_t s_recent[6]; static int s_dom;
#define H(i) (&K.h[i])
#define HAS(h, c) ((h)->words >> (c) & 1)
static int s_seg = -1, s_nextup = -1;
static int s_husb = 99, s_lasttopic; static int16_t s_segt[8];      // s_segt: what she's already covered on this house
static bool s_allclues; static bool said_(int t) { if (s_allclues) return false; for (int i = 0; i < 8; i++) if (s_segt[i] == t) return true; return false; }
static void note_(int t) { if (!t || said_(t)) return; memmove(s_segt + 1, s_segt, sizeof s_segt - sizeof *s_segt); s_segt[0] = t; }      // lines since she last brought up a husband. what the last line was about, so the next one is about something else
void talk_moved(int a, int b) { if (s_seg == a) s_seg = b; if (s_nextup == a) s_nextup = b; if (s_last == a) s_last = b; for (int i = 0; i < 6; i++) if (s_recent[i] == a) s_recent[i] = b; if (s_sa == a) s_sa = b; if (s_sb == a) s_sb = b; if (s_sa == s_sb) s_saga = -1; }
void talk_reset(void) { memset(s_used, 0, sizeof s_used); memset(s_when, 0, sizeof s_when); s_gn = 0; s_last = s_lastcat = -1; s_beat = s_turn = 0; s_saga = s_sa = s_sb = -1; s_sagas = 0; memset(s_recent, 255, sizeof s_recent); s_dom = 0; s_hello = s_cut = s_pair = s_judge = false; s_spot = K.spotat; s_askat = s_askd = 0; s_best = s_asks = 0; s_seg = s_nextup = -1; s_husb = 99; s_lasttopic = 0; s_awat = 0; memset(s_awnew, 0, sizeof s_awnew); memset(s_awold, 0, sizeof s_awold); memset(s_awn, 0, sizeof s_awn); s_since = 0; }
const char *shown(int h) { return h < 0 ? "SOMEBODY" : H(h)->hidden || !H(h)->name[0] ? "the hidden one" : H(h)->name; }
static const char *const NOUN[KINDS] = { [G_UNKNOWN] = "mystery gadget", [G_PHONE] = "phone", [G_TV] = "TV", [G_APPLE] = "Apple gadget", [G_LAPTOP] = "laptop", [G_CONSOLE] = "", [G_AMAZON] = "Alexa", [G_GOOGLE] = "Google speaker", [G_SPEAKER] = "speaker", [G_CAMERA] = "camera", [G_SMART] = "smart plug", [G_LIGHT] = "fancy light bulb", [G_PRINTER] = "printer", [G_CAR] = "", [G_VACUUM] = "robot vacuum", [G_DYSON] = "", [G_BIKE] = "bike", [G_APPLIANCE] = "smart fridge", [G_BED] = "smart bed", [G_TOILET] = "smart toilet", [G_THERMO] = "smart thermostat", [G_GARAGE] = "garage door opener", [G_BBQ] = "smart barbecue", [G_PET] = "pet feeder", [G_WATCH] = "watch", [G_VR] = "VR headset", [G_ROUTER] = "router", [G_SOLAR] = "solar panel box", [G_POOL] = "hot tub", [G_MAKER3D] = "3D printer", [G_NAS] = "file server", [G_PI] = "Raspberry Pi", [G_CONTROL] = "big money home system", [G_ALARM] = "alarm system", [G_SPRINKLER] = "smart sprinkler", [G_AIRCON] = "smart furnace", [G_FANCYKITCHEN] = "Sub-Zero fridge", [G_DESKPHONE] = "desk phone", [G_ROWER] = "rowing machine" };
static const char *const TYPE[PERSONAS] = { "perfectly normal", "a retiree", "one big family", "gamer teens", "a gamer", "a couch potato", "a tech nerd", "Apple snobs", "a young couple", "a cat person", "a party animal", "a work from home type", "a cheapskate", "somebody with secrets", "a loner", "somebody loaded" };
static void noun_(char *o, int max, int kind, int mk) { const bool m = mk && (kind == G_TV || kind == G_CONSOLE || kind == G_SPEAKER || kind == G_CAMERA || kind == G_PRINTER || kind == G_CAR || kind == G_VACUUM || kind == G_DYSON || kind == G_BIKE || kind == G_WATCH); snprintf(o, max, "%s%s%s", m ? MAKER[mk].name : "", m && NOUN[kind][0] ? " " : "", NOUN[kind]); if (!o[0]) snprintf(o, max, "%s", kind == G_CAR ? "car" : "game console"); }

// the clues on a house, best first, joined up like a detective would
/* s_allclues */      // when leaving out what she's already said would leave her next to nothing, she lists it all
static int clues1_(int hi, char *o, int max);
static int clues_(int hi, char *o, int max) { s_allclues = false; const int n = clues1_(hi, o, max); if (n >= 2) return n; s_allclues = true; const int m = clues1_(hi, o, max); s_allclues = false; return m; }
static int clues1_(int hi, char *o, int max)
{
    const house_t *h = H(hi); char c[14][44]; int n = 0, w[14]; char t[40];
#define CL(wt, ...) do { if (n < 14) { w[n] = (wt) * 8 + rnd(16); snprintf(c[n++], 44, __VA_ARGS__); } } while (0)
    for (int i = 0; i < K.nb; i++) if (K.b[i].house == hi && K.b[i].model[0]) CL(10, "%s %.36s", strchr("AEIO8", K.b[i].model[0]) ? "an" : "a", K.b[i].model); if (h->boxsure) CL(7, "a %.36s", h->box);
    if (h->twin && !said_(215)) CL(9, "a hidden second network"); if (h->sec == SEC_OPEN) CL(8, "no password"); if (h->sec == SEC_WEP) CL(9, "a lock from 1999"); if (said_(100 + G_TV)) ; else if (h->n[G_TV] > 1) CL(8, "%d TVs", h->n[G_TV]); else if (h->n[G_TV]) CL(4, "one sad TV");
    static const uint8_t SP[] = { G_SOLAR, G_POOL, G_MAKER3D, G_NAS, G_PI, G_CONTROL, G_ALARM, G_FANCYKITCHEN, G_DESKPHONE, G_ROWER, G_BED, G_TOILET, G_BIKE, G_DYSON, G_VACUUM, G_BBQ, G_PET, G_VR, G_APPLIANCE, G_CAR }; for (int i = 0; i < (int)sizeof SP; i++) if (h->n[SP[i]] && !said_(100 + SP[i])) { noun_(t, sizeof t, SP[i], h->topmaker[SP[i]]); CL(9, "%s %s", strchr("AEIOU", t[0]) ? "an" : "a", t); }
    if (said_(100 + G_CONSOLE)) ; else if (h->n[G_CONSOLE] > 1) CL(6, "%d game consoles", h->n[G_CONSOLE]); else if (h->n[G_CONSOLE]) CL(5, "a game console"); if (h->n[G_CAMERA] > 1 && !said_(100 + G_CAMERA)) CL(7, "%d cameras", h->n[G_CAMERA]); if (h->n[G_APPLE] > 1) CL(5, "%d Apple gadgets", h->n[G_APPLE]); if (h->n[G_LAPTOP] > 1) CL(4, "%d laptops", h->n[G_LAPTOP]); if (h->n[G_PRINTER]) CL(5, "a printer"); if (h->n[G_AMAZON]) CL(4, "Alexa"); if (h->n[G_SPEAKER]) CL(5, "fancy speakers"); if (h->zb > 3 && !said_(100 + G_LIGHT)) CL(6, "%d bulbs and sensors", h->zb); if (h->n[G_SMART] > 1) CL(4, "%d smart gadgets", h->n[G_SMART]); if (said_(209)) ; else if (h->n[G_PHONE] > 1) CL(4, "%d phones", h->n[G_PHONE]); else if (h->n[G_PHONE]) CL(3, "one lonely phone");
    if (h->isp == 1) CL(5, "a Bell box"); if (h->isp == 3) CL(6, "a dish on the roof"); if (h->dflt) CL(5, "the factory name"); if (h->maker && MAKER[h->maker].router == 4 && MAKER[h->maker].kind == G_ROUTER) CL(6, "a%s %s router", strchr("AEIOUaeio", MAKER[h->maker].name[0]) ? "n" : "", MAKER[h->maker].name); if (h->gen && h->gen < 5) CL(6, "an ancient router"); if (h->gen >= 7) CL(6, "a brand new router"); if (h->guest) CL(4, "a guest network"); if (h->fake) CL(8, "a fake name"); if (h->hidden) CL(8, "a hidden name");
    if (HAS(h, C_K_CATS)) CL(7, "cats in the name"); if (HAS(h, C_K_BEER)) CL(7, "booze in the name"); if (HAS(h, C_K_DOG)) CL(6, "a dog"); if (HAS(h, C_K_COUPLE)) CL(6, "pet names on the Wi-Fi"); if (HAS(h, C_K_GOD)) CL(5, "a prayer for a name");
#undef CL
    const int want = n < 3 ? n : 3; int got = 0; o[0] = 0; while (got < want) { int b = 0; for (int i = 1; i < n; i++) if (w[i] > w[b]) b = i; w[b] = -1; const int l = strlen(o); snprintf(o + l, max - l, "%s%s", got == 0 ? "" : got == want - 1 ? " and " : ", ", c[b]); got++; } return n;
}
// "The Hendersons has" makes even Karen wince
static bool many_(const char *v) { const int l = strlen(v); return (!strncasecmp(v, "the ", 4) && l > 6 && tolower((unsigned char)v[l - 1]) == 's' && tolower((unsigned char)v[l - 2]) != 's' && v[l - 2] != '\'') || strstr(v, " and ") || strstr(v, " And ") || strstr(v, " & "); }
static const char *agree_(const char *s, char *o, int *n, int max)      // s is just after the name. swaps the verb if there is one
{
    static const char *const V[][2] = { {" has "," have "}, {" is "," are "}, {" was "," were "}, {" gets "," get "}, {" makes "," make "}, {" spends "," spend "}, {" buys "," buy "}, {" owns "," own "}, {" uses "," use "}, {" finishes "," finish "}, {" gives "," give "}, {" brings "," bring "}, {" screams "," scream "}, {" streams "," stream "}, {" watches "," watch "}, {" seems "," seem "}, {" says "," say "}, {" doesn't "," don't "}, {" doesn't."," don't."}, {" runs "," run "}, {" keeps "," keep "}, {" needs "," need "}, {" shouts "," shout "}, {" moves "," move "}, {" manages "," manage "}, {" pays "," pay "}, {" smells "," smell "}, {" goes "," go "}, {" puts "," put "}, {" scores "," score "}, {" wants "," want "}, {" hasn't "," haven't "}, {" isn't "," aren't "}, {" wasn't "," weren't "}, {" wins,"," win,"}, {" shares "," share "}, {" shouts "," shout "}, {" drives "," drive "}, {" hides "," hide "} };
    static const char *const ADV[] = { " still", " never", " always", " only", " just", " ever" }; for (int i = 0; i < 6; i++) { const int l = strlen(ADV[i]); if (!strncmp(s, ADV[i], l) && s[l] == ' ') { for (int q = 0; q < l && *n < max - 1; q++) o[(*n)++] = s[q]; return agree_(s + l, o, n, max); } }
    for (int i = 0; i < (int)(sizeof V / sizeof *V); i++) { const int l = strlen(V[i][0]); if (!strncmp(s, V[i][0], l)) { for (const char *q = V[i][1]; *q && *n < max - 1; q++) o[(*n)++] = *q; return s + l; } } return s;
}
#define THIS_YEAR 2026
static int s_brand = -1; static char s_era[34]; static int s_age, s_price;      // for lines about a certain model
static void model_(int year, int price) { snprintf(s_era, sizeof s_era, "%d", year); s_age = THIS_YEAR - year; s_price = price; }
static bool s_they;      // she has said the name once already. from here on it's "they", like people talk
static const char *land_(const char *c);
static void put_(char *o, int max, const char *s, int who, int vs, int k, int j, const char *g, const char *a, const char *own)
{
    int n = strlen(o); char tmp[140]; const int from = n; const bool they = s_they && who >= 0 && !strstr(s, "{M}"); while (*s && n < max - 1) {
        if (*s == '{' && s[1] && s[2] == '}') { const char *v = "?"; const house_t *h = who >= 0 ? H(who) : NULL, *m = vs >= 0 ? H(vs) : NULL; switch (s[1]) {
            case 'N': v = shown(who); break; case 'M': v = shown(vs); break; case 'K': snprintf(tmp, sizeof tmp, "%d", k); v = tmp; break; case 'J': snprintf(tmp, sizeof tmp, "%d", j); v = tmp; break; case 'F': v = h ? h->who : "Gary"; break; case 'H': v = h ? h->mate : "Linda"; break; case 'E': v = m ? m->who : "Brenda"; break;
            case 'L': v = h ? h->sur : "?"; break; case 'O': v = own ? own : "Somebody"; break; case 'B': v = s_brand > 0 ? MAKER[s_brand].name : h && h->maker ? MAKER[h->maker].name : "mystery"; break; case 'G': v = g ? g : "fancy"; break; case 'A': v = a ? a : "TV"; break; case 'D': v = h && h->aka[0] && h->past < 0 ? h->aka : h && h->past >= 0 && h->past < K.nwas ? K.was[h->past].name : "somebody else"; break; case 'R': clues_(who, tmp, sizeof tmp); v = tmp; break;
            case 'S': v = h && h->wisp ? ISP[h->wisp - 1].name : "the internet company"; break; case 'T': v = h && h->wisp && ISP[h->wisp - 1].cc[0] ? land_(ISP[h->wisp - 1].cc) : NULL; if (!v) v = "this country"; break; case 'C': snprintf(tmp, sizeof tmp, "%d", brain_count(NULL) + K.nb); v = tmp; break; case 'I': v = s_era; break; case 'U': snprintf(tmp, sizeof tmp, "%d", s_age); v = tmp; break; case 'V': if (s_price > 999) snprintf(tmp, sizeof tmp, "%d,%03d", s_price / 1000, s_price % 1000); else snprintf(tmp, sizeof tmp, "%d", s_price); v = tmp; break; case 'Y': { int q; brain_count(&q); snprintf(tmp, sizeof tmp, "%d", q); } v = tmp; break; case 'W': snprintf(tmp, sizeof tmp, "%d", brain_count(NULL)); v = tmp; break; case 'P': { int p = 0; for (int i = 0; i < K.ns; i++) p += K.s[i].kind == G_PHONE; snprintf(tmp, sizeof tmp, "%d", p); v = tmp; break; } }
            // "a Apple" isn't how anybody talks
            if (strchr("GABF", s[1]) && n >= 2 && o[n - 1] == ' ' && (o[n - 2] == 'a' || o[n - 2] == 'A') && (n == 2 || o[n - 3] == ' ') && (strchr("AEIOaeio", v[0]) || !strncmp(v, "Xbox", 4) || !strncmp(v, "HP", 2) || !strncmp(v, "LG", 2) || v[0] == '8')) { o[n - 1] = 'n'; o[n++] = ' '; }
            const char *const nm = v; bool subj = n == from || (n >= 2 && o[n - 1] == ' ' && strchr(".!?:,", o[n - 2])); static const char *const LEAD[] = { " and ", " while ", " but ", " because ", " that ", " when ", " if ", " and only ", " why ", " course ", " say " }; for (int q = 0; q < 11 && !subj; q++) { const int l = strlen(LEAD[q]); if (n >= l && !strncmp(o + n - l, LEAD[q], l)) subj = true; } const bool start = n == from || (n >= 2 && o[n - 1] == ' ' && strchr(".!?", o[n - 2])); const bool lowfix = start && (s[1] == 'R' || ((s[1] == 'N' || s[1] == 'M') && !strcmp(v, "the hidden one")));
            if (they && s[1] == 'N' && !(start && strchr(".?!,", s[3])) && !(n >= from + 2 && o[n - 1] == ' ' && o[n - 2] == ',' && strchr(".?!", s[3]))) {      // (a name all by itself stays a name, and so does "Hello again, {N}.")
                const char *nx = s + 3; if (!strncmp(nx, "'s", 2)) { const char *w = start ? "Their" : "their"; while (*w && n < max - 1) o[n++] = *w++; s = nx + 2; continue; }
                if (n >= from + 3 && !strncasecmp(o + n - 3, "at ", 3) && (n == from + 3 || o[n - 4] == ' ')) { const bool cap = o[n - 3] == 'A'; n -= 3; const char *w = cap ? "Over there" : "over there"; while (*w && n < max - 1) o[n++] = *w++; s = nx; continue; }
                const bool su = subj || (n >= from + 3 && !strncmp(o + n - 3, "If ", 3)) || !strncmp(nx, " has ", 5) || !strncmp(nx, " is ", 4); const char *w = su ? start ? "They" : "they" : "them"; while (*w && n < max - 1) o[n++] = *w++; s = nx; if (su) s = agree_(s, o, &n, max); continue; }
            for (int i = 0; *v && n < max - 1; v++, i++) o[n++] = !i && lowfix ? toupper((unsigned char)*v) : *v; s += 3; if ((s[-2] == 'N' || s[-2] == 'M') && many_(nm)) { const int nl = strlen(nm); if (!strncmp(s, "'s", 2) && tolower((unsigned char)nm[nl - 1]) == 's') { if (n < max - 1) o[n++] = '\''; s += 2; } else if (subj) s = agree_(s, o, &n, max); }
                else if ((s[-2] == 'N' || s[-2] == 'M') && !strncmp(s, "'s", 2)) { const int nl = strlen(nm); if (nl >= 4 && nm[nl - 1] == 's' && isalpha((unsigned char)nm[nl - 2]) && nm[nl - 2] != 's' && nm[nl - 2] != '\'') { if (n < max - 1) o[n++] = '\''; s += 2; } }      // "Smiths' Wi-Fi", not "Smiths's Wi-Fi"
                continue; }
        o[n++] = *s++; }
    o[n] = 0;
}
int talk_said = -1;      // the last line she picked, for the tests
static int best_(int c) { const int a = CAT0[c], n = CAT0[c + 1] - a; if (n <= 0) return -1; int low = 255, old = 70000, at = 0, m = 0; for (int i = 0; i < n; i++) if (s_used[a + i] < low) low = s_used[a + i]; for (int i = 0; i < n; i++) if (s_used[a + i] == low) { const int w = s_when[a + i]; if (w < old) { old = w; at = i; m = 1; } else if (w == old && !rnd(++m)) at = i; } return a + at; }      // the least said, and of those the longest ago
static int cool_(int c) { const int b = best_(c); if (b < 0 || !s_used[b]) return 16; const int age = (uint16_t)(s_gn - s_when[b]); return age >= 400 ? 16 : age < 150 ? 0 : (age - 150) * 16 / 250; }      // 0 if her freshest line here was said in the last 150, back to full after 400
static int bestp_(int c)      // like best_, but skips the husband lines if she told one lately and this kind has others
{
    const int a = CAT0[c], n = CAT0[c + 1] - a; bool clean = false; if (s_husb < 8) for (int i = 0; i < n; i++) if (!HUSB[a + i]) clean = true; if (!clean) return best_(c);
    int low = 255, old = 70000, at = 0, m = 0; for (int i = 0; i < n; i++) if (!HUSB[a + i] && s_used[a + i] < low) low = s_used[a + i]; for (int i = 0; i < n; i++) if (!HUSB[a + i] && s_used[a + i] == low) { const int w = s_when[a + i]; if (w < old) { old = w; at = i; m = 1; } else if (w == old && !rnd(++m)) at = i; } return a + at;
}
static uint8_t s_wink; static const char *pick_(int c) { const int a = CAT0[c], n = CAT0[c + 1] - a; s_wink = 0; if (n <= 0) return ""; const int at = bestp_(c) - a; if (HUSB[a + at]) s_husb = 0; else if (s_husb < 99) s_husb++; if (s_used[a + at] < 250) s_used[a + at]++; s_when[a + at] = ++s_gn; if (!s_gn) s_gn = 1; s_wink = WINK[a + at]; talk_said = a + at; return LINE[a + at]; }
static int worn_(int c) { const int a = CAT0[c], n = CAT0[c + 1] - a; int s = 0; for (int i = 0; i < n; i++) s += s_used[a + i]; return s * 16 / (n ? n : 1); }      // 16: every line in here has been said once
static uint8_t mood_(int c)
{
    switch (c) { case C_PRICEY: case C_MODEL_NEW: case C_JEALOUS: case C_NOISE: case C_ENTITLED: case C_NOTGOOD: case C_BYLAW: case C_K_GETOWN: case C_STREETBAD: return MOOD_MAD; case C_RANT: case C_EX_RICHARD: case C_XR_RICH: case C_XR_CAR: case C_XR_CAMERA: case C_XR_POOL: case C_XR_ROUTER: case C_XR_SPEAKER: case C_XR_KITCHEN: case C_XR_VACUUM: return MOOD_MAD; case C_EX_DOUG: case C_EX_KYLE: case C_EX_ALL: case C_XD_OLD: case C_XD_DEFAULT: case C_XD_POOR: case C_XD_SLOW: case C_XK_CONSOLE: case C_XK_VR: case C_XK_TV: case C_XK_LIGHT: return MOOD_SIDE; case C_GUESTS: case C_GUESTS_MORE: case C_NEWONE: case C_NEWLOCAL: case C_NEW_GADGET: case C_HIDDEN_TWIN: case C_TVS: case C_RICH: case C_TESLA: return MOOD_GASP; case C_BOUGHT: case C_BOUGHT_FIRST: case C_RENAMED: return MOOD_GASP; case C_MODEL_LIKELY: case C_ROUTER_BOX: case C_CROWDED: case C_COUNTRY: case C_REMEMBER: case C_WELCOME: return MOOD_SIDE; case C_MODEL_OLD: case C_ROUTER_OLD: case C_BUDS_OLD: case C_WATCH_OLD: case C_POOR: case C_VS_MONEY: case C_VS_SPEED: case C_VS_TV: case C_VS_GADGET: case C_RUDE: case C_PRICE: return MOOD_LAUGH; case C_HIDDEN: case C_EVIDENCE: case C_WHO: case C_K_SPY: case C_SELF: case C_SAME_BRAND: return MOOD_SIDE; case C_NOBODY: case C_POKE: return MOOD_SAD; }
    static const uint8_t M[] = { MOOD_TALK, MOOD_SMUG, MOOD_TALK, MOOD_SIDE, MOOD_LAUGH }; return M[rnd(5)];
}
// what a remark is really about, so she doesn't say the same thing twice in a row in other words
static int topic_of_(int c, int kind)
{
    switch (c) { case C_TVS: case C_TV_ONE: case C_ROKU: case C_XK_TV: case C_D_TV_ROUTER: return 100 + G_TV; case C_CONSOLES: case C_XK_CONSOLE: case C_D_LAG: return 100 + G_CONSOLE; case C_CAMERAS: case C_K_CAMERA: case C_XR_CAMERA: case C_D_WATCHERS: return 100 + G_CAMERA; case C_VACUUM: case C_XR_VACUUM: return 100 + G_VACUUM; case C_POOL: case C_XR_POOL: return 100 + G_POOL; case C_TESLA: case C_XR_CAR: return 100 + G_CAR; case C_SONOS: case C_XR_SPEAKER: return 100 + G_SPEAKER; case C_VR: case C_XK_VR: return 100 + G_VR; case C_ZIG: case C_ZIG_HUE: case C_XK_LIGHT: return 100 + G_LIGHT;
    case C_OLD: case C_ROUTER_OLD: case C_XD_OLD: case C_D_UPGRADE: return 201; case C_DEFAULT: case C_XD_DEFAULT: case C_K_ISP: case C_K_BRAND: case C_D_NEVER: return 202; case C_SLOW: case C_XD_SLOW: case C_FAST: case C_XK_FAST: case C_TOPSPEED: return 203; case C_OPEN: case C_XD_OPEN: return 204; case C_ISP_ROUTER: case C_XD_RENT: return 205; case C_K_EXT: case C_D_EXT: case C_XD_EXT: return 206;
    case C_WEALTH_HI: case C_WEALTH_MID: case C_WEALTH_LO: case C_RICH: case C_POOR: case C_XR_RICH: case C_XD_POOR: return 207; case C_GADGETS: case C_STAS: case C_D_CROWD: case C_MOST: return 208; case C_PHONES: case C_PHONE_OLD: case C_PHONE_NEW: case C_PHONE_MIX: return 209; case C_CLOSE: case C_SIG_LOUD: return 210; case C_FAR: case C_SIG_FAINT: return 211; case C_MYCROWD: case C_BADCHANNEL: case C_BUSY: return 212; case C_UPTIME_LONG: case C_UPTIME_SHORT: case C_UPTIME_MID: return 213; case C_K_COUPLE: case C_X_COUPLE: return 214; case C_HIDDEN_TWIN: return 215; }
    return kind ? 100 + kind : 0;
}
static void topic_(gossip_t *g, int who) { g->who = who; if (who >= 0) snprintf(g->tag, sizeof g->tag, "%s", H(who)->hidden ? "(NO NAME)" : H(who)->name); }
// writes up one line for her to say
static void say_(gossip_t *g, int cat, int who, int vs, int k, int j, const char *gn, const char *an, const char *own)
{
    if (g->t[0]) { const int l = strlen(g->t); if (l < (int)sizeof g->t - 2) { g->t[l] = '\f'; g->t[l + 1] = 0; } } else { g->mood = mood_(cat); g->cat = cat; g->vs = vs; topic_(g, who); }
    // put_ starts counting capitals from here
    char part[340] = ""; const char *ln = pick_(cat); if (s_wink) g->wink = 1; if (cat == C_WHO && who >= 0) H(who)->named = true; if (who >= 0 && !H(who)->named && !H(who)->sur[0] && strstr(ln, "{F}")) { H(who)->named = true; put_(part, sizeof part, pick_(C_NICK), who, -1, 0, 0, NULL, NULL, NULL); strcat(part, " "); }
    put_(part, sizeof part, ln, who, vs, k, j, gn, an, own); const int l = strlen(g->t); snprintf(g->t + l, sizeof g->t - l, "%s", part);
}
static void fresh_(gossip_t *g) { memset(g, 0, sizeof *g); g->who = g->vs = -1; }
void talk_cat(gossip_t *g, int c, int who, int vs, int k) { fresh_(g); say_(g, c, who, vs, k, 0, NULL, NULL, NULL); }

// ---------------------------------------------------------------- one house: everything that's true about it, and pick one
typedef struct { uint16_t c; uint8_t w; int16_t vs, k; uint8_t kind; int16_t b; } fact_t; enum { B_BOX = -2, B_LONG = -3, B_SHORT = -4, B_CC = -5, B_CHAN = -6, B_CROWD = -7, B_MY = -8, B_BRAND = -20 }; static fact_t F[140]; static int nf;
static void fact_(int c, int w, int k, int kind) { if (nf < 140 && w > 0) F[nf++] = (fact_t){ c, w > 250 ? 250 : w, -1, k, kind, -1 }; }
static void ago_(uint32_t s) { const uint32_t m = s / 60, h = m / 60, d = h / 24; if (d > 1) snprintf(s_era, sizeof s_era, "%u days", (unsigned)d); else if (h > 1) snprintf(s_era, sizeof s_era, "%u hours", (unsigned)h); else snprintf(s_era, sizeof s_era, "%u minutes", (unsigned)(m < 2 ? 2 : m)); }
static const char *land_(const char *c) { static const char *const L[][2] = { {"US","the United States"},{"GB","Britain"},{"IE","Ireland"},{"NZ","New Zealand"},{"ZA","South Africa"},{"KE","Kenya"},{"NG","Nigeria"},{"PH","the Philippines"},{"JM","Jamaica"},{"DE","Germany"},{"FR","France"},{"CN","China"},{"JP","Japan"},{"AU","Australia"},{"MX","Mexico"},{"IT","Italy"},{"ES","Spain"},{"NL","Holland"},{"KR","South Korea"},{"TW","Taiwan"},{"IN","India"},{"BR","Brazil"},{"SG","Singapore"},{"CA","Canada"},{"SE","Sweden"},{"PL","Poland"},{"HK","Hong Kong"} }; for (int i = 0; i < (int)(sizeof L / sizeof *L); i++) if (L[i][0][0] == c[0] && L[i][0][1] == c[1]) return L[i][1]; return NULL; }
static const char *odd_land_(int hi)      // only worth a word if nearly everybody else's says something different
{
    const house_t *h = H(hi); if (!h->cc[0]) return NULL; int same = 0, other = 0; for (int i = 0; i < K.nh; i++) if (H(i)->cc[0]) { if (H(i)->cc[0] == h->cc[0] && H(i)->cc[1] == h->cc[1]) same++; else other++; } return other >= 3 && other >= same * 3 ? land_(h->cc) : NULL;
}
static int best_chan_(int skip) { int b = 0, n = 999; static const uint8_t C[] = { 1, 6, 11 }; for (int i = 0; i < 3; i++) { int k = brain_crowd(C[i]); const int me = brain_24(skip); if (me && abs(me - C[i]) < 4) k--; if (k < n) { n = k; b = C[i]; } } return b; }
// where a house comes among everybody she can hear, by signal. 1: the loudest. -1: the faintest (only with 3 or more). 0: in between
static int signal_rank_(int hi, int *of) { int n = 0, louder = 0, softer = 0; const int me = brain_near(hi); for (int i = 0; i < K.nh; i++) { if (H(i)->mine || H(i)->hotspot) continue; n++; if (i == hi) continue; const int v = brain_near(i); if (v > me) louder++; else if (v < me) softer++; } if (of) *of = n; if (n < 3 || H(hi)->mine || H(hi)->hotspot) return 0; return !louder ? 1 : !softer ? -1 : louder + 1; }
static void factb_(int c, int w, int k, int b) { const int was = nf; fact_(c, w, k, 0); if (nf > was) F[nf - 1].b = b; }
static void facts_(int hi)
{
    house_t *h = H(hi); const uint8_t *n = h->n; nf = 0; if (h->mine) { fact_(C_MINE, 30, 0, 0); const int c = brain_24(hi); if (c && K.nh > 3) { const int k = brain_crowd(c) - 1, bc = best_chan_(hi); if (k > 2 && abs(bc - c) > 3 && brain_crowd(bc) < k) factb_(C_MYCHANNEL, 60, k, B_MY); else factb_(C_MYFINE, 16, 0, B_MY); } return; }
    const uint32_t up = brain_up(hi); if (up > 86400u * 45) factb_(C_UPTIME_LONG, 30, 0, B_LONG); else if (up > 120 && up < 3600 * 3) factb_(C_UPTIME_SHORT, 34, 0, B_SHORT); else if (up >= 3600 * 3) factb_(C_UPTIME_MID, 14, 0, B_LONG); if (h->stas > 5) fact_(C_STAS, h->stas > 14 ? 26 : 14, h->stas, 0); if (odd_land_(hi)) factb_(C_COUNTRY, 34, 0, B_CC); if (h->ss && h->gen > 3 && h->g5) fact_(C_TOPSPEED, 8, brain_top(hi), 0); if (h->tkip || h->sec == SEC_WPA) fact_(C_WEAKLOCK, 22, 0, 0);
    { const int c = brain_24(hi); if (c && c != 1 && c != 6 && c != 11 && c < 12) factb_(C_BADCHANNEL, 22, 0, B_CHAN); }
    for (int i = 0; i < WORDS; i++) if (h->words >> i & 1) { if (i == C_K_NCATS) { if (h->num > 1 || strstr(h->name, "5")) fact_(i, 40, h->num > 1 ? h->num : 5, 0); continue; } if (i == C_K_CATS && (h->words >> C_K_ZKITTEN & 1)) continue; if ((i == C_K_ISP || i == C_K_BRAND) && !h->dflt) continue; if (i == C_K_ISP && h->isp == 1) continue; if ((i == C_K_FIVEG || i == C_K_EXT || i == C_K_ISP || i == C_K_BRAND)) fact_(i, 6, 0, 0); else if (i == C_K_PRINTER && h->fake) continue; else fact_(i, 30, 0, 0); }
    if (h->hidden) fact_(C_HIDDEN, 40, 0, 0); if (h->num > 1 && !h->dflt) { fact_(C_NUM, 5, h->num, 0); } if (brain_near(hi) > -52) fact_(C_CLOSE, 10, 0, 0); if (h->rssi < -84) fact_(C_FAR, 8, 0, 0);
    { int r = signal_rank_(hi, NULL); if (r == 1) fact_(C_SIG_LOUD, 22, 0, 0); else if (r < 0) fact_(C_SIG_FAINT, 18, 0, 0); }      // the loudest and the faintest on the street
    if (h->g24 && !h->g5 && h->gen >= 4 && brain_sure(hi) >= 2) fact_(C_BAND24, 16, 0, 0);
    { const int ch = brain_24(hi); if (ch) { const int k = brain_crowd(ch) - 1; bool top = true; static const uint8_t C3[] = { 1, 6, 11 }; for (int i = 0; i < 3; i++) if (abs(C3[i] - ch) > 3 && brain_crowd(C3[i]) > k + 1) top = false; if (k >= 4 && top) fact_(C_MYCROWD, 14, k, 0); } }      // only when it really is the busiest lane if (h->dflt) fact_(C_DEFAULT, 16, 0, 0); if (h->isp == 1) fact_(C_BELL, 24, 0, 0); if (h->isp == 2) fact_(C_ROGERS, 24, 0, 0); if (h->isp == 3) fact_(C_STARLINK, 30, 0, 0); if (h->wisp) { const isp_t *q = &ISP[h->wisp - 1]; static const int WC[W_KINDS] = { C_WISP_OLD, C_WISP_CABLE, C_WISP_CHEAP, C_WISP_MOBILE, C_WISP_FIBRE, C_WISP_SPOT, C_WISP_SAT, C_WISP_SETUP }; fact_(WC[q->kind], q->kind >= W_SPOT ? 34 : 24, 0, 0); if (q->kind < W_SPOT) fact_(C_WISP_ANY, 16, 0, 0); if (q->kind == W_OLD && q->cc[0] && land_(q->cc)) fact_(C_WISP_LAND, 10, 0, 0); } if (h->gen && h->gen < 5) fact_(C_OLD, 18, 0, 0); if (h->gen >= 6) fact_(C_NEW6, h->gen > 6 ? 16 : 7, 0, 0); if (h->sec == SEC_OPEN && !h->guest) fact_(C_OPEN, 24, 0, 0); if (h->sec == SEC_WEP) fact_(C_WEP, 40, 0, 0); if (h->sec == SEC_WPA3) fact_(C_WPA3, 6, 0, 0); if (h->fake) fact_(C_DISGUISE, 40, 0, 0);
    if (h->maker && MAKER[h->maker].kind == G_ROUTER) { static const int R[] = {0, C_ISP_ROUTER, C_CHEAP_ROUTER, C_MID_ROUTER, C_POSH_ROUTER}; fact_(R[MAKER[h->maker].router], MAKER[h->maker].router == 1 ? 8 : 16, 0, 0); } else if (h->maker == M_GOOGLE || h->maker == M_APPLE) fact_(C_POSH_ROUTER, 16, 0, 0);
    if (h->speed < 40) fact_(C_SLOW, 14, 0, 0); if (h->speed > 84) fact_(C_FAST, 14, 0, 0); if (h->util > 120) fact_(C_BUSY, 14, 0, 0); if (h->twin) fact_(C_HIDDEN_TWIN, 34, 0, 0); if (h->guest) fact_(C_GUEST_NET, 14, 0, 0); if (h->boxes >= 2) fact_(C_MANY_NETS, 24, h->boxes, 0); if (h->aka[0]) fact_(C_D_TWOBOX, 26, 0, 0); if (h->ext && !(h->words >> C_K_EXT & 1)) fact_(C_D_EXT, 18, 0, 0); if (h->emoji) fact_(C_EMOJI, 36, 0, 0); if (strlen(h->name) > 21 && !h->dflt) fact_(C_LONGNAME, 14, 0, 0); if (strlen(h->name) < 5 && !h->hidden) fact_(C_SHORTNAME, 14, 0, 0); if (h->known && !h->dflt) fact_(C_AGAIN, 2, 0, 0);
    if (h->sur[0]) fact_(h->firstname ? C_NAME_FIRST : C_NAME_FAM, 40, 0, 0); else fact_(C_WHO, h->words ? 5 : 12, 0, 0);
    if (n[G_TV] > 2) fact_(C_TVS, 34, n[G_TV], G_TV); else if (n[G_TV] == 1) fact_(h->topmaker[G_TV] == M_ROKU ? C_ROKU : C_TV_ONE, 18, 1, G_TV); if (h->devs > 7) fact_(C_GADGETS, 18, h->devs, 0);     // two and two together
    { const int rt = h->maker ? MAKER[h->maker].router : 0; int br = 0, bn = 0; { uint8_t cnt[MAKERS] = {0}; for (int i = 0; i < K.ns; i++) if (K.s[i].house == hi && K.s[i].maker && K.s[i].maker != M_APPLE && K.s[i].maker != M_TUYA && K.s[i].maker != M_INTEL && K.s[i].maker != M_AZURE && K.s[i].maker != M_CCTV) if (++cnt[K.s[i].maker] > bn) { bn = cnt[K.s[i].maker]; br = K.s[i].maker; } }
        if (n[G_TV] > 1 && h->gen && h->gen < 6) factb_(C_D_TV_ROUTER, 40, n[G_TV], B_BOX); if (h->devs > 11 && h->gen && h->gen < 6) fact_(C_D_CROWD, 40, h->devs, 0); if (n[G_CONSOLE] && h->speed < 50) fact_(C_D_LAG, 42, 0, 0); if (h->gen >= 7 && h->devs < 5 && brain_sure(hi) >= 3) fact_(C_D_WASTE, 34, 0, 0); if (bn >= 3) factb_(C_D_LOYAL, 34, bn, B_BRAND - br); if (n[G_APPLE] > 1 && n[G_TV] && h->topmaker[G_TV] && h->topmaker[G_TV] != M_APPLE) factb_(C_D_MIXED, 28, 0, B_BRAND - h->topmaker[G_TV]);
        if (h->dflt && rt == 1 && brain_up(hi) > 86400u * 30) factb_(C_D_NEVER, 44, 0, B_LONG); if (!h->dflt && !h->isp && rt >= 3 && h->sec == SEC_WPA3) fact_(C_D_NERD, 36, 0, 0); if (h->tier >= 3 && h->gen && h->gen < 6) fact_(C_D_UPGRADE, 36, 0, 0); if (n[G_AMAZON] && n[G_GOOGLE]) fact_(C_D_VOICE, 36, 0, 0); if (n[G_CAMERA] > 1 && (h->fake || (h->words >> C_K_SPY & 1))) fact_(C_D_WATCHERS, 44, n[G_CAMERA], 0); if (n[G_SOLAR] && (n[G_CAR])) fact_(C_D_GREEN, 60, 0, 0); if ((n[G_BIKE] || n[G_ROWER]) && n[G_TV] > 1) fact_(C_D_FIT, 40, n[G_TV], n[G_BIKE] ? G_BIKE : G_ROWER); }
    if (h->devs == 1) fact_(C_ONEGADGET, 12, 1, 0); 
    if (n[G_CONSOLE]) fact_(C_CONSOLES, 24, n[G_CONSOLE], G_CONSOLE); if (n[G_PHONE] > 2) fact_(C_PHONES, 14, n[G_PHONE], 0); if (n[G_PRINTER]) fact_(C_REALPRINTER, 20, 0, G_PRINTER); if (n[G_SMART] > 1) fact_(C_SMART, 18, n[G_SMART], 0); if (n[G_APPLE] > 1) fact_(C_APPLES, 20, n[G_APPLE], 0); if (n[G_AMAZON] > 1) fact_(C_AMAZON, 18, n[G_AMAZON], 0); if (n[G_LAPTOP] > 1) fact_(C_LAPTOPS, 16, n[G_LAPTOP], 0);
    static const uint16_t SP[][2] = { {G_CAR, C_TESLA}, {G_VACUUM, C_VACUUM}, {G_DYSON, C_DYSON}, {G_BIKE, C_BIKE}, {G_APPLIANCE, C_APPLIANCE}, {G_BED, C_BED}, {G_TOILET, C_TOILET}, {G_THERMO, C_THERMO}, {G_GARAGE, C_GARAGE}, {G_BBQ, C_BBQ}, {G_PET, C_PET}, {G_WATCH, C_WATCH2}, {G_VR, C_VR}, {G_SPEAKER, C_SONOS}, {G_LIGHT, C_ZIG_HUE}, {G_SOLAR, C_SOLAR}, {G_POOL, C_POOL}, {G_MAKER3D, C_MAKER3D}, {G_NAS, C_NAS}, {G_PI, C_PI}, {G_CONTROL, C_CONTROL}, {G_ALARM, C_ALARM}, {G_SPRINKLER, C_SPRINKLER}, {G_AIRCON, C_AIRCON}, {G_FANCYKITCHEN, C_FANCYKITCHEN}, {G_DESKPHONE, C_DESKPHONE}, {G_ROWER, C_ROWER} }; for (int i = 0; i < (int)(sizeof SP / sizeof *SP); i++) if (n[SP[i][0]]) fact_(SP[i][1], 38, n[SP[i][0]], SP[i][0]);
    if (n[G_CAMERA] > 1) fact_(C_CAMERAS, 28, n[G_CAMERA], G_CAMERA); else if (n[G_CAMERA]) fact_(C_K_CAMERA, 18, 1, G_CAMERA); if (h->zb > 2) fact_(C_ZIG, 26, h->zb, 0); if (h->hue) fact_(C_ZIG_HUE, 26, 0, 0); if (h->zbs > 1) fact_(C_ZIG_SENSOR, 20, h->zbs, 0); if (h->thread) fact_(C_THREAD, 14, 0, 0);
    if (brain_sure(hi) >= 2) fact_(h->wealth >= 7 ? C_WEALTH_HI : h->wealth <= 3 ? C_WEALTH_LO : C_WEALTH_MID, 26, h->rich, 0); if (h->tier == 4) fact_(C_RICH, 26, 0, 0); if (h->tier >= 3) fact_(C_JEALOUS, 24, 0, 0); if (h->tier == 1 && brain_sure(hi) >= 2) fact_(C_POOR, 14, 0, 0); if (loudest(-1) == hi && h->devs > 5) fact_(C_MOST, 14, h->devs, 0);
    char t[140]; if (h->devs + (h->words != 0) > 1 && clues_(hi, t, sizeof t) > 2) { fact_(C_EVIDENCE, 34, 0, 0); }
    // exact models. the best stuff she has, so it comes up a lot
    for (int i = 0; i < K.nb; i++) { const ble_t *b = &K.b[i]; if (b->house != hi || !b->model[0]) continue; const int age = THIS_YEAR - b->year; fact_(b->how == LIKELY && !b->year ? C_MODEL_LIKELY : !b->year ? C_MODEL_NOYEAR : age <= 2 ? C_MODEL_NEW : age >= 6 ? C_MODEL_OLD : C_MODEL_MID, 46, 0, 0); if (nf) F[nf - 1].b = i; if (b->how == LIKELY && b->year) { fact_(C_MODEL_LIKELY, 16, 0, 0); F[nf - 1].b = i; } if (b->price >= 400) { fact_(C_PRICEY, 24, 0, 0); F[nf - 1].b = i; } }
    if (h->gen && !h->hotspot) { fact_(h->boxsure ? C_ROUTER_SURE : h->gen < 5 ? C_ROUTER_OLD : h->gen >= 7 ? C_ROUTER_NEW : C_ROUTER_BOX, h->boxsure ? 34 : 20, 0, 0); F[nf - 1].b = -2; if (h->boxsure) { fact_(h->year && h->year < 2016 ? C_ROUTER_OLD : C_ROUTER_BOX, 16, 0, 0); F[nf - 1].b = -2; } }
    if (h->ph7 && h->ph5) fact_(C_PHONE_MIX, 30, 0, 0); else if (h->ph7) fact_(C_PHONE_NEW, 26, 0, 0); else if (h->ph5) fact_(C_PHONE_OLD, 26, 0, 0);
    if (h->known && !h->renamed) fact_(C_REMEMBER, 7, 0, 0);
    // the all purpose nastiness. the more she really knows about a house, the less she needs it
    { char q[140]; const int cl = clues_(hi, q, sizeof q), few = nf < 7 ? 2 : 1, real = nf; if (cl > 1) fact_(C_RANT, 26, 0, 0); fact_(C_RUDE, 8 * few, 0, 0); fact_(C_ENTITLED, 7 * few, 0, 0); if (cl) { fact_(C_BYLAW, 6, 0, 0); fact_(C_HR, 4, 0, 0); fact_(C_NOTGOOD, 5, 0, 0); } fact_(C_NOISE, n[G_SPEAKER] || n[G_CONSOLE] ? 12 : 4, 0, 0); if (h->tier > 1 && h->devs) fact_(C_PRICE, 9, 0, 0); if (HAS(h, C_K_COUPLE)) fact_(C_X_COUPLE, 40, 0, 0);
      if (real >= 6) for (int i = real; i < nf; i++) if (F[i].c != C_RANT && F[i].c != C_X_COUPLE) F[i].w = F[i].w / 2 + 1; }      // when she has real dirt, the all purpose stuff takes a back seat
}
// what's different since last time. one thing, or nothing
static bool since_(gossip_t *g, int i)
{
    house_t *h = H(i); if (h->past < 0 || h->past >= K.nwas || h->mine || K.now - h->first < 15000) return false; const past_t *p = &K.was[h->past]; char an[40];
    if (h->renamed && !h->toldpast) { h->toldpast = true; fresh_(g); say_(g, C_RENAMED, i, -1, 0, 0, NULL, NULL, NULL); return true; }
    for (int k = 1; k < KINDS; k++) if (k != G_PHONE && k != G_ROUTER && h->n[k] > p->n[k] && !(h->toldk >> k & 1)) { h->toldk |= 1ull << k; noun_(an, sizeof an, k, h->topmaker[k]); fresh_(g); say_(g, p->n[k] ? C_BOUGHT : C_BOUGHT_FIRST, i, -1, h->n[k], p->n[k], NULL, an, NULL); return true; }
    if (!h->toldnew) { if (p->gen && h->gen > p->gen) { h->toldnew = true; fresh_(g); say_(g, C_NEWROUTER, i, -1, 0, 0, NULL, NULL, NULL); return true; } if (p->sec == SEC_OPEN && p->gen && h->sec > SEC_OPEN && h->sec < 9) { h->toldnew = true; fresh_(g); say_(g, C_NEWLOCK, i, -1, 0, 0, NULL, NULL, NULL); return true; } } return false;
}
static bool vs_ok_(int i) { return !H(i)->hidden && !H(i)->mine && !H(i)->hotspot; }
bool vs_pick(int *a, int *b)
{
    int best = -99999; for (int t = 0; t < 60; t++) { const int x = rnd(K.nh), y = rnd(K.nh); if (x == y || !vs_ok_(x) || !vs_ok_(y)) continue; int s = H(x)->interest + H(y)->interest + abs(H(x)->money - H(y)->money) + abs(H(x)->speed - H(y)->speed) / 3 + rnd(90) - (H(x)->talked + H(y)->talked) * 9; for (int i = 0; i < 6; i++) if (s_recent[i] == x || s_recent[i] == y) s -= 30; if (best == -99999 || s > best) { best = s; *a = x; *b = y; } } return best > -99999;
}
static bool alike_(int a, int b) { if (H(a)->dflt || H(b)->dflt) return false; const char *x = shown(a), *y = shown(b); int n = 0; while (x[n] && tolower((unsigned char)x[n]) == tolower((unsigned char)y[n])) n++; return n >= 6; }
void talk_vs(gossip_t *g, int a, int b)
{
    fresh_(g); struct { int c, w, k, j; bool sw; } o[8]; int n = 0; const house_t *x = H(a), *y = H(b);
#define VS(cat, va, vb, wt) do { const int p = va, q = vb; if (p != q) { o[n].c = cat; o[n].sw = q > p; o[n].k = p > q ? p : q; o[n].j = p > q ? q : p; o[n++].w = wt; } } while (0)
    if (x->n[G_TV] + y->n[G_TV] > 1 && x->n[G_TV] && y->n[G_TV]) VS(C_VS_TV, x->n[G_TV], y->n[G_TV], 30); if (x->devs && y->devs && x->devs + y->devs > 6) VS(C_VS_GADGET, x->devs, y->devs, 18); if (abs(x->wealth - y->wealth) > 1) VS(C_VS_MONEY, x->rich, y->rich, 34); if (abs(x->speed - y->speed) > 12) { VS(C_VS_SPEED, x->speed, y->speed, 22); if ((x->isp == 1) != (y->isp == 1)) { o[n].c = C_SLOWER; o[n].sw = x->speed > y->speed; o[n].k = o[n].j = 0; o[n++].w = 16; } }
    if (alike_(a, b)) { o[n].c = C_COPYCAT; o[n].sw = false; o[n].k = o[n].j = 0; o[n++].w = 60; } if (x->maker && x->maker == y->maker && MAKER[x->maker].router > 1) { o[n].c = C_SAME_BRAND; o[n].sw = false; o[n].k = o[n].j = 0; o[n++].w = 26; } if (!n) { o[n].c = C_VS_TIE; o[n].sw = false; o[n].k = o[n].j = 0; o[n++].w = 10; }
#undef VS
    int t = 0, tc = 0; for (int i = 0; i < n; i++) tc += cool_(o[i].c); for (int i = 0; i < n; i++) { o[i].w = (tc ? o[i].w * cool_(o[i].c) / 16 : o[i].w) * 16 / (6 + worn_(o[i].c)) + (tc && !cool_(o[i].c) ? 0 : 1); t += o[i].w; } if (!t) for (int i = 0; i < n; i++) t += o[i].w = 1; int r = rnd(t), i = 0; while (r >= o[i].w) r -= o[i++].w; say_(g, o[i].c, o[i].sw ? b : a, o[i].sw ? a : b, o[i].k, o[i].j, NULL, NULL, NULL);
}

// ---------------------------------------------------------------- the dramas: five parts each, two houses, always the same two till it's over
static bool meets_(int i, int r)
{
    const house_t *h = H(i); if (!vs_ok_(i)) return false; switch (r) { case R_ANY: return true; case R_FAST: return h->speed > 70; case R_SLOW: return h->speed < 50; case R_TV: return h->n[G_TV] > 0 && loudest(G_TV) == i; case R_CAT: return HAS(h, C_K_CATS) || HAS(h, C_K_ZKITTEN) || h->n[G_PET]; case R_DOG: return HAS(h, C_K_DOG); case R_COUPLE: return HAS(h, C_K_COUPLE) || h->persona == P_COUPLE; case R_HIDDEN: return h->twin; case R_SPEAKER: return h->n[G_SPEAKER] > 0; case R_CAMERA: return h->n[G_CAMERA] > 0; case R_RICH: return h->tier >= 3; case R_POOR: return h->tier == 1; case R_CONSOLE: return h->n[G_CONSOLE] > 0; case R_OPEN: return h->sec == SEC_OPEN; case R_PRINTER: return h->n[G_PRINTER] > 0; case R_LIGHT: return h->n[G_LIGHT] || h->hue; case R_PHONES: return h->n[G_PHONE] >= 3; } return false;
}
static bool newsaga_(void)
{
    int best = -1, bs = -1, ba = 0, bb = 0; for (int t = 0; t < 500; t++) { const int s = rnd(SAGAS), a = rnd(K.nh), b = rnd(K.nh); if (a == b || !meets_(a, SAGA[s].a) || !meets_(b, SAGA[s].b) || !strcmp(H(a)->who, H(b)->who)) continue; if (strstr(SAGA[s].title, "CASE:")) { char z[140]; if (clues_(a, z, sizeof z) < 3) continue; } int v = (s_sagas >> s & 1 ? 0 : 200) + (SAGA[s].a != R_ANY ? 60 : 0) + (SAGA[s].b != R_ANY ? 40 : 0) + H(a)->interest / 2 + H(b)->interest / 2 + rnd(50); if (a == s_sa || b == s_sb) v -= 30; if (v > bs) { bs = v; best = s; ba = a; bb = b; } }
    if (best < 0) return false; if (s_sagas >> best & 1) s_sagas = 0; s_sagas |= 1u << best; s_saga = best; s_sa = ba; s_sb = bb; s_sah = H(ba)->hash; s_sbh = H(bb)->hash; s_beat = 0; return true;
}
const char *saga_title(int *part) { if (part) *part = s_beat; return s_saga < 0 ? NULL : SAGA[s_saga].title; }
void talk_saga(gossip_t *g, bool more)
{
    fresh_(g); (void)more; if (s_saga >= 0 && (s_beat >= BEATS || s_sa >= K.nh || s_sb >= K.nh || H(s_sa)->hash != s_sah || H(s_sb)->hash != s_sbh)) s_saga = -1;
    if (s_saga < 0 && !newsaga_()) { say_(g, K.nh ? C_SELF : C_NOBODY, -1, -1, 0, 0, NULL, NULL, NULL); return; }
    g->who = s_sa; g->vs = s_sb; g->cat = CATS; static const uint8_t M[BEATS] = { MOOD_SIDE, MOOD_TALK, MOOD_MAD, MOOD_GASP, MOOD_SMUG }; g->mood = M[s_beat]; put_(g->t, 300, SAGA[s_saga].beat[s_beat], s_sa, s_sb, 0, 0, NULL, NULL, NULL); s_beat++; if (s_beat == 1) { char q[400]; snprintf(q, sizeof q, "%s\f%s", s_opened++ ? "New chapter. Still fiction. Mostly." : "This is my NOVEL, sweetie. I made it all up. The names are just handy.", g->t); snprintf(g->t, sizeof g->t, "%s", q); } snprintf(g->tag, sizeof g->tag, "%s", SAGA[s_saga].title);
}
static bool ownername_(const ble_t *b, char *o, int max) { const char *q = strstr(b->name, "'s "); if (!q || q == b->name || q - b->name > 14) return false; for (const char *s = b->name; s < q; s++) if (!isalpha((unsigned char)*s) && *s != ' ') return false; snprintf(o, max, "%.*s", (int)(q - b->name), b->name); return true; }
static uint32_t s_ble[3];
static bool ble_gossip_(gossip_t *g)
{
    if (!K.nb) return false; const ble_t *b = NULL; for (int t = 0; t < 12; t++) { const ble_t *q = &K.b[rnd(K.nb)]; if (K.now - q->seen < 120000 && q->id != s_ble[0] && q->id != s_ble[1] && q->id != s_ble[2] && (!b || q->name[0] || q->kind >= 100)) b = q; if (b && b->name[0]) break; } if (!b) return false; s_ble[2] = s_ble[1]; s_ble[1] = s_ble[0]; s_ble[0] = b->id; char own[20]; const char *mk = b->maker ? MAKER[b->maker].name : "mystery"; if (b->year) model_(b->year, b->price); const int age = THIS_YEAR - b->year; const bool wear = b->kind == BUDS || b->kind == G_WATCH; const int c = wear && b->year && b->price && (rnd(3) || !strstr(b->name, "'s ")) ? (b->kind == BUDS ? (age <= 3 ? C_BUDS_NEW : C_BUDS_OLD) : age <= 3 ? C_WATCH_NEW : C_WATCH_OLD) : b->kind == G_WATCH && !strcmp(b->model, "Apple Watch") ? C_APPLEWATCH : ownername_(b, own, sizeof own) ? C_OWNER : b->kind == G_TV ? (b->inch ? C_TV_BIG : C_BLE_TV) : b->kind == G_CAR ? C_BLE_CAR : b->kind == G_VR + 100 ? C_TOOTHBRUSH : b->kind == G_PET + 100 ? C_TILE : b->kind == G_WATCH + 100 ? C_AIRPODS : b->kind == G_APPLE ? C_BLEAPPLE : C_BLE;
    say_(g, c, -1, -1, b->inch, 0, mk, b->model[0] ? b->model : NULL, own); if (g->who < 0) { const int h = K.nh ? brain_rank(rnd(K.nh < 5 ? K.nh : 5)) : -1; (void)h; snprintf(g->tag, sizeof g->tag, "%s", c == C_OWNER ? own : b->model[0] ? b->model : b->name[0] ? b->name : "A NEARBY GADGET"); } return true;
}
static int whom_(void)
{
    int t = 0, w[HOUSES]; for (int i = 0; i < K.nh; i++) { const house_t *h = H(i); int v = h->interest * 4 / (4 + h->talked * 2) + 1; for (int j = 0; j < 6; j++) if (s_recent[j] == i) v = K.nh > 7 ? 0 : v / (7 - j) ; if (i == s_last && K.nh > 1) v = 0; if (h->mine) v = v / 6; if (h->hotspot) v /= 2; w[i] = v; }
    int few = 255; for (int i = 0; i < K.nh; i++) if (w[i] > 0 && H(i)->turns < few) few = H(i)->turns; for (int i = 0; i < K.nh; i++) { if (H(i)->turns > few) w[i] = 0; t += w[i]; } if (!t) return K.nh ? (int)rnd(K.nh) : -1; int r = rnd(t); for (int i = 0; i < K.nh; i++) { if (r < w[i]) return i; r -= w[i]; } return 0;
}
// something in a house reminds her of a husband. Doug: cheap. Richard: rich. Kyle: never got off the couch
static bool ex_(gossip_t *g, int only)
{
    for (int tr = 0; tr < (only >= 0 ? 1 : 8); tr++) {
        const int i = only >= 0 ? only : whom_(); if (i < 0 || !vs_ok_(i)) continue; const house_t *h = H(i); const uint8_t *n = h->n; int c[20], kd[20], z = 0;
#define X_(on, cat, kind) if (on) { c[z] = cat; kd[z++] = kind; }
        X_(h->gen && h->gen < 5, C_XD_OLD, 0) X_(h->dflt, C_XD_DEFAULT, 0) X_(h->wealth < 3 && brain_sure(i) >= 2, C_XD_POOR, 0) X_(h->sec == SEC_OPEN && !h->guest, C_XD_OPEN, 0) X_(h->speed < 40, C_XD_SLOW, 0) X_(h->maker && MAKER[h->maker].router == 1, C_XD_RENT, 0) X_(h->ext, C_XD_EXT, 0)
        X_(h->wealth > 6, C_XR_RICH, 0) X_(n[G_CAR], C_XR_CAR, G_CAR) X_(n[G_POOL], C_XR_POOL, 0) X_(h->gen > 6, C_XR_ROUTER, 0) X_(n[G_SPEAKER] > 1, C_XR_SPEAKER, G_SPEAKER) X_(n[G_CAMERA], C_XR_CAMERA, 0) X_(n[G_FANCYKITCHEN] || n[G_APPLIANCE], C_XR_KITCHEN, n[G_FANCYKITCHEN] ? G_FANCYKITCHEN : G_APPLIANCE) X_(n[G_VACUUM], C_XR_VACUUM, 0)
        X_(n[G_CONSOLE], C_XK_CONSOLE, G_CONSOLE) X_(n[G_VR], C_XK_VR, 0) X_(n[G_TV] > 1, C_XK_TV, G_TV) X_(h->hue || n[G_LIGHT], C_XK_LIGHT, 0) if (z < 19) X_(h->speed > 84, C_XK_FAST, 0) if (z < 19) X_(HAS(h, C_K_FOOD), C_XK_FOOD, 0)
#undef X_
        for (int q = 0; q < z; q++) if ((worn_(c[q]) >= 16 && only >= 0) || (s_lasttopic && topic_of_(c[q], kd[q]) == s_lasttopic)) { c[q] = c[--z]; kd[q] = kd[z]; q--; }      // on her own house she only tells a story once
        int b = -1, low = 9999; for (int q = 0; q < z; q++) { const int v = worn_(c[q]) * 4 + rnd(30); if (v < low) { low = v; b = q; } } if (b < 0 || worn_(c[b]) >= 32) continue;
        char an[40]; noun_(an, sizeof an, kd[b] ? kd[b] : G_TV, kd[b] ? h->topmaker[kd[b]] : 0); say_(g, c[b], i, -1, n[G_TV], 0, NULL, an, NULL); s_lasttopic = topic_of_(c[b], kd[b]); note_(s_lasttopic); s_last = i; for (int j = 5; j > 0; j--) s_recent[j] = s_recent[j - 1]; s_recent[0] = i; return true; }
    return false;
}
// what kind of remark is it? 0: the name on the door. 1: what's in there. 2: what she thinks of them
static int class_(int c)
{
    if (c < WORDS) return 0; switch (c) { case C_NAME_FAM: case C_NAME_FIRST: case C_WHO: case C_DEFAULT: case C_HIDDEN: case C_DISGUISE: case C_LONGNAME: case C_SHORTNAME: case C_EMOJI: case C_NUM: case C_CLOSE: case C_FAR: case C_REMEMBER: case C_AGAIN: case C_D_TWOBOX: return 0;
    case C_RANT: case C_RUDE: case C_ENTITLED: case C_BYLAW: case C_HR: case C_NOTGOOD: case C_NOISE: case C_PRICE: case C_JEALOUS: case C_RICH: case C_POOR: case C_WEALTH_HI: case C_WEALTH_LO: case C_WEALTH_MID: case C_EVIDENCE: case C_X_COUPLE: return 2; } return 1;
}
static int s_beatn, s_beats, s_gap; static bool s_cutto; static uint16_t s_said[8];
bool talk_busy(void) { return s_seg >= 0 && s_seg < K.nh && s_beatn < s_beats; }      // halfway through somebody. don't interrupt
bool talk_cut(void) { const bool c = s_cutto; s_cutto = false; return c; }             // she has just turned to a new house
static void recent_(int i) { s_last = i; for (int j = 5; j > 0; j--) s_recent[j] = s_recent[j - 1]; s_recent[0] = i; }
static void turn_(int i) { if (H(i)->turns < 200) H(i)->turns++; s_seg = i; s_beatn = 0; s_lasttopic = 0; memset(s_segt, 0, sizeof s_segt); const house_t *h = H(i); s_beats = h->hotspot || h->mine ? 1 : h->devs > 6 || h->tier > 2 ? 4 : 3;      /* the name, at least one hard fact, and the verdict */ s_cutto = true; memset(s_said, 255, sizeof s_said); }
// the clue a line hangs on, for the bar over her bubble. lines about the name keep the name
static void up_(char *o) { char *s = o; for (; *o; o++) *o = toupper((unsigned char)*o); static const char *const K_[][2] = { { "TVS", "TVs" }, { "MBPS", "Mbps" }, { "GHZ", "GHz" } }; for (int i = 0; i < 3; i++) for (char *q = strstr(s, K_[i][0]); q; q = strstr(q + 1, K_[i][0])) memcpy(q, K_[i][1], strlen(K_[i][1])); }
static void clue_(gossip_t *g, int c, int who, const void *fp, const char *an)
{
    const fact_t *f = fp; const house_t *h = H(who); char t[34] = ""; const int k = f->k; bool keep = false;      // keep: leave the case alone (model and box names)
    switch (c) {
    case C_UPTIME_LONG: case C_UPTIME_SHORT: case C_UPTIME_MID: snprintf(t, sizeof t, "awake %s", s_era); break;
    case C_STAS: snprintf(t, sizeof t, "%d on the Wi-Fi", k); break;
    case C_TOPSPEED: snprintf(t, sizeof t, "%d Mbps", k); break;
    case C_WEAKLOCK: snprintf(t, sizeof t, "weak lock"); break; case C_OPEN: snprintf(t, sizeof t, "no password"); break; case C_WEP: snprintf(t, sizeof t, "lock from 1999"); break; case C_WPA3: snprintf(t, sizeof t, "best lock there is"); break;
    case C_BADCHANNEL: case C_MYCROWD: snprintf(t, sizeof t, "channel %d", brain_24(who)); break; case C_BUSY: snprintf(t, sizeof t, "jammed channel"); break;
    case C_SIG_LOUD: snprintf(t, sizeof t, "loudest signal"); break; case C_SIG_FAINT: snprintf(t, sizeof t, "faintest signal"); break; case C_CLOSE: snprintf(t, sizeof t, "right next door"); break; case C_FAR: snprintf(t, sizeof t, "faint signal"); break;
    case C_BAND24: snprintf(t, sizeof t, "2.4 GHz only"); break; case C_OLD: snprintf(t, sizeof t, "Wi-Fi %d", h->gen); break; case C_NEW6: snprintf(t, sizeof t, "Wi-Fi %d", h->gen); break;
    case C_SLOW: snprintf(t, sizeof t, "slow Wi-Fi"); break; case C_FAST: snprintf(t, sizeof t, "fast Wi-Fi"); break;
    case C_HIDDEN_TWIN: snprintf(t, sizeof t, "hidden 2nd network"); break; case C_GUEST_NET: snprintf(t, sizeof t, "guest network"); break; case C_MANY_NETS: snprintf(t, sizeof t, "%d networks", h->boxes); break; case C_D_EXT: snprintf(t, sizeof t, "an extender"); break;
    case C_TVS: snprintf(t, sizeof t, "%d TVs", k); break; case C_TV_ONE: case C_ROKU: snprintf(t, sizeof t, "1 TV"); break; case C_GADGETS: snprintf(t, sizeof t, "%d gadgets", k); break; case C_ONEGADGET: snprintf(t, sizeof t, "1 gadget"); break;
    case C_D_TV_ROUTER: snprintf(t, sizeof t, "%d TVs, old router", h->n[G_TV]); break; case C_D_CROWD: snprintf(t, sizeof t, "%d gadgets, old router", h->devs); break;
    case C_CONSOLES: snprintf(t, sizeof t, "%d %s", k, k > 1 ? "consoles" : "console"); break; case C_PHONES: snprintf(t, sizeof t, "%d phones", k); break; case C_CAMERAS: snprintf(t, sizeof t, "%d cameras", k); break; case C_K_CAMERA: snprintf(t, sizeof t, "a camera"); break;
    case C_SMART: snprintf(t, sizeof t, "%d smart plugs", k); break; case C_APPLES: snprintf(t, sizeof t, "%d Apple gadgets", k); break; case C_AMAZON: snprintf(t, sizeof t, "%d Alexas", k); break; case C_LAPTOPS: snprintf(t, sizeof t, "%d laptops", k); break; case C_REALPRINTER: snprintf(t, sizeof t, "a printer"); break;
    case C_ZIG: snprintf(t, sizeof t, "%d bulbs and sensors", h->zb); break; case C_ZIG_SENSOR: snprintf(t, sizeof t, "%d sensors", h->zbs); break;
    case C_PHONE_OLD: snprintf(t, sizeof t, "old phone"); break; case C_PHONE_NEW: snprintf(t, sizeof t, "Wi-Fi 7 phone"); break; case C_PHONE_MIX: snprintf(t, sizeof t, "old and new phones"); break;
    case C_WEALTH_HI: case C_WEALTH_MID: case C_WEALTH_LO: case C_RICH: case C_POOR: if (brain_sure(who) >= 2) snprintf(t, sizeof t, "$%d out of 100", h->rich); break;
    case C_ISP_ROUTER: case C_CHEAP_ROUTER: case C_MID_ROUTER: case C_POSH_ROUTER: case C_ROUTER_SURE: case C_ROUTER_OLD: case C_ROUTER_NEW: case C_ROUTER_BOX: if (h->box[0]) { snprintf(t, sizeof t, "%s", h->box); keep = true; } break;
    case C_MODEL_NEW: case C_MODEL_OLD: case C_MODEL_MID: case C_MODEL_NOYEAR: case C_MODEL_LIKELY: case C_PRICEY: if (f->b >= 0 && an && an[0]) { snprintf(t, sizeof t, "%s", an); keep = true; } break;
    default: if (f->kind && an && an[0] && (c == C_TESLA || c == C_VACUUM || c == C_DYSON || c == C_BIKE || c == C_APPLIANCE || c == C_BED || c == C_TOILET || c == C_THERMO || c == C_GARAGE || c == C_BBQ || c == C_PET || c == C_WATCH2 || c == C_VR || c == C_SONOS || c == C_SOLAR || c == C_POOL || c == C_MAKER3D || c == C_NAS || c == C_PI || c == C_CONTROL || c == C_ALARM || c == C_SPRINKLER || c == C_AIRCON || c == C_FANCYKITCHEN || c == C_DESKPHONE || c == C_ROWER)) { char q[40]; noun_(q, sizeof q, f->kind, h->topmaker[f->kind]); snprintf(t, sizeof t, "%s", f->kind == G_SOLAR ? "solar panels" : f->kind == G_CONTROL ? "home control system" : q); } }
    if (!t[0]) return; if (!keep) up_(t); snprintf(g->tag, sizeof g->tag, "%s", t);
}
// the evidence card she shows before she starts on a house: the hard facts, best first. each row has a long and a short way to say it
int talk_card(int hi, char lab[CARD][9], char val[CARD][2][26])
{
    if (hi < 0 || hi >= K.nh) return 0; const house_t *h = H(hi); if (h->mine || h->hotspot) return 0; enum { R_ROUTER, R_BUILT, R_AWAKE, R_LOCK, R_NAME, R_GADGETS, R_BEST, R_PHONES, R_SIGNAL, R_CHAN, R_MONEY, R_N };
    int sc[R_N] = {0}; char L[R_N][9], V[R_N][2][26]; memset(V, 0, sizeof V);
#define ROW(r, s, lb, ...) do { sc[r] = (s); snprintf(L[r], 9, "%s", lb); snprintf(V[r][0], 26, __VA_ARGS__); } while (0)
    if (h->box[0]) { ROW(R_ROUTER, 100, "ROUTER", "%s", h->box); snprintf(V[R_ROUTER][1], 26, "%s", h->maker ? MAKER[h->maker].name : h->box); }
    if (h->year) ROW(R_BUILT, 22, "BUILT", "%d", h->year);
    { const uint32_t up = brain_up(hi), d = up / 86400, hr = up / 3600; if (up > 120) ROW(R_AWAKE, up > 86400u * 45 ? 62 : up < 3600 * 3 ? 52 : 26, "AWAKE", "%u %s", (unsigned)(d > 1 ? d : hr > 1 ? hr : up / 60), d > 1 ? "days" : hr > 1 ? "hours" : "minutes"); }
    if (h->sec == SEC_OPEN && !h->guest) ROW(R_LOCK, 80, "LOCK", "NONE!"); else if (h->sec == SEC_WEP) ROW(R_LOCK, 75, "LOCK", "from 1999"); else if (h->sec == SEC_WPA || h->tkip) ROW(R_LOCK, 50, "LOCK", "old and weak"); else if (h->sec == SEC_WPA3) ROW(R_LOCK, 18, "LOCK", "the best");
    if (h->fake) ROW(R_NAME, 58, "NAME", "a disguise"); else if (h->hidden) ROW(R_NAME, 50, "NAME", "hidden"); else if (h->dflt) ROW(R_NAME, 42, "NAME", "off the sticker");
    if (h->devs) { ROW(R_GADGETS, h->devs > 10 ? 64 : 44, "GADGETS", "%d", h->devs); if (h->n[G_TV]) { snprintf(V[R_GADGETS][1], 26, "%s", V[R_GADGETS][0]); snprintf(V[R_GADGETS][0], 26, "%d, with %d TV%s", h->devs, h->n[G_TV], h->n[G_TV] > 1 ? "s" : ""); } }
    { int bi = -1; for (int i = 0; i < K.nb; i++) if (K.b[i].house == hi && K.b[i].model[0] && (bi < 0 || K.b[i].year > K.b[bi].year)) bi = i;
      if (bi >= 0) { char m[34]; snprintf(m, sizeof m, "%s", K.b[bi].model); ROW(R_BEST, 56, "BEST", "%s", m); char *q = strstr(m, " inch"); if (q) { memmove(q, q + 1, strlen(q + 1) + 1); memmove(q + 2, q + 4, strlen(q + 4) + 1); }      /* 65 inch -> 65in */ const int l = strlen(m); if (l > 3 && !strcmp(m + l - 3, " TV")) m[l - 3] = 0; snprintf(V[R_BEST][1], 26, "%s", m); }
      else { static const uint8_t SP[] = { G_POOL, G_CAR, G_SOLAR, G_FANCYKITCHEN, G_CONTROL, G_MAKER3D, G_NAS, G_ROWER, G_BIKE, G_VR, G_DYSON, G_VACUUM, G_CONSOLE }; for (int i = 0; i < (int)sizeof SP; i++) if (h->n[SP[i]]) { char q[40]; noun_(q, sizeof q, SP[i], h->topmaker[SP[i]]); ROW(R_BEST, 40, "BEST", "%s", q); snprintf(V[R_BEST][1], 26, "%s", NOUN[SP[i]][0] ? NOUN[SP[i]] : q); break; } } }
    if (h->ph5 && !h->ph7) ROW(R_PHONES, 30, "PHONES", "old ones"); else if (h->n[G_PHONE] > 2) ROW(R_PHONES, 16, "PHONES", "%d", h->n[G_PHONE]);
    { int of = 0; const int r = signal_rank_(hi, &of); if (r == 1) ROW(R_SIGNAL, 46, "SIGNAL", "loudest here"); else if (r < 0) ROW(R_SIGNAL, 40, "SIGNAL", "faintest here"); else if (r > 1) ROW(R_SIGNAL, 10, "SIGNAL", "%d%s of %d", r, r % 100 / 10 == 1 ? "th" : r % 10 == 1 ? "st" : r % 10 == 2 ? "nd" : r % 10 == 3 ? "rd" : "th", of); }
    { const int ch = brain_24(hi); if (ch) { const int k = brain_crowd(ch) - 1; if (k >= 4) { ROW(R_CHAN, 22, "CHANNEL", "%d, with %d more", ch, k); snprintf(V[R_CHAN][1], 26, "%d", ch); } } }
    if (brain_sure(hi) >= 2) ROW(R_MONEY, 38, "MONEY", "$%d/100", h->rich);
#undef ROW
    int n = 0; for (int r = 0; r < R_N; r++) if (sc[r]) n++; while (n > CARD) { int lo = -1; for (int r = 0; r < R_N; r++) if (sc[r] && (lo < 0 || sc[r] < sc[lo])) lo = r; sc[lo] = 0; n--; }      // keep the best, show them in a steady order
    n = 0; for (int r = 0; r < R_N; r++) if (sc[r]) { snprintf(lab[n], 9, "%s", L[r]); snprintf(val[n][0], 26, "%s", V[r][0]); snprintf(val[n][1], 26, "%s", V[r][1][0] ? V[r][1] : V[r][0]); n++; } return n;
}
void talk_next(gossip_t *g, int who)
{
    int want = -1; fresh_(g); s_turn++; const int near_ = brain_count(NULL); if (!near_) { if (ble_gossip_(g) && rnd(2)) return; fresh_(g); say_(g, C_NOBODY, -1, -1, 0, 0, NULL, NULL, NULL); return; }
    if (who < 0) {
        if (!talk_busy()) {
            // done with that one. sometimes she looks up from the binder first: the whole street, or herself
            if (s_seg >= 0) { const int was = s_seg; s_seg = -1; s_gap++;
                if (was < K.nh && vs_ok_(was) && near_ > 2 && rnd(5) < 2) { int m = -1; for (int q = 0; q < 12 && m < 0; q++) { const int x = whom_(); if (x >= 0 && x != was && vs_ok_(x)) m = x; } if (m >= 0) { talk_vs(g, was, m); s_nextup = m; return; } }      // held up against the next house, and off she goes to that one
                if (s_gap % 3 == 0) { static const uint16_t ME[] = { C_SELF, C_EX_DOUG, C_EX_RICHARD, C_EX_KYLE, C_EX_ALL }; int c = C_SELF, low = 9999; for (int i = 0; i < 5; i++) { const int v = worn_(ME[i]) * 4 + rnd(24); if (v < low && (s_husb >= 8 || ME[i] == C_SELF)) { low = v; c = ME[i]; } } say_(g, c, -1, -1, 0, 0, NULL, NULL, NULL); snprintf(g->tag, sizeof g->tag, "%s", c == C_EX_DOUG ? "HUSBAND ONE" : c == C_EX_RICHARD ? "HUSBAND TWO" : c == C_EX_KYLE ? "HUSBAND THREE" : c == C_EX_ALL ? "ALL THREE" : "ME, KAREN"); return; }
                if (s_gap % 3 == 1) {
                const uint32_t r = rnd(45);
        if (r < 29 && ble_gossip_(g)) return; if (r < 34) { static const uint8_t C3[] = { 1, 6, 11 }; const int c = C3[rnd(3)]; int n = 0, a1 = -1, b1 = -1; for (int i = 0; i < K.nh; i++) if (brain_24(i) == c && vs_ok_(i)) { n++; if (a1 < 0 || !rnd(n)) { b1 = a1; a1 = i; } else if (b1 < 0) b1 = i; } if (n >= 4 && b1 >= 0 && worn_(C_CROWDED) < 40) { say_(g, C_CROWDED, a1, b1, n, c, NULL, NULL, NULL); return; } int q = 0, w = -1; for (int i = 0; i < K.nh; i++) { if (!H(i)->maker || MAKER[H(i)->maker].kind != G_ROUTER || !vs_ok_(i)) continue; int k = 0; for (int j = 0; j < K.nh; j++) k += H(j)->maker == H(i)->maker; if (k > q) { q = k; w = i; } } if (q >= 4 && w >= 0 && worn_(C_COMMON) < 40) { say_(g, C_COMMON, w, -1, q, 0, NULL, NULL, NULL); return; } }
        if (r < 40 && near_ > 5) { int d = 0, w7 = 0, old = 0, open = 0, tv = 0, tb = 0; uint8_t bc[MAKERS] = {0}; for (int i = 0; i < K.nh; i++) { const house_t *q = H(i); d += q->dflt; w7 += q->gen >= 7; old += q->gen && q->gen < 5; open += q->sec < SEC_WPA; const int m = q->topmaker[G_TV]; if (q->n[G_TV] && m && ++bc[m] > tv) { tv = bc[m]; tb = m; } }
            int o[5], z = 0; if (d > 2) o[z++] = C_ST_RENAMED; if (tv > 2) o[z++] = C_ST_BRAND; if (w7 > 1) o[z++] = C_ST_WIFI7; if (old > 1) o[z++] = C_ST_OLD; if (!open && near_ > 9) o[z++] = C_ST_OPENLOCK; if (z) { const int c = o[rnd(z)]; if (worn_(c) < 20) { if (c == C_ST_BRAND) s_brand = tb; say_(g, c, -1, -1, c == C_ST_RENAMED ? d : c == C_ST_BRAND ? tv : c == C_ST_WIFI7 ? w7 : old, d * 100 / near_, NULL, NULL, NULL); s_brand = -1; return; } } }
        if (r < 44 && near_ > 2) { say_(g, near_ > 4 && rnd(2) ? C_COUNT : C_STREETBAD, -1, -1, 0, 0, NULL, NULL, NULL); return; }      /* a whole street of one or two houses is no street */
                } }
            int i = s_nextup; s_nextup = -1; if (i < 0 || i >= K.nh || !brain_near(i)) i = whom_(); if (i < 0) i = 0; turn_(i); recent_(i); }
        who = s_seg; want = s_beatn == 0 ? 0 : s_beatn == s_beats - 1 ? 2 : 1; if (!want && H(who)->turns > 2 && rnd(4)) want = 1; s_beatn++;      // third time round, everybody's heard the one about the name
       
        if (want == 2 && s_gap % 2 == 0 && vs_ok_(who) && s_husb >= 8) { s_they = true; const bool ok = ex_(g, who); s_they = false; if (ok) return; }      // and it reminds her of somebody
    }
    s_they = want > 0 && s_beatn > 1;
    facts_(who); house_t *h = H(who); int t = 0; { int tc = 0; for (int i = 0; i < nf; i++) tc += F[i].w * cool_(F[i].c); if (tc) for (int i = 0; i < nf; i++) F[i].w = F[i].w * cool_(F[i].c) / 16 + (cool_(F[i].c) > 0); }      // anything she said lately sits out, if there's anything else to say
    for (int i = 0; i < nf; i++) { int w = F[i].w * 16 / (8 + worn_(F[i].c)); if (F[i].c == s_lastcat) w = nf > 1 ? 0 : w; if (s_lasttopic && topic_of_(F[i].c, F[i].kind) == s_lasttopic && nf > 1) w = 0; if (want >= 0) { if (class_(F[i].c) != want) w = 0; for (int q = 0; q < 8; q++) if (s_said[q] == F[i].c) w = 0; } F[i].w = w; t += w; } if (!t && want >= 0) for (int i = 0; i < nf; i++) { int w = F[i].w = 16 / (1 + worn_(F[i].c) / 8) + 1; for (int q = 0; q < 8; q++) if (s_said[q] == F[i].c) F[i].w = w = 0; t += w; }      // nothing left to say of that kind
    if (!t) { F[0].w = t = 1; } int r = rnd(t), i = 0; while (r >= F[i].w) r -= F[i++].w; const fact_t f = F[i];
    char an[40]; int kd = f.kind; if (!kd || f.c == C_PRICE) { int best = 0; for (int k = 1; k < KINDS; k++) if (h->n[k] && k != G_UNKNOWN && k != G_PHONE && k != G_ROUTER && (int)rnd(20) + (k == G_SMART ? 0 : 10) > best) { best = 30; kd = k; } } noun_(an, sizeof an, kd ? kd : h->n[G_TV] ? G_TV : G_ROUTER, kd ? h->topmaker[kd] : 0); if (f.b >= 0) { const ble_t *b = &K.b[f.b]; snprintf(an, sizeof an, "%s", b->model); model_(b->year, b->price); } else if (f.b == B_LONG || f.b == B_SHORT) ago_(brain_up(who)); else if (f.b == B_CC) snprintf(s_era, sizeof s_era, "%s", odd_land_(who)); else if (f.b == B_MY) snprintf(s_era, sizeof s_era, "%d", best_chan_(who)); else if (f.b <= B_BRAND) s_brand = B_BRAND - f.b; else if (f.b == B_BOX) { snprintf(an, sizeof an, "%s", h->box); if (h->year) model_(h->year, h->price); else snprintf(s_era, sizeof s_era, "%s", gear_era(h->gen, h->six)); }
    const char *mk = kd && h->topmaker[kd] ? MAKER[h->topmaker[kd]].name : "fancy"; int vs = -1; for (int q = 0; q < 20 && vs < 0; q++) { const int x = rnd(K.nh); if (x != who && vs_ok_(x)) vs = x; }
    // now and then she winds up first
    if (rnd(9) == 0 && f.c != C_MINE && !h->hidden && (f.c == C_RUDE || f.c == C_NOTGOOD || f.c == C_EVIDENCE)) say_(g, C_ASIDE, who, vs, 0, 0, mk, an, NULL);
    // lines that need a second house go to something else when there isn't one
    int c = f.c; if (vs < 0 && (c == C_PRICE || c == C_SOLVE)) c = C_NOTGOOD; say_(g, c, who, vs, f.k, brain_24(who), mk, an, NULL); s_brand = -1; g->cat = c; g->mood = mood_(c); if (c == C_EVIDENCE) h->said = h->persona + 1; if (c == C_EVIDENCE) { const int at = strlen(g->t); say_(g, C_P_RETIREE + (h->persona ? h->persona - 1 : PERSONAS - 1), who, vs, 0, 0, mk, an, NULL); static const char *const G_[] = { "My guess? ", "If I had to bet: ", "Here's my read. ", "I'd put money on it. " }; char q[400]; snprintf(q, sizeof q, "%s%s", G_[rnd(4)], g->t + at + 1); snprintf(g->t + at + 1, sizeof g->t - at - 1, "%s", q); } else if (rnd(100) < 7) say_(g, C_CLOSER, who, vs, 0, 0, mk, an, NULL);
    clue_(g, c, who, &f, an); s_lasttopic = topic_of_(c, f.kind); note_(s_lasttopic); if (want >= 0) { memmove(s_said + 1, s_said, sizeof s_said - 2); s_said[0] = c; } s_last = who; s_lastcat = c; if (h->talked < 200) h->talked++; if (want < 0) recent_(who); s_they = false;
}
// who's winning right now. worked out fresh every time, so a trophy moves the moment somebody beats them
static const char *const AWN[AWARDS] = {"BIG SPENDER","MOST TVs","MOST GADGETS","MOST PHONES","FASTEST WI-FI","SLOWEST WI-FI","OLDEST ROUTER","NO PASSWORD","NEXT DOOR"};
static int winner_(int i, int *sec, int *val)
{
    int w = -1, v = 0, second = -1; for (int j = 0; j < K.nh; j++) { const house_t *h = H(j); if (h->mine || h->hidden) continue; int x = 0; switch (i) { case 0: x = h->tier > 1 ? h->money : 0; break; case 1: x = h->n[G_TV] > 1 ? h->n[G_TV] : 0; break; case 2: x = h->devs > 2 ? h->devs : 0; break; case 3: x = h->n[G_PHONE] > 1 ? h->n[G_PHONE] : 0; break; case 4: x = h->speed > 50 ? h->speed : 0; break; case 5: x = h->speed < 60 ? 100 - h->speed : 0; break; case 6: x = h->gen && h->gen < 6 ? 10 - h->gen : 0; break; case 7: x = h->sec == SEC_OPEN && !h->guest ? 100 + brain_near(j) : 0; break; case 8: x = 130 + brain_near(j); break; } if (x > v) { second = w; v = x; w = j; } else if (x && (second < 0)) second = j; }
    *sec = second; *val = v; return w;
}
int talk_winner(int i) { int s, v; return winner_(i, &s, &v); }
void talk_award(gossip_t *g, int i, const char **title, int *who)
{
     static const int C[AWARDS] = {C_RICH, C_AW_TV, C_AW_GADGET, C_AW_PHONE, C_AW_FAST, C_AW_SLOW, C_AW_OLD, C_AW_OPEN, C_AW_CLOSE};
    int second, v, w = winner_(i, &second, &v);
    *title = AWN[i]; *who = w; fresh_(g); if (w < 0) { snprintf(g->t, sizeof g->t, "Nobody has earned this one yet. Typical. Nobody on this street TRIES."); g->mood = MOOD_MAD; return; } if (second < 0) second = w; int open = 0; for (int j = 0; j < K.nh; j++) open += H(j)->sec == SEC_OPEN && !H(j)->hidden && !H(j)->mine; say_(g, i == 7 && open > 1 ? C_OPEN : C[i], w, second, v, 0, NULL, NULL, NULL); if (!strstr(g->t, shown(w))) { char q[400]; snprintf(q, sizeof q, "%s! %s", shown(w), g->t); snprintf(g->t, sizeof g->t, "%s", q); } g->mood = i == 0 || i == 4 ? MOOD_MAD : MOOD_LAUGH;
}
static int hears_(void) { int n = 0; for (int i = 0; i < K.nh; i++) n += brain_hears(i); return n; }
bool talk_event(gossip_t *g)
{
    if (!s_hello) { s_hello = true; int near = -1; for (int i = 0; i < K.nh && near < 0; i++) { const int h = brain_rank(i); if (H(h)->known && !H(h)->hidden && !H(h)->mine) near = h; } fresh_(g); if (near >= 0) { s_nextup = near; say_(g, C_WELCOME, near, -1, 0, 0, NULL, NULL, NULL); } else { say_(g, C_HELLO, -1, -1, 0, 0, NULL, NULL, NULL); snprintf(g->tag, sizeof g->tag, "KAREN"); } return true; }
    for (int i = 0; i < K.nh; i++) { house_t *h = H(i); if (h->mine) { h->told = h->burst; continue; }
        if (h->burst >= 2 && h->burst > h->told + (h->told ? 1 : 0) && K.now - h->lastph > 6000) { fresh_(g); say_(g, h->told ? C_GUESTS_MORE : C_GUESTS, i, -1, h->burst - (h->told ? h->told : 0), 0, NULL, NULL, NULL); h->told = h->burst; return true; } }
    for (int i = 0; i < K.ns; i++) if (K.s[i].news) { sta_t *s = &K.s[i]; s->news = false; if (H(s->house)->mine) continue; char an[40]; noun_(an, sizeof an, s->kind, s->maker); fresh_(g); say_(g, C_NEW_GADGET, s->house, -1, 0, 0, NULL, an, NULL); return true; }
    for (int i = 0; i < K.nh; i++) { house_t *h = H(i); if (h->first > 60000 && !h->late && !h->known) { h->late = true; if (brain_moved_lately() || h->hidden || brain_near(i) < -74) continue; fresh_(g); say_(g, K.nwas && !h->known ? C_NEWLOCAL : C_NEWONE, i, -1, 0, 0, NULL, NULL, NULL); return true; } if (h->first <= 60000 || h->known) h->late = true; }
    // worked out from the whole street at once
    { uint32_t ago; const int n = brain_outage(&ago); if (n && !s_cut && K.now > 45000 && ago < 172800) { s_cut = true; fresh_(g); ago_(ago); say_(g, C_OUTAGE, -1, -1, n, 0, NULL, NULL, NULL); snprintf(g->tag, sizeof g->tag, "THE POWER CUT"); g->mood = MOOD_GASP; return true; } }
    for (int i = 0; i < K.nh; i++) { house_t *h = H(i); if (h->said && h->said != h->persona + 1 && brain_sure(i) >= 2 && !h->mine) { snprintf(s_era, sizeof s_era, "%s", TYPE[h->said - 1]); h->said = h->persona + 1; fresh_(g); say_(g, C_CHANGED, i, -1, 0, 0, NULL, TYPE[h->persona], NULL); g->mood = MOOD_GASP; return true; } }
    if (K.pairA >= 0 && K.pairB >= 0 && K.pairA < K.nh && K.pairB < K.nh && !s_pair) { s_pair = true; fresh_(g); const int k = K.pairK; const bool go = k == G_LAPTOP || k == G_APPLE || k == G_CONSOLE || k == G_WATCH || k == G_SPEAKER; char an[40]; noun_(an, sizeof an, k, K.pairM); say_(g, go ? C_D_FRIENDS : C_D_SAMENAME, K.pairA, K.pairB, 0, 0, NULL, an, NULL); return true; }
    if (K.joined >= 0 && K.joined < K.nh) { const int q = K.joined; K.joined = -1; if (H(q)->aka[0] && !H(q)->mine) { fresh_(g); say_(g, C_D_JOINED, q, -1, 0, 0, NULL, NULL, NULL); g->mood = MOOD_GASP; return true; } }
    // carried to another room
    if (K.spotat != s_spot) { s_spot = K.spotat; s_judge = false; if (!K.walking) { fresh_(g); say_(g, C_SPOT, -1, -1, 0, 0, NULL, NULL, NULL); return true; } }
    if (s_spot && !s_judge && !K.walking && K.now - s_spot > 50000) { s_judge = true; int nw = 0, gone = 0, one = -1; for (int i = 0; i < K.nh; i++) { const house_t *h = H(i); if (h->mine || h->hotspot || h->hidden) continue; const bool here = brain_hears(i); if (!here && h->washere) H(i)->away = true; if (h->first >= K.walkat) { nw++; one = i; } else if (!here && h->washere) gone++; } const int n = hears_(); fresh_(g); if (n > s_best && s_best) say_(g, C_SPOT_BEST, -1, -1, n, 0, NULL, NULL, NULL); else if (gone > 1 && gone > nw) say_(g, C_SPOT_WORSE, -1, -1, gone, 0, NULL, NULL, NULL); else if (nw > 1) say_(g, C_SPOT_NEW, -1, -1, nw, 0, NULL, NULL, NULL); else if (nw == 1) say_(g, C_SPOT_ONE, one, -1, 0, 0, NULL, NULL, NULL); else say_(g, C_SPOT_SAME, -1, -1, 0, 0, NULL, NULL, NULL); if (n > s_best) s_best = n; return true; }
    if (!K.spotat && K.now > 60000) { const int n = hears_(); if (n > s_best) s_best = n; }
    // back in earshot of somebody: what's changed since? the gadgets only. never the phones, never who's in
    if (!K.walking) for (int i = 0; i < K.nh; i++) { house_t *h = H(i); if (!h->back || h->heard - h->back0 < 9000) continue; const uint32_t b = h->back; h->back = 0; if (h->mine || h->hidden) continue; static const uint8_t KD[] = { G_TV, G_CONSOLE, G_VACUUM, G_SPEAKER, G_PRINTER }; for (int q = 0; q < 5; q++) { int off = 0, on = 0, mk = 0; for (int j = 0; j < K.ns; j++) { const sta_t *s = &K.s[j]; if (s->house != i || s->kind != KD[q]) continue; const bool now = s->seen >= b; if (now) on++; if (s->was && !now) { off++; mk = s->maker; } if (!s->was && now) mk = mk ? mk : s->maker; if (s->was && now) off = -99; } char an[40]; noun_(an, sizeof an, KD[q], mk); if (off > 0 && !on) { fresh_(g); say_(g, q ? C_UP_OFF : C_UP_TVOFF, i, -1, 0, 0, NULL, an, NULL); return true; } if (on > 0 && off == 0) { fresh_(g); say_(g, q ? C_UP_ON : C_UP_TVON, i, -1, 0, 0, NULL, an, NULL); return true; } } if (rnd(2)) { fresh_(g); say_(g, C_UP_SAME, i, -1, 0, 0, NULL, NULL, NULL); return true; } }
    // a trophy changed hands. it has to stay changed for a minute and a half, so she isn't handing it back and forth
    if (K.now > 90000 && K.now - s_awat > 30000 && !K.walking) { s_awat = K.now; for (int i = 0; i < AWARDS - 1; i++) { int s, v; const int w = winner_(i, &s, &v); const uint32_t h = w < 0 ? 0 : H(w)->hash; if (h != s_awnew[i]) { s_awnew[i] = h; s_awn[i] = 0; continue; } if (s_awn[i] < 9) s_awn[i]++; if (s_awn[i] < 3 || h == s_awold[i] || !h) continue; const uint32_t was = s_awold[i]; s_awold[i] = h; if (!was) continue; int m = -1; for (int j = 0; j < K.nh; j++) if (H(j)->hash == was) m = j; if (m < 0 || H(m)->mine) continue; fresh_(g); snprintf(s_era, sizeof s_era, "%s", AWN[i]); say_(g, C_STOLEN, w, m, v, 0, NULL, NULL, NULL); snprintf(g->tag, sizeof g->tag, "NEW WINNER"); g->mood = MOOD_GASP; return true; } }
    // which one is yours? it's the one that's right on top of her
    if (!K.mine && !K.noask && s_asks < 2 && K.now > 45000 && !K.walking && (!s_asks || K.now - s_askat > 240000)) { int a = -1, b = -200; for (int i = 0; i < K.nh; i++) { const house_t *h = H(i); if (h->hotspot || h->hidden || !brain_hears(i)) continue; if (a < 0 || h->rssi > H(a)->rssi) { if (a >= 0) b = H(a)->rssi; a = i; } else if (h->rssi > b) b = h->rssi; } if (a >= 0 && H(a)->hash != s_askd && H(a)->rssi > -60 && H(a)->rssi - b >= (s_asks ? 0 : 5)) { s_asks++; s_askat = K.now; s_askd = H(a)->hash; fresh_(g); say_(g, C_ASKME, a, -1, 0, 0, NULL, NULL, NULL); say_(g, C_ASKME_Q, a, -1, 0, 0, NULL, NULL, NULL); return true; } }
    if (K.now - s_since > 35000 || !s_since) for (int i = 0; i < K.nh; i++) { const int h = brain_rank(i); if (since_(g, h)) { s_since = K.now ? K.now : 1; return true; } }
    return false;
}

int talk_asked(void) { return s_asks; }
void talk_back(gossip_t *g, uint32_t ms, int gadgets) { fresh_(g); ago_(ms / 1000); say_(g, gadgets > 1 ? C_BACK_MORE : C_BACK, -1, -1, gadgets, 0, NULL, NULL, NULL); }
