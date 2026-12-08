#include "check.h"
#include "envelope.h"

#include <algorithm>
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

// The levels of an envelope that is released after `held` of them.
std::vector<double> released_levels(double attack_seconds, double release_seconds, int sample_rate,
                                    std::size_t held, std::size_t count) {
    std::vector<double> values(count);
    Envelope envelope(attack_seconds, release_seconds, sample_rate);
    for (std::size_t n = 0; n < count; ++n) {
        if (n == held) envelope.release();
        values[n] = envelope.next();
    }
    return values;
}

// A 10 ms attack is 480 samples and a 50 ms release 2400.
void test_release_is_a_straight_fall_to_0() {
    const std::vector<double> values = released_levels(0.01, 0.05, 48000, 1000, 4000);
    // Until it is released it is the attack and nothing else.
    const std::vector<double> unreleased = levels(0.01, 48000, 1000);
    CHECK(std::equal(unreleased.begin(), unreleased.end(), values.begin()));

    CHECK(values[999] == 1.0);
    CHECK(values[1000] == 1.0);  // the first value of the release is the level it had
    CHECK(std::fabs(values[2200] - 0.5) < 1e-12);  // halfway down
    CHECK(values[3399] > 0.0);
    CHECK(std::fabs(values[3399] - 1.0 / 2400.0) < 1e-12);

    // Every step of the fall is the same size.
    double worst = 0.0;
    for (std::size_t n = 1000; n < 3400; ++n) {
        worst = std::max(worst, std::fabs(values[n] - values[n + 1] - 1.0 / 2400.0));
    }
    CHECK(worst < 1e-12);

    // It is at 0 when the release time is up, and stays there.
    for (std::size_t n = 3400; n < values.size(); ++n) CHECK(values[n] == 0.0);
}

// A 100 ms attack is 4800 samples. Released after 1200 it has climbed to a
// quarter, and falls from there over the whole release time.
void test_release_during_the_attack_falls_from_the_level_reached() {
    const std::vector<double> values = released_levels(0.1, 0.05, 48000, 1200, 4000);
    CHECK(std::fabs(values[1199] - 1199.0 / 4800.0) < 1e-12);
    CHECK(std::fabs(values[1200] - 0.25) < 1e-12);
    CHECK(std::fabs(values[2400] - 0.125) < 1e-12);
    double worst = 0.0;
    for (std::size_t n = 1200; n < 3600; ++n) {
        worst = std::max(worst, std::fabs(values[n] - values[n + 1] - 0.25 / 2400.0));
    }
    CHECK(worst < 1e-12);
    CHECK(values[3599] > 0.0);
    for (std::size_t n = 3600; n < values.size(); ++n) CHECK(values[n] == 0.0);
}

void test_release_time_sets_how_long_the_fall_takes() {
    struct Case {
        double seconds;
        int rate;
    };
    for (const Case& c : {Case{0.001, 48000}, Case{0.001, 8000}, Case{0.05, 44100},
                          Case{0.3, 48000}, Case{5.0, 8000}, Case{5.0, 192000}}) {
        const double release_samples = c.seconds * c.rate;
        const std::size_t held = 300;  // the 1 ms attack is over
        const auto count = held + static_cast<std::size_t>(release_samples) + 100;
        const std::vector<double> values = released_levels(0.001, c.seconds, c.rate, held, count);
        bool in_step = true;
        for (std::size_t n = held; n < count; ++n) {
            const double expected =
                std::max(0.0, 1.0 - static_cast<double>(n - held) / release_samples);
            if (std::fabs(values[n] - expected) > 1e-12) in_step = false;
            if (values[n] > values[n - 1]) in_step = false;
        }
        CHECK(in_step);
        CHECK(values[held] == 1.0);
        CHECK(values.back() == 0.0);
    }
}

// 1 ms at 44100 samples per second is 44.1 samples: the 44th sample after
// the release began is not quite silent and the 45th is.
void test_release_that_ends_between_two_samples() {
    const std::vector<double> values = released_levels(0.001, 0.001, 44100, 100, 200);
    CHECK(std::fabs(values[144] - (1.0 - 44.0 / 44.1)) < 1e-12);
    CHECK(values[144] > 0.0);
    CHECK(values[145] == 0.0);
}

