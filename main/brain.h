// What Karen knows, and what she makes of it. Plain C, nothing here touches the radio, so the tests run this exact file on a computer.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "gear.h"
#define HOUSES 120      // plenty for every room in the house
#define STAS 800
#define BLES 128
#define ZNETS 8
#define ZNODES 48
typedef struct {
    char name[33], who[14], mate[14], sur[16]; uint32_t hash, first, listened; uint8_t bssid[10][6], nap, chans[10]; char aka[33]; uint8_t boxes; bool washere, away, named; uint8_t turns; uint32_t back, back0; int8_t rssi, peak; uint32_t seen;
    uint8_t gen, width, util, maker, sec, isp, wisp; bool smodel, g24, g5, hidden, twin, guest, fake, dflt, emoji, ext, mine, known, late, firstname, hotspot; int16_t num; uint64_t words;
    uint8_t n[KINDS], devs, topmaker[KINDS]; uint8_t speed, tier, wealth, rich, persona; int16_t money; uint8_t talked; uint32_t lastph, burst0; uint8_t burst, told; uint8_t zb, zbs, hue; bool thread; uint16_t interest; int8_t past; bool renamed, toldpast, toldnew; uint64_t toldk; char model[28], box[34]; uint16_t year, price; bool six, boxsure; uint32_t heard; uint32_t up, upat; char cc[2]; uint8_t stas, ss, said; bool tkip; uint8_t ph7, ph6, ph5;
} house_t;
// what she remembers about a house from the last times: its name, what was in it, how good its router was. no times, no phones, and nothing about who was in
#define PASTS 64
typedef struct { uint32_t hash, box; char name[33]; uint8_t n[KINDS], gen, sec, order; } past_t;
typedef struct { uint32_t id, near; uint8_t house, kind, maker, gen; int8_t rssi; bool news; uint32_t seen; bool was; uint8_t hits; } sta_t;      // was: it was chatting away when she got carried out of earshot
enum { SURE = 1, LIKELY };
typedef struct { uint32_t id, seen, near; uint8_t kind, maker, inch, house, how; int8_t rssi; uint16_t year, price; char name[25], model[34]; } ble_t;      // house: 255 is nobody in particular. how: how she knows      // name: what it calls itself
typedef struct { uint16_t pan; uint8_t ch, n, routers, sleepy, hue, house; bool thread; int8_t rssi; uint16_t node[ZNODES]; } znet_t;
enum { SEC_OPEN, SEC_WEP, SEC_WPA, SEC_WPA2, SEC_WPA3 };
enum { P_NORMAL, P_RETIREE, P_FAMILY, P_TEENS, P_GAMER, P_TV, P_NERD, P_APPLE, P_COUPLE, P_CAT, P_PARTY, P_WORK, P_CHEAP, P_SECRET, P_ALONE, P_LOADED, PERSONAS };
extern const char *const PERSONA[PERSONAS];
typedef struct { house_t h[HOUSES]; sta_t s[STAS]; ble_t b[BLES]; znet_t z[ZNETS]; int nh, ns, nb, nz; uint32_t now, mine; past_t was[PASTS], keep[PASTS]; int nwas, nkeep; bool dirty, walking, noask; uint32_t walkat, spotat; int pairA, pairB; uint8_t pairK, pairM; int joined; } brain_t;
extern brain_t *Kp;      // it lives in the POOM's big memory
#define K (*Kp)
bool brain_init(void);
extern void (*brain_moved)(int from, int to);      // two houses turned out to be one, so the numbers shuffle up
void brain_join(int a, int b);         // b is really a
int  brain_near(int h);                // the loudest it's been, from any room
typedef struct { const uint8_t *bssid; const uint8_t *ssid; uint8_t len, ch, gen, width, sec, util, isp; int8_t rssi; bool g5, six; const char *model; char cc[2]; uint8_t stas, ss; bool tkip; uint32_t up; } ap_t;

bool brain_hears(int h);               // can she hear it from where she's sitting right now?
int  brain_count(int *gadgets);        // every house she's heard since she was switched on
void brain_move(bool on);              // picked up and carried, or put down again
bool brain_moved_lately(void);         // then what she hears isn't new, she's just closer to it
void brain_reset(uint32_t seed);      // forget everyone (her notes from the last times stay)
uint32_t rnd(uint32_t n);
uint32_t hash_(const void *p, int n);
int  brain_ap(const ap_t *a);          // a router said its name
void brain_sta(const uint8_t *bssid, const uint8_t *mac, int8_t rssi, uint8_t gen);      // a gadget talking to that router
int  brain_ble(const uint8_t *addr, bool random, const char *name, int company, const uint8_t *mfg, int mlen, int appear, uint16_t svc, int8_t rssi);
void brain_zb(const uint8_t *frame, int len, uint8_t ch, int8_t rssi);
void brain_sat(uint8_t ch, uint16_t ms); // she listened to this channel for this long
int  brain_sure(int h);                // how well she knows a house, 0 to 4
void brain_think(uint32_t ms);         // works out everybody's money, speed and type
int  brain_rank(int i);                // the i-th closest house, or -1
bool brain_notes(void);                // writes up her notes in K.keep. true if there's something new to save
void brain_forget(void);               // tears them all up
void brain_mine(int h);                // that one's yours

enum { MOOD_SMUG, MOOD_TALK, MOOD_MAD, MOOD_GASP, MOOD_LAUGH, MOOD_SIDE, MOOD_SAD };
typedef struct { char t[460]; int who, vs; uint8_t mood, wink; uint16_t cat; char tag[34]; } gossip_t;      // \f in the text starts a fresh bubble. wink: one of her cheeky ones
void talk_reset(void);
bool talk_busy(void);                  // she's in the middle of a house
bool talk_cut(void);                   // she's just turned to a new one. says so once
int  talk_asked(void);                 // how many times she's asked which house is yours
void talk_back(gossip_t *g, uint32_t ms, int gadgets);      // you left her alone with the screen dark for this long, and she heard this many more
void talk_moved(int from, int to);
void talk_next(gossip_t *g, int who);  // who: a house, or -1 for whoever is on her nerves
bool talk_event(gossip_t *g);          // something just happened
void talk_cat(gossip_t *g, int cat, int who, int vs, int k);
void talk_saga(gossip_t *g, bool more); // the next part of the current drama
const char *saga_title(int *part);
void talk_award(gossip_t *g, int i, const char **title, int *who); // i: 0 to AWARDS-1. who is -1 if nobody has earned it
#define AWARDS 9
int  talk_winner(int i);               // who holds that trophy this second
void talk_vs(gossip_t *g, int a, int b);
#define CARD 5
int  talk_card(int h, char lab[CARD][9], char val[CARD][2][26]);      // the evidence card on a house. returns how many rows
bool vs_pick(int *a, int *b);
const char *shown(int h);
uint32_t brain_up(int h);              // seconds since its router was last switched on. 0: it won't say
int  brain_outage(uint32_t *ago);       // how many routers came back at the same moment, and how long ago. 0: no sign of a power cut
int  brain_24(int h);                  // its slow band channel, 0 if none
int  brain_crowd(int ch);              // how many houses get in the way there
int  brain_top(int h);                 // the most its Wi-Fi could do, in megabits
int  loudest(int kind);                // the house with the most of a kind
