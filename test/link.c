// extenders, second routers, friends, and two houses that both kept the name on the box
#include "street.h"
static void ap(const char *n, uint32_t box, int last, int ch, int rssi) { uint8_t b[6] = { 0xB0, 0x4E, box >> 16, box >> 8, box, last }; ap_t a = { b, (const uint8_t *)n, strlen(n), ch, 5, 80, SEC_WPA2, 0, 0, rssi, ch > 14, false, "", "CA", 0, 2, false, 0 }; brain_ap(&a); }
static void on(uint32_t box, int last, int mk, uint32_t id) { uint8_t b[6] = { 0xB0, 0x4E, box >> 16, box >> 8, box, last }, m[6]; mac_(m, oui_of(mk), id); brain_sta(b, m, -60, 0); }
static void list(const char *w) { brain_think(K.now + 30000); printf("%s: %d houses:", w, K.nh); for (int i = 0; i < K.nh; i++) printf(" [%s%s%s boxes %d ext %d tvs %d devs %d]", K.h[i].name, K.h[i].aka[0] ? " = " : "", K.h[i].aka, K.h[i].boxes, K.h[i].ext, K.h[i].n[G_TV], K.h[i].devs); puts(""); gossip_t g; for (int i = 0; i < 5; i++) if (talk_event(&g)) printf("   she says: %s\n", g.t); }
static void clean(void) { brain_reset(9); talk_reset(); K.now = 1000; }
int main(void)
{
    brain_init(); clean(); ap("Smiths", 1, 0, 6, -50); ap("Smiths-5G", 1, 4, 44, -55); ap("Smiths Guest", 1, 1, 6, -50); ap("", 1, 2, 6, -50); list("one router, four networks (want 1, boxes 1)");
    clean(); ap("Smiths", 1, 0, 6, -50); ap("Smiths_EXT", 0x55501, 0, 11, -60); list("extender with _EXT (want 1, boxes 2, ext)");
    clean(); ap("Smiths", 1, 0, 1, -50); ap("Smiths", 0x777, 0, 6, -55); ap("Smiths", 0x888, 0, 11, -65); list("mesh (want 1, boxes 3)");
    clean(); ap("Smiths", 1, 0, 1, -50); ap("Upstairs", 0x777, 0, 6, -55); { uint8_t b[6] = { 0xB0, 0x4E, 0, 0, 1, 0 }, m[6] = { 0xB0, 0x4E, 0, 7, 0x77, 3 }; brain_sta(b, m, -60, 0); } ap("Upstairs", 0x777, 0, 6, -55); list("second router plugged into the first (want 1)");
    clean(); ap("Smiths", 1, 0, 1, -50); ap("Basement", 0x777, 0, 6, -55); on(1, 0, M_LG, 5); on(1, 0, M_HP, 6); on(0x777, 0, M_LG, 5); on(0x777, 0, M_HP, 6); on(0x777, 0, M_ROKU, 9); list("same TV and printer on both (want 1, 2 tvs)");
    clean(); ap("Smiths", 1, 0, 1, -50); ap("Jones", 0x777, 0, 6, -55); on(1, 0, M_NINTENDO, 5); on(0x777, 0, M_NINTENDO, 5); list("a game console on both (want 2, friends)");
    clean(); ap("Smiths", 1, 0, 1, -50); ap("Jones", 0x777, 0, 6, -55); on(1, 0, M_LG, 5); on(0x777, 0, M_LG, 5); list("one TV on both (want 2, not sure)");
    clean(); ap("linksys", 1, 0, 1, -50); ap("linksys", 0x777, 0, 6, -55); ap("linksys", 1, 1, 44, -55); list("two houses that never changed the name (want 2)");
}
