/* See sx1262_iq.h. */
#include "sx1262_iq.h"
#include "sx1262_narrow.h"
#include "sx1262_wide.h"

enum { SET_RX = 0x82, SET_STANDBY = 0x80, SET_PACKET_TYPE = 0x8A, SET_RF_FREQUENCY = 0x86, SET_MODULATION = 0x8B,
       SET_PACKET = 0x8C, CLEAR_IRQ = 0x02, WRITE_REGISTER = 0x0D, READ_REGISTER = 0x1D };
enum { FILTER_467K = 0x09, FILTER_117K = 0x0B, SIGNS_ON_PINS = 0xE4 };

static bool send(sx1262_iq_t *s, const uint8_t *tx, size_t len)
{
    return s->spi.ready(s->spi.ctx, 20) && s->spi.transfer(s->spi.ctx, tx, NULL, len);
}

bool sx1262_iq_tune(sx1262_iq_t *s, uint32_t hz, bool wide)
{
    if (s->on || hz < 150000000u || hz > 960000000u) return false;
    const uint32_t tune = (uint32_t)((int64_t)hz + (wide ? SX_WIDE_OFFSET : SX_NARROW_OFFSET));
    const uint32_t steps = (uint32_t)(((uint64_t)tune << 25) / 32000000u);
    const uint8_t standby[] = { SET_STANDBY, 0 }, gfsk[] = { SET_PACKET_TYPE, 0 };
    const uint8_t freq[] = { SET_RF_FREQUENCY, (uint8_t)(steps >> 24), (uint8_t)(steps >> 16), (uint8_t)(steps >> 8), (uint8_t)steps };
    /* Only the filter bandwidth affects the I/Q output. */
    const uint8_t modulation[] = { SET_MODULATION, 0x03, 0x41, 0x55, 0, wide ? FILTER_467K : FILTER_117K, 0, 0x09, 0xD5 };
    const uint8_t packet[] = { SET_PACKET, 0, 32, 0, 32, 0, 0, 16, 1, 0 };
    const uint8_t clear[] = { CLEAR_IRQ, 0xFF, 0xFF }, rx[] = { SET_RX, 0xFF, 0xFF, 0xFF };
    return send(s, standby, sizeof standby) && send(s, gfsk, sizeof gfsk) && send(s, freq, sizeof freq) &&
           send(s, modulation, sizeof modulation) && send(s, packet, sizeof packet) && send(s, clear, sizeof clear) &&
           send(s, rx, sizeof rx);
}

/* Must not poll BUSY: it may be carrying the clock. */
static bool mux(sx1262_iq_t *s, uint8_t value)
{
    const uint8_t tx[] = { WRITE_REGISTER, 0x05, 0x87, value };
    const bool sent = s->spi.transfer(s->spi.ctx, tx, NULL, sizeof tx);
    s->spi.delay_us(s->spi.ctx, 60);
    return sent;
}

static bool read_mux(sx1262_iq_t *s, uint8_t *value)
{
    const uint8_t tx[] = { READ_REGISTER, 0x05, 0x87, 0, 0 };
    uint8_t rx[sizeof tx] = { 0 };
    if (!s->spi.ready(s->spi.ctx, 20) || !s->spi.transfer(s->spi.ctx, tx, rx, sizeof tx)) return false;
    *value = rx[4];
    return true;
}

bool sx1262_iq_off(sx1262_iq_t *s)
{
    uint8_t now = 0;
    const bool sent = mux(s, s->mux);
    s->on = false;
    if (sent && read_mux(s, &now) && now == s->mux) return true;
    s->spi.reset(s->spi.ctx);
    return false;
}

bool sx1262_iq_on(sx1262_iq_t *s)
{
    if (s->on || !read_mux(s, &s->mux) || !s->spi.ready(s->spi.ctx, 20)) return false;
    if (!mux(s, SIGNS_ON_PINS)) { (void)sx1262_iq_off(s); return false; }
    s->on = true;
    return true;
}
