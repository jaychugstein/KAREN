// left on for twelve hours by the window: houses come and go, gadgets wake up, somebody buys TVs, the screen goes dark
#include "street.h"
#include "../main/ui.h"
#include <stdlib.h>
static long n_; void snd(int a,int b,int c,int d,int e,int f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;n_++;}
int main(void) { brain_init(); brain_reset(7); talk_reset(); ui_begin(); uint32_t t = 1000; int saves = 0; EARS.sweeps = EARS.bles = EARS.zigs = 3; int last[AWARDS]; for (int i = 0; i < AWARDS; i++) last[i] = -2;
 for (long f = 0; f < 12L * 3600 * 25; f++) { t += 40; K.now = t; const long s = f / 25; if (f % (33 * 25) == 0) { street(99); bles(); zigs(); for (int i = 0; i < K.nh; i++) brain_sat(6, 900); for (int q = 0; q < 3; q++) { uint8_t m[6] = { 0x82, rand(), rand(), rand(), rand(), rand() }; brain_sta(K.h[rand() % K.nh].bssid[0], m, -60, 6); } if (s > 7200) for (int q = 0; q < 7; q++) { uint8_t m[6]; mac_(m, oui_of(M_LG), 0x900000 + q); brain_sta(K.h[1].bssid[0], m, -60, 0); } }
  if (f % 25 == 0) brain_think(t); if (f % (90 * 25) == 0 && brain_notes()) saves++; ui_frame(t, f % (400 * 25) == 7 ? K_A : 0, false);
  if (f % (3600L * 25) == 0) printf("hour %2ld: %d houses, %d gadgets, %d bluetooth, saves %d, dim %d\n", s / 3600, K.nh, K.ns, K.nb, saves, ui_dim);
  if (f % (60 * 25) == 0) for (int i = 0; i < 3; i++) { const int w = talk_winner(i); if (w != last[i]) { printf("  %ld min: award %d goes to %s\n", s / 60, i, w < 0 ? "nobody" : shown(w)); last[i] = w; } } }
 puts("still going"); return 0; }
