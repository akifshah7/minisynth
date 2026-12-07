#include "check.h"
#include "measure.h"

#include <cmath>
#include <vector>

namespace {

const double kTwoPi = 6.283185307179586476925;

std::vector<float> tone(double hz, double amplitude, int count, int sample_rate) {
    std::vector<float> samples(static_cast<std::size_t>(count));
    for (int n = 0; n < count; ++n) {
        samples[static_cast<std::size_t>(n)] =
            static_cast<float>(amplitude * std::sin(kTwoPi * hz * n / sample_rate));
    }
    return samples;
}

void add(std::vector<float>& into, const std::vector<float>& other) {
    for (std::size_t i = 0; i < into.size(); ++i) into[i] += other[i];
}

bool near(double value, double expected, double tolerance) {
    return std::fabs(value - expected) <= tolerance;
}

void test_level_at() {
    const std::vector<float> a = tone(440.0, 0.5, 48000, 48000);
    CHECK(near(level_at(a.data(), a.size(), 48000, 440.0), 0.5, 0.0005));
    CHECK(level_at(a.data(), a.size(), 48000, 220.0) < 0.00001);
    CHECK(level_at(a.data(), a.size(), 48000, 450.0) < 0.00001);
    CHECK(level_at(a.data(), a.size(), 48000, 880.0) < 0.00001);

    // Not a whole number of cycles in the block.
    const std::vector<float> c = tone(261.63, 0.8, 30000, 44100);
    CHECK(near(level_at(c.data(), c.size(), 44100, 261.63), 0.8, 0.0008));

    // Two tones at once are measured separately.
    std::vector<float> two = tone(300.0, 0.2, 48000, 48000);
    add(two, tone(700.0, 0.6, 48000, 48000));
    CHECK(near(level_at(two.data(), two.size(), 48000, 300.0), 0.2, 0.0002));
    CHECK(near(level_at(two.data(), two.size(), 48000, 700.0), 0.6, 0.0006));

    CHECK(level_at(nullptr, 0, 48000, 440.0) == 0.0);
}

void check_finds(double hz, double amplitude, int count, int sample_rate, double tolerance_hz) {
    const std::vector<float> samples = tone(hz, amplitude, count, sample_rate);
    const Pitch pitch = strongest_frequency(samples.data(), samples.size(), sample_rate);
    CHECK(pitch.found);
    CHECK(near(pitch.hz, hz, tolerance_hz));
    CHECK(near(pitch.level, amplitude, 0.002 * amplitude));
    if (!near(pitch.hz, hz, tolerance_hz)) {
        std::fprintf(stderr, "  wanted %g Hz, found %.6f Hz\n", hz, pitch.hz);
    }
}

void test_strongest_frequency_of_one_tone() {
    check_finds(440.0, 0.5, 48000, 48000, 0.001);
    check_finds(261.63, 0.5, 48000, 48000, 0.001);
    check_finds(1000.0, 1.0, 44100, 44100, 0.001);
    check_finds(55.0, 0.25, 48000, 48000, 0.001);
    check_finds(15000.0, 0.5, 48000, 48000, 0.001);
    check_finds(23900.0, 0.5, 48000, 48000, 0.001);
    check_finds(30000.0, 0.5, 96000, 96000, 0.001);
    check_finds(440.0, 0.001, 48000, 48000, 0.001);
    check_finds(440.0, 0.5, 4800, 48000, 0.01);   // a tenth of a second
    check_finds(1000.0, 0.5, 480, 48000, 0.5);    // ten cycles
    check_finds(440.0, 0.5, 240000, 48000, 0.001);
}

void test_strongest_of_several() {
    std::vector<float> two = tone(300.0, 0.2, 48000, 48000);
    add(two, tone(700.0, 0.6, 48000, 48000));
    const Pitch louder = strongest_frequency(two.data(), two.size(), 48000);
    CHECK(louder.found);
    CHECK(near(louder.hz, 700.0, 0.001));
    CHECK(near(louder.level, 0.6, 0.001));

    // A naive square wave: the fundamental is its strongest part, at 4/pi
    // times the height of the square.
    std::vector<float> square(48000);
    for (std::size_t n = 0; n < square.size(); ++n) {
        square[n] = std::sin(kTwoPi * 220.0 * static_cast<double>(n) / 48000.0) >= 0.0 ? 0.5f : -0.5f;
    }
    const Pitch fundamental = strongest_frequency(square.data(), square.size(), 48000);
    CHECK(fundamental.found);
    CHECK(near(fundamental.hz, 220.0, 0.01));
    CHECK(near(fundamental.level, 0.5 * 4.0 / 3.14159265358979, 0.002));
}

void test_constant_offset_is_not_a_pitch() {
    std::vector<float> shifted = tone(440.0, 0.1, 48000, 48000);
    for (float& sample : shifted) sample += 0.7f;
    const Pitch pitch = strongest_frequency(shifted.data(), shifted.size(), 48000);
    CHECK(pitch.found);
    CHECK(near(pitch.hz, 440.0, 0.001));
}

void test_nothing_to_find() {
    const std::vector<float> silence(48000, 0.0f);
    CHECK(!strongest_frequency(silence.data(), silence.size(), 48000).found);

    const std::vector<float> constant(48000, 0.5f);
    CHECK(!strongest_frequency(constant.data(), constant.size(), 48000).found);

    const std::vector<float> tiny = tone(1000.0, 0.5, 15, 48000);
    CHECK(!strongest_frequency(tiny.data(), tiny.size(), 48000).found);

    CHECK(!strongest_frequency(nullptr, 0, 48000).found);
}

// A tone that falls by 60 dB a second, switched on at sample 4800: what is
// still to come falls at the same rate, so it is 60 dB down after a second,
// 20 dB after a third, from wherever it is measured.
void test_seconds_to_fall() {
    std::vector<float> samples(4 * 48000, 0.0f);
    for (std::size_t n = 4800; n < samples.size(); ++n) {
        const double seconds = static_cast<double>(n - 4800) / 48000.0;
        samples[n] = static_cast<float>(0.5 * std::pow(10.0, -3.0 * seconds) * std::sin(kTwoPi * 440.0 * seconds));
    }
    CHECK(near(seconds_to_fall(samples.data(), samples.size(), 48000, 4800, 60.0), 1.0, 0.002));
    CHECK(near(seconds_to_fall(samples.data(), samples.size(), 48000, 4800, 20.0), 1.0 / 3.0, 0.002));
    CHECK(near(seconds_to_fall(samples.data(), samples.size(), 48000, 4800 + 24000, 60.0), 1.0, 0.002));
    CHECK(near(seconds_to_fall(samples.data(), samples.size(), 48000, 4800, 6.0), 0.1, 0.002));
    // Twice as loud is the same fall.
    std::vector<float> louder = samples;
    for (float& sample : louder) sample *= 2.0f;
    CHECK(seconds_to_fall(louder.data(), louder.size(), 48000, 4800, 60.0) ==
          seconds_to_fall(samples.data(), samples.size(), 48000, 4800, 60.0));

    // A sound that stops at once has fallen at once.
    std::vector<float> burst(48000, 0.0f);
    for (std::size_t n = 0; n < 4800; ++n) burst[n] = 0.5f;
    CHECK(near(seconds_to_fall(burst.data(), burst.size(), 48000, 0, 60.0), 0.1, 0.0005));
    // No fall to find: silence, a start past the end, and a start after
    // the sound.
    const std::vector<float> silence(48000, 0.0f);
    CHECK(seconds_to_fall(silence.data(), silence.size(), 48000, 0, 60.0) == -1.0);
    CHECK(seconds_to_fall(burst.data(), burst.size(), 48000, 48000, 60.0) == -1.0);
    CHECK(seconds_to_fall(burst.data(), burst.size(), 48000, 10000, 60.0) == -1.0);
    // From samples that stop half a second into the falling tone, the fall
    // comes out too short.
    const double cut_short = seconds_to_fall(samples.data(), 4800 + 24000, 48000, 4800, 60.0);
    CHECK(cut_short > 0.4 && cut_short < 0.5);
}

}  // namespace

int main() {
    test_level_at();
    test_strongest_frequency_of_one_tone();
    test_strongest_of_several();
    test_constant_offset_is_not_a_pitch();
    test_nothing_to_find();
    test_seconds_to_fall();
    return check_result();
}
