// internet companies in English-speaking places, found by the name they put on their boxes.
// key is how the name splits into small words ("BTHub6-ABCD" is " bthub 6 abcd "), so "bthub" finds it.
// strict ones are ordinary words too ("Sky", "Flow"), so they only count when the rest of the name is the box's code.
#pragma once
#include <stdint.h>
enum { W_OLD, W_CABLE, W_CHEAP, W_MOBILE, W_FIBRE, W_SPOT, W_SAT, W_SETUP, W_KINDS };
typedef struct { const char *key, *name; char cc[3]; uint8_t kind, strict; } isp_t;
// longer keys first wherever one sits inside another
static const isp_t ISP[] = {
 // United States
 {"xfinitywifi","Xfinity","US",W_SPOT,0},{"xfsetup","Xfinity","US",W_SETUP,0},{"xfinity","Xfinity","US",W_CABLE,0},
 {"spectrumsetup","Spectrum","US",W_SETUP,0},{"myspectrumwifi","Spectrum","US",W_CABLE,0},{"spectrum","Spectrum","US",W_CABLE,1},
 {"attwifi","AT&T","US",W_SPOT,0},{"att","AT&T","US",W_OLD,1},{"verizon","Verizon","US",W_OLD,0},{"fios","Verizon Fios","US",W_FIBRE,0},
 {"centurylink","CenturyLink","US",W_OLD,0},{"frontier","Frontier","US",W_OLD,1},{"windstream","Windstream","US",W_OLD,0},
 {"optimumwifi","Optimum","US",W_SPOT,0},{"optimum","Optimum","US",W_CABLE,1},{"coxwifi","Cox","US",W_SPOT,0},{"cox","Cox","US",W_CABLE,1},{"cablewifi","the cable company","US",W_SPOT,0},
 {"google fiber","Google Fiber","US",W_FIBRE,0},{"gfiber","Google Fiber","US",W_FIBRE,0},{"ziply","Ziply","US",W_FIBRE,0},{"metronet","Metronet","US",W_FIBRE,0},
 {"mediacom","Mediacom","US",W_CABLE,0},{"sparklight","Sparklight","US",W_CABLE,0},{"tmobile","T-Mobile","US",W_MOBILE,0},{"t mobile","T-Mobile","US",W_MOBILE,0},
 {"earthlink","EarthLink","US",W_CHEAP,0},{"hughesnet","HughesNet","US",W_SAT,0},{"viasat","Viasat","US",W_SAT,0},
 // United Kingdom and Ireland
 {"btwifi","BT","GB",W_SPOT,0},{"bthub","BT","GB",W_OLD,0},{"btwhole","BT","GB",W_OLD,0},{"bt","BT","GB",W_OLD,1},
 {"sky","Sky","GB",W_CABLE,1},{"virgin media","Virgin Media","GB",W_CABLE,0},{"virginmedia","Virgin Media","GB",W_CABLE,0},{"vm","Virgin Media","GB",W_CABLE,1},
 {"talktalk","TalkTalk","GB",W_CHEAP,0},{"plusnet","Plusnet","GB",W_CHEAP,0},{"ee","EE","GB",W_MOBILE,1},{"hyperoptic","Hyperoptic","GB",W_FIBRE,0},{"communityfibre","Community Fibre","GB",W_FIBRE,0},
 {"vodafone","Vodafone","",W_MOBILE,0},{"eircom","Eir","IE",W_OLD,0},{"eir","Eir","IE",W_OLD,1},
 // Australia and New Zealand
 {"telstra air","Telstra","AU",W_SPOT,0},{"telstra","Telstra","AU",W_OLD,0},{"optus","Optus","AU",W_MOBILE,0},{"tpg","TPG","AU",W_CHEAP,0},{"iinet","iiNet","AU",W_CHEAP,0},
 {"aussie broadband","Aussie Broadband","AU",W_FIBRE,0},{"superloop","Superloop","AU",W_CHEAP,0},{"dodo","Dodo","AU",W_CHEAP,1},{"belong","Belong","AU",W_CHEAP,1},
 {"spark","Spark","NZ",W_OLD,1},{"one nz","One NZ","NZ",W_MOBILE,0},{"2 degrees","2degrees","NZ",W_MOBILE,0},
 // India, Africa, Asia and the Caribbean
 {"jio","Jio","IN",W_MOBILE,0},{"airtel","Airtel","",W_MOBILE,0},{"act","ACT","IN",W_CHEAP,1},{"bsnl","BSNL","IN",W_OLD,0},{"excitel","Excitel","IN",W_CHEAP,0},{"hathway","Hathway","IN",W_CABLE,0},
 {"telkom","Telkom","ZA",W_OLD,0},{"vodacom","Vodacom","ZA",W_MOBILE,0},{"mtn","MTN","",W_MOBILE,0},{"safaricom","Safaricom","KE",W_MOBILE,0},{"afrihost","Afrihost","ZA",W_CHEAP,0},
 {"singtel","Singtel","SG",W_OLD,0},{"starhub","StarHub","SG",W_CABLE,0},{"myrepublic","MyRepublic","",W_FIBRE,0},
 {"pldt","PLDT","PH",W_OLD,0},{"globe at home","Globe","PH",W_MOBILE,0},{"globeathome","Globe","PH",W_MOBILE,0},{"converge","Converge","PH",W_FIBRE,1},
 {"digicel","Digicel","",W_MOBILE,0},{"flow","Flow","",W_CABLE,1},
 // Canada's public spots (the rest of Canada she already knows)
 {"shaw go","Shaw","CA",W_SPOT,0},{"shawopen","Shaw","CA",W_SPOT,0},
};
#define ISPS (int)(sizeof ISP / sizeof *ISP)
