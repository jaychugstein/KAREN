#pragma once
#include <stdint.h>
#include <stdbool.h>
enum { K_U=1, K_D=2, K_L=4, K_R=8, K_A=16, K_B=32 };
typedef struct { bool sound, dark, up; } set_t; extern set_t SET;      // her settings: sound on, lights off, never sleeps
typedef struct { uint16_t sweeps, bles, zigs; bool wifi, ble, zig; } ears_t; extern volatile ears_t EARS;      // how much she has listened to so far, and which ear she's using now
void ui_begin(void);
void ui_frame(uint32_t ms, uint8_t hits, bool shaken);      // hits: buttons pressed since the last frame
extern uint8_t LED[9][3];
extern bool ui_leave, ui_save, ui_wipe;      // wants to go back to the POOM's menu, wants its settings kept
extern uint8_t ui_dim;              // 0 bright, 1 dim, 2 off
void snd(int in, int ms, int f0, int f1, int vol, int kind);
