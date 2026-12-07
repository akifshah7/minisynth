#pragma once

// How loud a note is from one moment to the next: one value per call, from
// 0 to 1, to multiply the samples by.
//
// So far it has only an attack. It starts at 0, climbs in a straight line to
// reach 1 after the attack time, and stays there. The attack time must be
// above 0. Decay, sustain and release are not built yet.
class Envelope {
public:
    Envelope(double attack_seconds, int sample_rate);

    double next();

private:
    double attack_samples_;
    double position_ = 0.0;  // samples since the start
};
