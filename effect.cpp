// oshibana: a mono guitar compressor. The interface is
// flowerbox/core/effect.h; nothing here may block. Its controls follow
// daisy-driver's and verb-garden's where they can: VR1 level, VR2 mix,
// VR6 tone, SW1's position on LED2 in the same colours.
//
// Signal chain:
//   guitar -> compressor -> tone -> mix with dry -> level -> limiter
//                ^
//   guitar -> [detector high-pass, SW5] -> detector
//
// The compressor (comp.cpp) is feed-forward with a 6 dB soft knee. Its auto
// makeup is the whole reduction a steady note at kRefDb (normal playing)
// gets, so at that level the effect is as loud as bypass whatever the
// sustain and ratio: quieter notes come up, louder ones go down. That
// gain is fixed by the knobs and never follows the signal. VR1 is the level
// after it, 0 dB at noon. No DaisySP LGPL modules.
#include "effect.h"
#include "daisysp.h"
#include "pedal_devkit.h"
#include "comp.h"
#include <cmath>

using namespace daisysp;

namespace effect
{
const char* const kKnobNames[kNumKnobs]
    = {"level", "mix", "sustain", "attack", "release", "tone"};

enum Knob
{
    KNOB_LEVEL,   // VR1, pot[0]
    KNOB_MIX,     // VR2, pot[1]
    KNOB_SUSTAIN, // VR3, pot[2]
    KNOB_ATTACK,  // VR4, pot[3]
    KNOB_RELEASE, // VR5, pot[4]
    KNOB_TONE,    // VR6, pot[5]
};

// Settings (flowerbox/core/effect.h), in Params::setting order:
//   ratio: SW1, 2:1 / 4:1 / 10:1. Index 0 (2:1) at libDaisy's POS_LEFT
//          (D7 low), 1 (4:1) centre, 2 (10:1) POS_RIGHT (D8 low), as core
//          maps them (flowerbox/core/effect.h, Source::kSw1): 2:1 with the
//          lever towards the USB-C ports, 10:1 away from them
//          (flowerbox/docs/pedal-kit.md "Controls in firmware").
//   schpf: SW5, a high-pass on the detector's copy of the signal only, so
//          the low strings don't pump the compressor. Off after reset; each
//          press toggles it.
enum SettingIndex
{
    SET_RATIO,
    SET_SCHPF,
};
const char* const kRatioNames[] = {"2", "4", "10", nullptr};
const char* const kOnOff[]      = {"off", "on", nullptr};
const Setting     kSettings[]   = {
    {"ratio", Source::kSw1, kRatioNames, 1},
    {"schpf", Source::kSw5, kOnOff, 0},
    {},
};

namespace
{
constexpr float kRatios[] = {2.0f, 4.0f, 10.0f};

// The guitar level the auto makeup is worked out for, dBFS (peak): the
// bench standard for normal playing, 150 mV peak at J2
// (flowerbox/docs/bench.md), measured as -25.9 dBFS at the detector
// (static curve, bench/2026-12-16-2034-j3-param-sustain-ratio*.csv and
// bench/2026-12-16-2035-j3-static-t30-r10-*.csv, on bee3392).
constexpr float kRefDb = -26.0f;

// VR3: threshold from kMaxThreshDb (fully down: 10 dB above normal
// playing, so hard pick attacks, 0.5-0.7 V peak or -15.4 to -12.5 dBFS
// (flowerbox/docs/pedal-kit.md "Audio path"), are held down a few dB) to
// kMinThreshDb (fully clockwise: 24 dB below normal playing), linear in
// dB. The first build's 0 to -50 dBFS left the lower half of the knob
// doing nothing at normal playing levels.
constexpr float kMaxThreshDb = -16.0f;
constexpr float kMinThreshDb = -50.0f;

// Detector high-pass: 120 Hz, second order, Butterworth. DaisySP's Svf
// (MIT, Source/Filters/svf.cpp) damps with 2 (1 - res^0.25) (svf.cpp:67),
// so res = (1 - 1/sqrt(2))^4 gives damping sqrt(2), Q 0.707.
constexpr float kSchpfHz  = 120.0f;
constexpr float kSchpfRes = 0.00736f;

// Output levels, as fractions of full scale, which is about 2.94 V peak at J3
// (flowerbox/docs/pedal-kit.md "Measured full scale"). Without a limit a hard
// pick attack at full sustain and a slow attack reaches full scale.
//   kLevelKnee: the limiter leaves everything below this alone.
//   kLevelMax:  it rounds off the rest and never passes this.
// Higher than daisy-driver's 0.3 and 0.6 V, which would distort hard playing:
// a guitar strummed as hard as it goes peaks at 1.28 V in bypass
// (daisy-driver's STATUS.md, 2026-12-26).
constexpr float kFullScaleVolts = 2.94f;
constexpr float kLevelKnee      = 1.0f / kFullScaleVolts;
constexpr float kLevelMax       = 1.5f / kFullScaleVolts;

osh::Compressor comp;
osh::OnePoleLp  tone;
Svf             schpf;

bool  schpf_on = false;
float mix      = 1.0f; // 0 dry .. 1 compressed (VR2)
float level    = 1.0f; // output level (VR1)

// Knob 0..1 -> value on a logarithmic scale from lo to hi
float KnobToLog(float knob, float lo, float hi)
{
    return lo * powf(hi / lo, knob);
}

// Straight up to kLevelKnee, then bends over to kLevelMax. SoftClip starts
// with a slope of 1 and stays within +-1 (DaisySP Source/Utility/dsp.h:242).
float Limit(float x)
{
    const float a = fabsf(x);
    if(a <= kLevelKnee)
        return x;
    constexpr float range = kLevelMax - kLevelKnee;
    return copysignf(kLevelKnee + range * SoftClip((a - kLevelKnee) / range), x);
}
} // namespace

void Init(float sample_rate)
{
    comp.Init(sample_rate);
    tone.Init(sample_rate);
    schpf.Init(sample_rate);
    // No saturation in the detector filter: Svf's cubic term scales with
    // the drive (svf.cpp:38, :78-85).
    schpf.SetDrive(0.0f);
    schpf.SetRes(kSchpfRes);
    schpf.SetFreq(kSchpfHz);
}

void SetParams(const Params& p)
{
    const float* k = p.knob;

    // VR1: level, a square law: silent fully down, 0 dB at noon, +12 dB
    // fully up, as on daisy-driver.
    level = 4.0f * k[KNOB_LEVEL] * k[KNOB_LEVEL];

    // VR2: mix, linear. The compressor only scales the signal, so dry and
    // compressed are in phase and a linear mix doesn't dip.
    mix = k[KNOB_MIX];

    // SW1: ratio
    int r = p.setting[SET_RATIO];
    if(r < 0 || r > 2)
        r = 1;
    comp.SetRatio(kRatios[r]);

    // VR3: sustain -> threshold, then the auto makeup for that threshold
    // and ratio. Both glide inside the compressor, so neither zippers.
    const float thresh
        = kMaxThreshDb + k[KNOB_SUSTAIN] * (kMinThreshDb - kMaxThreshDb);
    comp.SetThreshold(thresh);
    comp.SetMakeup(comp.StaticReduction(kRefDb, thresh));

    // VR4: attack, 0.3 ms to 50 ms. VR5: release, 40 ms to 1.5 s.
    comp.SetAttack(KnobToLog(k[KNOB_ATTACK], 0.0003f, 0.050f));
    comp.SetRelease(KnobToLog(k[KNOB_RELEASE], 0.040f, 1.5f));

    // VR6: tone, low-pass on the compressed signal, 1.5 kHz (dark) to
    // 16 kHz (open).
    tone.SetFreq(KnobToLog(k[KNOB_TONE], 1500.0f, 16000.0f));

    schpf_on = p.setting[SET_SCHPF] == 1;
}

float Process(float in)
{
    // The filter runs always, so it is settled when SW5 turns it on.
    schpf.Process(in);
    const float key = schpf_on ? schpf.High() : in;

    const float wet = tone.Process(comp.Process(in, key));
    return Limit(((1.0f - mix) * in + mix * wet) * level);
}

// LED2: the gain reduction while the effect is on: off below 1 dB, green
// to 3 dB, yellow to 10 dB, red above. For 1 s after SW1 moves it shows
// the ratio instead, in daisy-driver's colours for the same positions:
// blue 2:1, green 4:1, red 10:1. Off in bypass, apart from that flash.
void UpdateUi(daisy::pedal_devkit::Hardware& hw, const Params& p, bool on)
{
    constexpr uint32_t kFlashMs = 1000;
    // Right after reset the switches read open (SW1 centre) until
    // debouncing settles (flowerbox/docs/pedal-kit.md "Controls in
    // firmware"; core waits 250 callbacks, about 0.25 s). Follow SW1
    // without flashing until twice that has passed.
    constexpr uint32_t kStartupMs  = 500;
    static int         last_ratio  = -1;
    static uint32_t    flash_until = 0;

    const int      ratio = p.setting[SET_RATIO];
    const uint32_t now   = daisy::System::GetNow(); // ms since start
    if(now >= kStartupMs && last_ratio >= 0 && ratio != last_ratio)
        flash_until = now + kFlashMs;
    last_ratio = ratio;

    if(static_cast<int32_t>(flash_until - now) > 0)
        hw.led2.Set(ratio == 2, ratio == 1, ratio == 0); // red, green, blue
    else if(!on)
        hw.led2.Set(0.0f, 0.0f, 0.0f);
    else
    {
        const float gr = comp.GainReductionDb();
        if(gr < 1.0f)
            hw.led2.Set(0.0f, 0.0f, 0.0f);
        else if(gr < 3.0f)
            hw.led2.Set(0.0f, 1.0f, 0.0f);
        else if(gr < 10.0f)
            hw.led2.Set(1.0f, 0.6f, 0.0f); // yellow; Led::Set cubes it
                                           // (libDaisy src/hid/led.cpp:32)
        else
            hw.led2.Set(1.0f, 0.0f, 0.0f);
    }
    hw.led2.Update();
}
} // namespace effect
