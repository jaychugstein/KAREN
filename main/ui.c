// Karen's screens. By Jay Chugstein. MIT License.
#include "ui.h"
#include "gfx.h"
#include "brain.h"
#include "lines.h"
#include "icons.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
set_t SET = { true, false, false }; volatile ears_t EARS; uint8_t LED[9][3]; bool ui_leave, ui_save, ui_wipe; uint8_t ui_dim;
enum { TITLE, SNOOP, TALK, MENU, STREET, FILE_, VS_, ABOUT, REPORT, TROPHY, EVID }; static int s_at, s_from; static uint32_t s_ms, s_in, s_idle, s_blink; static face_t s_f; static uint8_t s_ord[HOUSES]; static int s_on, s_rep; static float s_cam;
static int s_sel, s_file, s_page, s_va, s_vb, s_about;
enum { M_CHAT, M_ONE, M_DRAMA, M_AWARD, M_VERSUS }; static int s_mode, s_who, s_award;
static gossip_t G; static bool s_ask, s_sleepy; static uint32_t s_poked; static int s_seen; static uint32_t s_dark; static int s_darkn; static struct { uint16_t a, n; } s_ln[64]; static uint8_t s_pg[24]; static int s_nln, s_npg, s_p, s_ch, s_tot; static uint32_t s_typed, s_done; static char s_listen[64];
static void beep_(int in, int ms, int f0, int f1, int v, int k) { if (SET.sound) snd(in, ms, f0, f1, v * 3 / 10, k); }
static void click_(void) { beep_(0, 18, 900, 1200, 260, 2); }
static void back_(void) { beep_(0, 24, 700, 480, 260, 2); }

// ---------------------------------------------------------------- the bubble: words are never cut in half, unless somebody's Wi-Fi name is one enormous word
#define BX 48
#define BW 80
#define TXW 73
#define ROWS 6
static void wrap_(void)
{
    s_nln = 0; s_npg = 0; const char *t = G.t; int i = 0, row = 0; s_pg[s_npg++] = 0; while (t[i] && s_nln < 63 && s_npg < 22) {
        while (t[i] == ' ') i++; if (t[i] == '\f') { i++; if (row && (G.cat == C_ASKME || s_mode == M_DRAMA)) { s_pg[s_npg++] = s_nln; row = 0; } continue; } if (!t[i]) break;
        int e = i, best = i; for (;;) { while (t[e] && t[e] != ' ' && t[e] != '\f') e++; if (Twn(t + i, e - i) > TXW) break; best = e; if (t[e] != ' ') break; e++; } if (best == i) { best = i + 1; while (Twn(t + i, best + 1 - i) <= TXW - 3) best++; }
        s_ln[s_nln].a = i; s_ln[s_nln++].n = best - i; i = best; row++; }
    s_pg[s_npg] = s_nln;
}
static int plen_(void) { int n = 0; for (int i = s_pg[s_p]; i < s_pg[s_p + 1]; i++) n += s_ln[i].n; return n; }
static int s_top; static float s_roll;      // the first line on show, and how far it has rolled
static int plines_(void) { return s_pg[s_p + 1] - s_pg[s_p]; }
static int line_(int ch) { int n = 0; for (int i = s_pg[s_p]; i < s_pg[s_p + 1]; i++) { n += s_ln[i].n; if (ch < n) return i - s_pg[s_p]; } return plines_() - 1; }
static int upto_(int lines) { int n = 0; for (int i = s_pg[s_p]; i < s_pg[s_p + 1] && i < s_pg[s_p] + lines; i++) n += s_ln[i].n; return n; }
static int rate_(void) { return plines_() > ROWS ? 47 : 36; }      // the long ones go slower, so you can read a line before it rolls away
static void open_page_(void) { s_top = 0; s_roll = 0; s_ch = 0; s_tot = plen_(); s_typed = s_ms; s_done = 0; }
// she doesn't talk out loud. one small noise before each line, the way people do
static void sting_(void)
{
    const int w = rnd(30) - 15; switch (G.mood) {
    case MOOD_MAD: beep_(0, 130, 230 + w, 165, 330, 1); break;                                                        // hmph
    case MOOD_GASP: beep_(0, 110, 420 + w, 610, 300, 0); break;                                                       // oh!
    case MOOD_LAUGH: beep_(0, 60, 360 + w, 310, 300, 1); beep_(105, 70, 330 + w, 270, 270, 1); break;                 // heh heh
    case MOOD_SIDE: beep_(0, 170, 290 + w, 390, 280, 0); break;                                                       // mm-hm?
    case MOOD_SAD: beep_(0, 360, 370 + w, 215, 260, 0); break;                                                        // a sigh
    case MOOD_SMUG: beep_(0, 90, 340 + w, 345, 260, 0); beep_(120, 150, 300 + w, 255, 260, 0); break;                 // mm hmm
    default: beep_(0, 16, 1900, 1500, 260, 4); beep_(120, 16, 1900, 1500, 230, 4); }                                  // tsk tsk
}
static void start_(void) { wrap_(); s_p = 0; open_page_(); sting_(); s_typed = s_ms + 180; }
static void go_(int to) { s_from = s_at; s_at = to; s_in = s_ms; }
static bool s_roll_on; static uint32_t s_cutend; static void cut_(void);      // nobody pressed anything, so she runs the show: a look at the house first, then what she thinks of it
static char s_cl[CARD][9], s_cv[CARD][2][26]; static int s_cn, s_ticks;      // the evidence card she shows before she starts on a house
#define CARD_AT(r) (350 + (r) * 520)      // when each row of it comes up
static bool card_(void) { if (G.who < 0 || G.who >= K.nh) return false; s_cn = talk_card(G.who, s_cl, s_cv); if (s_cn < 3) return false; go_(EVID); s_ticks = 0; s_cutend = s_ms + CARD_AT(s_cn - 1) + 3000; return true; }
static void gossip_(void)
{
    switch (s_mode) { case M_ONE: talk_next(&G, s_who); break; case M_DRAMA: talk_saga(&G, true); break; case M_AWARD: { const char *t; int w; talk_award(&G, s_award, &t, &w); snprintf(G.tag, sizeof G.tag, "%s", t); break; } case M_VERSUS: talk_vs(&G, s_va, s_vb); break; default: if (talk_busy() || !talk_event(&G)) talk_next(&G, -1); }
    const bool cut = talk_cut() && s_mode == M_CHAT && G.who >= 0; if (cut && s_roll_on) { cut_(); return; } if (cut && card_()) return; start_();
}
static void talk_(int mode, int who) { s_mode = mode; s_who = who; go_(TALK); gossip_(); }

