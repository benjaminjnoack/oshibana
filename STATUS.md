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
