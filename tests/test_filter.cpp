#include "check.h"
#include "filter.h"
#include "measure.h"
#include "note.h"
#include "oscillator.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace {

const int kRate = 48000;

double db(double ratio) {
    return 20.0 * std::log10(ratio);
}

// `count` samples of a wave of height 1 through a filter. With `cutoff` 0
// the wave is left as it is.
std::vector<float> filtered_wave(Wave wave, double hz, double cutoff, std::size_t count,
                                 double resonance = 0.0) {
    std::vector<float> samples(count);
    Oscillator oscillator(wave, hz, kRate);
    LowPass filter(cutoff > 0.0 ? cutoff : 1000.0, resonance, kRate);
    for (float& sample : samples) {
        const double in = oscillator.next();
        sample = static_cast<float>(cutoff > 0.0 ? filter.next(in) : in);
    }
    return samples;
}

// How much of a sine at `hz` of height 1 comes through the filter: 1 if it
// passes unchanged. Measured over the second half of `seconds`, when the
// filter has settled.
double gain(double cutoff, double hz, double seconds = 2.0, double resonance = 0.0) {
    const auto count = static_cast<std::size_t>(seconds * kRate);
    const std::vector<float> samples = filtered_wave(Wave::Sine, hz, cutoff, count, resonance);
    return level_at(samples.data() + count / 2, count / 2, kRate, hz);
}

void test_below_the_cutoff_passes_and_above_it_falls_12_db_an_octave() {
    // Three octaves, two and one under a cutoff of 500 Hz.
    CHECK(std::fabs(gain(500.0, 62.5) - 1.0) <= 0.001);
    CHECK(std::fabs(gain(500.0, 125.0) - 1.0) <= 0.003);
    CHECK(std::fabs(db(gain(500.0, 250.0)) + 0.26) <= 0.02);
    // Nothing is louder than it went in.
    for (double hz : {20.0, 62.5, 125.0, 250.0, 353.0, 420.0, 500.0}) CHECK(gain(500.0, hz) <= 1.0001);

    // One, two and three octaves over it. Each octave is 12 dB down on the
    // one before, and a little more as it nears half the sample rate.
    const double one = db(gain(500.0, 1000.0));
    const double two = db(gain(500.0, 2000.0));
    const double three = db(gain(500.0, 4000.0));
    CHECK(std::fabs(one + 12.3) <= 0.1);
    CHECK(one - two >= 11.8 && one - two <= 12.2);
    CHECK(two - three >= 12.0 && two - three <= 12.5);
    CHECK(std::fabs(three + 36.5) <= 0.2);
}

void test_the_cutoff_is_where_it_is_asked_for() {
    // At the cutoff the level is 3.01 dB down, 0.7071 of what went in, all
    // the way up the range of the knob.
    for (double cutoff : {kMinCutoffHz, 100.0, 800.0, 5000.0, 12000.0, kMaxCutoffHz}) {
        // The lowest cutoffs take longest to settle.
        const double seconds = cutoff < 50.0 ? 8.0 : 2.0;
        CHECK(std::fabs(gain(cutoff, cutoff, seconds) - 0.70711) <= 0.0005);
        // An octave under it is nearly untouched, and an octave over it,
        // where there is one, is well down.
        CHECK(std::fabs(db(gain(cutoff, cutoff / 2.0, seconds)) + 0.26) <= 0.26);
        if (cutoff * 2.0 < 0.45 * kRate) CHECK(db(gain(cutoff, cutoff * 2.0, seconds)) <= -12.2);
    }
}

