#include "envelope.h"

Envelope::Envelope(double attack_seconds, int sample_rate)
    : Envelope(attack_seconds, 0.0, sample_rate) {}

Envelope::Envelope(double attack_seconds, double release_seconds, int sample_rate)
    : attack_samples_(attack_seconds * sample_rate), release_samples_(release_seconds * sample_rate) {}

double Envelope::held_level() const {
    return position_ < attack_samples_ ? position_ / attack_samples_ : 1.0;
}

double Envelope::next() {
    double level = 0.0;
    if (!released_) {
        level = held_level();
    } else if (position_ < release_samples_) {
        level = released_from_ * (1.0 - position_ / release_samples_);
    }
    position_ += 1.0;
    return level;
}

void Envelope::release() {
    if (released_) return;
    released_from_ = held_level();
    released_ = true;
    position_ = 0.0;
}
