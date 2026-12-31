"""Bit error rate of FSK from one-bit I/Q, two simultaneous AIS channels, and AM from RSSI."""
import numpy as np
from onebit import FS, convolve, fir, noise, shift, sign

rng = np.random.default_rng(9)


def fsk(bits, baud, deviation, gauss=0):
    spb = FS / baud
    f = (2. * bits - 1)[(np.arange(int(len(bits) * spb)) / spb).astype(int)]
    if gauss:
        f = convolve(f, fir(301, gauss * baud)).real
    return np.exp(2j * np.pi * np.cumsum(f) * deviation / FS)


def errors(x, offset, bits, baud, channel):
    """Share of wrong bits after a channel filter, a discriminator and most of a bit summed."""
    y, spb = convolve(shift(x, -offset), channel), FS / baud
    d = np.angle(y[1:] * np.conj(y[:-1]))
    d = convolve(d, np.ones(int(spb * .8)) / int(spb * .8)).real
    at = ((np.arange(len(bits)) + .5) * spb).astype(int)[20:-20]
    return 100 * np.mean((d[at] > 0) != (bits[20:-20] > 0))


def sweep(name, baud, deviation, gauss, width, snrs, count):
    filters = (58600, 117300, 467000)
    print(name)
    channel = fir(1001, width / 2)
    for snr in snrs:
        row = []
        for bandwidth in filters:
            bits = rng.integers(0, 2, count)
            x = shift(fsk(bits, baud, deviation, gauss), 15625) * np.sqrt(10 ** (snr / 10) * width / bandwidth)
            x = x + noise(rng, len(x), bandwidth)
            row.append((errors(x, 15625, bits, baud, channel), errors(sign(x), 15625, bits, baud, channel)))
        print(f"  SNR {snr:2d} dB   linear {row[0][0]:5.2f} %   one-bit " +
              "   ".join(f"{b / 1e3:.0f} kHz {r[1]:5.2f} %" for b, r in zip(filters, row)))


sweep("POCSAG 1200, bit errors", 1200, 4500, 0, 12500, (4, 6, 8, 10), 2400)
sweep("AIS 9600 GMSK, bit errors", 9600, 2400, .4, 14000, (8, 10, 12, 14), 12000)

print("Both AIS channels at once behind the 117 kHz filter, bit errors of the weaker ship")
channel = fir(1001, 7000)
for apart in (0, 3, 6, 10, 20):
    strong, weak = rng.integers(0, 2, 9600), rng.integers(0, 2, 9600)
    a, b = fsk(strong, 9600, 2400, .4), fsk(weak, 9600, 2400, .4)
    x = np.sqrt(10 ** 2.5 * 14000 / 117300) * (10 ** (apart / 20) * shift(a, -25000) + shift(b, 25000)) + noise(rng, len(a), 117300)
    print(f"  {apart:2d} dB weaker   linear {errors(x, 25000, weak, 9600, channel):5.2f} %   one-bit {errors(sign(x), 25000, weak, 9600, channel):5.2f} %"
          f"   stronger signal, one-bit {errors(sign(x), -25000, strong, 9600, channel):5.2f} %")

print("AM from power readings (0x08BE): 9.7 kHz filter, 32 k readings/s, 1 kHz tone 60 %, audio SINAD in dB")
t = np.arange(FS) / FS
for snr in (10, 20, 30, 40):
    x = (1 + .6 * np.cos(2 * np.pi * 1000 * t)) * np.sqrt(10 ** (snr / 10) / 1.18) * np.exp(2j * np.pi * 700 * t) + noise(rng, FS, 9700)
    reading = 10 * np.log10(abs(x[::31]) ** 2 + 1e-9)
    out = []
    for v in (reading, np.round(reading * 2) / 2):
        e = 10 ** (v / 20)
        e, tt = convolve(e - e.mean(), fir(101, 3000, FS / 31)).real[200:-200], t[::31][200:-200]
        basis = np.stack([np.cos(2 * np.pi * 1000 * tt), np.sin(2 * np.pi * 1000 * tt)], 1)
        tone = basis @ np.linalg.lstsq(basis, e, rcond=None)[0]
        out.append(10 * np.log10(np.mean(tone ** 2) / np.mean((e - tone) ** 2)))
    print(f"  SNR {snr} dB   exact {out[0]:5.1f}   0.5 dB steps {out[1]:5.1f}")