// The check the design asks for: the overtones of a saw under the cutoff
// keep their level and those well over it fall by 12 dB an octave. The saw
// is A2, 110 Hz, and the cutoff sits on its 8th overtone.
void test_overtones_of_a_saw() {
    const std::size_t count = 2 * kRate;
    const std::vector<float> plain = filtered_wave(Wave::Saw, 110.0, 0.0, count);
    const std::vector<float> filtered = filtered_wave(Wave::Saw, 110.0, 880.0, count);
    const auto change = [&](int overtone) {
        const double hz = 110.0 * overtone;
        return db(level_at(filtered.data() + kRate, kRate, kRate, hz) /
                  level_at(plain.data() + kRate, kRate, kRate, hz));
    };
    CHECK(std::fabs(change(1)) <= 0.01);
    CHECK(std::fabs(change(2)) <= 0.03);
    CHECK(std::fabs(change(3)) <= 0.1);
    CHECK(std::fabs(change(4) + 0.26) <= 0.02);
    CHECK(std::fabs(change(8) + 3.01) <= 0.02);
    CHECK(std::fabs(change(16) + 12.4) <= 0.1);
    CHECK(std::fabs(change(32) + 24.4) <= 0.1);
    CHECK(std::fabs(change(64) + 37.4) <= 0.2);
    // The pitch of the note is still its strongest frequency.
    const Pitch pitch = strongest_frequency(filtered.data() + kRate, kRate, kRate);
    CHECK(pitch.found && std::fabs(pitch.hz - 110.0) <= 0.01);
}

void test_silence_stays_silent_and_a_steady_level_passes() {
    LowPass quiet(800.0, 0.0, kRate);
    bool silent = true;
    for (int n = 0; n < 1000; ++n) silent = silent && quiet.next(0.0) == 0.0;
    CHECK(silent);

    // A level that is switched on and stays. The filter starts from
    // silence, swings 4.3% past the level, and settles on it.
    for (double cutoff : {kMinCutoffHz, 800.0, 2000.0}) {
        LowPass filter(cutoff, 0.0, kRate);
        const double first = filter.next(0.5);
        CHECK(first > 0.0 && first < 0.01);
        double peak = first;
        double last = first;
        bool climbing = true;  // until the peak, each sample is above the last
        for (int n = 1; n < 10 * kRate; ++n) {
            const double out = filter.next(0.5);
            if (peak < 0.5) climbing = climbing && out > last;
            peak = std::max(peak, out);
            last = out;
        }
        CHECK(climbing);
        CHECK(peak >= 0.5 * 1.043 && peak <= 0.5 * 1.045);
        CHECK(std::fabs(last - 0.5) <= 1e-9);
    }
}

void test_twice_the_wave_in_is_twice_the_wave_out() {
    for (double resonance : {0.0, 0.7}) {
        Oscillator a(Wave::Square, 220.0, kRate);
        Oscillator b(Wave::Square, 220.0, kRate);
        LowPass one(1500.0, resonance, kRate);
        LowPass two(1500.0, resonance, kRate);
        bool doubled = true;
        for (int n = 0; n < kRate; ++n) doubled = doubled && two.next(2.0 * b.next()) == 2.0 * one.next(a.next());
        CHECK(doubled);
    }
}

void test_same_wave_same_samples() {
    CHECK(filtered_wave(Wave::Saw, 261.63, 700.0, kRate) == filtered_wave(Wave::Saw, 261.63, 700.0, kRate));
    // And a filter is not the wave it was given, even at the top of the
    // knob's range.
    CHECK(filtered_wave(Wave::Saw, 261.63, kMaxCutoffHz, kRate) != filtered_wave(Wave::Saw, 261.63, 0.0, kRate));
}

// Every wave at the lowest and highest notes and some between, through the
// lowest and highest cutoffs and some between: no invalid numbers, and the
// filtered wave is never more than a quarter taller than the wave.
void test_extremes_give_valid_numbers() {
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        for (int pitch : {12, 45, 69, 100, 115, 131}) {
            for (double cutoff : {kMinCutoffHz, 150.0, 2000.0, 12000.0, kMaxCutoffHz}) {
                const std::vector<float> samples = filtered_wave(wave, note_hz(pitch), cutoff, kRate);
                bool in_range = true;
                for (float sample : samples) in_range = in_range && sample >= -1.25f && sample <= 1.25f;
                CHECK(in_range);  // false for an invalid number too
            }
        }
    }
    // With the cutoff at 2000 Hz or under, a square swings 9% past its
    // height and no further.
    for (int pitch = 12; pitch <= 131; ++pitch) {
        for (double cutoff : {kMinCutoffHz, 100.0, 800.0, 2000.0}) {
            const std::vector<float> samples = filtered_wave(Wave::Square, note_hz(pitch), cutoff, kRate);
            bool in_range = true;
            for (float sample : samples) in_range = in_range && std::fabs(sample) <= 1.093f;
            CHECK(in_range);
        }
    }
}

