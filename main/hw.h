// The POOM's screen, buttons, lights, buzzer and motion chip (pins from the POOM's bsp_pong.h)
#pragma once
#include <stdbool.h>
#include <stdint.h>
void hw_init(void);
void hw_screen(const uint8_t fb[1024]);
void hw_dim(int how);                 // 0 bright, 1 dim, 2 off
uint8_t hw_hits(uint8_t *held);       // buttons pressed since last time, and what's down now
void hw_leds(const uint8_t q[27]);
bool hw_shaken(void);
bool hw_walking(void);                // being carried: a steady bounce, a step or two a second
void hw_unstep(void);                 // that bounce was only a thumb on the buttons
void hw_quiet(void);
void hw_menu(void);                   // back to the POOM's menu
