#include "check.h"
#include "measure.h"
#include "oscillator.h"

#include <cmath>
#include <cstddef>
#include <vector>

namespace {

const double kPi = 3.14159265358979323846;

std::vector<float> render(Wave wave, double hz, int sample_rate, std::size_t count) {
    std::vector<float> samples(count);
    Oscillator oscillator(wave, hz, sample_rate);
    for (float& sample : samples) sample = static_cast<float>(oscillator.next());
    return samples;
}

// A square with no band-limiting, to compare against.
std::vector<float> plain_square(double hz, int sample_rate, std::size_t count) {
    std::vector<float> samples(count);
    for (std::size_t n = 0; n < count; ++n) {
        const double cycles = hz * static_cast<double>(n) / sample_rate;
        samples[n] = cycles - std::floor(cycles) < 0.5 ? 1.0f : -1.0f;
    }
    return samples;
}

// A saw with no band-limiting, to compare against.
std::vector<float> plain_saw(double hz, int sample_rate, std::size_t count) {
    std::vector<float> samples(count);
    for (std::size_t n = 0; n < count; ++n) {
        const double cycles = hz * static_cast<double>(n) / sample_rate + 0.5;
        samples[n] = static_cast<float>(2.0 * (cycles - std::floor(cycles)) - 1.0);
    }
    return samples;
}

// A triangle with plain corners, to compare against.
std::vector<float> plain_triangle(double hz, int sample_rate, std::size_t count) {
    std::vector<float> samples(count);
    for (std::size_t n = 0; n < count; ++n) {
        const double cycles = hz * static_cast<double>(n) / sample_rate + 0.25;
        samples[n] = static_cast<float>(1.0 - 4.0 * std::fabs(cycles - std::floor(cycles) - 0.5));
    }
    return samples;
}

// How tall the k-th overtone of each wave is, for a wave of height 1.
double square_overtone(int k) { return 4.0 / (kPi * k); }
double saw_overtone(int k) { return 2.0 / (kPi * k); }
double triangle_overtone(int k) { return 8.0 / (kPi * kPi * k * k); }

// Where a frequency above half the sample rate is heard instead.
double folded(double hz, int sample_rate) {
    const double within = std::fmod(hz, sample_rate);
    return within > sample_rate / 2.0 ? sample_rate - within : within;
}

bool near(double value, double expected, double tolerance) {
    return std::fabs(value - expected) <= tolerance;
}

void test_sine_is_a_sine() {
    for (double hz : {440.0, 261.63, 19999.9}) {
        Oscillator oscillator(Wave::Sine, hz, 48000);
        double worst = 0.0;
        for (int n = 0; n < 48000; ++n) {
            const double expected = std::sin(2.0 * kPi * hz * n / 48000.0);
            worst = std::max(worst, std::fabs(oscillator.next() - expected));
        }
        CHECK(worst < 1e-9);
    }
}

void test_pitch_of_each_wave() {
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        const std::vector<float> a4 = render(wave, 440.0, 48000, 48000);
        const Pitch pitch = strongest_frequency(a4.data(), a4.size(), 48000);
        CHECK(pitch.found);
        CHECK(near(pitch.hz, 440.0, 0.01));

        // Not a whole number of samples per cycle, at another sample rate.
        const std::vector<float> c4 = render(wave, 261.63, 44100, 44100);
        const Pitch other = strongest_frequency(c4.data(), c4.size(), 44100);
        CHECK(other.found);
        CHECK(near(other.hz, 261.63, 0.01));
    }
}

void test_each_wave_starts_at_zero_going_up() {
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        Oscillator oscillator(wave, 440.0, 48000);
        CHECK(oscillator.next() == 0.0);
        CHECK(oscillator.next() > 0.0);
    }
}

void test_square_is_two_flat_levels() {
    // 100.7 Hz: about 477 samples per cycle, with the edges falling between
    // samples at a different place each time.
    const std::size_t count = 48000;
    Oscillator oscillator(Wave::Square, 100.7, 48000);
    std::size_t high = 0;
    std::size_t low = 0;
    std::size_t between = 0;
    bool inside = true;
    for (std::size_t n = 0; n < count; ++n) {
        const double value = oscillator.next();
        if (value == 1.0) {
            ++high;
        } else if (value == -1.0) {
            ++low;
        } else {
            ++between;
        }
        if (!(value >= -1.0 && value <= 1.0)) inside = false;
    }
    CHECK(inside);

    // 100.7 cycles have 202 edges, and each moves at most the two samples
    // around it. Everything else is exactly +1 or -1.
    CHECK(between >= 202);
    CHECK(between <= 2 * 202);
    // The last 0.7 of a cycle is 0.5 high and 0.2 low.
    CHECK(near(static_cast<double>(high) - static_cast<double>(low), 0.3 * 48000 / 100.7, 3.0));
}

