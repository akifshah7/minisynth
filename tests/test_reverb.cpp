#include "check.h"
#include "measure.h"
#include "oscillator.h"
#include "reverb.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace {

const int kRate = 48000;
const double kPi = 3.14159265358979323846;

// What comes out of a reverb for what goes in, followed by silence going
// in, `count` samples in all.
std::vector<float> reverbed(const std::vector<float>& in, double seconds, std::size_t count) {
    Reverb reverb(seconds, kRate);
    std::vector<float> out(count);
    for (std::size_t n = 0; n < count; ++n) out[n] = reverb.next(n < in.size() ? in[n] : 0.0f);
    return out;
}

// A tenth of a second of a sine on A4 at 0.5, faded in and out over 5 ms.
std::vector<float> short_sound() {
    std::vector<float> sound(4800);
    for (std::size_t n = 0; n < sound.size(); ++n) {
        const double fade = std::min(1.0, std::min(n / 240.0, (4800.0 - n) / 240.0));
        sound[n] = static_cast<float>(0.5 * fade * std::sin(2.0 * kPi * 440.0 * n / kRate));
    }
    return sound;
}

double loudness(const std::vector<float>& samples, std::size_t from, std::size_t to) {
    double squares = 0.0;
    for (std::size_t n = from; n < to; ++n) squares += static_cast<double>(samples[n]) * samples[n];
    return std::sqrt(squares / static_cast<double>(to - from));
}

void test_tail_is_played_for_twice_the_time() {
    CHECK(reverb_tail_samples(2.0, kRate) == 192000);
    CHECK(reverb_tail_samples(0.2, kRate) == 19200);
    CHECK(reverb_tail_samples(10.0, kRate) == 960000);
    CHECK(reverb_tail_samples(0.25001, kRate) == 24001);
}

void test_silence_stays_silent() {
    const std::vector<float> out = reverbed({}, 2.0, 10000);
    CHECK(std::all_of(out.begin(), out.end(), [](float sample) { return sample == 0.0f; }));
}

// One sample of sound comes out at once as it went in. Its tail begins
// when the shortest of the reverb's delays first comes round, 1427 samples
// later, and is at most a quarter as tall.
void test_sound_passes_and_the_tail_begins_30_ms_later() {
    for (double seconds : {kMinReverbSeconds, 2.0, kMaxReverbSeconds}) {
        const std::vector<float> out = reverbed({0.8f}, seconds, 48000);
        CHECK(out[0] == 0.8f);
        CHECK(std::all_of(out.begin() + 1, out.begin() + 1427, [](float sample) { return sample == 0.0f; }));
        CHECK(out[1427] != 0.0f);
        const float tallest = *std::max_element(out.begin() + 1, out.end(),
                                                [](float a, float b) { return std::fabs(a) < std::fabs(b); });
        CHECK(std::fabs(tallest) <= 0.8f * 0.25f && std::fabs(tallest) >= 0.8f * 0.01f);
    }
    // A longer sound is itself until then.
    const std::vector<float> sound = short_sound();
    const std::vector<float> out = reverbed(sound, 2.0, 4800);
    CHECK(std::equal(out.begin(), out.begin() + 1427, sound.begin()));
    CHECK(!std::equal(out.begin() + 1427, out.end(), sound.begin() + 1427));
}

// The time is how long the tail takes to fall by 60 dB. Measured on the
// tail of one sample of sound, from the moment after it: the time asked
// for and 0.03 seconds more, which is the wait before the tail begins.
void test_the_tail_of_one_sample_falls_60_db_over_the_time() {
    double last = 0.0;
    for (double seconds : {kMinReverbSeconds, 0.5, 1.0, 2.0, 5.0, kMaxReverbSeconds}) {
        const std::size_t count = 1 + reverb_tail_samples(seconds, kRate);
        const std::vector<float> out = reverbed({1.0f}, seconds, count);
        const double fall = seconds_to_fall(out.data(), out.size(), kRate, 1, 60.0);
        CHECK(std::fabs(fall - seconds - 0.028) <= 0.006);
        // And evenly: 15 dB in each quarter of it.
        for (int quarter = 1; quarter <= 3; ++quarter) {
            const double part = seconds_to_fall(out.data(), out.size(), kRate, 1, 15.0 * quarter);
            CHECK(std::fabs(part - 0.25 * quarter * seconds - 0.028) <= 0.012);
        }
        CHECK(fall > last);  // a longer time rings for longer
        last = fall;
    }
}

