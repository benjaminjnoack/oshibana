# oshibana status

The dated log of what was tried on hardware, oldest first: the firmware
commit, what was tried and what happened, with links to the captures in
[bench/](bench/MANIFEST.md).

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
- 2026-12-25 14:12-14:20: **runs from SRAM under the Daisy Bootloader**
  (v6.4 extdfu-2000ms), now flowerbox's default build. b5ead82 (flowerbox
  c6e3f5d; the effect is unchanged since 1f0d0aa; 108004 bytes, 22% of
  480 KB; 66.6 KB of 128 KB DTCM) flashed over J7 without buttons. `id`
  reports `oshibana b5ead82 ... app=sram`. Standard setup, J7 connected,
  1 kHz, compared with the 2026-12-16 captures from internal flash:
  - bypass +0.20 dB, THD 0.07%; mix 0 with the effect on, the same;
  - input-level sweeps, 0.02-0.7 V, at sustain 0.5 4:1
    ([0.7 V](bench/2026-12-25-1413-j3-levels-s0p5-r4-1khz-0p7v-sram.png)) and sustain 1 10:1
    ([0.7 V](bench/2026-12-25-1413-j3-levels-s1-r10-1khz-0p7v-sram.png)): gain within 0.02 dB
    at all ten points;
  - loudness at 150 mV over sustain, at 2:1
    ([plot](bench/2026-12-25-1414-j3-param-sustain-ratio2-1khz-150mv-sram.png)) and 4:1
    ([plot](bench/2026-12-25-1414-j3-param-sustain-ratio4-1khz-150mv-sram.png)): within 0.01 dB from sustain
    0.4 up. The first points read up to 1.8 dB low (sustain 0: -1.19 and
    -1.88 dB) because the sweep caught the compressor still settling: given
    0.5 s or more with the tone on, sustain 0 and 0.2 read +0.19 dB at both
    ratios (not saved), as on 2026-12-16;
  - tone sweep ([response](bench/2026-12-25-1414-j3-response-tone-sram.png)): within 0.08 dB
    at every frequency and setting;
  - trim +12.10 and -11.91 dB at the ends of VR1;
  - detector high-pass at 82 Hz, 10:1, sustain 0.6: +0.11 dB off,
    +6.83 dB on ([off](bench/2026-12-25-1414-j3-schpf-off-82hz-150mv-sram.png),
    [on](bench/2026-12-25-1414-j3-schpf-on-82hz-150mv-sram.png)). The 2026-12-16 figures used an
    older sustain range, so they don't compare directly.
  **CPU** 4.3-4.4% average, 4.7% peak (4.5% and 4.6% on 2026-12-16). Not
  checked: the controls by hand, a cold start, and playing a guitar through
  this build. Left on the board. [manifest](bench/MANIFEST.md).
- 2026-12-25, by 14:18, by hand (user): on the SRAM build above
  (b5ead82), the hand controls work and it starts by itself after a power
  cycle. Not yet played with a guitar in this build.
- 2026-12-25 15:18-15:48: **bench tests added: `make test`** (`tests/`,
  flowerbox 137f320). The effect is unchanged since 1f0d0aa. Standard setup,
  J7 connected, all set over J7, no buttons. 3ec68fc: 48 passed in 69 s after
  a 3.8 s flash; the 27 tests of the effect passed in three more runs.
  - The gain at 20, 150 and 700 mV, at 2:1, 4:1 and 10:1 and sustain 0, 0.5
    and 1, is within 0.12 dB of the design, worked out in the tests from
    `effect.cpp` and `comp.cpp`. At 150 mV the effect is 0.01 to 0.11 dB
    below bypass. The soft knee, mix, trim, tone and detector high-pass
    match it too.
  - **Attack and release times, measured on hardware for the first time:**
    3.9-4.0 and 49 ms at attack 0.5 and 1 (3.9 and 50 designed), 40 and
    251-254 ms at release 0 and 0.5 (40 and 245 designed).
  - Noise without input, against bypass: +3.4 to +3.8 dB at sustain 0.5 4:1,
    +19.1 to +19.4 dB at sustain 1 10:1. Load 4.26%.
  - **The tests can fail:** builds with the makeup for -20 dBFS, attack only
    to 30 ms, the detector high-pass unused, and a hard knee each failed the
    tests meant to catch them (not committed).
  Not checked: attack at 0 and release at 1, the controls by hand, the LEDs,
  a cold start, and playing a guitar. Left on the board: 3ec68fc.
  [`bench/2026-12-25-1544-test-results.csv`](bench/2026-12-25-1544-test-results.csv),
  [manifest](bench/MANIFEST.md).
