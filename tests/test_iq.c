/* sx1262_iq.c against a chip made of its register 0x0587. */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "check.h"
#include "sx1262_iq.h"

static uint8_t log_bytes[256], reg;
static unsigned logged, resets, busy_waits_while_on;
static bool stuck;
static bool transfer(void *ctx, const uint8_t *tx, uint8_t *rx, size_t len)
{
    (void)ctx;
    memcpy(log_bytes + logged, tx, len); logged += (unsigned)len;
    if (tx[0] == 0x0D && !(stuck && tx[3] != 0xE4)) { CHECK(tx[1] == 0x05 && tx[2] == 0x87); reg = tx[3]; }
    if (tx[0] == 0x1D && rx) rx[4] = reg;
    return true;
}
static bool ready(void *ctx, unsigned ms) { (void)ctx; (void)ms; if ((reg & 0x0F) == 4) busy_waits_while_on++; return true; }
static void delay_us(void *ctx, unsigned us) { (void)ctx; (void)us; }
static void reset(void *ctx) { (void)ctx; resets++; reg = 0xE1; }

int main(void)
{
    sx1262_iq_t s = { .spi = { NULL, transfer, ready, delay_us, reset } };
    reg = 0xE1;
    CHECK(!sx1262_iq_tune(&s, 149999999, true) && !sx1262_iq_tune(&s, 960000001, false));
    CHECK(sx1262_iq_tune(&s, 433920000, true));
    /* 433.8575 MHz, the wide filter, receive without end. */
    static const uint8_t want[] = { 0x80, 0, 0x8A, 0, 0x86, 0x1B, 0x1D, 0xB8, 0x51, 0x8B, 0x03, 0x41, 0x55, 0, 0x09, 0, 0x09, 0xD5,
                                    0x8C, 0, 32, 0, 32, 0, 0, 16, 1, 0, 0x02, 0xFF, 0xFF, 0x82, 0xFF, 0xFF, 0xFF };
    CHECK(logged == sizeof want && !memcmp(log_bytes, want, sizeof want));
    CHECK(sx1262_iq_on(&s) && reg == 0xE4);
    CHECK(!sx1262_iq_tune(&s, 433920000, true));     /* BUSY is a clock now */
    CHECK(sx1262_iq_off(&s) && reg == 0xE1 && !resets && !busy_waits_while_on);
    /* A chip that does not give the pins back is reset. */
    CHECK(sx1262_iq_on(&s));
    stuck = true;
    CHECK(!sx1262_iq_off(&s) && resets == 1);
    puts("iq: ok");
    return 0;
}
