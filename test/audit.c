// random streets, the evidence card on every house rendered and checked, and what she says for 10 minutes
#include "rstreet.h"
#include "../main/ui.c"
static uint32_t t = 1000; void snd(int a,int b,int c,int d,int e,int f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;}
static int px(int x,int y){ return fb[(y>>3)*128+x]>>(y&7)&1; }
static void dump(FILE *f){ for(int y=0;y<64;y++){for(int x=0;x<128;x++) fputc(px(x,y)?'1':'0',f); fputc('\n',f);} }
int main(int c, char **v) { const int seeds = atoi(v[1]); const char *dir = c > 2 ? v[2] : NULL; int bad = 0, cards = 0, cut = 0, lines = 0, husb = 0, rep = 0, tags = 0; FILE *cf = dir ? fopen(dir, "w") : NULL;
 for (int sd = 1; sd <= seeds; sd++) { brain_init(); brain_reset(sd); ui_begin(); SET.up = 1; t = 1000; K.now = t; const int n = 1 + (sd * 37) % 30; rstreet(sd, n); for (int i = 0; i < K.nh; i++) brain_sat(6, 900); brain_think(60000); EARS.sweeps = EARS.bles = EARS.zigs = 3;
  for (int h = 0; h < K.nh; h++) { G.who = h; s_cn = talk_card(h, s_cl, s_cv); if (s_cn < 3) continue; cards++; s_ms = 100000; s_in = 0; cls(); draw_evid_();
    for (int y = 0; y < 64; y++) for (int x = 0; x < 128; x++) { const int edge = x == 0 || x == 127 || y == 0 || y == 63, gap = !edge && (x == 1 || x == 126 || y == 1 || y == 62); if (gap && px(x, y)) { bad++; printf("GAP seed %d house %d at %d,%d\n", sd, h, x, y); goto nx; } }
    nx: for (int r = 0; r < s_cn; r++) { const int x = 4 + Tw(s_cl[r]) + 5, room = 124 - x; if (Tw(s_cv[r][1]) > room) { cut++; printf("CUT seed %d [%s] %s | %s\n", sd, s_cl[r], s_cv[r][0], s_cv[r][1]); } if (strchr(s_cv[r][0], '?') || strchr(s_cv[r][0], '{')) printf("ODD [%s] %s\n", s_cl[r], s_cv[r][0]); }
    if (cf && cards % 3 == 0) { fprintf(cf, "P1\n128 64\n"); dump(cf); } }
  // ten minutes of her show
  char prev[460] = ""; int pw = -2; for (long f = 0; f < 10 * 60L * 25; f++) { t += 40; K.now = t; if (f % 25 == 0) brain_think(t); ui_frame(t, 0, false);
   if (s_at == TALK && strcmp(prev, G.t)) { snprintf(prev, sizeof prev, "%s", G.t); lines++; const char *q = G.t; if (strcasestr(q, "doug") || strcasestr(q, "richard") || strcasestr(q, "kyle") || strcasestr(q, "husband")) husb++; if (strchr(q, '{') || strstr(q, " ?") ) printf("ODDLINE %s\n", q); if (strstr(G.tag, "TVS") || strstr(G.tag, "MBPS")) printf("TAGCASE %s\n", G.tag); if (G.tag[0] && strcmp(G.tag, shown(G.who)) && G.who >= 0 && strcmp(G.tag, "(NO NAME)")) tags++; pw = G.who; if (getenv("SAY")) printf("SAY %d [%s] %s\n", G.cat, G.tag, G.t); } }
 }
 printf("cards %d gap %d cut %d | lines %d husband %d (1 in %.1f) clue tags %d\n", cards, bad, cut, lines, husb, husb ? (double)lines / husb : 0, tags); if (cf) fclose(cf); (void)rep; return bad || cut; }