- 2026-12-26: **VR1 is the level; the trim on SW4 is removed**, as on
  daisy-driver (its c99536a). Silent fully down, 0 dB at noon, +12 dB fully
  up, always active, so also as soon as the pedal starts. SW4 does nothing
  and `set trim` is gone. New limiter: straight up to 1.0 V peak at J3, never
  above 1.5 V (user's choice; daisy-driver's 0.3 and 0.6 V would distort hard
  playing). The auto makeup stays: it is fixed by the knobs and can't lag.
  Builds; SRAM 108068 B (22%). **Simulated only, not flashed or measured**
  (`effect.cpp` on the computer, script not kept), 64,800 combinations of
  settings, signal and level, up to a full-scale input:
  - level at noon gives exactly the old output wherever that is below 1.0 V;
  - the output never passed 1.500 V, and is zero with the level fully down.
    The old one, trim off, reached 3.43 V, beyond the converter's full scale;
  - the loudest input of the other bench tests, the 0.5 V burst, peaks at
    0.91 V, below the limiter.
- 2026-12-26 15:14-15:18, **1529b15 flashed over J7 and measured**, standard
  setup, no amp: **50 passed, 1 skipped**, twice; the second run is saved
  ([results](bench/2026-12-26-1517-test-results.csv),
  [manifest](bench/MANIFEST.md)). `make test` flashed the board but stopped
  because SW2 was on local, so the tests ran with `make test-only`, which
  skips the start-up test (`test_start_copies_the_hardware`).
  - Level at 0.25, noon and full up: -12.06, -0.01 and +12.02 dB against
    bypass. THD 0.06% full up at 0.6 V, so the limiter leaves that alone.
    Fully down: 0.25 mV rms.
  - Limiter, 1.3 V in and level full up: 1.56 V peak and 1.43 V rms dry,
    1.55 V and 1.36 V compressed (the leads add 0.2 dB).
  - The compression curve, mix, tone, detector high-pass, attack, release
    and noise are still within their limits. Load 4.41%.
  Not checked: the start-up test, the controls by hand, a guitar, the amp,
  the output during a flash or power on and off. Left on the board: 1529b15.
- 2026-12-27 07:58: **moved to flowerbox v0.1.0**, 1462ca4, flashed over J7.
  The effect is 1529b15's, unchanged. Standard setup, no amp. `make test`:
  51 passed, load 4.46%. That includes the start-up test
  (`test_start_copies_the_hardware`) skipped on 1529b15
  ([results](bench/2026-12-27-0758-test-results.csv),
  [manifest](bench/MANIFEST.md)). Still not checked: the controls by hand, a
  guitar, the amp.
- 2026-12-27, about 08:04: **1.0.0 drafted, not published** (flowerbox
  v0.1.0). The `.bin` from GitHub, flashed over J7: `id` reports `v1.0.0`, 51
  passed (`make release-check`, results not saved). Standard setup, no amp.
  It waits for a listen with a guitar, which this level knob never had; then
  `gh release edit v1.0.0 --draft=false`.
- 2026-12-30 13:40-14:01: **FSW1 switches the effect, besides SW3**
  (a7e336c, flowerbox v0.1.0-10-gb1b6267, flashed over J7). Standard setup, no amp.
  `make test`: 51 passed, load 4.46%; results not saved. By hand in
  local mode (user, by 14:01): each press of FSW1 switches LED1. Not
  checked: a guitar, an amp, how switching sounds.
