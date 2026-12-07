#pragma once

// The range of the cutoff of the low-pass filter and of the high-pass
// filter, in Hz.
constexpr double kMinCutoffHz = 20.0;
constexpr double kMaxCutoffHz = 18000.0;

// The range of the resonance knob, and how far it raises the level at its
// top.
constexpr double kMinResonance = 0.0;
constexpr double kMaxResonance = 1.0;
constexpr double kMaxResonancePeakDb = 24.0;

// A low-pass filter: one sample in, one sample out per call. What lies well
// below the cutoff passes at the level it came in at, and what lies above
// it is turned down by 12 dB for each octave it is above. The cutoff must
// be above 0 and below half the sample rate.
//
// With a resonance of 0 the filter is as flat as it can be below the
// cutoff, with no rise in level near it, and at the cutoff itself the level
// is down by 3 dB. Resonance raises what lies near the cutoff into a peak.
// The top of the peak is 24 dB times the resonance above the level that
// came in: 6 dB at 0.25, 12 dB at 0.5, 24 dB at 1. It lies just under the
// cutoff, and nearer to it the higher the resonance.
//
// It starts out silent, and with no resonance takes about one cycle of its
// cutoff to settle on a sound that begins all at once. With resonance it
// rings at the cutoff after every sharp edge in the sound, for longer the
// higher the resonance, and dies away; it does not ring on its own.
//
// It is a state variable filter in the form that stays stable when the
// cutoff is moved from one sample to the next, which the filter envelope
// will do. For now the cutoff is fixed when the filter is made.
class LowPass {
public:
    LowPass(double cutoff_hz, double resonance, int sample_rate);

    double next(double sample);

private:
    double a1_;
    double a2_;
    double a3_;
    // What the filter's two integrators remember from one sample to the
    // next.
    double state1_ = 0.0;
    double state2_ = 0.0;
};

// A high-pass filter, the low-pass turned over: one sample in, one sample
// out per call. What lies well above the cutoff passes at the level it came
// in at, and what lies below it is turned down by 12 dB for each octave it
// is below. At the cutoff itself the level is down by 3 dB, and there is no
// rise in level near it. The cutoff must be above 0 and below half the
// sample rate.
//
// A level that does not change is turned down to nothing, and a sudden
// jump comes through whole and then falls away. So a wave with sharp edges
// can come out taller than it went in, though it has lost its low part.
//
// It has no resonance, and its cutoff is fixed when the filter is made.
class HighPass {
public:
    HighPass(double cutoff_hz, int sample_rate);

    double next(double sample);

private:
    double a1_;
    double a2_;
    double a3_;
    double state1_ = 0.0;
    double state2_ = 0.0;
};
