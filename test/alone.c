#include "street.h"
#include "../main/ui.c"
static uint32_t t = 1000; void snd(int a,int b,int c,int d,int e,int f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;}
int main(int c, char **v) { srand(c > 1 ? atoi(v[1]) : 1); brain_init(); brain_reset(rand()); ui_begin(); SET.up = rand() & 1; long dark = 0, same = 0, seen[12] = {0}; char was[460] = ""; uint32_t since = 0; int stuck = 0;
 for (long f = 0; f < 5L * 3600 * 25; f++) { t += 40; K.now = t; if (f % 825 == 100) { street(99); bles(); zigs(); for (int i = 0; i < K.nh; i++) brain_sat(6, 900); } EARS.sweeps = EARS.bles = EARS.zigs = t / 14000; if (f % 25 == 0) brain_think(t); if (f % 50000 == 49999) brain_move(true); if (f % 50000 == 200) brain_move(false);
  uint8_t hit = 0; if (rand() % (SET.up ? 60000 : 90000) == 0) hit = 1 << rand() % 6; else if ((f / 25) % 5000 > 4900 && rand() % 12 == 0) hit = 1 << rand() % 6; ui_frame(t, hit, rand() % 200000 == 0); ui_leave = false; dark += ui_dim == 2; seen[s_at]++;
  if (strcmp(was, G.t) || s_at != TALK) { snprintf(was, sizeof was, "%s", G.t); since = t; } else if (ui_dim < 2 && t - since > 70000) { if (!stuck++) printf("STUCK on: %s (cat %d mode %d page %d of %d)\n", G.t, G.cat, s_mode, s_p, s_npg); since = t; } if (s_at == TALK && ui_dim < 2 && G.t[0] == 0) same++; if (SET.up && ui_dim == 2) { printf("fell asleep\n"); return 1; } }
 printf("up %d: dark %ld%%, empty %ld, stuck %d, time on screens", SET.up, dark * 100 / (5L * 3600 * 25), same, stuck); for (int i = 0; i < 10; i++) printf(" %ld", seen[i] / 1500); puts(""); return 0; }
