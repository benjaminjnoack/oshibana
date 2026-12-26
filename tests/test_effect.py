"""Bench tests of the compressor (README.md "Controls"), run by `make test`
after the tests every pedal shares: flowerbox/docs/testing.md.

Gains are relative to bypass, measured in the same test, so they don't
depend on the leads. What to expect is worked out here from the design in
effect.cpp and comp.cpp, not copied from a measurement.

Limits: in five runs on 2026-12-25 gains stayed within 0.15 dB of the
design and moved by at most 0.07 dB; attack and release were within 5% of
it, noise moved by up to 0.4 dB."""

import math
import time

import numpy as np
import pytest

from pedal_test import BYPASS_THD_PCT

FS = 48000.0
# 150 mV peak at J2, normal playing, reads -25.9 dBFS at the detector
# (STATUS.md, 2026-12-16).
NORMAL_V, NORMAL_DBFS = 0.15, -25.9


# --------------------------------------------------- the design, in Python

def threshold(sustain):
    return -16.0 - 34.0 * sustain  # effect.cpp, kMaxThreshDb, kMinThreshDb


def reduction(level_db, thresh_db, ratio):
    """Gain computer with a 6 dB soft knee (comp.cpp, StaticReduction)."""
    over, slope = level_db - thresh_db, 1 - 1 / ratio
    if over <= -3:
        return 0.0
    return slope * over if over >= 3 else slope * (over + 3) ** 2 / 12


def steady_gain(volts, sustain, ratio, key_db=0.0):
    """Gain in dB for a steady tone; key_db: the detector filter's gain."""
    level = NORMAL_DBFS + 20 * math.log10(volts / NORMAL_V) + key_db
    t = threshold(sustain)
    return reduction(-26.0, t, ratio) - reduction(level, t, ratio)  # kRefDb


def tone_db(freqs, knob):
    """One-pole low-pass, 1.5 to 16 kHz (comp.cpp, OnePoleLp)."""
    a = 1 - math.exp(-2 * math.pi * 1500 * (16 / 1.5) ** knob / FS)
    z = np.exp(-2j * np.pi * freqs / FS)
    return 20 * np.log10(np.abs(a / (1 - (1 - a) * z)))


# ------------------------------------------------------------------- tests

@pytest.fixture
def settled(pedal, bench):
    """bench.tone(), but first lets go of the reduction that a louder tone,
    or the click of W1 starting, has left: the release is at 40 ms while
    the tone starts. At its normal 245 ms the gain would still be off by up
    to 0.7 dB after half a second. For levels that rise, bench.tone() does."""
    def _settled(freq=1000.0, amp=NORMAL_V, fs=None):
        release = pedal.value("release")
        pedal.set("release", 0.0)
        bench.tone(freq, amp, settle=0.4, fs=fs)
        pedal.set("release", release)
        return bench.tone(freq, amp, settle=0.3, fs=fs)
    return _settled


BYPASS_DB = []


@pytest.fixture
def bypass_db(pedal, bench):
    """The gain in bypass, the reference for the effect's. Measured once
    a run: it moves by less than 0.01 dB."""
    if not BYPASS_DB:
        pedal.set("fx", "off")
        BYPASS_DB.append(bench.tone()["gain_db"])
        pedal.set("fx", "on")
    return BYPASS_DB[0]


@pytest.mark.parametrize("ratio", ["2", "4", "10"])
@pytest.mark.parametrize("sustain", [0.0, 0.5, 1.0])
def test_static_curve(pedal, bench, settled, check, bypass_db, ratio, sustain):
    """Quiet notes come up, loud ones go down by the ratio, and normal
    playing stays as loud as bypass at every sustain and ratio."""
    pedal.set("ratio", ratio)
    pedal.set("sustain", sustain)
    for volts, tone in ((0.02, settled), (0.15, bench.tone), (0.7, bench.tone)):
        r = tone(amp=volts)
        want = steady_gain(volts, sustain, float(ratio))
        check(f"gain_db_{volts * 1000:.0f}mv", r["gain_db"] - bypass_db, want - 0.25, want + 0.25)
        if volts == NORMAL_V:
            check("thd_pct", r["thd"] * 100, *BYPASS_THD_PCT)


