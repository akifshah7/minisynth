#include "tone.h"

#include "envelope.h"

#include <algorithm>
#include <cmath>

std::vector<float> tone(Wave wave, double hz, std::size_t count, double amplitude, int sample_rate) {
    std::vector<float> samples(count);
    Oscillator oscillator(wave, hz, sample_rate);
    for (float& sample : samples) sample = static_cast<float>(amplitude * oscillator.next());
    return samples;
}

void apply_attack(std::vector<float>& samples, double attack_seconds, int sample_rate) {
    Envelope envelope(attack_seconds, sample_rate);
    for (float& sample : samples) sample = static_cast<float>(sample * envelope.next());
}

void fade_ends(std::vector<float>& samples, int sample_rate, bool fade_in) {
    const double pi = 3.14159265358979323846;
    const std::size_t wanted = static_cast<std::size_t>(std::lround(kFadeSeconds * sample_rate));
    const std::size_t fade = std::min(wanted, samples.size() / 2);
    for (std::size_t k = 0; k < fade; ++k) {
        const auto gain = static_cast<float>(
            0.5 - 0.5 * std::cos(pi * static_cast<double>(k) / static_cast<double>(fade)));
        if (fade_in) samples[k] *= gain;
        samples[samples.size() - 1 - k] *= gain;
    }
}
