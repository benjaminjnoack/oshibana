# oshibana

A Daisy Seed3 Pedal dev kit effect on flowerbox, started from flowerbox
e25f59d on 2026-12-16. A mono guitar compressor: sustain (threshold),
ratio on SW1, attack, release, parallel mix and tone, with a gain-reduction
meter on LED2. Its controls follow daisy-driver's and verb-garden's where
they can.

The compressor is feed-forward with a 6 dB soft knee and a smooth peak
detector (`comp.cpp`, after Giannoulis, Massberg and Reiss, JAES 2012),
not DaisySP's LGPL `Compressor`. The auto makeup is half the reduction a
note at a reference level gets, so sustain and ratio keep the loudness
roughly even.

Chain: guitar → compressor (its detector optionally high-passed) → tone →
mix with dry → trim.

## Controls

| Control | Function |
|---------|----------|
| Knob 1 (VR1) | Level trim while the effect is on: -12 dB to +12 dB. Only while the trim is on (SW4); otherwise 0 dB. As daisy-driver |
| Button SW4 | Trim on/off: off after reset (0 dB, VR1 ignored); each press toggles. Set VR1 near noon before turning it on |
| Knob 2 (VR2) | Mix: fully down = dry, fully clockwise = compressed only (parallel compression in between). Linear: the compressor only scales the signal, so the mix doesn't dip |
| Knob 3 (VR3) | Sustain: threshold from 0 dBFS (fully down, barely compressing) to -50 dBFS (fully clockwise), linear in dB. Range to be calibrated on the bench |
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