// ---------------------------------------------------------------- how she looks while she's saying it
static void face_(void)
{
    const bool talking = s_at == TALK && s_ch < s_tot && s_ms >= s_typed; const uint8_t m = s_at == TALK ? G.mood : MOOD_SMUG; s_f.lookx = s_f.looky = 0; const uint32_t t = s_ms / 100;
    static const uint8_t E[] = { EYE_NARROW, EYE_OPEN, EYE_NARROW, EYE_WIDE, EYE_SHUT, EYE_SIDE, EYE_OPEN }, B[] = { BROW_ONE, BROW_FLAT, BROW_MAD, BROW_UP, BROW_UP, BROW_ONE, BROW_SAD }, Q[] = { MO_SMIRK, MO_SMIRK, MO_FROWN, MO_GASP, MO_GRIN, MO_SMIRK, MO_FROWN };
    s_f.eyes = E[m]; s_f.brow = B[m]; s_f.mouth = Q[m]; if (m == MOOD_GASP && s_ch * 3 > s_tot) s_f.eyes = EYE_OPEN; if (m == MOOD_LAUGH && talking) s_f.eyes = EYE_NARROW;
    if (talking) { int n = 0, c = ' '; for (int i = s_pg[s_p]; i < s_pg[s_p + 1]; i++) { if (s_ch < n + s_ln[i].n) { c = tolower((unsigned char)G.t[s_ln[i].a + s_ch - n]); break; } n += s_ln[i].n; } static uint8_t mo; if (c == 'a' || c == 'i' || c == 'y') mo = MO_A; else if (c == 'o' || c == 'u' || c == 'w') mo = MO_O; else if (c == 'e' || c == 's' || c == 't') mo = MO_E; else if (c == '.' || c == ',' || c == 'm' || c == 'b' || c == 'p') mo = MO_SHUT; s_f.mouth = mo; }
    else if ((t / 14) % 5 == 3 && s_f.eyes == EYE_OPEN) s_f.lookx = (t / 70) & 1 ? 2 : -2; else if (s_at == MENU) s_f.lookx = 2;
    if (s_ms > s_blink + 130) { if (rnd(90) == 0) s_blink = s_ms; } if (s_ms - s_blink < 110 && s_f.eyes != EYE_WIDE) s_f.eyes = EYE_SHUT;
    if (s_at == TALK && G.wink && s_done && s_ch >= s_tot && s_p + 1 >= s_npg && s_ms - s_done > 250 && s_ms - s_done < 1050) { s_f.eyes = EYE_WINK; s_f.brow = BROW_ONE; s_f.mouth = MO_SMIRK; s_f.lookx = 0; }      // a cheeky one gets a wink
}
// a name that's too long slides past instead of being cut off
static void slide_(const char *s, int x, int y, int w, int c) { const int full = Tw(s); if (full <= w) { T(s, x + (w - full) / 2, y, c); return; } const int over = full - w, t = (int)((s_ms - s_in) / 45) % (over * 2 + 90), o = t < 35 ? 0 : t < 35 + over ? t - 35 : t < 80 + over ? over : over - (t - 80 - over); clip_on(x, y, w, 9); T(s, x - (o < 0 ? 0 : o), y, c); clip_off(); }
static void bar_(const char *s, int x, int w) { box(x, 0, w, 10, 1); slide_(s, x + 3, 1, w - 6, 0); }
static void draw_talk_(void)
{
    int loud = 0; if (s_ch < s_tot && s_ch > 1) for (int i = s_pg[s_p], n = 0; i < s_pg[s_p + 1]; i++) { if (s_ch < n + s_ln[i].n) { const char *q = G.t + s_ln[i].a + s_ch - n; const int in = s_ch - n; loud = in > 0 && isupper((unsigned char)q[0]) && isupper((unsigned char)q[-1]) && (in < 2 || !isdigit((unsigned char)q[-2])); break; } n += s_ln[i].n; }
    static uint32_t shout; if (loud && strcmp(G.tag, "HUSBAND ONE")) shout = s_ms + 160; const int jx = s_ms < shout ? (s_ms / 40 & 1 ? 1 : -1) : 0;
    const int nod = s_ch < s_tot && (s_ms / 130) % 3 == 0 ? 1 : 0; const int burn = (s_ms / 90000) & 1; karen(jx > 0 ? 1 : 0, 2 + (burn && s_ch >= s_tot ? 1 : nod), &s_f);
    if (s_done && s_ch >= s_tot && s_tot % 3 == 1 && !s_ask && !G.wink) { const int q = (int)(s_ms - s_done); if (q > 700 && q < 4300) { const int up = q < 1200 ? (1200 - q) / 25 : q > 3800 ? (q - 3800) / 25 : 0, x = 16, y = 36 + up; clip_on(0, 0, BX - 1, 64); { static const char *const CUP[] = { "############   ", "############   ", "###############", "############  #", "############  #", "############  #", "###############", "############   ", " ##########    ", "  ########     " }; for (int r = -1; r <= 10; r++) for (int q = -1; q <= 15; q++) { bool in = r >= 0 && r < 10 && q >= 0 && q < 15 && CUP[r][q] == '#', near = false; for (int a = -1; a <= 1 && !in; a++) for (int c = -1; c <= 1; c++) { const int rr = r + a, qq = q + c; if (rr >= 0 && rr < 10 && qq >= 0 && qq < 15 && CUP[rr][qq] == '#') near = true; } if (in) dot(x + q, y + r, 1); else if (near) dot(x + q, y + r, 0); } box(x + 1, y + 1, 10, 1, 0); }      /* her cup, with a thin dark edge that hugs it so it shows against her face */ clip_off(); } }
    // her bubble, with its tail pointing at her mouth
    box(BX + 2, 10, BW - 4, 1, 1); box(BX + 2, 63, BW - 4, 1, 1); box(BX, 12, 1, 50, 1); box(BX + BW - 1, 12, 1, 50, 1); dot(BX + 1, 11, 1); dot(BX + BW - 2, 11, 1); dot(BX + 1, 62, 1); dot(BX + BW - 2, 62, 1);
    if (G.tag[0]) { bar_(G.tag, BX + 1, BW - 2); box(BX + 1, 10, BW - 2, 1, 0); box(BX + 2, 11, BW - 4, 1, 1); dot(BX + 1, 11, 0); dot(BX + BW - 2, 11, 0); dot(BX + 1, 12, 1); dot(BX + BW - 2, 12, 1); dot(BX, 12, 0); dot(BX + BW - 1, 12, 0); }
    dot(BX, 40, 0); dot(BX, 41, 0); dot(BX, 42, 0); dot(BX - 1, 40, 1); dot(BX - 1, 42, 1); dot(BX - 2, 41, 1);
    s_roll += (s_top * 8 - s_roll) * .22f; if (fabsf(s_top * 8 - s_roll) < .5f) s_roll = s_top * 8; clip_on(BX + 1, 13, BW - 2, 49);
    int left = s_ch, y = 14 - (int)s_roll; for (int i = s_pg[s_p]; i < s_pg[s_p + 1] && left > 0; i++, y += 8) { char b[80]; int n = s_ln[i].n; if (n > left) n = left; if (n > 78) n = 78; memcpy(b, G.t + s_ln[i].a, n); b[n] = 0; if (y > 4 && y < 64) T(b, BX + 4 + jx, y, 1); left -= s_ln[i].n; }
    clip_off();
    if (s_done && s_ask) { box(BX + 2, 51, BW - 4, 11, 1); T("A: YES", BX + 5, 53, 0); T("B: NO", BX + BW - 6 - Tw("B: NO"), 53, 0); }
    else if (s_done && (s_ms / 300) % 2) { const int x = BX + BW - 12; box(x - 1, 63, 9, 1, 0); box(x, 62, 7, 1, 1); box(x + 1, 63, 5, 1, 1); }
}
static void type_(void)
{
    if (s_ch >= s_tot) { if (!s_done) s_done = s_ms; return; } if (s_ms < s_typed) return; const int want = (int)(s_ms - s_typed) / rate_(); if (want <= s_ch) return; int c = 0, at = 0; for (int i = s_pg[s_p], n = 0; i < s_pg[s_p + 1]; i++) { if (s_ch < n + s_ln[i].n) { at = s_ln[i].a + s_ch - n; c = G.t[at]; break; } n += s_ln[i].n; }
    s_ch++; const int l = line_(s_ch < s_tot ? s_ch : s_tot - 1); if (l - ROWS + 1 > s_top) s_top = l - ROWS + 1;
    if (strchr(".!?", c) && c) { const char *q = G.t + at + 1; if (*q && !strchr(".!?", *q)) { bool more = false; for (; *q && *q != '\f'; q++) if (strchr(".!?", *q) && q[1] == ' ') more = true; s_typed += *q == '\f' && q == G.t + at + 1 ? 900 : more ? 260 : 620; } }      // she holds it a beat before the punch line
    else if (c == ',') s_typed += 90;
}

// ---------------------------------------------------------------- the front page and the first look through the blinds
static void draw_title_(void)
{
    const uint32_t t = s_ms - s_in; s_f.eyes = (t / 900) % 4 == 2 ? EYE_SIDE : EYE_NARROW; if (s_ms - s_blink < 110) s_f.eyes = EYE_SHUT; s_f.lookx = 0; s_f.brow = (t / 1800) & 1 ? BROW_ONE : BROW_MAD; s_f.mouth = (t / 3600) & 1 ? MO_FROWN : MO_SMIRK; clip_on(2, 2, 124, 60); karen(2, 2, &s_f);
    const int x = 47, w = Jw("KAREN", 2); J("KAREN", x + (78 - w) / 2, 3, 1, 2); static const char *const N[] = { "THE", "NOSEY", "NEIGHBOUR!" }; for (int i = 0; i < 3; i++) T(N[i], x + (78 - Tw(N[i])) / 2, 26 + i * 8 + (i > 1), 1); if (t > 4000 && (t / 500) % 3) T("PRESS A", x + (78 - Tw("PRESS A")) / 2, 53, 1);
    // the blinds: the slats tip open first, she has a look, and then the whole lot goes up, slowly
    if (t < 3900) { const int slat = t < 500 ? 5 : t < 1100 ? 5 - (int)(t - 500) / 200 : 2; const float f = t < 1500 ? 0 : (t - 1500) / 2400.f; const int end = 64 - (int)(64 * f * f * (3 - 2 * f)); for (int y = 2; y < end; y += 6) { box(2, y, 124, slat, 1); if (slat > 2) box(2, y + slat, 124, 6 - slat, 0); } if (t > 1500) { box(2, end - 1, 124, 1, 0); box(2, end, 124, 3, 1); box(2, end + 3, 124, 1, 0); line(116, end + 3, 116, end + 9, 1); box(115, end + 9, 3, 3, 1); } }
    clip_off(); box(0, 0, 128, 1, 1); box(0, 63, 128, 1, 1); box(0, 0, 1, 64, 1); box(127, 0, 1, 64, 1);
}
static void draw_snoop_(void)
{
    // her eyes, between two slats
    const uint32_t t = s_ms - s_in; for (int y = 0; y < 44; y += 6) if (y != 18 && y != 24) { box(0, y, 128, 4, 1); } line(0, 18, 34, 18, 1); line(34, 18, 44, 15, 1); line(84, 15, 94, 18, 1); line(94, 18, 127, 18, 1); line(0, 27, 34, 27, 1); line(34, 27, 44, 30, 1); line(84, 30, 94, 27, 1); line(94, 27, 127, 27, 1); box(0, 19, 34, 2, 1); box(95, 19, 33, 2, 1); box(0, 25, 34, 2, 1); box(95, 25, 33, 2, 1);
    box(44, 14, 40, 18, 1); box(38, 17, 52, 12, 1); const int look = (int)((t / 700) % 6), lx = look == 1 || look == 2 ? 3 : look == 4 ? -3 : 0; const bool sh = s_ms - s_blink < 110; for (int e = 0; e < 2; e++) { const int x = 45 + e * 22; if (sh) { box(x, 24, 16, 2, 0); continue; } box(x + 1, 18, 14, 2, 0); box(x - 1 + e * 16, 19, 2, 2, 0); box(x, 20, 1, 5, 0); box(x + 15, 20, 1, 5, 0); line(x + 2, 26, x + 13, 26, 0); box(x + 6 + lx, 20, 5, 6, 0); box(x + 7 + lx, 21, 2, 2, 1); } if (s_ms > s_blink + 130 && rnd(80) == 0) s_blink = s_ms; line(44, 15, 60, 16, 0); line(68, 16, 84, 15, 0);
    box(0, 45, 128, 19, 0); char b[48]; T(s_listen, 2, 45, 1); snprintf(b, sizeof b, "%d houses, %d gadgets", K.nh, K.ns + K.nb); T(b, 2, 54, 1); int p = (EARS.sweeps ? 1 : 0) * 35 + (EARS.bles ? 35 : 0) + (EARS.zigs ? 30 : 0); if (p > 100) p = 100; box(0, 63, 128 * p / 100, 1, 1);
}