void test_release_happens_once() {
    // A second release() does not start the fall again.
    Envelope envelope(0.001, 0.01, 48000);  // 480 samples of release
    for (int n = 0; n < 100; ++n) envelope.next();
    envelope.release();
    for (int n = 0; n < 240; ++n) envelope.next();
    envelope.release();
    CHECK(std::fabs(envelope.next() - 0.5) < 1e-12);

    // Released before it has begun, it has nothing to fall from.
    Envelope unplayed(0.001, 0.01, 48000);
    unplayed.release();
    for (int n = 0; n < 600; ++n) CHECK(unplayed.next() == 0.0);

    // One made without a release time is silent at once.
    Envelope abrupt(0.001, 48000);
    for (int n = 0; n < 100; ++n) abrupt.next();
    abrupt.release();
    CHECK(abrupt.next() == 0.0);
}

// With a release of 0.1 seconds, 4800 samples, and a stop of 5 ms, 240.
void test_stop_is_a_straight_fall_from_the_level_reached() {
    // Partway through the release: after 1200 samples of it the level is
    // three quarters, and the stop falls from there.
    Envelope releasing(0.001, 0.1, 48000);
    for (int n = 0; n < 100; ++n) releasing.next();
    releasing.release();
    for (int n = 0; n < 1200; ++n) releasing.next();
    releasing.stop(0.005);
    double worst = 0.0;
    for (int n = 0; n < 240; ++n) {
        worst = std::max(worst, std::fabs(releasing.next() - 0.75 * (1.0 - n / 240.0)));
    }
    CHECK(worst < 1e-12);
    for (int n = 0; n < 5000; ++n) CHECK(releasing.next() == 0.0);

    // On the sample the release starts, and while the note is held: from 1.
    Envelope just_released(0.001, 0.1, 48000);
    for (int n = 0; n < 100; ++n) just_released.next();
    just_released.release();
    just_released.stop(0.005);
    CHECK(just_released.next() == 1.0);
    CHECK(std::fabs(just_released.next() - 239.0 / 240.0) < 1e-12);

    Envelope held(0.001, 0.1, 48000);
    for (int n = 0; n < 100; ++n) held.next();
    held.stop(0.005);
    CHECK(held.next() == 1.0);
    for (int n = 1; n < 120; ++n) held.next();
    CHECK(std::fabs(held.next() - 0.5) < 1e-12);
    // A release after it does not start the fall again.
    held.release();
    CHECK(std::fabs(held.next() - 119.0 / 240.0) < 1e-12);
    for (int n = 122; n < 240; ++n) held.next();
    CHECK(held.next() == 0.0);

    // Partway up the attack: from the level the climb has reached.
    Envelope climbing(0.1, 0.1, 48000);
    for (int n = 0; n < 1200; ++n) climbing.next();
    climbing.stop(0.001);  // 48 samples
    CHECK(std::fabs(climbing.next() - 0.25) < 1e-12);
    for (int n = 1; n < 47; ++n) climbing.next();
    CHECK(std::fabs(climbing.next() - 0.25 / 48.0) < 1e-12);
    CHECK(climbing.next() == 0.0);
}

void test_same_levels_every_time() {
    CHECK(levels(0.05, 48000, 4000) == levels(0.05, 48000, 4000));
    CHECK(released_levels(0.05, 0.02, 48000, 3000, 5000) == released_levels(0.05, 0.02, 48000, 3000, 5000));
}

}  // namespace

int main() {
    test_attack_is_a_straight_climb_to_1();
    test_attack_time_sets_how_long_the_climb_takes();
    test_attack_that_ends_between_two_samples();
    test_release_is_a_straight_fall_to_0();
    test_release_during_the_attack_falls_from_the_level_reached();
    test_release_time_sets_how_long_the_fall_takes();
    test_release_that_ends_between_two_samples();
    test_release_happens_once();
    test_stop_is_a_straight_fall_from_the_level_reached();
    test_same_levels_every_time();
    return check_result();
}