// The sine that comes through the filter loudest, found by trying sines
// from half the cutoff to just over it 2% apart, and then 0.1% apart around
// the loudest of those.
struct Loudest {
    double hz;
    double db;
};
Loudest loudest_sine(double cutoff, double resonance, double seconds) {
    double best_hz = 0.0;
    double best = 0.0;
    for (int k = 0; k <= 30; ++k) {
        const double hz = cutoff * (0.5 + 0.02 * k);
        const double level = gain(cutoff, hz, seconds, resonance);
        if (level > best) {
            best = level;
            best_hz = hz;
        }
    }
    const double middle = best_hz;
    for (int k = -20; k <= 20; ++k) {
        const double hz = middle + cutoff * 0.001 * k;
        const double level = gain(cutoff, hz, seconds, resonance);
        if (level > best) {
            best = level;
            best_hz = hz;
        }
    }
    return {best_hz, db(best)};
}

// Resonance raises what lies near the cutoff into a peak, whose top is
// 24 dB times the resonance above the level that came in, wherever the
// cutoff is.
void test_resonance_raises_a_peak_of_24_db_times_the_knob() {
    struct Case {
        double resonance;
        double peak_db;       // the top of the peak
        double at_cutoff_db;  // the level at the cutoff itself
        double lowest_hz;     // the peak lies between this much of the cutoff and the cutoff
    };
    for (double cutoff : {100.0, 800.0, 5000.0}) {
        // A low cutoff takes longer to stop ringing.
        const double seconds = cutoff < 500.0 ? 2.0 : 0.5;
        for (const Case& c : {
                 Case{0.25, 6.0, 5.70, 0.90},
                 Case{0.5, 12.0, 11.93, 0.97},
                 Case{0.75, 18.0, 17.98, 0.99},
                 Case{1.0, 24.0, 24.0, 0.995},
             }) {
            const Loudest loudest = loudest_sine(cutoff, c.resonance, seconds);
            CHECK(std::fabs(loudest.db - c.peak_db) <= 0.03);
            CHECK(loudest.hz >= c.lowest_hz * cutoff && loudest.hz <= cutoff);
            const double at_cutoff = db(gain(cutoff, cutoff, seconds, c.resonance));
            CHECK(std::fabs(at_cutoff - c.at_cutoff_db) <= 0.03);
            CHECK(at_cutoff <= loudest.db + 0.001);
        }
    }

    // At the lowest and highest cutoffs, with the resonance all the way up.
    CHECK(std::fabs(db(gain(kMinCutoffHz, kMinCutoffHz, 16.0, 1.0)) - 24.0) <= 0.03);
    CHECK(std::fabs(db(gain(kMaxCutoffHz, kMaxCutoffHz, 0.5, 1.0)) - 24.0) <= 0.03);

    // The more resonance, the louder the cutoff, all the way up the knob.
    double last = gain(800.0, 800.0, 0.5, 0.0);
    CHECK(std::fabs(db(last) + 3.01) <= 0.01);
    for (int k = 1; k <= 20; ++k) {
        const double level = gain(800.0, 800.0, 0.5, k / 20.0);
        CHECK(level > last * 1.1);  // each twentieth is 1.2 dB at the top, more lower down
        last = level;
    }
}

// Away from the cutoff the resonance changes little: what lies well under
// it passes at its level, and what lies well over it still falls by 12 dB
// an octave.
void test_resonance_leaves_the_rest_nearly_as_it_was() {
    for (double resonance : {0.25, 0.5, 1.0}) {
        // Three octaves under a cutoff of 500 Hz, then two and three over.
        const double under = db(gain(500.0, 62.5, 1.0, resonance));
        CHECK(under >= 0.0 && under <= 0.15);
        const double two = db(gain(500.0, 2000.0, 1.0, resonance));
        const double three = db(gain(500.0, 4000.0, 1.0, resonance));
        CHECK(two - three >= 12.0 && two - three <= 12.9);
        // Without resonance two octaves over are 24.2 dB down.
        CHECK(two <= -23.5 && two >= -24.2);
    }
}

