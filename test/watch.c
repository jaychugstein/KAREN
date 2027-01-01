// sit and watch her: what's on the screen, when, and for how long
#include "street.h"
#include "../main/ui.c"
static uint32_t t = 1000; void snd(int a,int b,int c,int d,int e,int f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;}
int main(int c, char **v) { const int mins = c > 1 ? atoi(v[1]) : 4; brain_init(); brain_reset(c > 2 ? atoi(v[2]) : 5); ui_begin(); SET.up = c > 3; char was[460] = ""; int at = -1; uint32_t st = t; int lines = 0;
 for (long f = 0; f < mins * 60L * 25; f++) { t += 40; K.now = t; if (t > 3000 && f % 825 == 100) { street(t < 9000 ? 7 : 99); bles(); zigs(); for (int i = 0; i < K.nh; i++) brain_sat(6, 900); } EARS.sweeps = EARS.bles = EARS.zigs = t / 14000; if (f % 25 == 0) brain_think(t); ui_frame(t, f == 50 * 1 + 60 ? K_A : 0, false);
  if (s_at != at || (s_at == TALK && strcmp(was, G.t))) { if (at == TALK) printf("      (%.1fs)\n", (t - st) / 1000.); st = t; at = s_at; snprintf(was, sizeof was, "%s", G.t); static const char *const NM[] = { "TITLE", "SNOOP", "TALK", "MENU", "STREET", "FILE", "VS", "ABOUT", "REPORT", "TROPHY", "EVID" }; printf("%5.1f %s%s", t / 1000., NM[at], ui_dim ? " DIM" : ""); if (at == TALK) { lines++; printf(" [%s] ", G.tag); for (char *q = G.t; *q; q++) putchar(*q == '\f' ? '/' : *q); } puts(""); } }
 printf("%d lines in %d minutes, dim %d\n", lines, mins, ui_dim); return 0; }