// The tail of a short sound, measured from where the sound stops: a tenth
// of a second of a sine on A4. It flutters, so it is less even than the
// tail of one sample, and takes within a tenth of the time asked for.
void test_the_tail_of_a_short_sound() {
    const std::vector<float> sound = short_sound();
    double last_start = 0.0;
    for (double seconds : {kMinReverbSeconds, 0.5, 1.0, 2.0, 5.0, kMaxReverbSeconds}) {
        const std::size_t count = sound.size() + reverb_tail_samples(seconds, kRate);
        const std::vector<float> out = reverbed(sound, seconds, count);
        const double fall = seconds_to_fall(out.data(), out.size(), kRate, sound.size(), 60.0);
        CHECK(fall >= 0.85 * seconds && fall <= 1.05 * seconds);

        // The tail starts out 21 dB under the sound at the shortest time
        // and 11 dB under it at the longest, and louder the longer the
        // time.
        const double start = 20.0 * std::log10(loudness(out, 4800, 7200) / loudness(sound, 240, 4560));
        CHECK(start >= -22.0 && start <= -9.0);
        CHECK(last_start == 0.0 || start > last_start);
        last_start = start;

        // By the end of the samples, twice the time, nothing is left that
        // a 16-bit file could hold.
        bool gone = true;
        for (std::size_t n = count - 2400; n < count; ++n) gone = gone && std::fabs(out[n]) < 0.5f / 32767.0f;
        CHECK(gone);
    }
}

void test_twice_the_sound_in_is_twice_out() {
    const std::vector<float> sound = short_sound();
    std::vector<float> twice = sound;
    for (float& sample : twice) sample *= 2.0f;
    const std::vector<float> one = reverbed(sound, 1.5, 96000);
    const std::vector<float> two = reverbed(twice, 1.5, 96000);
    bool doubled = true;
    for (std::size_t n = 0; n < one.size(); ++n) doubled = doubled && two[n] == 2.0f * one[n];
    CHECK(doubled);
    CHECK(reverbed(sound, 1.5, 96000) == one);  // the same again
}

// A sound that goes on builds the reverb up, most of all at the longest
// time and on a pitch one of its delays rings at. Every wave at several
// pitches for two seconds, at the shortest and longest times: no invalid
// numbers, and never more than 9 times the height of the wave.
void test_extremes_give_valid_numbers() {
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        // The last has 20 cycles to one trip round the shortest delay.
        for (double hz : {16.35, 110.0, 440.0, 3520.0, 15804.0, 20.0 * 48000.0 / 1427.0}) {
            for (double seconds : {kMinReverbSeconds, kMaxReverbSeconds}) {
                Oscillator oscillator(wave, hz, kRate);
                Reverb reverb(seconds, kRate);
                bool in_range = true;
                for (int n = 0; n < 2 * kRate; ++n) {
                    const float out = reverb.next(static_cast<float>(oscillator.next()));
                    in_range = in_range && out >= -9.0f && out <= 9.0f;
                }
                CHECK(in_range);  // false for an invalid number too
            }
        }
    }
    // The worst found: a square with 5 cycles to one trip round the second
    // delay, 134.6 Hz, held for 20 seconds at the longest time, is 8.7
    // times its height. At the shortest time it is 1.4 times.
    const auto tallest = [](double seconds, int samples) {
        Oscillator oscillator(Wave::Square, 5.0 * 48000.0 / 1783.0, kRate);
        Reverb reverb(seconds, kRate);
        double peak = 0.0;
        for (int n = 0; n < samples; ++n) {
            peak = std::max(peak, std::fabs(static_cast<double>(reverb.next(static_cast<float>(oscillator.next())))));
        }
        return peak;
    };
    CHECK(std::fabs(tallest(kMaxReverbSeconds, 20 * kRate) - 8.7) <= 0.1);
    CHECK(std::fabs(tallest(kMinReverbSeconds, 2 * kRate) - 1.39) <= 0.02);
}

}  // namespace

int main() {
    test_tail_is_played_for_twice_the_time();
    test_silence_stays_silent();
    test_sound_passes_and_the_tail_begins_30_ms_later();
    test_the_tail_of_one_sample_falls_60_db_over_the_time();
    test_the_tail_of_a_short_sound();
    test_twice_the_sound_in_is_twice_out();
    test_extremes_give_valid_numbers();
    return check_result();
}
