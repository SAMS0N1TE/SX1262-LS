"""Shared by the three simulations: a filter, noise behind it, and the sign the SX1262 leaves."""
import numpy as np

FS = 1_000_000


def fir(n, cut, fs=FS):
    t = np.arange(n) - (n - 1) / 2
    h = np.sinc(2 * cut / fs * t) * np.hamming(n)
    return h / h.sum()


def convolve(x, h):
    n = 1 << int(np.ceil(np.log2(len(x) + len(h))))
    return np.fft.ifft(np.fft.fft(x, n) * np.fft.fft(h, n))[len(h) // 2:len(h) // 2 + len(x)]


def noise(rng, n, bandwidth):
    """Complex noise of power 1 behind a filter of that width."""
    x = convolve(rng.normal(size=n) + 1j * rng.normal(size=n), fir(255, bandwidth / 2))
    return x / np.sqrt(np.mean(abs(x) ** 2))


def sign(x):
    return np.sign(x.real) + 1j * np.sign(x.imag)


def shift(x, hz, fs=FS):
    return x * np.exp(2j * np.pi * hz / fs * np.arange(len(x)))