// The filter rings at its cutoff after a single sample of sound, for longer
// the higher the resonance, and the ringing dies away: it never rings on
// its own.
void test_ringing_dies_away() {
    // How many samples it takes to stay under a thousandth of its largest.
    const auto rings_for = [](double cutoff, double resonance) {
        LowPass filter(cutoff, resonance, kRate);
        std::vector<double> out(2 * kRate);
        for (std::size_t n = 0; n < out.size(); ++n) out[n] = std::fabs(filter.next(n == 0 ? 1.0 : 0.0));
        const double largest = *std::max_element(out.begin(), out.end());
        std::size_t last = 0;
        for (std::size_t n = 0; n < out.size(); ++n) {
            if (out[n] > 0.001 * largest) last = n;
        }
        CHECK(out.back() <= 1e-12 * largest);
        return static_cast<double>(last + 1);
    };
    // In cycles of the cutoff, 60 samples each at 800 Hz: 2 with no
    // resonance, 9 at a half and 35 with it all the way up.
    const double none = rings_for(800.0, 0.0) / 60.0;
    const double half = rings_for(800.0, 0.5) / 60.0;
    const double full = rings_for(800.0, 1.0) / 60.0;
    CHECK(none >= 1.0 && none <= 2.5);
    CHECK(half >= 8.0 && half <= 10.0);
    CHECK(full >= 33.0 && full <= 37.0);
    // The same number of cycles at another cutoff, so a low one rings for
    // longer.
    CHECK(std::fabs(rings_for(200.0, 1.0) / 240.0 - full) <= 1.0);

    // What rings is the cutoff.
    LowPass filter(800.0, 1.0, kRate);
    std::vector<float> ring(2048);
    for (std::size_t n = 0; n < ring.size(); ++n) ring[n] = static_cast<float>(filter.next(n == 0 ? 1.0 : 0.0));
    const Pitch pitch = strongest_frequency(ring.data(), ring.size(), kRate);
    CHECK(pitch.found && std::fabs(pitch.hz - 800.0) <= 8.0);

    // A level switched on swings further past itself with resonance, up to
    // 91% with it all the way up, and is still settled on.
    for (double cutoff : {kMinCutoffHz, 800.0}) {
        LowPass step(cutoff, 1.0, kRate);
        double peak = 0.0;
        double last = 0.0;
        for (int n = 0; n < 20 * kRate; ++n) {
            last = step.next(0.5);
            peak = std::max(peak, last);
        }
        CHECK(peak >= 0.5 * 1.89 && peak <= 0.5 * 1.92);
        CHECK(std::fabs(last - 0.5) <= 1e-9);
    }
}

// With resonance a wave can come out far taller than it went in: most of
// all when its pitch sits on the cutoff, where a square with the resonance
// all the way up is 20.2 times its height.
void test_resonant_extremes_give_valid_numbers() {
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        for (int pitch : {12, 45, 69, 100, 115, 131}) {
            const double hz = note_hz(pitch);
            for (double cutoff : {kMinCutoffHz, 150.0, 2000.0, 12000.0, kMaxCutoffHz, hz, 3.0 * hz}) {
                if (cutoff < kMinCutoffHz || cutoff > kMaxCutoffHz) continue;
                for (double resonance : {0.5, 1.0}) {
                    const std::vector<float> samples = filtered_wave(wave, hz, cutoff, 2 * kRate, resonance);
                    bool in_range = true;
                    for (float sample : samples) in_range = in_range && sample >= -20.5f && sample <= 20.5f;
                    CHECK(in_range);  // false for an invalid number too
                }
            }
        }
    }
    const std::vector<float> square = filtered_wave(Wave::Square, 55.0, 55.0, 3 * kRate, 1.0);
    double peak = 0.0;
    for (float sample : square) peak = std::max(peak, std::fabs(static_cast<double>(sample)));
    CHECK(std::fabs(peak - 20.17) <= 0.1);
}