def test_soft_knee(pedal, settled, check, bypass_db):
    """A note right at the threshold is already held down a little: 0.7 dB
    at 10:1, where a hard knee gives none. The levels of test_static_curve
    all lie outside the knee."""
    pedal.set("ratio", "10")
    volts = NORMAL_V * 10 ** ((threshold(0.5) - NORMAL_DBFS) / 20)
    want = steady_gain(volts, 0.5, 10)
    got = settled(amp=volts)["gain_db"] - bypass_db
    check("gain_db", got, want - 0.25, want + 0.25)


@pytest.mark.parametrize("mix", [0.0, 0.5])
def test_mix(pedal, settled, check, bypass_db, mix):
    """Dry and compressed add in phase: no dip in between."""
    pedal.set("sustain", 1.0)
    pedal.set("ratio", "10")
    pedal.set("mix", mix)
    wet = 10 ** (steady_gain(0.02, 1.0, 10) / 20)
    want = 20 * math.log10(1 - mix + mix * wet)
    got = settled(amp=0.02)["gain_db"] - bypass_db
    check("gain_db", got, want - 0.25, want + 0.25)


@pytest.mark.parametrize("level,want,thd", [
    (0.25, -12.04, 0.6), (0.5, 0.0, 0.15), (1.0, 12.04, 0.15)])
def test_level_knob(pedal, settled, check, bypass_db, level, want, thd):
    """The level knob follows its square law, 0 dB at noon, and at full
    level normal playing (0.6 V) is still below the limiter. At 0.25 the
    tone is only 38 mV, where bypass itself reads 0.39-0.42 % THD
    (daisy-driver, 2026-12-26), hence the wider limit."""
    pedal.set("sustain", 0.0)
    pedal.set("level", level)
    r = settled()
    check("gain_db", r["gain_db"] - bypass_db, want - 0.1, want + 0.1)
    check("thd_pct", r["thd"] * 100, 0, thd)


def test_level_down_is_silent(pedal, bench, check):
    pedal.set("sustain", 1.0)
    pedal.set("level", 0.0)
    check("rms_v", bench.tone()["rms_ac"], 0, 0.002)


@pytest.mark.parametrize("mix", [0.0, 1.0])
def test_level_is_limited(pedal, bench, check, mix):
    """A 1.3 V input with the level full up, dry and compressed: the limiter
    flattens the output at 1.5 V (1.53 at J3 with the leads' +0.2 dB), so its
    rms can't pass that. The peak can: the codec's filter overshoots sharp
    edges, on daisy-driver to 0.84 V from a 0.6 V limit (2026-12-26)."""
    pedal.set("sustain", 0.0)
    pedal.set("ratio", "2")
    pedal.set("mix", mix)
    pedal.set("level", 1.0)
    r = bench.tone(amp=1.3)
    check("peak_v", max(abs(r["pk_pos"]), abs(r["pk_neg"])), 1.0, 2.3)
    check("rms_v", r["rms_ac"], 0.7, 1.57)


@pytest.mark.parametrize("knob", [0.0, 0.5, 1.0])
def test_tone(pedal, bench, check, knob):
    """The tone knob's low-pass, 24 Hz-20 kHz, with nothing compressed."""
    pedal.set("sustain", 0.0)
    pedal.set("tone", knob)
    freqs, db = bench.response()
    check("worst_error_db", np.max(np.abs(db - tone_db(freqs, knob))), 0, 0.3)


def test_detector_highpass(pedal, bench, check, settled):
    """The low E string is compressed less with it on; 1 kHz isn't."""
    pedal.set("sustain", 0.6)
    pedal.set("ratio", "10")
    for freq, fs in ((82.0, 10000), (1000.0, None)):
        pedal.set("fx", "off")
        dry = bench.tone(freq, fs=fs)
        pedal.set("fx", "on")
        for state in ("off", "on"):
            pedal.set("schpf", state)
            got = settled(freq, fs=fs)["gain_db"] - dry["gain_db"]
            r2 = (dry["f1"] / 120) ** 2  # second-order Butterworth, 120 Hz
            key = 20 * math.log10(r2 / math.sqrt(1 + r2 ** 2)) if state == "on" else 0.0
            want = steady_gain(0.15, 0.6, 10, key)
            check(f"{state}_{freq:.0f}hz_db", got, want - 0.3, want + 0.3)


