# Pins

[Guides](README.md) / Pins

**The low half of register `0x0587` picks what MISO and BUSY carry. Only `4` gave I/Q on these two pins.**

Both pins sampled at up to 80 MS/s in continuous FSK receive, 0.8 ms at a time.

| Low half | MISO | BUSY |
| --- | --- | --- |
| `0`, `1`, `C` to `F` | Still | Still |
| `2`, `3`, `6`, `8`, `A`, `B` | Still | 32 MHz clock |
| `4` | **Signs of I and Q** | 16 MHz clock, high for I |
| `5` | Still | 16 MHz clock |
| `7` | 32 MHz clock | Rare pulses, high 1.3 % of the time |
| `9` | 35.63 MHz clock, the same at 300, 480 and 868 MHz | 32 MHz clock |

`4` and `7` were published by [Jefferson Pimenta](https://github.com/jeffersonpimenta/sx1262-re). With `7` the converter bits come out on DIO1. DIO1 sits behind an I/O expander on our board, so we could not capture it.

## Notes

- Keep bits 6 and 7 set. On our board clearing them takes the antenna switch (DIO2) or the oscillator supply (DIO3) away.
- The clocks carry no data: their level varies by under 1 % over 0.8 ms.
- The BUSY pulses at `7` keep mostly to every second tick, so they look like data. We could not say of what. A LoRa chirp at -30 dBm did not show in them.
- `0x0586` and the high half of `0x0581` change nothing on the two pins. Bit 0 of `0x0581` holds BUSY high.
- Not tried: `0x0680`, and captures longer than 0.8 ms.

Next: [Registers](registers.md) · [Raw I/Q](iq.md)
