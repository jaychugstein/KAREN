// Her three ears. Everything in here only listens: no joining, no connecting, no asking.
#pragma once
#include <stdbool.h>
#include <stdint.h>
void radio_begin(void);
void radio_drain(void);                                  // hand everything overheard to the brain. call it from the screen's task
void radio_want(const uint8_t *ch, int n);               // the channels worth lingering on
void radio_stop(void);
void radio_rest(bool on);
void radio_fresh(void);                      // she's somewhere else now: start again with a quick look at everything
