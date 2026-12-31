"""How much of a signal's level survives in the signs, and what AM made from them sounds like."""
import numpy as np
from onebit import FS, convolve, fir, noise, shift, sign

rng = np.random.default_rng(5)
n = FS // 2
t = np.arange(n) / FS


def sinad(audio):
    """1 kHz tone against everything else, dB."""
    a, tt = audio[20000:-20000].real, t[20000:-20000]
    a = a - a.mean()
    basis = np.stack([np.cos(2 * np.pi * 1000 * tt), np.sin(2 * np.pi * 1000 * tt)], 1)
    tone = basis @ np.linalg.lstsq(basis, a, rcond=None)[0]
    return 10 * np.log10(np.mean(tone ** 2) / np.mean((a - tone) ** 2))


print("AM, 60 % 1 kHz tone, 8 kHz channel: audio SINAD in dB")
channel = fir(1501, 4000)
for bandwidth in (117300, 467000):
    for snr in (10, 15, 20, 25, 30, 40):
        power = 10 ** (snr / 10) * 8000 / bandwidth
        x = np.sqrt(power / 1.18) * (1 + .6 * np.cos(2 * np.pi * 1000 * t)) * np.exp(2j * np.pi * 3700 * t) + noise(rng, n, bandwidth)
        linear, signs = (sinad(abs(convolve(shift(y, -3700), channel))) for y in (x, sign(x)))
        print(f"  filter {bandwidth / 1e3:5.0f} kHz  SNR {snr:2d} dB   linear {linear:5.1f}   signs {signs:5.1f}")

print("Level in a 12.5 kHz channel, 467 kHz filter, against the 0 dB case")
channel, base = fir(1501, 6250), None
for snr in (0, 5, 10, 15, 20, 25, 30, 40):
    x = np.sqrt(10 ** (snr / 10) * 12500 / 467000) * np.exp(2j * np.pi * 3700 * t) + noise(rng, n, 467000)
    level = 10 * np.log10(np.mean(abs(convolve(shift(sign(x), -3700), channel)[3000:-3000]) ** 2))
    base = level if base is None else base
    print(f"  true {snr:2d} dB   signs {level - base:5.1f} dB")