void test_square_and_triangle_halves_mirror_each_other() {
    // 100 Hz is 480 samples per cycle: the second half is the first upside down.
    for (Wave wave : {Wave::Square, Wave::Triangle}) {
        const std::vector<float> samples = render(wave, 100.0, 48000, 48000);
        double worst = 0.0;
        double sum = 0.0;
        for (std::size_t n = 0; n + 240 < samples.size(); ++n) {
            worst = std::max(worst, std::fabs(static_cast<double>(samples[n]) + samples[n + 240]));
        }
        for (float sample : samples) sum += sample;
        CHECK(worst < 1e-6);
        CHECK(std::fabs(sum / static_cast<double>(samples.size())) < 1e-6);
    }
}

// The overtones of a 440 Hz note up to the 9th are as tall as `height` says.
// Smoothing the edges or corners takes a little off the high ones and never
// adds. `every` is 2 for a wave with only odd overtones, and then the even
// ones are absent.
void check_overtones(Wave wave, double (*height)(int), int every) {
    const std::vector<float> samples = render(wave, 440.0, 48000, 48000);
    for (int k = 1; k <= 9; k += every) {
        const double level = level_at(samples.data(), samples.size(), 48000, 440.0 * k);
        CHECK(level <= 1.001 * height(k));
        CHECK(level >= 0.97 * height(k));
    }
    if (every != 2) return;
    for (int k = 2; k <= 10; k += 2) {
        CHECK(level_at(samples.data(), samples.size(), 48000, 440.0 * k) < 0.0001);
    }
}

// A square holds only odd overtones, the k-th at 4/(pi k) of its height.
void test_square_overtones() {
    check_overtones(Wave::Square, square_overtone, 2);
}

// A 3100 Hz note has room under 24000 Hz for its first 7 overtones. Later
// ones come back as false tones: the 8th at 23200 Hz, the 9th at 20100, the
// 10th at 17000, the 13th at 7700, the 15th at 1500 and so on. `plain` is the
// same wave with plain edges or corners, `height` how tall each overtone is,
// and `every` is 2 for a wave with only odd overtones.
void check_false_tones_are_quiet(Wave wave, const std::vector<float>& plain, double (*height)(int),
                                 int every) {
    const int rate = 48000;
    const std::vector<float> samples = render(wave, 3100.0, rate, 48000);
    const double fundamental = level_at(samples.data(), samples.size(), rate, 3100.0);

    for (int k = 8 + every - 1; k <= 41; k += every) {
        const double hz = folded(3100.0 * k, rate);
        const double level = level_at(samples.data(), samples.size(), rate, hz);
        const double plain_level = level_at(plain.data(), plain.size(), rate, hz);

        // The plain wave really does have a false tone here.
        CHECK(plain_level > 0.5 * height(k));
        // Ours is under half of it everywhere, under a third below 21000 Hz,
        // and under a twentieth below 10000 Hz, where it is also more than
        // 46 dB below the note itself.
        CHECK(level < plain_level / 2.0);
        if (hz < 21000.0) CHECK(level < plain_level / 3.0);
        if (hz < 10000.0) {
            CHECK(level < plain_level / 20.0);
            CHECK(level < fundamental / 200.0);
        }
    }

    // The overtones that do fit are still there.
    for (int k = 1; k <= 5; k += every) {
        CHECK(level_at(samples.data(), samples.size(), rate, 3100.0 * k) > 0.65 * height(k));
    }
}

void test_square_false_tones_are_quiet() {
    check_false_tones_are_quiet(Wave::Square, plain_square(3100.0, 48000, 48000), square_overtone, 2);
}

// Away from its edge a saw climbs by the same amount every sample.
void test_saw_is_a_straight_climb() {
    // 100.7 Hz: about 477 samples per cycle, with the edge falling between
    // samples at a different place each time.
    const double climb = 2.0 * 100.7 / 48000.0;
    Oscillator oscillator(Wave::Saw, 100.7, 48000);
    double previous = oscillator.next();
    double highest = previous;
    double lowest = previous;
    std::size_t off_the_line = 0;
    double largest_fall = 0.0;
    for (std::size_t n = 1; n < 48000; ++n) {
        const double value = oscillator.next();
        if (std::fabs(value - previous - climb) > 1e-12) ++off_the_line;
        largest_fall = std::max(largest_fall, previous - value);
        highest = std::max(highest, value);
        lowest = std::min(lowest, value);
        previous = value;
    }

    // 100.7 cycles have 101 edges. Each moves at most the two samples around
    // it, which changes at most three steps.
    CHECK(off_the_line >= 101);
    CHECK(off_the_line <= 3 * 101);

    // It runs from just under +1 to just over -1, and the fall is spread
    // over two samples: at most 1.5, where a plain saw falls by nearly 2.
    CHECK(highest < 1.0);
    CHECK(highest > 1.0 - 1.5 * climb);
    CHECK(lowest > -1.0);
    CHECK(lowest < -1.0 + 1.5 * climb);
    CHECK(largest_fall > 1.0);
    CHECK(largest_fall <= 1.5);
}

