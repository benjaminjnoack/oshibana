<p align="center"><img src="images/oshibana.svg" alt="A framed oshibana of smiling pressed flowers (a daisy, cosmos, a pansy and a poppy tied with a pink ribbon) on an easel in a meadow, beside a little flower press" width="100%"></p>

# oshibana

A Daisy Seed3 Pedal dev kit effect on flowerbox, started from flowerbox
e25f59d on 2026-12-16. A mono guitar compressor: sustain (threshold),
ratio on SW1, attack, release, parallel mix and tone, with a gain-reduction
meter on LED2. Its controls follow daisy-driver's and verb-garden's where
they can.

The compressor is feed-forward with a 6 dB soft knee and a smooth peak
detector (`comp.cpp`, after Giannoulis, Massberg and Reiss, JAES 2012),
not DaisySP's LGPL `Compressor`. The auto makeup is the whole reduction a
note at normal playing level (150 mV peak at J2) gets, so at that level the
effect is as loud as bypass whatever the sustain and ratio.

Chain: guitar → compressor (its detector optionally high-passed) → tone →
mix with dry → trim.

## Controls

| Control | Function |
|---------|----------|
| Knob 1 (VR1) | Level trim while the effect is on: -12 dB to +12 dB. Only while the trim is on (SW4); otherwise 0 dB. As daisy-driver |
| Button SW4 | Trim on/off: off after reset (0 dB, VR1 ignored); each press toggles. Set VR1 near noon before turning it on |
| Knob 2 (VR2) | Mix: fully down = dry, fully clockwise = compressed only (parallel compression in between). Linear: the compressor only scales the signal, so the mix doesn't dip |
| Knob 3 (VR3) | Sustain: threshold from -16 dBFS (fully down: only hard pick attacks are compressed, by a few dB) to -50 dBFS (fully clockwise: 24 dB below normal playing), linear in dB. Normal playing (150 mV peak at J2) is about -26 dBFS |
| Knob 4 (VR4) | Attack: 0.3 ms to 50 ms, log. Slower lets the pick attack through |
| Knob 5 (VR5) | Release: 40 ms to 1.5 s, log |
| Knob 6 (VR6) | Tone: low-pass on the compressed signal, 1.5 kHz (dark) to 16 kHz (open), log |
| Toggle SW1 (3-position) | Ratio: 2:1 (lever towards the USB-C ports) / 4:1 (centre) / 10:1 (away from them) |
| Button SW5 | Detector high-pass on/off (120 Hz, 2nd order, on the detector only), so the low strings don't pump the compressor. Off after reset; each press toggles |
| Toggle SW3 | Effect on (lever away from the USB-C ports) / bypass |
| Toggle SW2 | Local (lever away from the USB-C ports) / remote (towards them) |
| LED1 (red) | Lit while the effect is on |
| LED2 (RGB) | Gain reduction while the effect is on: off below 1 dB, green to 3 dB, yellow to 10 dB, red above. For 1 s after SW1 moves: the ratio, blue 2:1, green 4:1, red 10:1 (daisy-driver's colours for the same positions). Off in bypass |
| Seed3 user LED (on the module) | Remote-control traffic |

Connections: guitar into IN LEFT (J2); OUT LEFT (J3) and OUT RIGHT (J5).
9 V centre-negative supply on the barrel jack. Seed3's own USB-C for
flashing only.

## Remote control

Over USB serial on the kit's J7, SW2 on remote
([flowerbox/docs/remote-control.md](flowerbox/docs/remote-control.md)).

| Command | Effect |
|---------|--------|
| `id`, `mode`, `get`, `stream <hz>`, `cpu`, `help` | As in flowerbox |
| `set <knob> <0..1>` | `level`, `mix`, `sustain`, `attack`, `release` or `tone` |
| `set fx on\|off` | Effect on / bypass (SW3's job in local mode) |
| `set ratio 2\|4\|10` | Ratio (SW1's job in local mode) |
| `set trim on\|off` | Trim on (VR1 / `level` applies) or off (SW4's job in local mode) |
| `set schpf on\|off` | Detector high-pass on or off (SW5's job in local mode) |

```sh
.venv/bin/python flowerbox/tools/bench/pedal_remote.py get
```

## Build and flash

```sh
git clone --recurse-submodules <this repository>   # or, in a clone:
flowerbox/tools/setup.sh   # once: submodules, libDaisy + DaisySP, bench venv
make
make program-dfu           # after BOOT + RESET, on the Seed3's own USB-C; then RESET
```

See [flowerbox/docs/flashing.md](flowerbox/docs/flashing.md). To move to a
newer flowerbox: `flowerbox/tools/update.sh`.

## Layout

| Path | What |
|------|------|
| `effect.cpp` | Knob names, the `ratio`, `trim` and `schpf` settings, the chain, LED2 in `UpdateUi` |
| `comp.cpp`, `comp.h` | The compressor and the tone low-pass |
| `Makefile` | `TARGET`, the extra source; includes `flowerbox/pedal.mk` |
| `flowerbox/` | flowerbox, pinned |
| `bench/` | This pedal's captures and `MANIFEST.md` |

## Status

- 2026-12-16: started from flowerbox e25f59d (passthrough).
- 2026-12-16: compressor with sustain, ratio (SW1), attack, release, mix,
  tone, detector high-pass (SW5) and the LED2 gain-reduction meter (a8520ce).
  Builds; FLASH 107828 B (82.3%). Static curve and attack/release times
  checked only in a host simulation (commit message a8520ce). Not yet flashed.
  The passthrough (545de3e) was not checked on hardware first either.
  `kRefDb` (-20 dBFS) and the sustain range are estimates until the
  static curve is measured at the 150 mV standard.
- 2026-12-16 20:34, first bench check of bee3392 (flashed over ROM DFU,
  usual `Error 74`, RESET by the user). Standard setup, J7 connected, SW2
  remote. `id` reports `oshibana bee3392`. **CPU** 4.3% of the block on
  average, 4.9% peak (`cpu`). 1 kHz at 150 mV peak:
  [bypass](bench/2026-12-16-2034-j3-bypass-1khz-150mv.png) +0.20 dB;
  [effect on with no compression](bench/2026-12-16-2034-j3-fx-on-sustain0-1khz-150mv.png)
  +0.19 dB, THD 0.09% (the setup's floor). **The ratio curves are right**
  ([static curve at 10:1](bench/2026-12-16-2035-j3-static-t30-r10-1khz-0p7v.png),
  0.02-0.7 V: 0.74 dB out for 7.4 dB in above the knee). They put normal
  playing (150 mV peak at J2) at **-25.9 dBFS** at the detector, not the
  -20 dBFS assumed. **Loudness drops with sustain and differs between
  ratios** ([2:1](bench/2026-12-16-2034-j3-param-sustain-ratio2-1khz-150mv.png),
  [4:1](bench/2026-12-16-2034-j3-param-sustain-ratio4-1khz-150mv.png),
  [10:1](bench/2026-12-16-2034-j3-param-sustain-ratio10-1khz-150mv.png)).
  At full sustain the output was 4.6 / 6.8 / 8.2 dB below bypass. Up to
  sustain 0.2 nothing happens, and at 0.4-0.6 it gets up to 0.8 dB
  louder. The makeup was half the reduction at the wrong reference level.
- 2026-12-16 20:36-20:37, more of bee3392 (same setup). The **tone** sweep
  ([response](bench/2026-12-16-2036-j3-response-tone.png)) behaves like a
  one-pole low-pass. Fully down it gives -1.7 dB at 1 kHz and -10.5 dB at
  5 kHz; fully open, -0.3 dB at 5 kHz and -2.0 dB at 20 kHz. The
  **detector high-pass** works: an 82 Hz tone at 150 mV is compressed like
  1 kHz with it off, and not at all with it on (+0.99 vs +4.63 dB,
  [off](bench/2026-12-16-2037-j3-schpf-off-82hz-150mv-fs10k.png),
  [on](bench/2026-12-16-2037-j3-schpf-on-82hz-150mv-fs10k.png)). At 1 kHz
  it changes nothing (0.04 dB). At 82 Hz, with a 245 ms release, THD is
  0.04-0.07%, so the gain doesn't ripple audibly. The first 82 Hz
  captures read 14-50% THD: that's an artefact of scope.py's default
  100 kHz / 8192-sample capture at low frequencies (the manifest rows say
  so). **CPU** is 4.3% average and 4.6% peak with everything running.
- 2026-12-16 20:42-20:44, bench check of 1f0d0aa (flashed over ROM DFU,
  RESET by the user, standard setup, J7 connected). **Loudness at normal
  playing level no longer depends on sustain or ratio:** at 150 mV peak,
  every sustain from 0 to 1 at 2:1, 4:1 and 10:1 reads +0.09 to +0.19 dB,
  against bypass's +0.20 dB
  ([2:1](bench/2026-12-16-2042-j3-param-sustain-ratio2-1khz-150mv.png),
  [4:1](bench/2026-12-16-2042-j3-param-sustain-ratio4-1khz-150mv.png),
  [10:1](bench/2026-12-16-2042-j3-param-sustain-ratio10-1khz-150mv.png)).
  The first point of each sweep reads up to 0.3 dB low: the compressor
  was still settling from the previous setting, and with a 2 s settle it
  reads +0.19 dB. **Input-level sweeps** (0.02-0.7 V, `j3-levels-*`): at
  sustain 0.5 and 4:1, the 31 dB input range comes out as 15.6 dB, with
  quiet notes lifted 5.4 dB. At sustain 1 and 10:1 it comes out as 3.1 dB,
  with 0.02 V lifted 15.8 dB. **Noise with no input**, 20 Hz-20 kHz, J7
  connected: bypass 214 µV rms, sustain 0.5 at 4:1 312 µV (+3.3 dB),
  sustain 1 at 10:1 1.8 mV (+18.5 dB, the 21.6 dB makeup on the codec's
  noise), 1.5 mV with tone at 0.5 (`j3-noise-*`). Full sustain will hiss
  between notes. **CPU** 4.5% average, 4.6% peak.
