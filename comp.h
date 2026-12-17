// oshibana's compressor: a feed-forward, log-domain compressor with a soft
// knee, made for one mono guitar channel at 48 kHz.
//
//   detector:  |x| (optionally of a high-passed copy) -> dB
//   computer:  threshold, ratio, 6 dB soft knee -> wanted reduction in dB
//   smoothing: smooth decoupled peak detector on the reduction: a release
//              stage that holds peaks, then an attack stage
//   gain:      10^((makeup - reduction) / 20)
//
// The soft-knee gain computer and the "smooth decoupled" peak detector
// follow Giannoulis, Massberg and Reiss, "Digital Dynamic Range Compressor
// Design - A Tutorial and Analysis", JAES 60(6), 2012.
//
// Own code, no LGPL: DaisySP's Compressor (LGPL) has a hard knee only,
// smooths the gain with the attack time both ways, and its auto makeup
// assumes signals near 0 dBFS (DaisySP-LGPL
// Source/Dynamics/compressor.cpp Process, compressor.h RecalculateAttack,
// RecalculateMakeup).
#pragma once

namespace osh
{
class Compressor
{
  public:
    void Init(float sample_rate);

    // Parameters; call from SetParams (once per block), not per sample.
    void SetThreshold(float db) { thresh_target_ = db; }
    void SetRatio(float ratio);
    void SetAttack(float seconds);
    void SetRelease(float seconds);
    // The makeup gain in dB, glided like the threshold
    void SetMakeup(float db) { makeup_target_ = db; }

    // The static reduction in dB (>= 0) for a steady level of x dBFS:
    // the gain computer alone, for working out the makeup.
    float StaticReduction(float x_db, float thresh_db) const;

    // One sample: `in` is compressed, `key` drives the detector (the same
    // signal, or a filtered copy of it). Returns the compressed sample,
    // makeup included.
    float Process(float in, float key);

    // The smoothed gain reduction in dB (>= 0), without the makeup. Written
    // in the audio callback, read from the main loop: a single aligned
    // float, so the read is never torn on the Cortex-M7 (aligned 32-bit
    // accesses are single-copy atomic in ARMv7-M).
    float GainReductionDb() const { return gr_out_; }

  private:
    float sample_rate_ = 48000.0f;
    float ratio_       = 4.0f;
    float slope_       = 0.75f; // 1 - 1/ratio
    float att_coef_    = 0.0f;  // one-pole coefficients, exp(-1/(t fs))
    float rel_coef_    = 0.0f;
    float glide_coef_  = 0.0f;  // threshold and makeup glide, about 20 ms

    float thresh_target_ = 0.0f, thresh_ = 0.0f; // dB
    float makeup_target_ = 0.0f, makeup_ = 0.0f; // dB

    float gr_hold_ = 0.0f; // release stage of the detector, dB
    float gr_out_  = 0.0f; // attack stage: the reduction applied, dB
};

// One-pole low-pass for the tone control (impulse-invariant pole, so the
// -3 dB point is close to `hz` well below Nyquist and drifts above it near
// the top of the range).
class OnePoleLp
{
  public:
    void  Init(float sample_rate) { sample_rate_ = sample_rate; }
    void  SetFreq(float hz);
    float Process(float in)
    {
        y_ += a_ * (in - y_);
        return y_;
    }

  private:
    float sample_rate_ = 48000.0f;
    float a_           = 1.0f;
    float y_           = 0.0f;
};
} // namespace osh
