#include "envelope.h"

Envelope::Envelope(double attack_seconds, int sample_rate)
    : attack_samples_(attack_seconds * sample_rate) {}

double Envelope::next() {
    const double level = position_ < attack_samples_ ? position_ / attack_samples_ : 1.0;
    position_ += 1.0;
    return level;
}
