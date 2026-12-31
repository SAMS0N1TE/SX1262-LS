/* Enables and disables the SX1262's one-bit I/Q output over SPI, using the
   undocumented register 0x0587 found by Jefferson Pimenta
   (https://github.com/jeffersonpimenta/sx1262-re). Receive only.

   While enabled, BUSY is a 16 MHz clock and MISO carries the sign bit of I
   (clock high) and Q (clock low), so SPI reads and BUSY polling do not work
   until sx1262_iq_off. */
#ifndef SX1262_IQ_H
#define SX1262_IQ_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    void *ctx;
    /* One transaction under chip select. rx may be NULL. We use 2 MHz for 0x0587. */
    bool (*transfer)(void *ctx, const uint8_t *tx, uint8_t *rx, size_t len);
    /* Waits for BUSY low; false after timeout_ms. */
    bool (*ready)(void *ctx, unsigned timeout_ms);
    void (*delay_us)(void *ctx, unsigned us);
    void (*reset)(void *ctx);            /* pulses NRESET */
} sx1262_spi_t;

typedef struct {
    sx1262_spi_t spi;
    uint8_t mux;                         /* saved value of 0x0587 */
    bool on;
} sx1262_iq_t;

#define SX1262_IQ_SETTLE_US 6000         /* between tune and on */

/* Starts FSK receive at hz, 150 to 960 MHz. wide selects the 467 kHz filter and
   1 MS/s for sx1262_wide.h, otherwise 117.3 kHz and 250 kS/s for
   sx1262_narrow.h. The tuning includes the offset the decoders mix out. The
   regulator, DIO2 switch, TCXO and calibration must be set up beforehand. */
bool sx1262_iq_tune(sx1262_iq_t *s, uint32_t hz, bool wide);
bool sx1262_iq_on(sx1262_iq_t *s);
/* Restores the pins and verifies the register. If that fails the chip is reset
   and has to be configured again. */
bool sx1262_iq_off(sx1262_iq_t *s);
#endif