// ---------------------------------------------------------------- lists and files
static const char *const MI[] = { "GOSSIP", "THE STREET", "STREET REPORT", "WHO'S WORSE", "AWARDS", "HER NOVEL", "SOUND", "LIGHTS", "SLEEP", "HOW SHE KNOWS" };
#define MN 10
enum { I_GOSSIP, I_STREET, I_REPORT, I_WORSE, I_AWARDS, I_NOVEL, I_SOUND, I_LIGHTS, I_SLEEP, I_HOW };
static void draw_menu_(void)
{
    karen(0, 2, &s_f); const int off = s_sel < 6 ? 0 : s_sel > MN - 2 ? MN - 7 : s_sel - 5; for (int i = off; i < off + 7; i++) { const int y = (i - off) * 9; char b[24]; if (i == I_SOUND) snprintf(b, sizeof b, "SOUND: %s", SET.sound ? "SOFT" : "OFF"); else if (i == I_LIGHTS) snprintf(b, sizeof b, "LIGHTS: %s", SET.dark ? "OFF" : "SOFT"); else if (i == I_SLEEP) snprintf(b, sizeof b, "SLEEP: %s", SET.up ? "NEVER" : "30 MIN"); else snprintf(b, sizeof b, "%s", MI[i]); if (i == s_sel) { box(47, y, 81, 9, 1); } T(b, 50, y + 1, i != s_sel); }
}
static int rich_(int right, int y, int n, int c) { char b[12]; if (n) snprintf(b, sizeof b, "$%d/100", n); else snprintf(b, sizeof b, "$?"); T(b, right - Tw(b), y, c); return Tw(b); }      // her money score: what their gadgets cost new, against everybody else's
static const char *const SPD[] = { "PAINFUL", "SLOW", "OKAY", "QUICK", "ROCKET" };
static bool on_(int s) { return (s_ms / 400 + s) % 2; }
// what she thinks it looks like, built out of what's really in there. more money, more house
static void house_(int x, int y, const house_t *h)
{
    const int t = h->tier, w = 20 + t * 4, ht = 11 + t * 4, x0 = x - w / 2, y0 = y - ht, rh = 6 + t; const uint8_t *n = h->n; const bool lit = h->hue || n[G_LIGHT];
    box(x0, y0, w, ht, 1); box(x0 + 1, y0 + 1, w - 2, ht - 1, 0); for (int r = 0; r <= rh; r++) { const int s = (w / 2 + 3) * r / rh; dot(x - s, y0 - rh + r, 1); dot(x + s - 1, y0 - rh + r, 1); if (r) { const int p = (w / 2 + 3) * (r - 1) / rh; line(x - s, y0 - rh + r, x - p, y0 - rh + r, 1); line(x + p - 1, y0 - rh + r, x + s - 1, y0 - rh + r, 1); } } line(x0 - 3, y0, x0 + w + 2, y0, 1);
    if (h->hidden) { box(x0 + 1, y0 + 1, w - 2, ht - 1, 0); J("?", x - 3, y0 + ht / 2 - 5, 1, 1); return; }
    if (t > 2) { box(x0 + 3, y0 - rh + 1, 4, rh - 3, 1); box(x0 + 4, y0 - rh + 2, 2, rh - 4, 0); const int k = s_ms / 300 % 6; dot(x0 + 5 + k / 2, y0 - rh - 1 - k, 1); dot(x0 + 4 + k / 3, y0 - rh - 3 - k, 1); }      // a chimney, if they can afford one
    if (n[G_SOLAR]) for (int r = 2; r < rh - 1; r++) for (int s = 2; s < (w / 2 + 3) * r / rh - 1; s++) dot(x + s, y0 - rh + r, (s % 4) && (r % 3));
    box(x - 3, y - 9, 7, 9, 1); box(x - 2, y - 8, 5, 8, 0); dot(x + 1, y - 4, 1); if (n[G_CAMERA]) { box(x + 5, y - 11, 3, 2, 1); if (on_(0)) dot(x + 8, y - 11, 1); }
    const int fl = t >= 3 ? 2 : 1; int tv = n[G_TV]; for (int r = 0; r < fl; r++) for (int s = -1; s < 2; s += 2) { const int wx = x + s * (w / 2 - 6) - 3, wy = y - 10 - r * 10; if (wy < y0 + 2) continue; box(wx, wy, 7, 6, 1); if (tv > 0) { tv--; box(wx + 1, wy + 1, 5, 4, 0); box(wx + 2, wy + 2, 3, 2, (s_ms / 130 + s + r) % 3 != 0); } else if (r == 0 && s < 0 && (h->words >> C_K_CATS & 1)) { box(wx + 1, wy + 1, 5, 4, 0); dot(wx + 2, wy + 1, 1); dot(wx + 4, wy + 1, 1); box(wx + 2, wy + 2, 3, 3, 1); } else { box(wx + 1, wy + 1, 5, 4, 0); line(wx + 3, wy, wx + 3, wy + 5, 1); } }
    if (h->isp == 3) { line(x0 + w - 5, y0 - 2, x0 + w - 5, y0 - 6, 1); line(x0 + w - 8, y0 - 9, x0 + w - 3, y0 - 5, 1); line(x0 + w - 9, y0 - 8, x0 + w - 6, y0 - 5, 1); }
    if (lit) for (int i = 0; i < w + 4; i += 4) dot(x0 - 2 + i, y0 + 1 + (i / 4 & 1), on_(i / 4));      // party lights
    if (n[G_CAR]) { const int cx = x0 + w + 1; box(cx + 2, y - 7, 8, 3, 1); box(cx + 3, y - 6, 2, 2, 0); box(cx + 6, y - 6, 3, 2, 0); box(cx, y - 4, 13, 3, 1); box(cx + 2, y - 2, 2, 2, 1); box(cx + 9, y - 2, 2, 2, 1); }
    if (n[G_POOL]) { const int cx = x0 - 12; box(cx, y - 4, 11, 4, 1); for (int i = 0; i < 3; i++) dot(cx + 2 + i * 3 + (s_ms / 250 + i) % 2, y - 6 - (s_ms / 250 + i) % 3, 1); } else if (h->words >> C_K_DOG & 1) { const int cx = x0 - 9; box(cx, y - 4, 6, 2, 1); dot(cx, y - 1, 1); dot(cx, y - 2, 1); dot(cx + 5, y - 1, 1); dot(cx + 5, y - 2, 1); box(cx + 5, y - 6, 3, 3, 1); dot(cx - 1, y - 5 - on_(0), 1); }
}
static void order_(void) { s_on = 0; for (int i = 0; i < K.nh; i++) { const int h = brain_rank(i); if (h >= 0) s_ord[s_on++] = h; } }
static int where_(int h) { for (int i = 0; i < s_on; i++) if (s_ord[i] == h) return i; return 0; }
#define SLOT 66
static void moved_(int from, int to) { talk_moved(from, to); int *const V[] = { &s_file, &s_va, &s_vb, &G.who, &G.vs }; for (int i = 0; i < 5; i++) if (*V[i] == from) *V[i] = to; int n = 0; bool in[HOUSES] = { false }; for (int i = 0; i < s_on; i++) { const int q = s_ord[i] == from ? to : s_ord[i]; if (in[q]) { if (s_at == STREET && i < s_sel) { s_sel--; s_cam -= SLOT; } continue; } in[q] = true; s_ord[n++] = q; } if (n < s_on && s_on) s_on = n; if (s_at == STREET && s_sel >= s_on) s_sel = s_on ? s_on - 1 : 0; }
static void draw_street_(void)      // the whole street, side by side, closest house first
{
    if (!K.nh || !s_on) { Tm("Nobody. Not one.", 64, 24, 1); Tm("Try another window.", 64, 35, 1); return; } if (s_sel >= s_on) s_sel = s_on - 1; const float to = s_sel * SLOT; static float v; static uint32_t was; if (s_ms - was > 200) v = 0; was = s_ms; v = (v + (to - s_cam) * .07f) * .74f; s_cam += v; if (s_cam - to < .6f && to - s_cam < .6f && v < .4f && v > -.4f) { s_cam = to; v = 0; } const int cam = (int)(s_cam + (s_cam < 0 ? -.5f : .5f));      // it glides over and settles, like a car slowing for a look
    for (int i = 0; i < 22; i++) { const int sx = (int)(hash_(&i, 4) % 170) - cam / 6 % 170, sy = hash_(&i, 4) / 999 % 26 + 1; const int x = (sx + 170) % 170; if ((s_ms / 700 + i) % 9 && !(x > 108 && x < 122 && sy < 14)) dot(x, sy, 1); }      // stars, a long way off
    for (int i = 0; i < s_on; i++) { const int x = 64 + i * SLOT - cam; if (x < -45 || x > 172 || s_ord[i] >= K.nh) continue; box(x - 19, 12, 38, 37, 0); house_(x, 50, &K.h[s_ord[i]]); { const int l = x + SLOT / 2; box(l, 31, 1, 19, 1); box(l - 2, 30, 5, 1, 1); box(l - 1, 31, 3, 2, 1); } if (i == s_sel && s_cam == to) { const int b = 1 + (s_ms / 250 & 1); const int top = 50 - 11 - K.h[s_ord[i]].tier * 5 - 6 - 7 - b; if (top > 0) { line(x - 2, top, x + 2, top, 1); line(x - 1, top + 1, x + 1, top + 1, 1); dot(x, top + 2, 1); } } }
    for (int r = -6; r < 7; r++) for (int q = -6; q < 7; q++) { const int d = r * r + q * q; if (d < 40) dot(115 + q, 6 + r, d < 28 && (q - 3) * (q - 3) + r * r > 20); }      // the moon stays put, in front of everybody's chimney smoke
    line(0, 50, 127, 50, 1); const house_t *h = &K.h[s_ord[s_sel]]; box(0, 53, 128, 11, 1); char b[40]; snprintf(b, sizeof b, "%s", h->hidden ? "(NO NAME)" : h->name); const int rw = h->mine ? 22 : rich_(126, 55, brain_sure(s_ord[s_sel]) ? h->rich : 0, 0), nw = 126 - rw - 6; if (h->mine) T("YOU", 104, 55, 0); if (Tw(b) > nw) slide_(b, 3, 55, nw, 0); else T(b, 3, 55, 0); for (int i = 0; i < 128; i += 8) box((i - cam % 8 + 136) % 136 - 4, 52, 4, 1, 1);
}
static void cut_(void) { order_(); s_sel = where_(G.who); const float to = s_sel * SLOT; if (s_cam < to - 2.5f * SLOT || s_cam > to + 2.5f * SLOT) s_cam = to + (s_cam > to ? 2.5f : -2.5f) * SLOT; s_cutend = s_ms + 3400; go_(STREET); }
static void draw_evid_(void)      // a white frame with a clear gap inside it, the house at the top, and the facts as they come up
{
    line(0, 0, 127, 0, 1); line(0, 63, 127, 63, 1); line(0, 0, 0, 63, 1); line(127, 0, 127, 63, 1); box(2, 2, 124, 10, 1);
    const house_t *h = G.who >= 0 && G.who < K.nh ? &K.h[G.who] : NULL; slide_(!h ? "" : h->hidden ? "(NO NAME)" : h->name, 5, 3, 118, 0);
    const int t = s_ms - s_in; int n = t < CARD_AT(0) ? 0 : 1 + (t - CARD_AT(0)) / 520; if (n > s_cn) n = s_cn;
    for (int r = 0; r < n; r++) { const int y = 15 + r * 9, x = 4 + Tw(s_cl[r]) + 5, room = 124 - x; char v[26]; snprintf(v, sizeof v, "%s", s_cv[r][Tw(s_cv[r][0]) <= room ? 0 : 1]); while (v[0] && Tw(v) > room) v[strlen(v) - 1] = 0; T(s_cl[r], 4, y, 1); T(v, 124 - Tw(v), y, 1); }
}
static void draw_file_(void)
{
    const house_t *h = &K.h[s_file]; char b[48]; bar_(h->hidden ? "(NO NAME)" : h->name, 0, 128);
    if (s_page == 0) { { house_t q = *h; q.n[G_CAR] = q.n[G_POOL] = 0; q.words &= ~(1ull << C_K_DOG); house_(24, 60, &q); line(2, 60, 46, 60, 1); } const int x = 51; if (h->mine) T("IT'S YOU", x, 13, 1); else if (h->sur[0]) { snprintf(b, sizeof b, "%s%s", h->sur, h->firstname ? "" : " family"); if (Tw(b) > 74) snprintf(b, sizeof b, "The %ss", h->sur); if (Tw(b) > 74) snprintf(b, sizeof b, "%s", h->sur); T(b, x, 13, 1); } else { snprintf(b, sizeof b, "\"%s\"", h->who); T(b, x, 13, 1); } if (Tw(PERSONA[h->persona]) > 75) slide_(PERSONA[h->persona], x, 23, 75, 1); else T(PERSONA[h->persona], x, 23, 1); T("MONEY", x, 33, 1); rich_(brain_sure(s_file) && h->rich > 99 ? 126 : 125, 33, brain_sure(s_file) ? h->rich : 0, 1);      /* a full score sits a little further right, so it keeps clear of the word */ T("WI-FI", x, 44, 1); T(SPD[h->speed < 25 ? 0 : h->speed < 45 ? 1 : h->speed < 65 ? 2 : h->speed < 86 ? 3 : 4], x + 30, 44, 1); snprintf(b, sizeof b, "%s%s", h->sec == SEC_OPEN ? "OPEN! " : h->sec == SEC_WEP ? "OLD LOCK " : "", h->box); if (Tw(b) > 75) slide_(b, x, 53, 75, 1); else T(b, x, 53, 1); }
    else if (s_page == 1) { int n = 0, ic[8]; char it[8][20]; for (int i = 0; i < (int)(sizeof ICON / sizeof *ICON) && n < 8; i++) { int v = h->n[ICON[i].k]; if (ICON[i].k == G_LIGHT) v += h->hue; if (!v) continue; char w[20]; snprintf(w, sizeof w, "%s", ICON[i].name); if (!strcmp(w, "goggles")) snprintf(w, sizeof w, "%s", v == 1 ? "VR set" : "VR sets"); const int l = strlen(w); if (v == 1 && l > 2 && strcmp(w, "VR set")) { if (!strcmp(w, "mysteries")) strcpy(w, "mystery"); else if (!strcmp(w, "watches")) strcpy(w, "watch"); else if (w[l - 1] == 's') w[l - 1] = 0; } snprintf(it[n], sizeof it[n], "%d %s", v, w); ic[n++] = i; }
        /* two columns: the right one starts as far left as the left one allows, and a name that still won't fit gets a shorter word, or just its number */ int lmax = 0, rmax = 0; for (int k = 0; k < n; k += 2) if (15 + Tw(it[k]) > lmax) lmax = 15 + Tw(it[k]); for (int k = 1; k < n; k += 2) if (Tw(it[k]) > rmax) rmax = Tw(it[k]); int xr = 126 - 13 - rmax; if (xr > 64) xr = 64; if (xr < lmax + 4) xr = lmax + 4;
        for (int k = 0; k < n; k++) { const int x = (k & 1) ? xr : 2, room = (k & 1) ? 126 - (x + 13) : xr - 4 - 15; if (Tw(it[k]) > room) { static const char *const SH[][2] = { { "furnaces", "heaters" }, { "furnace", "heater" }, { "hot tubs", "tubs" }, { "hot tub", "tub" }, { "vacuums", "vacs" }, { "VR sets", "VRs" }, { "printers", "printer" } }; const char *sp = strchr(it[k], ' '); for (int s2 = 0; s2 < 7 && sp; s2++) if (!strcmp(sp + 1, SH[s2][0]) && strcmp(SH[s2][0], "printers")) { char t2[20]; snprintf(t2, sizeof t2, "%.*s %s", (int)(sp - it[k]), it[k], SH[s2][1]); snprintf(it[k], sizeof it[k], "%s", t2); break; } } if (Tw(it[k]) > room) { char *sp2 = strchr(it[k], ' '); if (sp2) *sp2 = 0; } const int y = 12 + (k >> 1) * 11, i = ic[k]; for (int r = 0; r < 9; r++) for (int q = 0; q < 11; q++) if (ICON[i].r[r][q] == '#') dot(x + q, y + r, 1); T(it[k], x + 13, y + 1, 1); } if (!n) { Tm("Nothing chatting yet.", 64, 22, 1); Tm("Give me a minute.", 64, 32, 1); } b[0] = 0; if (h->stas > h->devs) snprintf(b, sizeof b, "+ %d more", h->stas - h->devs); if (h->zb) snprintf(b + strlen(b), sizeof b - strlen(b), "%s%d Zigbee", b[0] ? ", " : "+ ", h->zb); if (b[0]) { box(0, 55, 104, 9, 0); T(b, 2, 56, 1); } }
    else if (s_page == 2) {      // exact gear, newest finds first. the little marks say how sure she is
        int y = 12; snprintf(b, sizeof b, "%s", h->box); if (Tw(b) > 84) slide_(b, 2, y, 84, 1); else T(b, 2, y, 1); snprintf(b, sizeof b, "%s", h->year ? "" : h->gen >= 7 ? "2024+" : h->six ? "2021+" : h->gen == 6 ? "2019+" : h->gen == 5 ? "2013+" : "OLD"); if (h->year) snprintf(b, sizeof b, "%d", h->year); T(b, 126 - Tw(b), y, 1); y += 10; int n = 0; for (int i = K.nb - 1; i >= 0; i--) { const ble_t *g = &K.b[i]; if (g->house != s_file || !g->model[0]) continue; if (n >= 3) break; snprintf(b, sizeof b, "%s%s", g->model, g->how == LIKELY ? "?" : ""); if (Tw(b) > 92) slide_(b, 2, y, 92, 1); else T(b, 2, y, 1); if (g->year) { snprintf(b, sizeof b, "%d", g->year); T(b, 126 - Tw(b), y, 1); } n++; y += 10; }
        if (n < 3 && (h->ph7 || h->ph5)) { snprintf(b, sizeof b, "%s", h->ph7 && h->ph5 ? "New phone, cheap phone" : h->ph7 ? "New phone (Wi-Fi 7)" : "Old or cheap phone"); T(b, 2, y, 1); n++; } if (!n) { T("No models yet. Some", 2, 26, 1); T("gadgets never say.", 2, 35, 1); } const int q = brain_sure(s_file); T("I KNOW THEM:", 2, 55, 1); for (int i = 0; i < 4; i++) { if (i < q) box(66 + i * 9, 56, 7, 5, 1); else { box(66 + i * 9, 56, 7, 5, 1); box(67 + i * 9, 57, 5, 3, 0); } } }
    else if (s_page == 3) {
        const uint32_t up = brain_up(s_file); int y = 12; if (up) { const unsigned d = up / 86400, hr = up / 3600; if (d > 1) snprintf(b, sizeof b, "%u days", d); else if (hr > 1) snprintf(b, sizeof b, "%u hours", hr); else snprintf(b, sizeof b, "%u min", (unsigned)(up / 60)); T("Router awake", 2, y, 1); T(b, 126 - Tw(b), y, 1); y += 9; } if (h->ss) { snprintf(b, sizeof b, "%d Mbps", brain_top(s_file)); T("Top speed", 2, y, 1); T(b, 126 - Tw(b), y, 1); y += 9; }
        int n = 0; b[0] = 0; for (int i = 0; i < h->nap && n < 3; i++) if (h->chans[i]) { bool dup = false; for (int j = 0; j < i; j++) if (h->chans[j] == h->chans[i]) dup = true; if (!dup) { snprintf(b + strlen(b), sizeof b - strlen(b), "%s%d", n ? ", " : "", h->chans[i]); n++; } } T("Channel", 2, y, 1); T(b, 126 - Tw(b), y, 1); y += 9; const int c = brain_24(s_file); if (c) { const int o = brain_crowd(c) - 1; if (o > 1) snprintf(b, sizeof b, "%d houses", o); else snprintf(b, sizeof b, "%s", o == 1 ? "1 house" : "nobody"); T("Shares it with", 2, y, 1); T(b, 126 - Tw(b), y, 1); y += 9; } if (h->aka[0] && y < 50) { T("Also", 2, y, 1); snprintf(b, sizeof b, "%s", h->aka); if (Tw(b) > 96) slide_(b, 30, y, 96, 1); else T(b, 126 - Tw(b), y, 1); y += 9; } else if (h->boxes > 1) { T("Boxes", 2, y, 1); snprintf(b, sizeof b, "%d", h->boxes); T(b, 126 - Tw(b), y, 1); y += 9; } static const char *const S[] = { "NONE!", "ancient", "old", "WPA2, good", "WPA3, best" }; if (h->sec < 5) { T("Lock", 2, y, 1); const char *q = h->tkip && h->sec > 2 ? "weak" : S[h->sec]; T(q, 126 - Tw(q), y, 1); } }
    else { if (h->hidden) { Tm("No name on this one.", 64, 20, 1); Tm("Shady.", 64, 32, 1); } else { Tm(h->mine ? "This one is YOURS." : "Is this YOUR house?", 64, 18, 1); Tm(h->mine ? "I'll behave. A bit." : "I'll go easy on you.", 64, 28, 1); box(24, 40, 80, 13, 1); const char *q = h->mine ? "A  NOT MINE" : "A  THAT'S ME"; T(q, 64 - Tw(q) / 2, 43, 0); } }
    for (int i = 0; i < 5; i++) { const int x = 103 + i * 5; if (i == s_page) box(x, 61, 3, 3, 1); else dot(x + 1, 62, 1); }
}
static void draw_vs_(void)
{
    const house_t *a = &K.h[s_va], *b = &K.h[s_vb]; box(0, 0, 63, 10, 1); box(65, 0, 63, 10, 1); for (int i = 0; i < 2; i++) { slide_(shown(i ? s_vb : s_va), i ? 67 : 2, 1, 59, 0); }
    static const char *const N[] = { "TVs", "stuff", "money", "speed" }; const int va[] = { a->n[G_TV], a->devs, a->rich, a->speed }, vb[] = { b->n[G_TV], b->devs, b->rich, b->speed }; const float g = s_ms - s_in < 900 ? (s_ms - s_in) / 900.f : 1;
    for (int i = 0; i < 4; i++) { const int y = 13 + i * 10, m = va[i] > vb[i] ? va[i] : vb[i], top = i < 2 ? (m < 4 ? 4 : m) : 100; T(N[i], 64 - Tw(N[i]) / 2, y, 1); const int wa = (int)(24 * va[i] / top * g), wb = (int)(24 * vb[i] / top * g); box(42 - wa, y + 1, wa, 5, 1); box(86, y + 1, wb, 5, 1); if (i < 2) { char q[8]; snprintf(q, sizeof q, "%d", va[i]); T(q, 2, y, 1); snprintf(q, sizeof q, "%d", vb[i]); T(q, 126 - Tw(q), y, 1); } } if (s_ms - s_in > 900) { const char *q = "A: ASK KAREN"; box(27, 53, 74, 11, 1); T(q, 64 - Tw(q) / 2, 55, 0); }
}
// ---------------------------------------------------------------- the street in numbers
static float grow_(int late) { const int t = (int)(s_ms - s_in) - late; if (t <= 0) return 0; const float f = t / 700.f; return f >= 1 ? 1 : f * (2 - f); }
static void icon_(int k, int x, int y) { for (int i = 0; i < (int)(sizeof ICON / sizeof *ICON); i++) if (ICON[i].k == k) for (int r = 0; r < 9; r++) for (int q = 0; q < 11; q++) if (ICON[i].r[r][q] == '#') dot(x + q, y + r, 1); }
static void chart_(const char *const *nm, const int *v, int n) { int m = 1; for (int i = 0; i < n; i++) if (v[i] > m) m = v[i]; for (int i = 0; i < n; i++) { const int y = 13 + i * 10, w = (int)(62 * v[i] / m * grow_(i * 130)); T(nm[i], 2, y, 1); box(48, y, w, 7, 1); char b[8]; snprintf(b, sizeof b, "%d", (int)(v[i] * grow_(i * 130) + .5f)); T(b, 48 + w + 3, y, 1); } }
#define REPS 5
static void draw_report_(void)
{
    static const char *const TT[REPS] = { "MY NEIGHBOURS", "WI-FI AGE", "MONEY", "TV BRANDS", "STREET GRADE" }; char b[40]; snprintf(b, sizeof b, "%s", TT[s_rep]); bar_(b, 0, 128); int gad; const int houses = brain_count(&gad); if (!houses) { Tm("Nothing to report.", 64, 30, 1); return; } int tv = 0, ph = 0, wf[4] = {0}, mo[10] = {0}, rs = 0, tot = 0, pts = 0, bc[MAKERS] = {0}; for (int i = 0; i < K.nh; i++) { const house_t *h = &K.h[i]; tv += h->n[G_TV]; ph += h->n[G_PHONE]; wf[h->gen >= 7 ? 3 : h->gen == 6 ? 2 : h->gen == 5 ? 1 : 0]++; mo[h->wealth ? h->wealth - 1 : 0]++; rs += h->rich; tot++; pts += (h->sec >= SEC_WPA2 ? 30 : 0) + (h->dflt ? 0 : 20) + (h->gen >= 6 ? 30 : h->gen == 5 ? 18 : 5) + h->tier * 5; }
    for (int i = 0; i < K.ns; i++) if (K.s[i].kind == G_TV && K.s[i].maker) bc[K.s[i].maker]++;
    if (s_rep == 0) { const int v[4] = { houses, gad, tv, ph }; const char *const N[] = { "houses", "gadgets", "TVs", "phones" }, *const N1[] = { "house", "gadget", "TV", "phone" }; for (int i = 0; i < 4; i++) { const int x = (i & 1) * 64, y = 13 + (i >> 1) * 25, now = (int)(v[i] * grow_(i * 120) + .5f); snprintf(b, sizeof b, "%d", now); J(b, x + 32 - Jw(b, 1) / 2, y, 1, 1); const char *w = v[i] == 1 ? N1[i] : N[i]; T(w, x + 32 - Tw(w) / 2, y + 14, 1); } line(64, 14, 64, 60, 1); line(4, 36, 124, 36, 1); }
    else if (s_rep == 1) { static const char *const N[] = { "Old", "Wi-Fi 5", "Wi-Fi 6", "Wi-Fi 7" }; chart_(N, wf, 4); }
    else if (s_rep == 2) { int m = 1, sum = 0; for (int i = 0; i < 10; i++) { if (mo[i] > m) m = mo[i]; sum += mo[i] * (i + 1); } for (int i = 0; i < 10; i++) { const int x = 5 + i * 12, ht = (int)(28 * mo[i] / m * grow_(i * 70)); box(x, 46 - ht, 9, ht, 1); line(x, 46, x + 8, 46, 1); char q[4]; snprintf(q, sizeof q, "%d", (i + 1) * 10); if (!(i & 1)) T(q, x + 5 - Tw(q) / 2, 48, 1); if (mo[i] && grow_(i * 70) >= 1) { snprintf(q, sizeof q, "%d", mo[i]); if (ht > 9) T(q, x + 5 - Tw(q) / 2, 47 - ht, 0); } } snprintf(b, sizeof b, "Average $%d/100", tot ? rs / tot : 0); (void)sum; T(b, 2, 56, 1); }
    else if (s_rep == 3) { const char *nm[4]; int v[4], n = 0; while (n < 4) { int w = 0; for (int i = 1; i < MAKERS; i++) if (bc[i] > bc[w]) w = i; if (!w) break; nm[n] = MAKER[w].name; v[n++] = bc[w]; bc[w] = 0; } if (n) chart_(nm, v, n); else { Tm("No TVs yet. Do these", 64, 24, 1); Tm("people READ?", 64, 34, 1); } }
    else { const int g = pts / tot; static const char *const G_[] = { "F", "D", "C", "C+", "B", "B+", "A" }; static const char *const W[] = { "Burn it down.", "I've seen worse.", "Fine. FINE.", "Trying. Barely.", "I could live here.", "Almost worthy of me.", "I hate how nice it is." }; const int k = g < 40 ? 0 : g < 50 ? 1 : g < 58 ? 2 : g < 66 ? 3 : g < 74 ? 4 : g < 84 ? 5 : 6; if (s_ms - s_in > 500) { J(G_[k], 64 - Jw(G_[k], 3) / 2, 13, 1, 3); Tm(W[k], 64, 53, 1); } else { static const char L[] = "ABCDF"; char q[2] = { L[s_ms / 60 % 5], 0 }; J(q, 64 - Jw(q, 3) / 2, 13, 1, 3); } }
    if (s_rep && s_rep < 4) for (int i = 0; i < REPS; i++) { if (i == s_rep) box(103 + i * 5, 61, 3, 3, 1); else dot(104 + i * 5, 62, 1); }
}
static void fanfare_(void);
static void draw_trophy_(void)
{
    const char *t; int w; gossip_t g; const uint32_t a = s_ms - s_in; static int had = -1, who = -1; static const char *ti; if (had != s_award || a < 60 || (a > 2000 && s_ms % 1000 < 40 && talk_winner(s_award) != who)) { if (had == s_award && a > 2000) { s_in = s_ms; fanfare_(); } talk_award(&g, s_award, &t, &w); had = s_award; who = w; ti = t; } bar_(ti, 0, 128); if (who >= K.nh) who = -1;
    // the cup drops in, then shines
    int y = a < 350 ? (int)(-40 + 54 * a / 350) : a < 450 ? 11 : 14; const int x = 21; if (who < 0) { T("Nobody has", 48, 22, 1); T("earned it.", 48, 32, 1); T("Typical.", 48, 45, 1); }
    clip_on(0, 11, 128, 53); box(x - 10, y, 21, 2, 1); for (int r = 0; r < 16; r++) { const int s = r < 9 ? 9 : 9 - (r - 8); box(x - s, y + 2 + r, s * 2 + 1, 1, 1); } for (int s = -1; s < 2; s += 2) { line(x + s * 10, y + 3, x + s * 14, y + 3, 1); line(x + s * 14, y + 3, x + s * 14, y + 8, 1); line(x + s * 14, y + 8, x + s * 9, y + 13, 1); } box(x - 1, y + 18, 3, 8, 1); box(x - 5, y + 26, 11, 2, 1); box(x - 9, y + 28, 19, 11, 1); box(x - 7, y + 30, 15, 7, 0); { char n[4]; snprintf(n, sizeof n, "%d", s_award + 1); T(n, x - Tw(n) / 2, y + 30, 1); } if (who >= 0) { box(x - 1, y + 5, 2, 8, 0); dot(x - 2, y + 6, 0); } else { line(x - 4, y + 3, x + 1, y + 9, 0); line(x + 1, y + 9, x - 2, y + 15, 0); }
    if (a > 450 && who >= 0) { const int k = s_ms / 160 % 14; if (k < 9) { line(x - 9 + k * 2, y + 3, x - 11 + k * 2, y + 9, 0); } static const int8_t SP[][2] = { {-17, 2}, {18, 12}, {-16, 24}, {17, -2} }; const int s = s_ms / 380 % 4, m = 1 + (s_ms / 190 & 1); line(x + SP[s][0] - m, y + SP[s][1], x + SP[s][0] + m, y + SP[s][1], 1); line(x + SP[s][0], y + SP[s][1] - m, x + SP[s][0], y + SP[s][1] + m, 1); } clip_off();
    if (who >= 0 && a > 350) { const house_t *h = &K.h[who]; char b[40]; slide_(shown(who), 44, 17, 82, 1); switch (s_award) { case 0: snprintf(b, sizeof b, "$%d out of 100", h->rich); break; case 1: snprintf(b, sizeof b, "%d TVs", h->n[G_TV]); break; case 2: snprintf(b, sizeof b, "%d gadgets", h->devs); break; case 3: snprintf(b, sizeof b, "%d phones", h->n[G_PHONE]); break; case 4: case 5: snprintf(b, sizeof b, "%d Mbps", brain_top(who)); break; case 6: snprintf(b, sizeof b, "%s", gear_era(h->gen, h->six)); break; case 7: snprintf(b, sizeof b, "wide open"); break; default: snprintf(b, sizeof b, "loudest signal"); } T(b, 85 - Tw(b) / 2, 31, 1); if (a > 900) { box(45, 48, 80, 12, 1); const char *q = "A: HER SPEECH"; T(q, 85 - Tw(q) / 2, 50, 0); } }
}
static const char *const AB[][6] = { { "Karen only LISTENS.", "Routers, gadgets and", "smart homes talk to", "each other all day.", "She never joins in", "and never logs on." }, { "Models and years are", "real, if a gadget says", "them out loud. A \"?\"", "means she worked it", "out. No name on the", "Wi-Fi? She picks one." }, { "She keeps no notes.", "Close her, or switch", "the POOM off, and she", "forgets every single", "neighbour. Only her", "settings are saved." } };
static void draw_about_(void) { char b[24]; snprintf(b, sizeof b, "HOW SHE KNOWS  %d/3", s_about + 1); bar_(b, 0, 128); for (int i = 0; i < 6; i++) T(AB[s_about][i], 5, 13 + i * 8 + (i > 5), 1); }

