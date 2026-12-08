#pragma once

// The range of the amp attack knob in the design, in seconds.
constexpr double kMinAttackSeconds = 0.001;
constexpr double kMaxAttackSeconds = 5.0;
// The range of the amp release knob.
constexpr double kMinReleaseSeconds = 0.001;
constexpr double kMaxReleaseSeconds = 5.0;

// How loud a note is from one moment to the next: one value per call, from
// 0 to 1, to multiply the samples by.
//
// So far it has an attack and a release. It starts at 0, climbs in a
// straight line to reach 1 after the attack time, and stays there. From
// release() on it falls in a straight line from the level it has reached to
// 0, which it reaches after the release time, and stays there. The attack
// time must be above 0. Decay and sustain are not built yet.
class Envelope {
public:
    // One that has no release time: release() silences it at once.
    Envelope(double attack_seconds, int sample_rate);
    Envelope(double attack_seconds, double release_seconds, int sample_rate);

    double next();

    // The note has ended. The next value is the level the climb has reached,
    // or 1 if it is over, and each one after is lower by the same amount. A
    // second call does nothing.
    void release();

    // The note is stopped short. The next value is the level it has reached,
    // held or partway through its release, and from there it falls in a
    // straight line to 0 over `seconds` and stays there. A release() after
    // it does nothing.
    void stop(double seconds);

private:
    double level() const;
    void fall(double samples);

    int sample_rate_;
    double attack_samples_;
    double release_samples_;
    double position_ = 0.0;  // samples since the start, or since the fall began
    bool falling_ = false;
    double falling_from_ = 0.0;  // the level where the fall began
    double fall_samples_ = 0.0;  // how long the fall takes
};
