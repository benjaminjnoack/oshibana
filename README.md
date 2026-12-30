<p align="center"><img src="images/oshibana.svg" alt="A framed oshibana of smiling pressed flowers (a daisy, cosmos, a pansy and a poppy tied with a pink ribbon) on an easel in a meadow, beside a little flower press" width="100%"></p>

# oshibana

An effect for the Daisy
[Seed3](https://daisy.audio/products/seed3) in the
[Seed3 Pedal dev kit](https://daisy.audio/products/seed3-development-kit-pedal) on flowerbox, started from flowerbox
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
mix with dry → level → limiter.

## Controls

| Control | Function |
|---------|----------|
| Knob 1 (VR1) | Level while the effect is on: silent fully down, as loud as bypass for normal playing at noon, +12 dB fully up. The output is clean up to 1.0 V peak and limited to 1.5 V. It works as soon as the pedal starts |
| Knob 2 (VR2) | Mix: fully down = dry, fully clockwise = compressed only (parallel compression in between). Linear: the compressor only scales the signal, so the mix doesn't dip |
| Knob 3 (VR3) | Sustain: threshold from -16 dBFS (fully down: only hard pick attacks are compressed, by a few dB) to -50 dBFS (fully clockwise: 24 dB below normal playing), linear in dB. Normal playing (150 mV peak at J2) is about -26 dBFS |
| Knob 4 (VR4) | Attack: 0.3 ms to 50 ms, log. Slower lets the pick attack through |
| Knob 5 (VR5) | Release: 40 ms to 1.5 s, log |
| Knob 6 (VR6) | Tone: low-pass on the compressed signal, 1.5 kHz (dark) to 16 kHz (open), log |
| Toggle SW1 (3-position) | Ratio: 2:1 (lever towards the USB-C ports) / 4:1 (centre) / 10:1 (away from them) |
| Button SW5 | Detector high-pass on/off (120 Hz, 2nd order, on the detector only), so the low strings don't pump the compressor. Off after reset; each press toggles |
| Footswitch FSW1 | Each press switches the effect on or off |
| Toggle SW3 | Moving it switches the effect on (lever away from the USB-C ports) or to bypass (towards them), whatever FSW1 did before. Its position decides at power-up |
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
| `set fx on\|off` | Effect on / bypass (FSW1's and SW3's job in local mode) |
| `set ratio 2\|4\|10` | Ratio (SW1's job in local mode) |
| `set schpf on\|off` | Detector high-pass on or off (SW5's job in local mode) |

```sh
.venv/bin/python flowerbox/tools/bench/pedal_remote.py get
```

## Download

The latest version, ready to flash:
**[oshibana releases](https://github.com/benjaminjnoack/oshibana/releases/latest)** (the file ending in
`-seed3-pedal.bin`). No toolchain needed.

1. **Disconnect or switch off the amp:** flashing and restarting can send
   loud bursts to the output.
2. The Seed3 needs the Daisy Bootloader v6.4 in its "external" version, which
   takes programs over the kit's own USB-C port (J7). If yours is missing:
   [Install it once](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/flashing.md#install-it-once).
3. Connect J7 to the computer. Press and release RESET, then tap BOOT while
   the Seed3's USER LED pulses.
4. With [dfu-util](https://dfu-util.sourceforge.net/):

```sh
dfu-util -a 0 -s 0x90040000:leave -d ,0483:df11 -D oshibana-v1.1.0-seed3-pedal.bin
```

"File downloaded successfully" is what counts; an error after it is normal.
`id` over the remote control reports the version. What changed in each one:
[CHANGELOG.md](CHANGELOG.md).

## Build and flash

```sh
git clone --recurse-submodules <this repository>   # or, in a clone:
flowerbox/tools/setup.sh   # once: submodules, libDaisy + DaisySP, bench venv
make
make flash                 # over J7, no buttons
make test                  # the same, then the bench tests
```

The pedal runs from SRAM under the Daisy Bootloader. If `make flash` can't
reach it (another firmware, or a crash), press and release RESET, tap BOOT
while the Seed3's USER LED pulses, and run it again. The bootloader adds about 2 s before the pedal starts. To run from
internal flash instead, which **replaces the Daisy Bootloader**, use
`make APP_TYPE=BOOT_NONE` and `make APP_TYPE=BOOT_NONE program-dfu` after
BOOT + RESET on the Seed3's own USB-C.

See [flowerbox/docs/flashing.md](flowerbox/docs/flashing.md). To move to a
newer flowerbox: `flowerbox/tools/update.sh`.

`make test` needs the bench setup and SW2 on remote
([flowerbox/docs/testing.md](flowerbox/docs/testing.md)) and takes about a
minute. Besides the tests every pedal shares, it checks the compression
curve and loudness at each ratio, attack and release times, mix, the level
knob and its limit, tone, the detector high-pass, the noise and the CPU load.

## Layout

| Path | What |
|------|------|
| `effect.cpp` | Knob names, the `ratio` and `schpf` settings, the chain, LED2 in `UpdateUi` |
| `comp.cpp`, `comp.h` | The compressor and the tone low-pass |
| `Makefile` | `TARGET`, the extra source; includes `flowerbox/pedal.mk` |
| `flowerbox/` | flowerbox, pinned |
| `tests/` | Bench tests of the effect, run by `make test` |
| `CHANGELOG.md` | What changed in each version |
| `STATUS.md` | The dated log of what was tried on hardware |
| `bench/` | This pedal's captures and `MANIFEST.md` |

## Status

What was tried on hardware and what happened, dated: [STATUS.md](STATUS.md).

## License

MIT: [LICENSE](LICENSE). [flowerbox](https://github.com/benjaminjnoack/flowerbox/blob/main/LICENSE) is MIT too. The
libraries it brings keep their own licenses: libDaisy and DaisySP are MIT,
and libDaisy includes ST and Arm code under their own terms.
The firmware uses no modules from DaisySP's LGPL part.
