/* A transmission given as its frequency, 50000 values a second: FSK, GFSK, 4FSK
   or NFM of steady level, without a break in the carrier or a jump in phase.
   The chip sends one endless FSK "1" and its deviation register follows the
   values, because a changed carrier frequency would make the synthesizer lock
   again. This is the arithmetic; docs/transmit.md has the order of the writes. */
#ifndef SX1262_FREQ_H
#define SX1262_FREQ_H
#include <stddef.h>
#include <stdint.h>

#define SX_FREQ_RATE   50000u
#define SX_FREQ_HZ     2                 /* a value of 1 is 2 Hz off the wanted frequency */
#define SX_FREQ_MAX    30000             /* 60 kHz to either side */
#define SX_FREQ_CENTRE 62500             /* Hz: the carrier is set this far below, and so is the deviation */

/* Signed 8-bit I/Q of a steady level at 4800 to 1000000 S/s into values. 0 with
   *why when the level changes or they reach further than SX_FREQ_MAX. */
size_t sx_freq_from_iq8(const int8_t *iq, size_t pairs, uint32_t rate, int16_t *out, size_t cap, const char **why);
/* The register write for one value: 0x06A4 to 0x06A6, the FSK deviation. */
void sx_freq_write(uint8_t spi[6], int16_t value);
/* 0x06BB, the byte the packet ends on. Send it every 64 values (16 bytes at
   100 kbit/s) and it stays 64 bytes behind, so the packet never ends. */
void sx_freq_keep(uint8_t spi[4], uint32_t values_sent);
#endif
