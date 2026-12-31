/* Turns the SX1262's sign output on and off over SPI. The pin function is in no
   data sheet: register 0x0587, found by Jefferson Pimenta
   (https://github.com/jeffersonpimenta/sx1262-re). Receive only.

   While it is on, BUSY is a 16 MHz clock and MISO carries the sign of I (clock
   high) and Q (clock low), so SPI reads and BUSY waits do not work until
   sx1262_iq_off. */
#ifndef SX1262_IQ_H
#define SX1262_IQ_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    void *ctx;
    /* One chip select. rx may be NULL. We run the pin switch at 2 MHz. */
    bool (*transfer)(void *ctx, const uint8_t *tx, uint8_t *rx, size_t len);
    /* Waits for BUSY low; false after timeout_ms. */
    bool (*ready)(void *ctx, unsigned timeout_ms);
    void (*delay_us)(void *ctx, unsigned us);
    void (*reset)(void *ctx);            /* the reset pin */
} sx1262_spi_t;

typedef struct {
    sx1262_spi_t spi;
    uint8_t mux;                         /* 0x0587 as it was */
    bool on;
} sx1262_iq_t;

#define SX1262_IQ_SETTLE_US 6000         /* between tune and on */

/* FSK receive at hz, 150 to 960 MHz. wide: 467 kHz filter, signs at 1 MS/s, for
   sx1262_wide.h; otherwise 117.3 kHz and 250 kS/s, for sx1262_narrow.h. The chip
   is tuned beside hz by the offset the two decoders take out. It has to be up
   already: regulator, DIO2 switch, TCXO, calibration. */
bool sx1262_iq_tune(sx1262_iq_t *s, uint32_t hz, bool wide);
bool sx1262_iq_on(sx1262_iq_t *s);
/* Puts the pins back and reads the register to prove it. When that fails the
   chip is reset and has to be set up again. */
bool sx1262_iq_off(sx1262_iq_t *s);
#endif
