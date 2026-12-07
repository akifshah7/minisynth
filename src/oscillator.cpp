#include "oscillator.h"

#include <cmath>

namespace {

const double kTwoPi = 6.283185307179586476925;

// What to add to a plain upward step of height 2 at phase 0 to band-limit it
// (polyBLEP): nonzero only within one sample either side of the edge.
double edge_correction(double phase, double step) {
    if (phase < step) {
        const double t = phase / step;  // 0..1 after the edge
        return t + t - t * t - 1.0;
    }
    if (phase > 1.0 - step) {
        const double t = (phase - 1.0) / step;  // -1..0 before the edge
        return t * t + t + t + 1.0;
    }
    return 0.0;
}

double square(double phase, double step) {
    const double plain = phase < 0.5 ? 1.0 : -1.0;
    const double half_later = phase < 0.5 ? phase + 0.5 : phase - 0.5;
    // The upward edge is at phase 0 and the downward one at 0.5.
    return plain + edge_correction(phase, step) - edge_correction(half_later, step);
}

double saw(double phase, double step) {
    const double plain = phase < 0.5 ? 2.0 * phase : 2.0 * phase - 2.0;
    const double half_later = phase < 0.5 ? phase + 0.5 : phase - 0.5;
    // The only edge is the downward one at 0.5.
    return plain - edge_correction(half_later, step);
}

// What to add to a plain corner at phase 0, where the slope rises by 1 per
// sample, to band-limit it (polyBLAMP): nonzero only within one sample
// either side of the corner.
double corner_correction(double phase, double step) {
    double samples_away = 0.0;
    if (phase < step) {
        samples_away = phase / step;
    } else if (phase > 1.0 - step) {
        samples_away = (1.0 - phase) / step;
    } else {
        return 0.0;
    }
    const double left = 1.0 - samples_away;
    return left * left * left / 6.0;
}

double triangle(double phase, double step) {
    const double plain = phase < 0.25 ? 4.0 * phase : phase < 0.75 ? 2.0 - 4.0 * phase : 4.0 * phase - 4.0;
    const double after_top = phase < 0.25 ? phase + 0.75 : phase - 0.25;
    const double after_bottom = phase < 0.75 ? phase + 0.25 : phase - 0.75;
    // The slope is 4 step per sample going up and the same going down, so it
    // falls by 8 step at the top corner and rises by 8 step at the bottom one.
    return plain +
           8.0 * step * (corner_correction(after_bottom, step) - corner_correction(after_top, step));
}

}  // namespace

Oscillator::Oscillator(Wave wave, double hz, int sample_rate)
    : wave_(wave), step_(hz / sample_rate) {}

double Oscillator::next() {
    double value = 0.0;
    switch (wave_) {
        case Wave::Sine:
            value = std::sin(kTwoPi * phase_);
            break;
        case Wave::Square:
            value = square(phase_, step_);
            break;
        case Wave::Saw:
            value = saw(phase_, step_);
            break;
        case Wave::Triangle:
            value = triangle(phase_, step_);
            break;
    }
    phase_ += step_;
    if (phase_ >= 1.0) phase_ -= 1.0;
    return value;
}
