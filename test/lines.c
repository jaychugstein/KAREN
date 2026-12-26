// every line she has, with long and short names, checked for leftovers and fit
#include "street.h"
#include "../main/lines.h"
#include "../main/ui.h"
#include "../main/gfx.h"
#include <stdlib.h>
void snd(int a,int b,int c,int d,int e,int f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;}
int main(void) { brain_init(); brain_reset(3); talk_reset(); K.now = 1000; street(99); bles(); zigs(); brain_think(60000); gossip_t g; int bad = 0, n = 0; size_t mx = 0; for (int c = 0; c < CATS; c++) if (c != C_NAME_FAM && c != C_NAME_FIRST) for (int i = CAT0[c]; i < CAT0[c + 1]; i++) for (int w = 0; w < K.nh; w += 5) { talk_cat(&g, c, w, (w + 3) % K.nh, 4); n++; if (strlen(g.t) > mx) mx = strlen(g.t); if (strchr(g.t, '{') || strstr(g.t, "  ") || !g.t[0]) { printf("BAD %s\n", g.t); bad++; } }
 // how soon does she repeat herself?
 static char seen[6000][120]; int ns = 0, rep = 0, first = 0; for (int i = 0; i < 400; i++) { brain_think(K.now + 12000); (({ for (int q_ = 0; q_ < K.nh; q_++) K.h[q_].seen = K.now; }), talk_next(&g, -1)); char *q = strchr(g.t, '\f'); if (q) *q = 0; char k[120]; snprintf(k, 120, "%.110s", g.t); int f = 0; for (int j = 0; j < ns; j++) if (!strcmp(seen[j], k)) f = 1; if (f) { rep++; if (!first) first = i; } else strcpy(seen[ns++], k); } printf("%d lines tried, %d bad, longest %zu. in 400 gossips %d were repeats, the first at number %d\n", n, bad, mx, rep, first); return bad; }
