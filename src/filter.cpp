#include "filter.h"

#include <cmath>

namespace {

const double kPi = 3.14159265358979323846;

// How strongly the filter is damped with no peak at all: the level on the
// side that passes is then as flat as a 12 dB filter can make it.
const double kFlatDamping = 1.41421356237309504880;

// How strongly the filter is damped, for a peak that many times the level
// that came in. No peak is the flat damping above. The less damping, the
// taller the peak, and at none the filter would ring for ever.
double damping_for_peak(double peak) {
    return std::sqrt(2.0 / (peak * peak + peak * std::sqrt(peak * peak - 1.0)));
}

// How far the filter's two integrators move in one sample, for a cutoff.
// The tangent bends the cutoff so that it lands where it was asked for
// rather than a little low, as it otherwise would near the top of the
// range.
double step_for(double cutoff_hz, int sample_rate) {
    return std::tan(kPi * cutoff_hz / sample_rate);
}

}  // namespace

LowPass::LowPass(double cutoff_hz, double resonance, int sample_rate) {
    const double g = step_for(cutoff_hz, sample_rate);
    const double k = damping_for_peak(std::pow(10.0, resonance * kMaxResonancePeakDb / 20.0));
    a1_ = 1.0 / (1.0 + g * (g + k));
    a2_ = g * a1_;
    a3_ = g * a2_;
}

double LowPass::next(double sample) {
    const double v3 = sample - state2_;
    const double v1 = a1_ * state1_ + a2_ * v3;
    const double v2 = state2_ + a2_ * state1_ + a3_ * v3;
    state1_ = 2.0 * v1 - state1_;
    state2_ = 2.0 * v2 - state2_;
    return v2;
}

HighPass::HighPass(double cutoff_hz, int sample_rate) {
    const double g = step_for(cutoff_hz, sample_rate);
    a1_ = 1.0 / (1.0 + g * (g + kFlatDamping));
    a2_ = g * a1_;
    a3_ = g * a2_;
}

double HighPass::next(double sample) {
    const double v3 = sample - state2_;
    const double v1 = a1_ * state1_ + a2_ * v3;
    const double v2 = state2_ + a2_ * state1_ + a3_ * v3;
    state1_ = 2.0 * v1 - state1_;
    state2_ = 2.0 * v2 - state2_;
    // What is left of the sample once the low part and the part around
    // the cutoff are taken away.
    return sample - kFlatDamping * v1 - v2;
}
