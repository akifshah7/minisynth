#include "check.h"
#include "envelope.h"

#include <cmath>
#include <vector>

namespace {

std::vector<double> levels(double attack_seconds, int sample_rate, std::size_t count) {
    std::vector<double> values(count);
    Envelope envelope(attack_seconds, sample_rate);
    for (double& value : values) value = envelope.next();
    return values;
}

// 50 ms at 48000 samples per second is 2400 samples.
void test_attack_is_a_straight_climb_to_1() {
    const std::vector<double> values = levels(0.05, 48000, 5000);
    CHECK(values[0] == 0.0);
    CHECK(std::fabs(values[1200] - 0.5) < 1e-12);  // halfway through
    CHECK(values[2399] < 1.0);

    // Every step of the climb is the same size.
    double worst = 0.0;
    for (std::size_t n = 0; n < 2400; ++n) {
        worst = std::max(worst, std::fabs(values[n + 1] - values[n] - 1.0 / 2400.0));
    }
    CHECK(worst < 1e-12);

    // It is at 1 when the attack time is up, and stays there.
    for (std::size_t n = 2400; n < values.size(); ++n) CHECK(values[n] == 1.0);
}

void test_attack_time_sets_how_long_the_climb_takes() {
    struct Case {
        double seconds;
        int rate;
    };
    for (const Case& c : {Case{0.001, 48000}, Case{0.001, 8000}, Case{0.05, 44100},
                          Case{0.3, 48000}, Case{5.0, 8000}, Case{5.0, 192000}}) {
        const double attack_samples = c.seconds * c.rate;
        const auto count = static_cast<std::size_t>(attack_samples) + 100;
        const std::vector<double> values = levels(c.seconds, c.rate, count);
        CHECK(values[0] == 0.0);
        bool in_step = true;
        for (std::size_t n = 0; n < count; ++n) {
            const double expected = std::min(1.0, static_cast<double>(n) / attack_samples);
            if (std::fabs(values[n] - expected) > 1e-12) in_step = false;
            if (n > 0 && values[n] < values[n - 1]) in_step = false;
        }
        CHECK(in_step);
        CHECK(values.back() == 1.0);
    }
}

// 1 ms at 44100 samples per second is 44.1 samples: the 44th sample after
// the start is not quite there and the 45th is.
void test_attack_that_ends_between_two_samples() {
    const std::vector<double> values = levels(0.001, 44100, 50);
    CHECK(std::fabs(values[44] - 44.0 / 44.1) < 1e-12);
    CHECK(values[44] < 1.0);
    CHECK(values[45] == 1.0);
}

void test_same_levels_every_time() {
    CHECK(levels(0.05, 48000, 4000) == levels(0.05, 48000, 4000));
}

}  // namespace

int main() {
    test_attack_is_a_straight_climb_to_1();
    test_attack_time_sets_how_long_the_climb_takes();
    test_attack_that_ends_between_two_samples();
    test_same_levels_every_time();
    return check_result();
}