// `count` samples of a wave of height 1 through a high-pass filter.
std::vector<float> high_passed_wave(Wave wave, double hz, double cutoff, std::size_t count) {
    std::vector<float> samples(count);
    Oscillator oscillator(wave, hz, kRate);
    HighPass filter(cutoff, kRate);
    for (float& sample : samples) sample = static_cast<float>(filter.next(oscillator.next()));
    return samples;
}

// How much of a sine at `hz` of height 1 comes through the high-pass,
// measured over the second half of `seconds`.
double high_pass_gain(double cutoff, double hz, double seconds = 2.0) {
    const auto count = static_cast<std::size_t>(seconds * kRate);
    const std::vector<float> samples = high_passed_wave(Wave::Sine, hz, cutoff, count);
    return level_at(samples.data() + count / 2, count / 2, kRate, hz);
}

void test_high_pass_passes_above_the_cutoff_and_below_it_falls_12_db_an_octave() {
    // Three octaves, two and one over a cutoff of 2000 Hz.
    CHECK(std::fabs(high_pass_gain(2000.0, 16000.0) - 1.0) <= 0.001);
    CHECK(std::fabs(high_pass_gain(2000.0, 8000.0) - 1.0) <= 0.003);
    CHECK(std::fabs(db(high_pass_gain(2000.0, 4000.0)) + 0.25) <= 0.02);
    // Nothing is louder than it went in.
    for (double hz : {2000.0, 2400.0, 2830.0, 4000.0, 8000.0, 16000.0, 23000.0}) {
        CHECK(high_pass_gain(2000.0, hz) <= 1.0001);
    }

    // One, two and three octaves under it, each 12 dB down on the one
    // before.
    const double one = db(high_pass_gain(2000.0, 1000.0));
    const double two = db(high_pass_gain(2000.0, 500.0));
    const double three = db(high_pass_gain(2000.0, 250.0));
    CHECK(std::fabs(one + 12.4) <= 0.1);
    CHECK(one - two >= 11.7 && one - two <= 12.1);
    CHECK(two - three >= 11.9 && two - three <= 12.1);
    CHECK(std::fabs(three + 36.2) <= 0.1);
}

void test_the_high_pass_cutoff_is_where_it_is_asked_for() {
    for (double cutoff : {kMinCutoffHz, 100.0, 800.0, 5000.0, 12000.0, kMaxCutoffHz}) {
        const double seconds = cutoff < 50.0 ? 8.0 : 2.0;
        CHECK(std::fabs(high_pass_gain(cutoff, cutoff, seconds) - 0.70711) <= 0.0005);
        // An octave under it is well down, and an octave over it, where
        // there is one, is nearly untouched.
        CHECK(db(high_pass_gain(cutoff, cutoff / 2.0, seconds)) <= -12.2);
        if (cutoff * 2.0 < 0.45 * kRate) {
            CHECK(std::fabs(db(high_pass_gain(cutoff, cutoff * 2.0, seconds)) + 0.26) <= 0.26);
        }
    }
}

// The overtones of a saw the other way round from the low-pass: those
// under the cutoff fall by 12 dB an octave and those over it keep their
// level. The saw is A2, 110 Hz, and the cutoff sits on its 8th overtone.
void test_high_passed_overtones_of_a_saw() {
    const std::size_t count = 2 * kRate;
    const std::vector<float> plain = filtered_wave(Wave::Saw, 110.0, 0.0, count);
    const std::vector<float> filtered = high_passed_wave(Wave::Saw, 110.0, 880.0, count);
    const auto change = [&](int overtone) {
        const double hz = 110.0 * overtone;
        return db(level_at(filtered.data() + kRate, kRate, kRate, hz) /
                  level_at(plain.data() + kRate, kRate, kRate, hz));
    };
    CHECK(std::fabs(change(1) + 36.1) <= 0.1);
    CHECK(std::fabs(change(2) + 24.1) <= 0.1);
    CHECK(std::fabs(change(4) + 12.3) <= 0.05);
    CHECK(std::fabs(change(8) + 3.01) <= 0.02);
    CHECK(std::fabs(change(16) + 0.26) <= 0.02);
    CHECK(std::fabs(change(32)) <= 0.03);
    CHECK(std::fabs(change(64)) <= 0.01);
}

