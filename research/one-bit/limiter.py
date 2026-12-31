"""Undoing the limiter: a carrier's level after sx1262_wide.c's method, against a linear receiver.

Float version of sx_wide_block without the photographs. Levels in a 512-point
FFT bin, relative to the noise in the same bin.
"""
import numpy as np

FS = 1_000_000
half = np.array([-6, -7, -5, 1, 9, 13, 11, -1, -18, -29, -25, 0, 34, 59, 52, 7, -59, -107, -99, -22, 95, 188, 187, 60,
                 -156, -351, -389, -168, 321, 969, 1581, 1951])
taps = np.r_[half, half[::-1]] / 8192


def channel(signal, ms, rng, signs):
    n = FS * ms // 1000
    w = rng.standard_normal(n) + 1j * rng.standard_normal(n)
    w = np.fft.ifft(np.fft.fft(w) / np.sqrt(1 + (np.fft.fftfreq(n, 1 / FS) / 233.5e3) ** 8))
    x = w / np.sqrt(np.mean(abs(w) ** 2)) + signal * np.exp(2j * np.pi * 62500 * np.arange(n) / FS)
    scale = 2
    if signs:
        x, scale = np.sign(x.real) + 1j * np.sign(x.imag), 2 * 4 / np.pi
    y = x[::2] + x[1::2]
    return np.convolve(y * np.exp(-2j * np.pi * 62500 * np.arange(len(y)) / 5e5), taps, "same")[::4] / scale


def rebuild(z, glide=True):
    share = np.convolve(abs(z) ** 2, np.ones(8) / 8, "same")
    snr = np.clip(np.maximum(share - .25, 0) / np.maximum(1 - share, .01), 0, 100)
    want, gain = np.sqrt(1 + snr), np.empty(len(z))
    if not glide:
        return z * want
    now = want[0]
    for i, w in enumerate(want):
        now = w if w > now * (2 if now < 1.25 else 4) or 4 * w < now else now + (w - now) / 32
        gain[i] = now
    return z * gain


def spectrum(z, n=512):
    w = np.hanning(n)
    return np.mean([abs(np.fft.fftshift(np.fft.fft(z[i:i + n] * w))) ** 2 for i in range(0, len(z) - n, n)], 0) / w.sum() ** 2


def run(snr_db, seed=1, ms=200):
    """Carrier 5 kHz off the middle, SNR in the 467 kHz filter: its height in dB, linear, signs, rebuilt."""
    n = FS * ms // 1000
    s = 10 ** (snr_db / 20) * np.exp(2j * np.pi * 5000 * np.arange(n) / FS)
    linear = channel(s, ms, np.random.default_rng(seed), False)
    signs = channel(s, ms, np.random.default_rng(seed), True)
    return [10 * np.log10(spectrum(z).max()) for z in (linear, signs, rebuild(signs))]


if __name__ == "__main__":
    print("Carrier's line, dB. SNR is in the whole 467 kHz filter")
    print("   SNR   linear   signs   rebuilt")
    for snr in range(-15, 28, 3):
        print(f"  {snr:4d}   {run(snr)[0]:6.1f}  {run(snr)[1]:6.1f}    {run(snr)[2]:6.1f}")
    n = FS // 5
    z = channel(10 ** (15 / 20) * np.exp(2j * np.pi * 5000 * np.arange(n) / FS), 200, np.random.default_rng(1), True)
    f = (np.arange(512) - 256) * 125000 / 512
    print("Noise 1 to 7 kHz beside a carrier 15 dB over the filter's noise, against 15 to 40 kHz away")
    for name, glide in (("gain follows every 64 us", False), ("gain glides", True)):
        p = 10 * np.log10(spectrum(rebuild(z, glide)))
        near, far = (abs(f - 5000) > 1000) & (abs(f - 5000) < 7000), (abs(f - 5000) > 15000) & (abs(f - 5000) < 40000)
        print(f"  {name:25} {p[near].mean() - p[far].mean():+5.1f} dB")
