#include "delay.h"

#include <cmath>

std::size_t delay_samples(double seconds, int sample_rate) {
    return static_cast<std::size_t>(std::llround(seconds * sample_rate));
}

Delay::Delay(double seconds, double feedback, int sample_rate)
    : feedback_(feedback), line_(delay_samples(seconds, sample_rate), 0.0f) {}

float Delay::next(float sample) {
    const auto out = static_cast<float>(sample + feedback_ * line_[at_]);
    line_[at_] = out;
    at_ = at_ + 1 == line_.size() ? 0 : at_ + 1;
    return out;
}

int echoes_played(double feedback) {
    const double half_a_step = 0.5 / 32767.0;
    int echoes = 0;
    // The level of the next echo, and then of all from it on added up.
    for (double level = feedback; level / (1.0 - feedback) >= half_a_step; level *= feedback) ++echoes;
    return echoes;
}
