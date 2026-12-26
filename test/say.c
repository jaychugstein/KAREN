#include "street.h"
#include <stdlib.h>
int main(int c, char **v) { brain_init(); int n = c > 1 ? atoi(v[1]) : 60; brain_reset(c > 2 ? atoi(v[2]) : 7); talk_reset(); K.now = 1000; street(99); bles(); zigs(); brain_think(50000); gossip_t g;
 for (int i = 0; i < K.nh; i++) { house_t *h = &K.h[i]; printf("%-24s %-12s who %-8s sur %-10s devs %2d tv %d money %3d tier %d speed %d isp %d dflt %d zb %d/%d hue %d twin %d fake %d\n", shown(i), PERSONA[h->persona], h->who, h->sur, h->devs, h->n[G_TV], h->money, h->tier, h->speed, h->isp, h->dflt, h->zb, h->zbs, h->hue, h->twin, h->fake); }
 for (int i = 0; i < n; i++) { if (i == n / 2) { K.now = 400000; phones(5, 3, 0); K.now = 408000; } brain_think(K.now + 5000); while (talk_event(&g)) printf("!! [%s] %s\n", g.tag, g.t); talk_next(&g, -1); for (char *p = g.t; *p; p++) if (*p == '\f') *p = '/'; printf("%d [%s] %s\n", g.mood, g.tag, g.t); }
 for (int i = 0; i < AWARDS; i++) { const char *t; int w; talk_award(&g, i, &t, &w); printf("AWARD %s: %s | %s\n", t, shown(w), g.t); } }
