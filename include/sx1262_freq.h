/* Constant-envelope transmit (FSK, GFSK, 4FSK, NFM) as a stream of 50000
   frequency values/s with continuous phase. The chip transmits an all-ones FSK
   packet and the deviation register is rewritten for each value, because
   writing the carrier frequency makes the PLL relock. This file only does the
   arithmetic; docs/transmit.md gives the register sequence. */
#ifndef SX1262_FREQ_H
#define SX1262_FREQ_H
#include <stddef.h>
#include <stdint.h>

#define SX_FREQ_RATE   50000u
#define SX_FREQ_HZ     2                 /* Hz per LSB, relative to the wanted carrier */
#define SX_FREQ_MAX    30000             /* +-60 kHz */
#define SX_FREQ_CENTRE 62500             /* Hz: center frequency offset, cancelled by the deviation */

/* Converts constant-envelope signed 8-bit I/Q at 4800 to 1000000 S/s. Returns 0
   and sets *why if the envelope varies or a value exceeds SX_FREQ_MAX. */
size_t sx_freq_from_iq8(const int8_t *iq, size_t pairs, uint32_t rate, int16_t *out, size_t cap, const char **why);
/* SPI write for one value to 0x06A4 to 0x06A6, the FSK deviation. */
void sx_freq_write(uint8_t spi[6], int16_t value);
/* SPI write to 0x06BB, the packet length. Sent every 64 values (16 bytes at
   100 kbit/s), it keeps the end of the packet 64 bytes ahead. */
void sx_freq_keep(uint8_t spi[4], uint32_t values_sent);
#endif
