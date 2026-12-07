#pragma once

enum class Wave { Sine, Square, Saw, Triangle };

// One oscillator: a wave with a peak of 1 at a fixed pitch, one sample per
// call. The pitch must be above 0 and below half the sample rate.
//
// Every oscillator starts at the same point in its cycle, rising through
// zero, so the same settings always give the same samples.
//
// The square is high for the first half of the cycle and low for the second.
// The saw climbs in a straight line from 0 to +1 over the first half, drops
// to -1, and climbs back to 0 over the second. The triangle climbs from 0 to
// +1 over the first quarter, comes down in a straight line to -1 over the
// middle half, and climbs back to 0 over the last quarter.
//
// The edges of the square and saw and the corners of the triangle are
// band-limited: the two samples around each one are moved onto a short
// curve, so the overtones that do not fit under half the sample rate come
// back as much quieter false tones than plain edges and corners give.
// Everything else is left exactly as it was and nothing overshoots +1 or -1.
// The curve rounds off the tips of the saw and the triangle, so their peaks
// are a little under 1: by about twice the pitch divided by the sample rate.
class Oscillator {
public:
    Oscillator(Wave wave, double hz, int sample_rate);

    double next();

private:
    Wave wave_;
    double step_;        // cycles per sample
    double phase_ = 0.0; // position in the cycle, 0 up to 1
};
