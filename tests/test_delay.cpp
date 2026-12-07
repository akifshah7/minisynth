#include "check.h"
#include "delay.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace {

const int kRate = 48000;

// What comes out of a delay for what goes in, followed by `extra` samples
// of silence going in.
std::vector<float> delayed(const std::vector<float>& in, double seconds, double feedback,
                           std::size_t extra) {
    Delay delay(seconds, feedback, kRate);
    std::vector<float> out;
    for (float sample : in) out.push_back(delay.next(sample));
    for (std::size_t n = 0; n < extra; ++n) out.push_back(delay.next(0.0f));
    return out;
}

void test_delay_time_is_its_nearest_sample() {
    CHECK(delay_samples(0.001, kRate) == 48);
    CHECK(delay_samples(0.25, kRate) == 12000);
    CHECK(delay_samples(0.3, kRate) == 14400);
    CHECK(delay_samples(2.0, kRate) == 96000);
    CHECK(delay_samples(0.00101, kRate) == 48);   // 48.48 samples
    CHECK(delay_samples(0.00199, kRate) == 96);   // 95.52 samples
    CHECK(delay_samples(1.0 / 3.0, kRate) == 16000);
}

// One sample of sound comes back one delay time later at the feedback
// times its height, and again and again, each time the feedback times the
// one before. Nothing else comes out.
void test_one_sample_echoes_at_the_feedback_each_time() {
    struct Case {
        double seconds;
        double feedback;
        std::size_t samples;  // the delay time
    };
    for (const Case& c : {Case{0.25, 0.5, 12000}, Case{0.001, 0.9, 48}, Case{0.0125, 0.25, 600},
                          Case{0.3, 0.7, 14400}}) {
        const std::vector<float> out = delayed({0.0f, 0.8f}, c.seconds, c.feedback, 12 * c.samples);
        double expected = 0.8;
        bool echoes_right = true;
        bool silent_between = true;
        for (std::size_t n = 0; n < out.size(); ++n) {
            if (n % c.samples == 1) {
                // Each echo is rounded to a float, and the next is made
                // from that.
                echoes_right = echoes_right && std::fabs(out[n] - expected) <= 1e-6 * expected;
                expected *= c.feedback;
            } else {
                silent_between = silent_between && out[n] == 0.0f;
            }
        }
        CHECK(echoes_right);
        CHECK(silent_between);
        // In dB, every echo is as much quieter than the one before.
        const double step = 20.0 * std::log10(out[1 + 5 * c.samples] / out[1 + 4 * c.samples]);
        CHECK(std::fabs(step - 20.0 * std::log10(c.feedback)) <= 1e-4);
    }
    // A feedback of a half is 6.02 dB an echo, and halves are exact.
    const std::vector<float> halves = delayed({1.0f}, 0.25, 0.5, 4 * 12000);
    CHECK(halves[0] == 1.0f && halves[12000] == 0.5f && halves[24000] == 0.25f);
    CHECK(halves[36000] == 0.125f && halves[48000] == 0.0625f);
    CHECK(std::fabs(20.0 * std::log10(0.5) + 6.0206) <= 1e-4);
}

void test_no_feedback_no_echoes() {
    std::vector<float> in;
    for (int n = 0; n < 5000; ++n) in.push_back(static_cast<float>(std::sin(0.05 * n)));
    std::vector<float> expected = in;
    expected.resize(in.size() + 3000, 0.0f);
    CHECK(delayed(in, 0.01, 0.0, 3000) == expected);
}

// A sound longer than the delay time runs into its own echoes: every
// sample out is the sample in plus the feedback times the sample that came
// out one delay time before.
void test_echoes_add_to_what_is_sounding() {
    std::vector<float> in;
    for (int n = 0; n < 4000; ++n) in.push_back(static_cast<float>(0.5 * std::sin(0.031 * n)));
    const std::vector<float> out = delayed(in, 0.0125, 0.6, 6000);  // 600 samples
    CHECK(out.size() == 10000);
    bool as_expected = true;
    for (std::size_t n = 0; n < out.size(); ++n) {
        const double dry = n < in.size() ? in[n] : 0.0;
        const double echo = n >= 600 ? 0.6 * out[n - 600] : 0.0;
        as_expected = as_expected && out[n] == static_cast<float>(dry + echo);
    }
    CHECK(as_expected);
    CHECK(delayed(in, 0.0125, 0.6, 6000) == out);  // the same again

    // A level that never stops is built up to 1 / (1 - feedback) of
    // itself: 10 times at the highest feedback.
    Delay delay(0.001, kMaxDelayFeedback, kRate);
    float last = 0.0f;
    float highest = 0.0f;
    for (int n = 0; n < 48 * 400; ++n) {
        last = delay.next(0.05f);
        highest = std::max(highest, last);
    }
    CHECK(std::fabs(last - 0.5) <= 1e-5);
    CHECK(highest <= 0.5f + 1e-5f);
}

// The echoes are played until all that are left, added up, are under half
// a step of a 16-bit file for a sound at full scale.
void test_echoes_played() {
    CHECK(echoes_played(0.0) == 0);
    CHECK(echoes_played(0.1) == 4);
    CHECK(echoes_played(0.25) == 8);
    CHECK(echoes_played(0.5) == 16);
    CHECK(echoes_played(0.7) == 34);
    CHECK(echoes_played(0.8) == 56);
    CHECK(echoes_played(kMaxDelayFeedback) == 127);

    const double half_a_step = 0.5 / 32767.0;
    int last = 0;
    for (int k = 1; k <= 900; ++k) {
        const double feedback = k / 1000.0;
        const int echoes = echoes_played(feedback);
        CHECK(echoes >= last);  // more feedback, more echoes
        last = echoes;
        // The echoes left out, added up, and those from the last one
        // played on.
        const double left_out = std::pow(feedback, echoes + 1) / (1.0 - feedback);
        const double from_last = std::pow(feedback, echoes) / (1.0 - feedback);
        CHECK(left_out < half_a_step);
        CHECK(echoes == 0 || from_last >= half_a_step * (1.0 - 1e-9));
    }
}

}  // namespace

int main() {
    test_delay_time_is_its_nearest_sample();
    test_one_sample_echoes_at_the_feedback_each_time();
    test_no_feedback_no_echoes();
    test_echoes_add_to_what_is_sounding();
    test_echoes_played();
    return check_result();
}