// ---------------------------------------------------------------- the lights
// The POOM's lights are two groups. The 6 under the arrows sit in steps (light 0 on top, 1 and 2 under it, 3, 4 and 5
// along the bottom): they're her STREET, six windows, one for each house she's heard, lit by how much money she thinks
// is in there. The 3 up by the buttons (6 and 7 side by side, 8 under 7) are KAREN: her mood colour, and her mouth,
// flickering with every word she types. A new house pops its window white; each fact on an evidence card clicks one on.
static const uint8_t WIN_[6] = { 3, 4, 5, 1, 2, 0 };      // which light is which window: the bottom row first, then up the steps
static const uint8_t MOODC_[][3] = { {210, 20, 120}, {210, 80, 20}, {255, 0, 0}, {255, 190, 0}, {230, 40, 90}, {120, 0, 230}, {0, 60, 230} };
static void money_c_(int rich, int *c) { const float k = (rich < 1 ? 1 : rich > 100 ? 100 : rich) / 100.f; c[0] = 255; c[1] = (int)(10 + 210 * k); c[2] = (int)(60 * k * k * k); }      // broke is red, middling is orange, loaded is gold
static float tri_(uint32_t ms, uint32_t per) { const uint32_t p = ms % per; return p < per / 2 ? p * 2.f / per : 2 - p * 2.f / per; }
static void lights_(void)
{
    float w[9][3] = { {0} }; static uint32_t pop[9], mouth; static int had_nh, had_ch, had_tick; static uint32_t had_sw; const uint32_t a = s_ms - s_in;
#define PUTL(i, r, g, b, k) do { const float k_ = (k) < 0 ? 0 : (k) > 1 ? 1 : (k); w[i][0] += (r) * k_; w[i][1] += (g) * k_; w[i][2] += (b) * k_; } while (0)
    const uint8_t m = s_at == TALK ? G.mood : s_at == SNOOP || s_at == EVID || s_at == STREET || s_at == FILE_ || s_at == VS_ ? MOOD_SIDE : MOOD_SMUG; const uint8_t *mc = MOODC_[m];
    // her, by the buttons: a slow breath in her mood, and a flick of light for each letter as she says it
    if (s_at == TALK && s_ch > had_ch && s_ch < s_tot && s_ms >= s_typed) mouth = s_ms; had_ch = s_ch;
    { const float br = .18f + .22f * tri_(s_ms, 2600), mo = s_ms - mouth < 140 ? 1 - (s_ms - mouth) / 140.f : 0; PUTL(6, mc[0], mc[1], mc[2], br + mo * .8f); PUTL(7, mc[0], mc[1], mc[2], br * .8f + mo * .8f); PUTL(8, mc[0], mc[1], mc[2], br * .6f + mo); }
    // her street, under the arrows
    if (K.nh > had_nh && had_nh < 6) for (int i = had_nh; i < K.nh && i < 6; i++) pop[WIN_[i]] = s_ms; had_nh = K.nh;      // somebody new: their window blinks on
    switch (s_at) {
    case TITLE: for (int i = 0; i < 6; i++) { const uint32_t q = (s_ms + i * 1733u) % 5200u; PUTL(WIN_[i], 255, 120, 30, .1f + (q < 900 ? .8f * (1 - q / 900.f) : 0)); } break;      // curtains twitching, one at a time
    case SNOOP: {      // a window for each house she's heard, and her ears: blue for Wi-Fi, white for Bluetooth, green for the smart homes
        const uint32_t sw = EARS.sweeps + EARS.bles + EARS.zigs; if (sw != had_sw) { had_sw = sw; pop[7] = s_ms; } const int c3[3] = { EARS.zig ? 40 : EARS.ble ? 200 : 20, EARS.zig ? 255 : EARS.ble ? 200 : 90, EARS.zig ? 60 : 255 };
        for (int i = 0; i < 3; i++) { w[6 + i][0] = w[6 + i][1] = w[6 + i][2] = 0; PUTL(6 + i, c3[0], c3[1], c3[2], .12f + .5f * (tri_(s_ms + i * 300, 900) > .8f)); }
        for (int i = 0; i < 6; i++) { if (i < K.nh) { int c[3]; money_c_(brain_sure(i) ? K.h[i].rich : 30, c); PUTL(WIN_[i], c[0], c[1], c[2], .5f + .25f * tri_(s_ms + i * 500, 3000)); } else PUTL(WIN_[i], 30, 60, 160, (s_ms / 160 % 6) == (uint32_t)i ? .12f : .02f); }      // empty windows: her eyes running along the dark
        break; }
    case EVID: {      // the card: each fact that lands lights the next window, in that house's money colour
        int c[3]; money_c_(G.who >= 0 && G.who < K.nh ? K.h[G.who].rich : 30, c); const int n = a < CARD_AT(0) ? 0 : 1 + (a - CARD_AT(0)) / 520; if (n != had_tick && n > 0 && n <= 6) pop[WIN_[n - 1]] = s_ms; had_tick = n;
        for (int i = 0; i < 6 && i < n && i < s_cn + 1; i++) PUTL(WIN_[i], c[0], c[1], c[2], .9f); break; }
    case TALK: {      // the house she's on about glows; the rest of the street reacts to her
        const int who = G.who >= 0 && G.who < 6 ? G.who : -1, vs = G.vs >= 0 && G.vs < 6 && G.vs != who ? G.vs : -1;
        for (int i = 0; i < 6 && i < K.nh; i++) { int c[3]; money_c_(brain_sure(i) ? K.h[i].rich : 30, c); PUTL(WIN_[i], c[0], c[1], c[2], i == who || i == vs ? .75f + .25f * tri_(s_ms, 1400) : .12f); }
        if (m == MOOD_GASP && s_ms - s_typed < 500) for (int i = 0; i < 9; i++) PUTL(i, 255, 240, 210, 1 - (s_ms - s_typed) / 500.f);      // oh!
        else if (m == MOOD_LAUGH) { const int k = s_ms / 110 % 6; PUTL(WIN_[k], 255, 190, 0, .9f); }      // heh heh, skipping down the street
        else if (m == MOOD_MAD) for (int i = 0; i < 6; i++) PUTL(i, 255, 0, 0, .12f + .3f * tri_(s_ms, 700));      // the whole street goes red
        else if (m == MOOD_SAD) for (int i = 0; i < 6; i++) PUTL(i, 0, 60, 230, .14f * (1 - a / 4000.f));
        else if (m == MOOD_SIDE) { const uint8_t P[4] = { 0, 2, 4, 2 }; PUTL(P[s_ms / 650 % 4], 120, 0, 230, .8f); }      // a peek here, a peek there
        break; }
    case STREET: case FILE_: { const int q = s_at == FILE_ ? s_file : s_sel < s_on ? s_ord[s_sel] : -1; for (int i = 0; i < 6 && i < K.nh; i++) { int c[3]; money_c_(brain_sure(i) ? K.h[i].rich : 30, c); PUTL(WIN_[i], c[0], c[1], c[2], i == q ? .9f : .12f); } break; }
    case VS_: { int c[3]; if (s_va < K.nh) { money_c_(K.h[s_va].rich, c); for (int i = 0; i < 3; i++) PUTL(WIN_[i], c[0], c[1], c[2], .8f); } if (s_vb < K.nh) { money_c_(K.h[s_vb].rich, c); for (int i = 3; i < 6; i++) PUTL(WIN_[i], c[0], c[1], c[2], .8f); } break; }      // one house along the bottom, the other up the steps
    case TROPHY: for (int i = 0; i < 6; i++) { const uint32_t q = (s_ms + i * 977u) % 1500u; PUTL(i, 255, 190, 30, .12f + (q < 200 ? .7f * (1 - q / 200.f) : 0)); } for (int i = 6; i < 9; i++) PUTL(i, 255, 190, 30, .35f); break;      // gold, glinting
    case REPORT: { const int k = s_rep; for (int i = 0; i < 6; i++) PUTL(WIN_[i], 180, 120, 255, i <= k ? .2f : .03f); break; }
    default: for (int i = 0; i < 6; i++) PUTL(WIN_[i], mc[0], mc[1], mc[2], .04f); break;
    }
    for (int i = 0; i < 9; i++) if (pop[i] && s_ms - pop[i] < 420) PUTL(i, 255, 255, 255, 1 - (s_ms - pop[i]) / 420.f);
#undef PUTL
    const int br = SET.dark ? 0 : 2;      // a glow, not a lighthouse: about two fifths of full
    for (int i = 0; i < 9; i++) for (int k = 0; k < 3; k++) { int v = (int)w[i][k]; v = v > 255 ? 255 : v; v = v * br / 5; const int o = LED[i][k]; LED[i][k] = ui_dim == 2 || SET.dark ? 0 : o + (v - o) / 3 + (v > o); if (LED[i][k] > v && v == 0 && LED[i][k] < 4) LED[i][k] = 0; }
}