def burst(bench, loud=0.5, quiet=0.02, loud_s=0.25):
    """Level at J3 in dB over one period of a 500 Hz tone that steps
    between two levels, from the step up. Returns (level, step down, rate).

    One W1 period (4096 points) is exactly one capture, 0.82 s, so the
    capture can be rotated to start at the step."""
    fs, n = bench.dev.set_rate(10_000.0, 8192)
    k = round(500 * n / fs)
    i = np.arange(4096)
    gate = np.where(i < loud_s * fs / n * 4096, loud, quiet)
    data = gate * np.sin(2 * np.pi * k * i / 4096)
    bench.dev.custom(data / loud, fs / n, loud)
    time.sleep(1)
    x = bench.dev.acquire(n)[0]
    # Shift the tone to 0 Hz and average over one cycle, circularly.
    y = np.fft.fft((x - x.mean()) * np.exp(-2j * np.pi * k * np.arange(n) / n))
    box = np.zeros(n)
    box[:20] = 1 / 20
    level = 20 * np.log10(2 * np.abs(np.fft.ifft(y * np.fft.fft(box))) + 1e-6)
    step = np.roll(level, -20) - level
    level = np.roll(level, -int(np.argmax(step)))
    down = int(np.argmin(np.roll(step, -int(np.argmax(step)))))
    return level, down, fs


def time_constant(y, fs):
    """Seconds, from the best fit of a + b exp(-t / tau) to y."""
    t = np.arange(len(y)) / fs
    best = None
    for tau in np.geomspace(0.001, 1.0, 600):
        m = np.column_stack([np.ones_like(t), np.exp(-t / tau)])
        sol, *_ = np.linalg.lstsq(m, y, rcond=None)
        err = float(np.sum((m @ sol - y) ** 2))
        if best is None or err < best[0]:
            best = (err, tau)
    return best[1]


@pytest.mark.parametrize("knob", [0.5, 1.0])
def test_attack_time(pedal, bench, check, knob):
    """0.3 to 50 ms, logarithmic: after a step up, the reduction in dB
    closes in on its new value with that time constant."""
    pedal.set("release", 0.0)
    pedal.set("attack", knob)
    level, down, fs = burst(bench)
    want = 0.3 * (50 / 0.3) ** knob
    check("attack_ms", 1000 * time_constant(level[25:down - 25], fs), want * 0.8, want * 1.2)


@pytest.mark.parametrize("knob", [0.0, 0.5])
def test_release_time(pedal, bench, check, knob):
    """40 ms to 1.5 s, logarithmic, after a step down below the threshold."""
    pedal.set("attack", 0.0)
    pedal.set("release", knob)
    level, down, fs = burst(bench)
    want = 40 * (1500 / 40) ** knob
    check("release_ms", 1000 * time_constant(level[down + 25:-25], fs), want * 0.8, want * 1.2)


@pytest.mark.parametrize("sustain,ratio,lo,hi", [(0.0, "4", -1, 1), (0.5, "4", 2, 5), (1.0, "10", 15, 21)])
def test_noise_without_input(pedal, bench, check, sustain, ratio, lo, hi):
    """The makeup lifts the noise too: how much, against bypass."""
    pedal.set("sustain", sustain)
    pedal.set("ratio", ratio)
    pedal.set("fx", "off")
    dry = bench.noise()["rms"]
    pedal.set("fx", "on")
    check("noise_vs_bypass_db", 20 * math.log10(bench.noise()["rms"] / dry), lo, hi)


def test_cpu_load(pedal, check):
    time.sleep(2.1)  # a full averaging window
    check("load_pct", float(pedal.cpu()["load"].rstrip("%")), 0, 5.5)
