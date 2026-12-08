#include "envelope.h"

Envelope::Envelope(double attack_seconds, int sample_rate)
    : Envelope(attack_seconds, 0.0, sample_rate) {}

Envelope::Envelope(double attack_seconds, double release_seconds, int sample_rate)
    : sample_rate_(sample_rate),
      attack_samples_(attack_seconds * sample_rate),
      release_samples_(release_seconds * sample_rate) {}

double Envelope::level() const {
    if (!falling_) return position_ < attack_samples_ ? position_ / attack_samples_ : 1.0;
    return position_ < fall_samples_ ? falling_from_ * (1.0 - position_ / fall_samples_) : 0.0;
}

double Envelope::next() {
    const double now = level();
    position_ += 1.0;
    return now;
}

void Envelope::fall(double samples) {
    falling_from_ = level();
    falling_ = true;
    fall_samples_ = samples;
    position_ = 0.0;
}

void Envelope::release() {
    if (!falling_) fall(release_samples_);
}

void Envelope::stop(double seconds) {
    fall(seconds * sample_rate_);
}
