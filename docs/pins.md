# Pins

[Guides](README.md) / Pins

**The low nibble of register `0x0587` selects the signals routed to MISO and BUSY. Only `4` outputs I/Q on these two pins.**

Both pins were captured at up to 80 MS/s in continuous FSK receive, 0.8 ms per capture.

| Low nibble | MISO | BUSY |
| --- | --- | --- |
| `0`, `1`, `C` to `F` | Static | Static |
| `2`, `3`, `6`, `8`, `A`, `B` | Static | 32 MHz clock |
| `4` | **I/Q sign bits** | 16 MHz clock, high for I |
| `5` | Static | 16 MHz clock |
| `7` | 32 MHz clock | Sparse pulses, 1.3 % duty cycle |
| `9` | 35.63 MHz clock, the same at 300, 480 and 868 MHz | 32 MHz clock |

[Jefferson Pimenta](https://github.com/jeffersonpimenta/sx1262-re) published `4` and `7`. Value `7` routes the ADC bitstream to DIO1, which sits behind an I/O expander on our board and could not be captured.

## Notes

- Keep bits 6 and 7 set. On our board, clearing them disables the antenna switch (DIO2) or the TCXO supply (DIO3).
- The clock outputs carry no data. Their duty cycle varies by less than 1 % over 0.8 ms.
- The BUSY pulses at `7` align mostly to every second clock, which suggests data of unknown content. A LoRa chirp at -30 dBm did not change them.
- `0x0586` and the high nibble of `0x0581` have no effect on either pin. Bit 0 of `0x0581` forces BUSY high.
- Untested: `0x0680`, and captures longer than 0.8 ms.

Next: [Registers](registers.md) · [Raw I/Q](iq.md)