void ui_begin(void) { brain_moved = moved_; s_at = TITLE; s_in = s_ms; s_idle = s_ms; talk_reset(); }
static void snoop_(void) { go_(SNOOP); talk_cat(&G, C_LISTEN, -1, -1, 0); snprintf(s_listen, sizeof s_listen, "%s", G.t); while (Tw(s_listen) > 124) s_listen[strlen(s_listen) - 1] = 0; for (int i = 0; i < 7; i++) beep_(i * 38, 26, 2500 - i * 160, 1900, 200, 4); }
static void fanfare_(void) { beep_(330, 70, 220, 160, 520, 4); beep_(360, 90, 1175, 1175, 380, 9); beep_(470, 60, 1175, 1175, 300, 9); beep_(560, 320, 1568, 1560, 420, 9); }
static void next_(void) { if (s_p + 1 < s_npg) { s_p++; open_page_(); return; } if (s_mode == M_AWARD) { s_award = (s_award + 1) % AWARDS; fanfare_(); go_(TROPHY); return; } if (s_mode == M_VERSUS) { s_mode = M_CHAT; } gossip_(); }
static void show_(void) { if (K.nh && EARS.sweeps) talk_(M_CHAT, -1); else snoop_(); }
void ui_frame(uint32_t ms, uint8_t hit, bool shaken)
{
    s_ms = ms; if (hit || shaken) { const bool was = ui_dim == 2; s_sleepy = false; const bool slept = ui_dim == 2; s_idle = ms; ui_dim = 0; if (was) { hit = 0; if (s_at == TALK) { s_done = ms; if (slept && K.nh) { talk_back(&G, ms - s_dark, K.ns + K.nb - s_darkn); s_mode = M_CHAT; start_(); } } } }
    const uint32_t idle = ms - s_idle; if (s_at != TALK && !s_cutend && s_at != TITLE && s_at != SNOOP && idle > 120000 && ui_dim < 2) { s_roll_on = true; talk_(M_CHAT, -1); s_roll_on = false; }      // left on some page? she gets bored and starts talking again
    else if (idle > 600000 && !ui_dim) ui_dim = 1;
    if (shaken && ui_dim < 2 && s_at == TALK && K.nh) { talk_cat(&G, C_SHAKE, -1, -1, 0); G.mood = MOOD_MAD; s_mode = M_CHAT; start_(); hit = 0; }
    if (s_cutend) {      // in the middle of a cutaway. A gets on with it, anything else and the page is yours
        if (hit & K_B) { s_cutend = 0; back_(); s_sel = I_GOSSIP; go_(MENU); hit = 0; } else if ((hit & K_A) || ms >= s_cutend) { const bool st = s_at == STREET, ev = s_at == EVID; s_cutend = 0; if (!(st && card_())) { go_(TALK); if (st || ev) start_(); else { s_roll_on = true; gossip_(); s_roll_on = false; } } if (st || ev) click_(); hit = 0; } else if (hit) s_cutend = 0; }
    switch (s_at) {
    case TITLE: if ((hit & K_A) || ms - s_in > 40000) { click_(); show_(); } else if (hit & K_B) { back_(); ui_leave = true; } break;
    case SNOOP: { const uint32_t t = ms - s_in; if (hit & K_B) { back_(); go_(TITLE); break; } if ((t > 5000 && EARS.sweeps && EARS.bles && EARS.zigs) || t > 45000 || ((hit & K_A) && t > 1500 && K.nh)) talk_(M_CHAT, -1); break; }
    case TALK: type_(); s_ask = G.cat == C_ASKME && s_mode == M_CHAT && s_p + 1 == s_npg && G.who >= 0 && G.who < K.nh;
        if (s_ask && s_done) { if (hit & (K_A | K_B)) { const int w = G.who; const bool yes = hit & K_A; click_(); if (yes) { brain_mine(w); } else if (talk_asked() > 1) { K.noask = true; ui_save = true; } talk_cat(&G, yes ? C_ASK_YES : C_ASK_NO, w, -1, 0); s_ask = false; start_(); break; } if (ms - s_done < 25000) break; }
        if (hit & K_A) { if (s_ch < s_tot) { const int l = line_(s_ch), to = l < ROWS && !s_top ? ROWS : l + ROWS - 1; s_ch = upto_(to); const int e = line_(s_ch - 1); if (e - ROWS + 1 > s_top) s_top = e - ROWS + 1; s_typed = s_ms + 1200 - s_ch * rate_(); } else if (s_top < plines_() - ROWS) { click_(); s_top = plines_() - ROWS; s_done = ms; } else { click_(); next_(); } } else if (hit & K_B) { back_(); go_(s_mode == M_ONE ? FILE_ : s_mode == M_AWARD ? TROPHY : MENU); if (s_mode == M_DRAMA) s_sel = I_NOVEL; else if (s_mode != M_ONE) s_sel = I_GOSSIP; }
        else if ((hit & K_R) && s_mode != M_AWARD && G.who >= 0 && G.who < K.nh) { click_(); s_file = G.who; s_page = 0; go_(FILE_); s_from = TALK; } else if ((hit & K_L) && s_ch >= s_tot && s_top) { click_(); s_top = s_top > ROWS - 1 ? s_top - ROWS + 1 : 0; s_done = ms; } else if ((hit & K_L) && s_p) { click_(); s_p--; open_page_(); s_ch = s_tot; s_top = plines_() > ROWS ? plines_() - ROWS : 0; s_roll = s_top * 8; } else if ((hit & K_U) && G.who >= 0 && G.who < K.nh) { click_(); const int w = G.who; talk_next(&G, w); start_(); }
        else if (s_at == TALK && s_done && ui_dim < 2) { const uint32_t w = ms - s_done; const int seen = s_tot < 80 ? s_tot : 80; const uint32_t hold = 3600 + seen * 38 + (idle > 600000 && !talk_busy() ? 14000 : 0);      // long enough to read it and laugh. after ten minutes alone she slows down
            if (s_p + 1 < s_npg) { if (w > 5600) next_(); } else if (s_sleepy) { if (w > 5000) { s_sleepy = false; ui_dim = 2; s_dark = ms; s_darkn = K.ns + K.nb; } }
            else if (w > hold && s_mode != M_AWARD) { if (s_mode == M_ONE || s_mode == M_VERSUS) s_mode = M_CHAT; s_roll_on = true; if (!SET.up && idle > 1800000) { s_sleepy = true; talk_cat(&G, C_SLEEPY, -1, -1, 0); start_(); } else if (idle > 300000 && ms - s_poked > 2400000 && !talk_busy()) { s_poked = ms; talk_cat(&G, C_POKE, -1, -1, 0); start_(); } else if (s_mode == M_CHAT && !talk_busy() && ++s_seen % 4 == 0 && K.nh > 3) { s_cutend = ms + 6500; if (s_seen % 8) { do s_award = (s_award + 1) % AWARDS; while (talk_winner(s_award) < 0 && s_award); s_at = TROPHY; s_in = ms; } else { s_rep = (s_rep + 1) % REPS; s_at = REPORT; s_in = ms; } } else gossip_(); s_roll_on = false; } } break;      // she can't stop
    case MENU: if (hit & K_U) { s_sel = (s_sel + MN - 1) % MN; click_(); } if (hit & K_D) { s_sel = (s_sel + 1) % MN; click_(); } if (hit & K_B) { back_(); go_(TITLE); } if (hit & K_A) { click_(); switch (s_sel) { case I_GOSSIP: talk_(M_CHAT, -1); break; case I_NOVEL: talk_(M_DRAMA, -1); break; case I_STREET: order_(); s_sel = 0; s_cam = -60; go_(STREET); break; case I_REPORT: s_rep = 0; go_(REPORT); break; case I_WORSE: if (vs_pick(&s_va, &s_vb)) go_(VS_); else { talk_cat(&G, C_NOBODY, -1, -1, 0); s_mode = M_CHAT; go_(TALK); start_(); } break; case I_AWARDS: s_award = 0; fanfare_(); go_(TROPHY); break; case I_SOUND: SET.sound = !SET.sound; ui_save = true; click_(); break; case I_SLEEP: SET.up = !SET.up; ui_save = true; break; case I_LIGHTS: SET.dark = !SET.dark; ui_save = true; break; case I_HOW: s_about = 0; go_(ABOUT); } } break;
    case STREET: if (s_on > K.nh) order_(); if (s_on < K.nh && ms - s_in > 4000) { bool in[HOUSES] = { false }; for (int i = 0; i < s_on; i++) in[s_ord[i]] = true; for (int i = 0; i < K.nh; i++) if (!in[i]) s_ord[s_on++] = i; }      // new ones move in at the far end, so nothing jumps
        if (s_on) { if ((hit & K_L) && s_sel > 0) { s_sel--; click_(); } if ((hit & K_R) && s_sel < s_on - 1) { s_sel++; click_(); } if (hit & K_U) { s_sel = 0; click_(); } if (hit & K_D) { s_sel = s_on - 1; click_(); } if (s_sel >= s_on) s_sel = s_on - 1; if (hit & K_A) { click_(); s_file = s_ord[s_sel]; s_page = 0; go_(FILE_); s_from = STREET; break; } } if (hit & K_B) { back_(); s_sel = I_STREET; go_(MENU); } break;
    case REPORT: if (hit & (K_A | K_R | K_D)) { click_(); s_rep = (s_rep + 1) % REPS; s_in = ms; } if (hit & (K_L | K_U)) { click_(); s_rep = (s_rep + REPS - 1) % REPS; s_in = ms; } if (hit & K_B) { back_(); s_sel = I_REPORT; go_(MENU); } break;
    case EVID: { const int t = ms - s_in; int n = t < CARD_AT(0) ? 0 : 1 + (t - CARD_AT(0)) / 520; if (n > s_cn) n = s_cn; if (n > s_ticks) { s_ticks = n; beep_(0, 16, 1900, 1500, 200, 0); }      // a tick for each fact as it lands
        if (hit & K_A) { click_(); go_(TALK); start_(); } else if (hit & K_B) { back_(); s_sel = I_GOSSIP; go_(MENU); } else if ((hit & K_R) && G.who >= 0 && G.who < K.nh) { click_(); s_file = G.who; s_page = 0; go_(FILE_); s_from = TALK; } break; }
    case TROPHY: if (hit & (K_R | K_D)) { s_award = (s_award + 1) % AWARDS; fanfare_(); s_in = ms; } if (hit & (K_L | K_U)) { s_award = (s_award + AWARDS - 1) % AWARDS; fanfare_(); s_in = ms; } if (hit & K_A) { click_(); talk_(M_AWARD, -1); } if (hit & K_B) { back_(); s_sel = I_AWARDS; go_(MENU); } break;
    case FILE_: if (s_file >= K.nh || s_file < 0) { order_(); s_sel = 0; go_(STREET); break; } if (hit & K_L) { s_page = (s_page + 4) % 5; click_(); } if (hit & K_R) { s_page = (s_page + 1) % 5; click_(); } if (hit & (K_U | K_D)) { if (!s_on || s_on > K.nh) order_(); if (!s_on) break; int i = where_(s_file); i = (i + (hit & K_D ? 1 : s_on - 1)) % s_on; s_file = s_ord[i]; click_(); }
        if (hit & K_A) { click_(); if (s_page == 4) { if (!K.h[s_file].hidden) { brain_mine(K.h[s_file].mine ? -1 : s_file); ui_save = true; } } else talk_(M_ONE, s_file); } if (hit & K_B) { back_(); order_(); s_sel = where_(s_file); s_cam = s_sel * SLOT; go_(STREET); } break;
    case VS_: if (s_va >= K.nh || s_vb >= K.nh) { s_sel = I_WORSE; go_(MENU); break; } if (hit & K_A) { click_(); s_mode = M_VERSUS; go_(TALK); gossip_(); } else if (hit & (K_L | K_R | K_U | K_D)) { click_(); vs_pick(&s_va, &s_vb); s_in = ms; } else if (hit & K_B) { back_(); s_sel = I_WORSE; go_(MENU); } break;
    case ABOUT: if ((hit & K_A) && s_about == 2) { click_(); s_sel = I_HOW; go_(MENU); break; } else if (hit & (K_A | K_R | K_D)) { click_(); s_about = (s_about + 1) % 3; } if (hit & (K_L | K_U)) { click_(); s_about = (s_about + 2) % 3; } if (hit & K_B) { back_(); s_sel = I_HOW; go_(MENU); } break;      // she keeps nothing, so there is nothing to wipe
    }
    if (K.dirty) { K.dirty = false; ui_save = true; }
    cls(); face_(); switch (s_at) { case TITLE: draw_title_(); break; case SNOOP: draw_snoop_(); break; case TALK: draw_talk_(); break; case MENU: draw_menu_(); break; case STREET: draw_street_(); break; case FILE_: draw_file_(); break; case VS_: draw_vs_(); break; case ABOUT: draw_about_(); break; case REPORT: draw_report_(); break; case TROPHY: draw_trophy_(); break; case EVID: draw_evid_(); break; } lights_();
}