void test_saw_backwards_is_the_saw_upside_down() {
    // 100 Hz is 480 samples per cycle, so 48000 samples are 100 whole cycles.
    const std::vector<float> samples = render(Wave::Saw, 100.0, 48000, 48000);
    double worst = 0.0;
    double sum = 0.0;
    for (std::size_t n = 1; n < samples.size(); ++n) {
        worst = std::max(worst,
                         std::fabs(static_cast<double>(samples[n]) + samples[samples.size() - n]));
    }
    for (float sample : samples) sum += sample;
    CHECK(worst < 1e-6);
    CHECK(std::fabs(sum / static_cast<double>(samples.size())) < 1e-6);
}

// A saw holds every overtone, the k-th at 2/(pi k) of its height.
void test_saw_overtones() {
    check_overtones(Wave::Saw, saw_overtone, 1);
}

void test_saw_false_tones_are_quiet() {
    check_false_tones_are_quiet(Wave::Saw, plain_saw(3100.0, 48000, 48000), saw_overtone, 1);
}

// A triangle is two straight lines: away from its corners every sample is
// the same amount above the one before, or the same amount below.
void test_triangle_is_two_straight_lines() {
    // 100.7 Hz: about 477 samples per cycle, with the corners falling
    // between samples at a different place each time.
    const double slope = 4.0 * 100.7 / 48000.0;
    Oscillator oscillator(Wave::Triangle, 100.7, 48000);
    double previous = oscillator.next();
    double highest = previous;
    double lowest = previous;
    double largest_move = 0.0;
    std::size_t up = 0;
    std::size_t down = 0;
    std::size_t turning = 0;
    for (std::size_t n = 1; n < 48000; ++n) {
        const double value = oscillator.next();
        const double move = value - previous;
        if (std::fabs(move - slope) <= 1e-12) {
            ++up;
        } else if (std::fabs(move + slope) <= 1e-12) {
            ++down;
        } else {
            ++turning;
        }
        largest_move = std::max(largest_move, std::fabs(move));
        highest = std::max(highest, value);
        lowest = std::min(lowest, value);
        previous = value;
    }

    // 100.7 cycles have 201 corners. Each moves at most the two samples
    // around it, which changes at most three steps.
    CHECK(turning >= 201);
    CHECK(turning <= 3 * 201);
    // The last 0.7 of a cycle goes up for 0.25 and down for 0.45.
    CHECK(near(static_cast<double>(down) - static_cast<double>(up), 0.2 * 48000 / 100.7, 4.0));

    // There is no jump anywhere: it never moves faster than its two lines.
    CHECK(largest_move <= slope + 1e-12);
    // The corners are rounded, so it turns just short of +1 and -1.
    CHECK(highest < 1.0);
    CHECK(highest > 1.0 - slope);
    CHECK(lowest > -1.0);
    CHECK(lowest < -1.0 + slope);
}

// A triangle holds only odd overtones, and they die away fast: the k-th is
// at 8 / (pi k)^2 of its height.
void test_triangle_overtones() {
    check_overtones(Wave::Triangle, triangle_overtone, 2);
}

// A corner is not a jump, but it too has overtones that do not fit.
void test_triangle_false_tones_are_quiet() {
    check_false_tones_are_quiet(Wave::Triangle, plain_triangle(3100.0, 48000, 48000),
                                triangle_overtone, 2);
}

void test_same_samples_every_time() {
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        CHECK(render(wave, 261.63, 48000, 20000) == render(wave, 261.63, 48000, 20000));
    }
}

void test_extreme_pitches_stay_in_range() {
    struct Case {
        double hz;
        int rate;
    };
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        for (const Case& c : {Case{0.001, 8000}, Case{0.5, 48000}, Case{12000.0, 48000},
                              Case{23999.9, 48000}, Case{95999.0, 192000}}) {
            Oscillator oscillator(wave, c.hz, c.rate);
            bool inside = true;
            for (int n = 0; n < 100000; ++n) {
                const double value = oscillator.next();
                if (!(value >= -1.0 && value <= 1.0)) inside = false;
            }
            CHECK(inside);
        }
    }
}

}  // namespace

int main() {
    test_sine_is_a_sine();
    test_pitch_of_each_wave();
    test_each_wave_starts_at_zero_going_up();
    test_square_is_two_flat_levels();
    test_square_and_triangle_halves_mirror_each_other();
    test_square_overtones();
    test_square_false_tones_are_quiet();
    test_saw_is_a_straight_climb();
    test_saw_backwards_is_the_saw_upside_down();
    test_saw_overtones();
    test_saw_false_tones_are_quiet();
    test_triangle_is_two_straight_lines();
    test_triangle_overtones();
    test_triangle_false_tones_are_quiet();
    test_same_samples_every_time();
    test_extreme_pitches_stay_in_range();
    return check_result();
}
