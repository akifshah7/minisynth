#include "reverb.h"

#include <algorithm>
#include <cmath>

namespace {

// The lengths of the delays in samples at 48000 samples per second: 29.7,
// 37.1, 41.1 and 43.7 ms, then 5.0 and 1.7 ms. All are prime, so their
// echoes do not fall on one another.
constexpr std::size_t kCombSamples[] = {1427, 1783, 1973, 2099};
constexpr std::size_t kAllPassSamples[] = {241, 83};
constexpr double kAllPassFeedback = 0.7;

std::size_t scaled(std::size_t samples, int sample_rate) {
    return std::max<std::size_t>(1, static_cast<std::size_t>(std::llround(samples * sample_rate / 48000.0)));
}

}  // namespace

std::size_t reverb_tail_samples(double seconds, int sample_rate) {
    return static_cast<std::size_t>(std::ceil(2.0 * seconds * sample_rate));
}

Reverb::Reverb(double seconds, int sample_rate) {
    for (std::size_t samples : kCombSamples) {
        Line line;
        line.held.assign(scaled(samples, sample_rate), 0.0);
        // Each trip round the delay takes its length, and 60 dB is a
        // thousandth: the echoes are at a thousandth after the reverb time.
        line.feedback = std::pow(10.0, -3.0 * static_cast<double>(line.held.size()) / (seconds * sample_rate));
        combs_.push_back(line);
    }
    for (std::size_t samples : kAllPassSamples) {
        Line line;
        line.held.assign(scaled(samples, sample_rate), 0.0);
        line.feedback = kAllPassFeedback;
        all_passes_.push_back(line);
    }
}

float Reverb::next(float sample) {
    double tail = 0.0;
    for (Line& comb : combs_) {
        const double out = comb.held[comb.at];
        comb.held[comb.at] = sample + comb.feedback * out;
        comb.at = comb.at + 1 == comb.held.size() ? 0 : comb.at + 1;
        tail += out;
    }
    tail /= static_cast<double>(combs_.size());
    for (Line& all_pass : all_passes_) {
        const double delayed = all_pass.held[all_pass.at];
        const double out = delayed - all_pass.feedback * tail;
        all_pass.held[all_pass.at] = tail + all_pass.feedback * out;
        all_pass.at = all_pass.at + 1 == all_pass.held.size() ? 0 : all_pass.at + 1;
        tail = out;
    }
    return static_cast<float>(sample + kReverbLevel * tail);
}
