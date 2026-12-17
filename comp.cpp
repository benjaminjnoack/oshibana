// oshibana's compressor: see comp.h.
#include "comp.h"
#include "daisysp.h" // fastlog10f, pow10f (Source/Utility/dsp.h:108, :132)
#include <cmath>

using daisysp::fastlog10f;
using daisysp::pow10f;

namespace osh
{
namespace
{
constexpr float kKneeDb = 6.0f;    // soft-knee width
constexpr float kGlideS = 0.020f;  // threshold and makeup glide
constexpr float kFloor  = 1.0e-6f; // -120 dBFS: no log of zero

float Coef(float seconds, float sample_rate)
{
    return expf(-1.0f / (seconds * sample_rate));
}
} // namespace

void Compressor::Init(float sample_rate)
{
    sample_rate_ = sample_rate;
    glide_coef_  = Coef(kGlideS, sample_rate);
    SetRatio(4.0f);
    SetAttack(0.005f);
    SetRelease(0.2f);
    thresh_target_ = thresh_ = 0.0f;
    makeup_target_ = makeup_ = 0.0f;
    gr_hold_ = gr_out_ = 0.0f;
}

void Compressor::SetRatio(float ratio)
{
    ratio_ = ratio < 1.0f ? 1.0f : ratio;
    slope_ = 1.0f - 1.0f / ratio_;
}

void Compressor::SetAttack(float seconds)
{
    att_coef_ = Coef(seconds, sample_rate_);
}

void Compressor::SetRelease(float seconds)
{
    rel_coef_ = Coef(seconds, sample_rate_);
}

// Giannoulis et al.'s soft-knee gain computer, written as the reduction
// (input - output) in dB.
float Compressor::StaticReduction(float x_db, float thresh_db) const
{
    const float over = x_db - thresh_db;
    if(2.0f * over < -kKneeDb)
        return 0.0f;
    if(2.0f * over > kKneeDb)
        return slope_ * over;
    const float k = over + 0.5f * kKneeDb;
    return slope_ * k * k / (2.0f * kKneeDb);
}

float Compressor::Process(float in, float key)
{
    thresh_ = thresh_target_ + glide_coef_ * (thresh_ - thresh_target_);
    makeup_ = makeup_target_ + glide_coef_ * (makeup_ - makeup_target_);

    const float level_db = 20.0f * fastlog10f(fabsf(key) + kFloor);
    const float want     = StaticReduction(level_db, thresh_);

    // Smooth decoupled peak detector (Giannoulis et al.), on the
    // reduction: the release stage jumps up to a new peak and decays with
    // the release time, so zero crossings don't let the gain ripple; the
    // attack stage then rises towards it with the attack time.
    const float released = want + rel_coef_ * (gr_hold_ - want);
    gr_hold_             = want > released ? want : released;
    gr_out_              = gr_hold_ + att_coef_ * (gr_out_ - gr_hold_);

    return in * pow10f(0.05f * (makeup_ - gr_out_));
}

void OnePoleLp::SetFreq(float hz)
{
    a_ = 1.0f - expf(-2.0f * 3.14159265f * hz / sample_rate_);
}
} // namespace osh