void test_high_pass_turns_a_steady_level_down_to_nothing() {
    HighPass quiet(800.0, kRate);
    bool silent = true;
    for (int n = 0; n < 1000; ++n) silent = silent && quiet.next(0.0) == 0.0;
    CHECK(silent);

    // A level that is switched on and stays. The jump comes through nearly
    // whole, falls away, swings 21% of the level past zero the other way
    // and settles on nothing.
    for (double cutoff : {kMinCutoffHz, 220.0, 2000.0}) {
        HighPass filter(cutoff, kRate);
        const double first = filter.next(0.5);
        CHECK(first >= 0.5 * 0.8 && first <= 0.5);
        double lowest = first;
        double last = first;
        for (int n = 1; n < 10 * kRate; ++n) {
            last = filter.next(0.5);
            lowest = std::min(lowest, last);
        }
        CHECK(lowest >= -0.5 * 0.215 && lowest <= -0.5 * 0.20);
        CHECK(std::fabs(last) <= 1e-12);
    }

    // Twice the wave in is twice the wave out, and the same wave gives the
    // same samples.
    Oscillator a(Wave::Square, 220.0, kRate);
    Oscillator b(Wave::Square, 220.0, kRate);
    HighPass one(1500.0, kRate);
    HighPass two(1500.0, kRate);
    bool doubled = true;
    for (int n = 0; n < kRate; ++n) doubled = doubled && two.next(2.0 * b.next()) == 2.0 * one.next(a.next());
    CHECK(doubled);
    CHECK(high_passed_wave(Wave::Saw, 261.63, 700.0, kRate) == high_passed_wave(Wave::Saw, 261.63, 700.0, kRate));
}

// A high-passed wave has lost its low part and can still be taller than it
// went in: each sharp edge comes through whole from wherever the wave has
// fallen back to. A saw is up to twice its height and a square up to 2.4
// times.
void test_high_pass_extremes_give_valid_numbers() {
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        for (int pitch : {12, 23, 45, 69, 100, 115, 131}) {
            const double hz = note_hz(pitch);
            for (double cutoff : {kMinCutoffHz, 24.0, 150.0, 2000.0, 12000.0, kMaxCutoffHz, hz, 2.0 * hz}) {
                if (cutoff < kMinCutoffHz || cutoff > kMaxCutoffHz) continue;
                const std::vector<float> samples = high_passed_wave(wave, hz, cutoff, kRate);
                bool in_range = true;
                for (float sample : samples) in_range = in_range && sample >= -2.4f && sample <= 2.4f;
                CHECK(in_range);  // false for an invalid number too
            }
        }
    }
    const auto tallest = [](const std::vector<float>& samples) {
        double peak = 0.0;
        for (float sample : samples) peak = std::max(peak, std::fabs(static_cast<double>(sample)));
        return peak;
    };
    // A saw on A2 with the cutoff an octave over it, and a square on B0
    // with the cutoff just under it.
    CHECK(std::fabs(tallest(high_passed_wave(Wave::Saw, 110.0, 220.0, kRate)) - 1.92) <= 0.02);
    CHECK(std::fabs(tallest(high_passed_wave(Wave::Square, note_hz(23), 24.0, kRate)) - 2.38) <= 0.02);
}

}  // namespace

int main() {
    test_below_the_cutoff_passes_and_above_it_falls_12_db_an_octave();
    test_the_cutoff_is_where_it_is_asked_for();
    test_overtones_of_a_saw();
    test_silence_stays_silent_and_a_steady_level_passes();
    test_twice_the_wave_in_is_twice_the_wave_out();
    test_same_wave_same_samples();
    test_extremes_give_valid_numbers();

    test_resonance_raises_a_peak_of_24_db_times_the_knob();
    test_resonance_leaves_the_rest_nearly_as_it_was();
    test_ringing_dies_away();
    test_resonant_extremes_give_valid_numbers();

    test_high_pass_passes_above_the_cutoff_and_below_it_falls_12_db_an_octave();
    test_the_high_pass_cutoff_is_where_it_is_asked_for();
    test_high_passed_overtones_of_a_saw();
    test_high_pass_turns_a_steady_level_down_to_nothing();
    test_high_pass_extremes_give_valid_numbers();
    return check_result();
}
