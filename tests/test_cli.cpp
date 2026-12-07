#include "check.h"
#include "cli.h"
#include "measure.h"
#include "read_wav.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

struct Run {
    int code;
    std::string out;
    std::string err;
};

Run run(const std::vector<std::string>& args) {
    std::ostringstream out;
    std::ostringstream err;
    const int code = run_command_line(args, out, err);
    return {code, out.str(), err.str()};
}

// Checks the size and header of a tone file and returns its samples, or
// none if the file is too short to hold any.
std::vector<int> check_header(const std::string& path, std::size_t expected_samples,
                              std::uint32_t expected_rate) {
    const std::vector<unsigned char> bytes = read_file(path);
    CHECK(bytes.size() == 44 + 2 * expected_samples);
    if (bytes.size() < 46) return {};
    CHECK(u32_at(bytes, 4) == bytes.size() - 8);
    CHECK(u32_at(bytes, 40) == 2 * expected_samples);
    CHECK(u32_at(bytes, 24) == expected_rate);
    CHECK(u32_at(bytes, 28) == 2 * expected_rate);  // bytes per second

    const std::vector<int> samples = samples_in(bytes);
    CHECK(samples.size() == expected_samples);
    return samples;
}

// Measures the strongest pitch in a file's samples and its level, where 1 is
// full scale.
void check_pitch(const std::vector<int>& samples, std::uint32_t rate, double expected_hz,
                 double expected_level) {
    std::vector<float> scaled;
    for (int sample : samples) scaled.push_back(static_cast<float>(sample) / 32767.0f);
    const Pitch pitch = strongest_frequency(scaled.data(), scaled.size(), static_cast<int>(rate));
    CHECK(pitch.found);
    CHECK(std::fabs(pitch.hz - expected_hz) <= 0.01);
    CHECK(std::fabs(pitch.level - expected_level) <= 0.002 * expected_level);
}

// Checks the size and header of a sine file, then measures the pitch and
// loudness of what is in it.
void check_tone(const std::string& path, std::size_t expected_samples, double expected_hz,
                int expected_peak = 16384, std::uint32_t expected_rate = 48000) {
    const std::vector<int> samples = check_header(path, expected_samples, expected_rate);
    if (samples.empty()) return;
    CHECK(*std::max_element(samples.begin(), samples.end()) == expected_peak);
    CHECK(*std::min_element(samples.begin(), samples.end()) == -expected_peak);
    check_pitch(samples, expected_rate, expected_hz, expected_peak / 32767.0);
}

// How much smoothing the edges and corners takes off an overtone at `hz`:
// next to nothing for a low one.
double after_smoothing(double hz, double sample_rate) {
    const double x = 3.14159265358979323846 * hz / sample_rate;
    return (std::sin(x) / x) * (std::sin(x) / x);
}

// The largest difference between neighbouring samples, counting the silence
// before the first sample and after the last. A click is a large one.
int largest_step(const std::vector<int>& samples) {
    int largest = 0;
    int previous = 0;
    for (int sample : samples) {
        largest = std::max(largest, std::abs(sample - previous));
        previous = sample;
    }
    return std::max(largest, std::abs(previous));
}

// What every wave file has at its ends, whatever is in the middle: it starts
// and stops at zero, and inside a fade the tone is only ever turned down and
// is nearly silent in the outermost tenth. `largest_allowed_step` is the
// most that neighbouring samples may differ by anywhere in the file.
void check_ends(const std::vector<int>& samples, int full, std::size_t fade,
                double largest_allowed_step) {
    const std::size_t count = samples.size();
    CHECK(samples.front() == 0);
    CHECK(samples.back() == 0);
    CHECK(largest_step(samples) <= largest_allowed_step);
    for (std::size_t k = 0; k < fade; ++k) {
        for (std::size_t n : {k, count - 1 - k}) {
            CHECK(std::abs(samples[n]) <= full);
            if (k < fade / 10) CHECK(std::abs(samples[n]) <= full / 30);
        }
    }
}

// Between the fades a square file holds two levels and nothing else, except
// for the two samples around each edge. Those keep the largest step to three
// quarters of the jump a plain edge makes.
void check_square_file(const std::string& path, double hz, double loudness, int sample_rate,
                       std::size_t fade) {
    const std::vector<int> samples = samples_in(read_file(path));
    CHECK(samples.size() > 2 * fade);
    if (samples.size() <= 2 * fade) return;
    const std::size_t count = samples.size();
    const int full = static_cast<int>(std::lround(loudness * 32767.0));
    check_ends(samples, full, fade, 1.5 * full + 2.0);

    std::size_t high = 0;
    std::size_t low = 0;
    for (std::size_t n = fade; n < count - fade; ++n) {
        if (samples[n] == full) ++high;
        if (samples[n] == -full) ++low;
    }
    const std::size_t middle = count - 2 * fade;
    const double edges = 2.0 * hz * static_cast<double>(middle) / sample_rate;
    CHECK(static_cast<double>(middle - high - low) <= 2.0 * (edges + 1.0));
    const double half_cycle = sample_rate / (2.0 * hz);
    CHECK(std::fabs(static_cast<double>(high) - static_cast<double>(low)) <= half_cycle + 2.0);
}

// Between the fades a saw file climbs by the same amount every sample, give
// or take rounding, except across the two samples around each edge. The
// edge is spread out like the square's.
void check_saw_file(const std::string& path, double hz, double loudness, int sample_rate,
                    std::size_t fade) {
    const std::vector<int> samples = samples_in(read_file(path));
    CHECK(samples.size() > 2 * fade);
    if (samples.size() <= 2 * fade) return;
    const std::size_t count = samples.size();
    const int full = static_cast<int>(std::lround(loudness * 32767.0));
    check_ends(samples, full, fade, 1.5 * full + 2.0);

    const double climb = 2.0 * hz / sample_rate * loudness * 32767.0;
    std::size_t off_the_line = 0;
    for (std::size_t n = fade; n + 1 < count - fade; ++n) {
        if (std::fabs(samples[n + 1] - samples[n] - climb) > 1.01) ++off_the_line;
    }
    const double edges = hz * static_cast<double>(count - 2 * fade) / sample_rate;
    CHECK(static_cast<double>(off_the_line) >= edges - 1.0);
    CHECK(static_cast<double>(off_the_line) <= 3.0 * (edges + 1.0));
}

// Between the fades a triangle file goes up by the same amount every sample
// or down by that amount, give or take rounding, except across the two
// samples around each corner, where it moves by less. A fade adds its own
// small movement to that, at most pi/2 of the height spread over the fade.
void check_triangle_file(const std::string& path, double hz, double loudness, int sample_rate,
                         std::size_t fade) {
    const std::vector<int> samples = samples_in(read_file(path));
    CHECK(samples.size() > 2 * fade);
    if (samples.size() <= 2 * fade) return;
    const std::size_t count = samples.size();
    const int full = static_cast<int>(std::lround(loudness * 32767.0));
    const double slope = 4.0 * hz / sample_rate * loudness * 32767.0;
    check_ends(samples, full, fade, slope + 1.5708 * full / static_cast<double>(fade) + 1.01);

    std::size_t up = 0;
    std::size_t down = 0;
    std::size_t turning = 0;
    double largest_move = 0.0;
    for (std::size_t n = fade; n + 1 < count - fade; ++n) {
        const double move = samples[n + 1] - samples[n];
        largest_move = std::max(largest_move, std::fabs(move));
        if (std::fabs(move - slope) <= 1.01) {
            ++up;
        } else if (std::fabs(move + slope) <= 1.01) {
            ++down;
        } else {
            ++turning;
        }
    }
    CHECK(largest_move <= slope + 1.01);
    const double corners = 2.0 * hz * static_cast<double>(count - 2 * fade) / sample_rate;
    CHECK(static_cast<double>(turning) >= corners - 1.0);
    CHECK(static_cast<double>(turning) <= 3.0 * (corners + 1.0));
    const double half_cycle = sample_rate / (2.0 * hz);
    CHECK(std::fabs(static_cast<double>(up) - static_cast<double>(down)) <= half_cycle + 2.0);
}

// The peak of a wave of height 1 lies between these two.
struct Peak {
    double least;
    double most;
};

// A square reaches its height exactly.
Peak square_peak(double) {
    return {1.0, 1.0};
}

// The tips of a saw and of a triangle are rounded off, by more or less
// depending on where the samples fall around them. `step` is the pitch
// divided by the sample rate.
Peak saw_peak(double step) {
    return {1.0 - 4.0 * step, (1.0 - step) * (1.0 - step)};
}

Peak triangle_peak(double step) {
    return {1.0 - 2.2 * step, 1.0 - 4.0 / 3.0 * step};
}

// What each wave command other than `sine` should put in a file.
struct WaveCommand {
    const char* name;
    // How tall the lowest overtone, which is the pitch, is for a wave of
    // height 1.
    double first_overtone;
    Peak (*peak)(double step);
    void (*check_file)(const std::string& path, double hz, double loudness, int sample_rate,
                       std::size_t fade);
    // What `info` says about the file the command writes when given no values.
    const char* info_peak;
    const char* info_pitch;
};

const WaveCommand kWaveCommands[] = {
    {"square", 4.0 / 3.14159265358979323846, square_peak, check_square_file,
     "0.5000 of full scale, sample value 16384", "440.00 Hz, level 0.6365 of full scale"},
    {"saw", 2.0 / 3.14159265358979323846, saw_peak, check_saw_file,
     "0.4908 of full scale, sample value 16083", "440.00 Hz, level 0.3182 of full scale"},
    {"triangle", 8.0 / (3.14159265358979323846 * 3.14159265358979323846), triangle_peak,
     check_triangle_file, "0.4939 of full scale, sample value 16183",
     "440.00 Hz, level 0.4052 of full scale"},
};

// Checks the size and header of a wave file, then its peak, pitch and the
// level of that pitch against the loudness it was asked for.
void check_wave_tone(const WaveCommand& wave, const std::string& path, std::size_t expected_samples,
                     double expected_hz, double loudness = 0.5, std::uint32_t expected_rate = 48000) {
    const std::vector<int> samples = check_header(path, expected_samples, expected_rate);
    if (samples.empty()) return;
    const double full = loudness * 32767.0;
    const Peak peak = wave.peak(expected_hz / expected_rate);
    const int highest = *std::max_element(samples.begin(), samples.end());
    const int lowest = *std::min_element(samples.begin(), samples.end());
    CHECK(highest <= full * peak.most + 1.0);
    CHECK(highest >= full * peak.least - 1.0);
    CHECK(-lowest <= full * peak.most + 1.0);
    CHECK(-lowest >= full * peak.least - 1.0);
    check_pitch(samples, expected_rate, expected_hz,
                loudness * wave.first_overtone * after_smoothing(expected_hz, expected_rate));
}

void test_no_arguments() {
    const Run r = run({});
    CHECK(r.code == 0);
    CHECK(r.out == "minisynth\n");
    CHECK(r.err.empty());
}

void test_defaults_are_440_hz_for_1_second(const std::string& path, const std::string& other_path) {
    const Run r = run({"sine", path});
    CHECK(r.code == 0);
    CHECK(r.out.find("440 Hz") != std::string::npos);
    CHECK(r.out.find(" 1 s,") != std::string::npos);
    check_tone(path, 48000, 440.0);

    CHECK(run({"sine", other_path, "440"}).code == 0);
    CHECK(read_file(path) == read_file(other_path));

    CHECK(run({"sine", other_path, "440", "1"}).code == 0);
    CHECK(read_file(path) == read_file(other_path));

    CHECK(run({"sine", other_path, "440", "1", "0.5"}).code == 0);
    CHECK(read_file(path) == read_file(other_path));

    CHECK(run({"sine", other_path, "440", "1", "0.5", "48000"}).code == 0);
    CHECK(read_file(path) == read_file(other_path));
}

void test_chosen_pitch(const std::string& path) {
    CHECK(run({"sine", path, "1000"}).code == 0);
    check_tone(path, 48000, 1000.0);

    CHECK(run({"sine", path, "220"}).code == 0);
    check_tone(path, 48000, 220.0);

    // Not a whole number of cycles in the second.
    const Run r = run({"sine", path, "55.5"});
    CHECK(r.code == 0);
    CHECK(r.out.find("55.5 Hz") != std::string::npos);
    check_tone(path, 48000, 55.5);
}

void test_chosen_length(const std::string& path) {
    const Run r = run({"sine", path, "440", "2.5"});
    CHECK(r.code == 0);
    CHECK(r.out.find(" 2.5 s,") != std::string::npos);
    check_tone(path, 120000, 440.0);

    CHECK(run({"sine", path, "1000", "0.25"}).code == 0);
    check_tone(path, 12000, 1000.0);

    // The shortest length allowed: 48 samples, one cycle of 1000 Hz. The
    // two fades meet in the middle, so it never reaches its full loudness.
    CHECK(run({"sine", path, "1000", "0.001"}).code == 0);
    const std::vector<int> shortest = samples_in(read_file(path));
    CHECK(shortest.size() == 48);
    if (shortest.size() != 48) return;
    CHECK(shortest.front() == 0);
    CHECK(shortest.back() == 0);
    const int peak = *std::max_element(shortest.begin(), shortest.end());
    CHECK(peak > 4000);
    CHECK(peak < 16384);
}

// A longer file must begin with exactly the samples of a shorter one, up to
// where the shorter one starts its 5 ms (240 sample) fade out.
void test_longer_file_extends_shorter(const std::string& path, const std::string& other_path) {
    CHECK(run({"sine", path, "333", "0.5"}).code == 0);
    CHECK(run({"sine", other_path, "333", "2"}).code == 0);
    const std::vector<int> shorter = samples_in(read_file(path));
    const std::vector<int> longer = samples_in(read_file(other_path));
    CHECK(shorter.size() == 24000);
    CHECK(longer.size() == 96000);
    if (longer.size() < shorter.size()) return;
    CHECK(std::equal(shorter.begin(), shorter.end() - 240, longer.begin()));
    CHECK(!std::equal(shorter.end() - 240, shorter.end(), longer.end() - 240 - 72000));
}

// What the tone would be with no fade, as the sample value written to the file.
int unfaded(double hz, double loudness, int sample_rate, std::size_t n) {
    const double two_pi = 6.283185307179586476925;
    return static_cast<int>(std::lround(
        loudness * 32767.0 * std::sin(two_pi * hz * static_cast<double>(n) / sample_rate)));
}

void check_fades(const std::string& path, double hz, double loudness, int sample_rate,
                 std::size_t fade) {
    const std::vector<int> samples = samples_in(read_file(path));
    CHECK(samples.size() > 2 * fade);
    if (samples.size() <= 2 * fade) return;
    const std::size_t count = samples.size();

    CHECK(samples.front() == 0);
    CHECK(samples.back() == 0);

    // No step is much larger than the steepest part of the sine itself.
    const double steepest = loudness * 32767.0 * 6.283185307179586 * hz / sample_rate;
    CHECK(largest_step(samples) <= 1.25 * steepest + 1.0);

    // Between the fades the tone is untouched.
    int worst_middle = 0;
    for (std::size_t n = fade; n < count - fade; ++n) {
        worst_middle = std::max(worst_middle, std::abs(samples[n] - unfaded(hz, loudness, sample_rate, n)));
    }
    CHECK(worst_middle <= 1);

    // Inside a fade the tone is only ever turned down, and it is nearly
    // silent in the outermost tenth.
    const int full = static_cast<int>(std::lround(loudness * 32767.0));
    for (std::size_t k = 0; k < fade; ++k) {
        for (std::size_t n : {k, count - 1 - k}) {
            CHECK(std::abs(samples[n]) <= std::abs(unfaded(hz, loudness, sample_rate, n)) + 1);
            if (k < fade / 10) CHECK(std::abs(samples[n]) <= full / 30);
        }
    }
}

void test_no_click_at_either_end(const std::string& path) {
    // 261.63 Hz does not fit a whole number of cycles into a second, so
    // without a fade the file would stop in the middle of a wave.
    CHECK(run({"sine", path, "261.63"}).code == 0);
    check_fades(path, 261.63, 0.5, 48000, 240);

    CHECK(run({"sine", path, "440", "0.5", "1"}).code == 0);
    check_fades(path, 440.0, 1.0, 48000, 240);

    CHECK(run({"sine", path, "55.5", "2", "1"}).code == 0);
    check_fades(path, 55.5, 1.0, 48000, 240);

    // 5 ms is 220.5 samples at 44100, rounded up to 221.
    CHECK(run({"sine", path, "1000.7", "0.3", "0.8", "44100"}).code == 0);
    check_fades(path, 1000.7, 0.8, 44100, 221);

    CHECK(run({"sine", path, "261.63", "1", "0.5", "8000"}).code == 0);
    check_fades(path, 261.63, 0.5, 8000, 40);
}

void test_bad_length_writes_nothing(const std::string& path) {
    std::filesystem::remove(path);
    for (const char* bad : {"abc", "2s", "", "0", "-1", "0.0001", "600.5", "1e9", "nan", "inf"}) {
        const Run r = run({"sine", path, "440", bad});
        CHECK(r.code == 2);
        CHECK(r.err.find("length") != std::string::npos);
        CHECK(r.out.empty());
        CHECK(!std::filesystem::exists(path));
    }
}

void test_chosen_loudness(const std::string& path, const std::string& other_path) {
    const Run r = run({"sine", path, "440", "1", "1"});
    CHECK(r.code == 0);
    CHECK(r.out.find("loudness 1,") != std::string::npos);
    check_tone(path, 48000, 440.0, 32767);

    // Twice the loudness is twice every sample, give or take rounding.
    CHECK(run({"sine", other_path, "440", "1", "0.5"}).code == 0);
    const std::vector<int> full = samples_in(read_file(path));
    const std::vector<int> half = samples_in(read_file(other_path));
    CHECK(full.size() == half.size());
    int worst = 0;
    for (std::size_t i = 0; i < full.size() && i < half.size(); ++i) {
        worst = std::max(worst, std::abs(full[i] - 2 * half[i]));
    }
    CHECK(worst <= 1);

    CHECK(run({"sine", path, "1000", "0.25", "0.25"}).code == 0);
    check_tone(path, 12000, 1000.0, 8192);

    CHECK(run({"sine", path, "440", "1", "0.1"}).code == 0);
    check_tone(path, 48000, 440.0, 3277);
}

void test_loudness_0_is_silence(const std::string& path) {
    CHECK(run({"sine", path, "440", "1", "0"}).code == 0);
    const std::vector<int> samples = samples_in(read_file(path));
    CHECK(samples.size() == 48000);
    CHECK(std::all_of(samples.begin(), samples.end(), [](int s) { return s == 0; }));
}

void test_bad_loudness_writes_nothing(const std::string& path) {
    std::filesystem::remove(path);
    for (const char* bad : {"abc", "50%", "", "-0.1", "1.01", "2", "nan", "inf"}) {
        const Run r = run({"sine", path, "440", "1", bad});
        CHECK(r.code == 2);
        CHECK(r.err.find("loudness") != std::string::npos);
        CHECK(r.out.empty());
        CHECK(!std::filesystem::exists(path));
    }
}

void test_chosen_sample_rate(const std::string& path) {
    // The pitch stays the same whatever the rate; only the number of
    // samples it is spread over changes.
    const Run r = run({"sine", path, "441", "1", "0.5", "44100"});
    CHECK(r.code == 0);
    CHECK(r.out.find("44100 samples at 44100 per second") != std::string::npos);
    check_tone(path, 44100, 441.0, 16384, 44100);

    CHECK(run({"sine", path, "441", "1", "0.5", "48000"}).code == 0);
    check_tone(path, 48000, 441.0, 16384, 48000);

    CHECK(run({"sine", path, "1000", "0.5", "1", "96000"}).code == 0);
    check_tone(path, 48000, 1000.0, 32767, 96000);

    CHECK(run({"sine", path, "1000", "1", "0.5", "8000"}).code == 0);
    check_tone(path, 8000, 1000.0, 16384, 8000);

    CHECK(run({"sine", path, "440", "0.01", "0.5", "192000"}).code == 0);
    CHECK(samples_in(read_file(path)).size() == 1920);
}

void test_highest_pitch_follows_sample_rate(const std::string& path) {
    std::filesystem::remove(path);
    const Run r = run({"sine", path, "23000", "1", "0.5", "44100"});
    CHECK(r.code == 2);
    CHECK(r.err.find("pitch") != std::string::npos);
    CHECK(r.err.find("22050") != std::string::npos);
    CHECK(!std::filesystem::exists(path));

    CHECK(run({"sine", path, "23000"}).code == 0);
    CHECK(run({"sine", path, "30000", "1", "0.5", "96000"}).code == 0);
    check_tone(path, 96000, 30000.0, 16384, 96000);
}

void test_bad_sample_rate_writes_nothing(const std::string& path) {
    std::filesystem::remove(path);
    for (const char* bad :
         {"abc", "44.1k", "", "44100.5", "0", "-48000", "7999", "192001", "nan", "inf"}) {
        const Run r = run({"sine", path, "440", "1", "0.5", bad});
        CHECK(r.code == 2);
        CHECK(r.err.find("sample rate") != std::string::npos);
        CHECK(r.out.empty());
        CHECK(!std::filesystem::exists(path));
    }
}

void test_bad_pitch_writes_nothing(const std::string& path) {
    std::filesystem::remove(path);
    for (const char* bad : {"abc", "440hz", "", "0", "-440", "24000", "30000", "nan", "inf",
                            "H4", "a4", "Bb3", "E#4", "A", "C10", "A4hz"}) {
        const Run r = run({"sine", path, bad});
        CHECK(r.code == 2);
        CHECK(r.err.find("pitch") != std::string::npos);
        CHECK(r.out.empty());
        CHECK(!std::filesystem::exists(path));
    }
}

void test_wave_defaults_and_chosen_values(const WaveCommand& wave, const std::string& path,
                                          const std::string& other_path) {
    const Run r = run({wave.name, path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    CHECK(r.out.find(std::string("440 Hz ") + wave.name + ", 1 s, loudness 0.5,") != std::string::npos);
    check_wave_tone(wave, path, 48000, 440.0);

    CHECK(run({wave.name, other_path, "440", "1", "0.5", "48000"}).code == 0);
    CHECK(read_file(path) == read_file(other_path));

    for (const std::string other_wave : {"sine", "square", "saw", "triangle"}) {
        if (other_wave == wave.name) continue;
        CHECK(run({other_wave, other_path}).code == 0);
        CHECK(read_file(path) != read_file(other_path));
    }

    CHECK(run({wave.name, path, "261.63", "2.5", "0.8", "44100"}).code == 0);
    check_wave_tone(wave, path, 110250, 261.63, 0.8, 44100);

    CHECK(run({wave.name, path, "1000", "0.25", "1"}).code == 0);
    check_wave_tone(wave, path, 12000, 1000.0, 1.0);

    // 50 samples per cycle, with every tip falling halfway between two.
    CHECK(run({wave.name, path, "960", "0.5", "1"}).code == 0);
    check_wave_tone(wave, path, 24000, 960.0, 1.0);

    CHECK(run({wave.name, path, "440", "1", "0"}).code == 0);
    const std::vector<int> silent = samples_in(read_file(path));
    CHECK(silent.size() == 48000);
    CHECK(std::all_of(silent.begin(), silent.end(), [](int s) { return s == 0; }));
}

void test_wave_shape_and_fades(const WaveCommand& wave, const std::string& path) {
    CHECK(run({wave.name, path, "261.63"}).code == 0);
    wave.check_file(path, 261.63, 0.5, 48000, 240);

    CHECK(run({wave.name, path, "55.5", "2", "1"}).code == 0);
    wave.check_file(path, 55.5, 1.0, 48000, 240);

    CHECK(run({wave.name, path, "1000.7", "0.3", "0.8", "44100"}).code == 0);
    wave.check_file(path, 1000.7, 0.8, 44100, 221);
}

void test_wave_refuses_what_sine_refuses(const WaveCommand& wave, const std::string& path) {
    std::filesystem::remove(path);
    const std::string name = wave.name;
    const std::vector<std::pair<std::vector<std::string>, std::string>> bad = {
        {{name, path, "24000"}, "pitch"},
        {{name, path, "abc"}, "pitch"},
        {{name, path, "440", "0"}, "length"},
        {{name, path, "440", "1", "1.01"}, "loudness"},
        {{name, path, "440", "1", "0.5", "7999"}, "sample rate"},
        {{name}, "usage"},
        {{name, path, "440", "1", "0.5", "48000", "extra"}, "usage"},
    };
    for (const auto& [args, word] : bad) {
        const Run r = run(args);
        CHECK(r.code == 2);
        CHECK(r.err.find(word) != std::string::npos);
        CHECK(r.out.empty());
        CHECK(!std::filesystem::exists(path));
    }
    CHECK(run({"bogus"}).err.find("minisynth " + name + " <file.wav>") != std::string::npos);
}

// The pitch of a wave is its lowest overtone. For a square that is a sine
// taller than the square itself, so its level is above the peak. The tips of
// a saw and a triangle are rounded off, so their peaks are a little under
// the loudness of 0.5.
void test_info_of_a_wave(const WaveCommand& wave, const std::string& path) {
    CHECK(run({wave.name, path}).code == 0);
    const Run r = run({"info", path});
    CHECK(r.code == 0);
    CHECK(r.out == path + "\n"
                   "  format   16-bit mono, 48000 samples per second\n"
                   "  length   1 s, 48000 samples\n"
                   "  peak     " + wave.info_peak + "\n"
                   "  pitch    " + wave.info_pitch + "\n");
}

void test_pitch_as_a_note_name(const std::string& path, const std::string& other_path) {
    // A4 is 440 Hz, so it gives the same file byte for byte.
    Run r = run({"sine", path, "A4"});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    CHECK(r.out.find(": A4 (440 Hz) sine, 1 s,") != std::string::npos);
    CHECK(run({"sine", other_path, "440"}).code == 0);
    CHECK(read_file(path) == read_file(other_path));

    r = run({"sine", path, "C#3"});
    CHECK(r.code == 0);
    CHECK(r.out.find(": C#3 (138.591 Hz) sine,") != std::string::npos);
    check_pitch(check_header(path, 48000, 48000), 48000, 138.5913, 0.5);

    // The values after it are read as before.
    CHECK(run({"sine", path, "C4", "0.5", "1", "44100"}).code == 0);
    check_pitch(check_header(path, 22050, 44100), 44100, 261.6256, 1.0);

    // The lowest and the highest name there is.
    CHECK(run({"sine", path, "C0", "2"}).code == 0);
    check_pitch(check_header(path, 96000, 48000), 48000, 16.3516, 0.5);
    CHECK(run({"sine", path, "B9"}).code == 0);
    check_pitch(check_header(path, 48000, 48000), 48000, 15804.2656, 0.5);

    // Every wave command takes one.
    for (const WaveCommand& wave : kWaveCommands) {
        r = run({wave.name, path, "F#5", "0.5", "0.8"});
        CHECK(r.code == 0);
        CHECK(r.out.find(std::string(": F#5 (739.989 Hz) ") + wave.name + ",") != std::string::npos);
        check_wave_tone(wave, path, 24000, 739.9888, 0.8);
    }

    // A note is held to the same limit as a number of Hz: C8 is 4186 Hz,
    // too high for 8000 samples per second, and B7 just fits.
    std::filesystem::remove(path);
    r = run({"sine", path, "C8", "1", "0.5", "8000"});
    CHECK(r.code == 2);
    CHECK(r.out.empty());
    CHECK(r.err.find("below 4000") != std::string::npos);
    CHECK(r.err.find("\"C8\", which is 4186.01 Hz") != std::string::npos);
    CHECK(!std::filesystem::exists(path));
    CHECK(run({"sine", path, "B7", "1", "0.5", "8000"}).code == 0);
    check_pitch(check_header(path, 8000, 8000), 8000, 3951.0664, 0.5);

    const std::string usage = run({"bogus"}).err;
    CHECK(usage.find("<file.wav> [pitch] [seconds] [loudness] [rate]") != std::string::npos);
    CHECK(usage.find("note name such as A4 or C#3") != std::string::npos);
}

// How much of one frequency is in a stretch of a file, where 1 is full scale.
double level_in(const std::vector<int>& samples, int sample_rate, double hz, double from_seconds,
                double to_seconds) {
    const auto from = static_cast<std::size_t>(std::lround(from_seconds * sample_rate));
    const auto to = static_cast<std::size_t>(std::lround(to_seconds * sample_rate));
    if (from >= to || to > samples.size()) return -1.0;
    std::vector<float> scaled;
    for (std::size_t n = from; n < to; ++n) scaled.push_back(static_cast<float>(samples[n]) / 32767.0f);
    return level_at(scaled.data(), scaled.size(), sample_rate, hz);
}

void test_attack_shapes_the_start_sample_by_sample(const std::string& path) {
    // 50 ms is 2400 samples, and the 5 ms fade out is the last 240.
    const Run r = run({"sine", path, "1000", "0.3", "1", "--attack", "0.05"});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    CHECK(r.out.find("1000 Hz sine, 0.3 s, loudness 1, attack 0.05 s, 14400 samples") !=
          std::string::npos);
    const std::vector<int> samples = check_header(path, 14400, 48000);
    if (samples.size() != 14400) return;

    // The sine is multiplied by a straight climb from 0 to 1 over the first
    // 2400 samples and is untouched from there to the fade out.
    const double two_pi = 6.283185307179586476925;
    int worst = 0;
    for (std::size_t n = 0; n < samples.size() - 240; ++n) {
        const double gain = std::min(1.0, static_cast<double>(n) / 2400.0);
        const double sine = std::sin(two_pi * 1000.0 * static_cast<double>(n) / 48000.0);
        const int expected = static_cast<int>(std::lround(gain * 32767.0 * sine));
        worst = std::max(worst, std::abs(samples[n] - expected));
    }
    CHECK(worst <= 1);

    // No click: no step is much larger than the steepest part of the sine
    // plus what the climb adds. The end still fades to zero.
    const double steepest = 32767.0 * two_pi * 1000.0 / 48000.0;
    CHECK(largest_step(samples) <= 1.25 * steepest + 32767.0 / 2400.0 + 1.0);
    CHECK(samples.front() == 0);
    CHECK(samples.back() == 0);
    for (std::size_t k = 0; k < 24; ++k) CHECK(std::abs(samples[samples.size() - 1 - k]) <= 32767 / 30);
}

// The loudness of the note in short stretches: a tenth of the way through a
// 100 ms attack it is at a tenth, halfway at half, and from the end of the
// attack on it is at its full level.
void test_attack_measured_for_each_wave(const std::string& path) {
    for (const char* wave : {"sine", "square", "saw", "triangle"}) {
        CHECK(run({wave, path, "1000", "0.3", "0.8", "--attack", "0.1"}).code == 0);
        const std::vector<int> samples = check_header(path, 14400, 48000);
        if (samples.size() != 14400) continue;
        const double full = level_in(samples, 48000, 1000.0, 0.2, 0.22);
        CHECK(full > 0.3);
        CHECK(std::fabs(level_in(samples, 48000, 1000.0, 0.0, 0.02) / full - 0.1) < 0.005);
        CHECK(std::fabs(level_in(samples, 48000, 1000.0, 0.04, 0.06) / full - 0.5) < 0.005);
        CHECK(std::fabs(level_in(samples, 48000, 1000.0, 0.08, 0.1) / full - 0.9) < 0.005);
        CHECK(std::fabs(level_in(samples, 48000, 1000.0, 0.1, 0.12) / full - 1.0) < 0.005);
        CHECK(std::fabs(level_in(samples, 48000, 1000.0, 0.15, 0.17) / full - 1.0) < 0.005);

        // Without the option the same note is at its full level by then.
        CHECK(run({wave, path, "1000", "0.3", "0.8"}).code == 0);
        const std::vector<int> plain = check_header(path, 14400, 48000);
        if (plain.size() != 14400) continue;
        CHECK(std::fabs(level_in(plain, 48000, 1000.0, 0.04, 0.06) / full - 1.0) < 0.005);
    }
}

void test_attack_can_go_anywhere_and_be_any_allowed_length(const std::string& path,
                                                          const std::string& other_path) {
    CHECK(run({"saw", path, "C4", "0.5", "0.8", "44100", "--attack", "0.05"}).code == 0);
    const std::vector<std::vector<std::string>> same = {
        {"saw", "--attack", "0.05", other_path, "C4", "0.5", "0.8", "44100"},
        {"saw", other_path, "--attack", "0.05", "C4", "0.5", "0.8", "44100"},
        {"saw", other_path, "C4", "0.5", "--attack", "0.05", "0.8", "44100"},
    };
    for (const std::vector<std::string>& args : same) {
        CHECK(run(args).code == 0);
        CHECK(read_file(path) == read_file(other_path));
    }

    // The values keep their defaults when only the option is given.
    CHECK(run({"sine", path, "--attack", "0.2"}).code == 0);
    CHECK(run({"sine", other_path, "440", "1", "0.5", "48000", "--attack", "0.2"}).code == 0);
    CHECK(read_file(path) == read_file(other_path));
    CHECK(run({"sine", other_path}).code == 0);
    CHECK(read_file(path) != read_file(other_path));

    // The shortest and the longest attack allowed.
    CHECK(run({"sine", path, "1000", "0.1", "1", "--attack", "0.001"}).code == 0);
    std::vector<int> samples = check_header(path, 4800, 48000);
    CHECK(samples.size() == 4800 && samples[0] == 0);
    CHECK(std::fabs(level_in(samples, 48000, 1000.0, 0.001, 0.021) - 1.0) < 0.005);

    // A 5 second attack on a 1 second note: it is still climbing when the
    // note ends, at a fifth of its loudness.
    const Run r = run({"sine", path, "1000", "1", "1", "--attack", "5"});
    CHECK(r.code == 0);
    CHECK(r.out.find("attack 5 s,") != std::string::npos);
    samples = check_header(path, 48000, 48000);
    if (samples.size() != 48000) return;
    const int peak = *std::max_element(samples.begin(), samples.end());
    CHECK(peak <= 32767 / 5);
    CHECK(peak >= 32767 / 5 - 100);
    CHECK(std::fabs(level_in(samples, 48000, 1000.0, 0.49, 0.51) - 0.1) < 0.0005);
}

void test_bad_attack_writes_nothing(const std::string& path) {
    std::filesystem::remove(path);
    for (const char* bad : {"abc", "50ms", "", "0", "0.0005", "5.01", "-1", "nan", "inf"}) {
        const Run r = run({"sine", path, "440", "--attack", bad});
        CHECK(r.code == 2);
        CHECK(r.err.find("--attack must be followed by the attack time") != std::string::npos);
        CHECK(r.err.find(std::string("not \"") + bad + "\"") != std::string::npos);
        CHECK(r.out.empty());
        CHECK(!std::filesystem::exists(path));
    }

    const std::vector<std::pair<std::vector<std::string>, std::string>> wrong = {
        {{"sine", path, "--attack"}, "--attack must be followed"},
        {{"sine", path, "--attack", "0.05", "--attack", "0.1"}, "twice"},
        {{"sine", path, "--decay", "0.1"}, "no option \"--decay\""},
        {{"triangle", path, "440", "--attack=0.05"}, "no option \"--attack=0.05\""},
        {{"square", path, "--attack", "7"}, "--attack must be followed"},
        {{"sine", "--attack", "0.05"}, "usage"},
        {{"sine", path, "440", "1", "0.5", "48000", "extra", "--attack", "0.05"}, "usage"},
        {{"sine", path, "abc", "--attack", "0.05"}, "pitch"},
    };
    for (const auto& [args, word] : wrong) {
        const Run r = run(args);
        CHECK(r.code == 2);
        CHECK(r.err.find(word) != std::string::npos);
        CHECK(r.out.empty());
        CHECK(!std::filesystem::exists(path));
    }

    const std::string usage = run({"bogus"}).err;
    CHECK(usage.find("[rate] [--attack <seconds>]") != std::string::npos);
    CHECK(usage.find("0.001 to 5 seconds") != std::string::npos);
}

void test_info_of_a_tone(const std::string& path) {
    CHECK(run({"sine", path}).code == 0);
    Run r = run({"info", path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    CHECK(r.out == path + "\n"
                   "  format   16-bit mono, 48000 samples per second\n"
                   "  length   1 s, 48000 samples\n"
                   "  peak     0.5000 of full scale, sample value 16384\n"
                   "  pitch    440.00 Hz, level 0.5000 of full scale\n");

    CHECK(run({"sine", path, "261.63", "2.5", "0.8", "44100"}).code == 0);
    r = run({"info", path});
    CHECK(r.code == 0);
    CHECK(r.out == path + "\n"
                   "  format   16-bit mono, 44100 samples per second\n"
                   "  length   2.5 s, 110250 samples\n"
                   "  peak     0.8000 of full scale, sample value 26214\n"
                   "  pitch    261.63 Hz, level 0.8000 of full scale\n");
}

bool has(const Run& r, const std::string& text) {
    return r.out.find(text) != std::string::npos;
}

void test_info_says_when_pitch_is_unsure(const std::string& path) {
    CHECK(run({"sine", path, "440", "1", "0"}).code == 0);
    CHECK(has(run({"info", path}), "pitch    none, the file is silent\n"));

    // 48 samples hold one cycle of 1000 Hz.
    CHECK(run({"sine", path, "1000", "0.001"}).code == 0);
    CHECK(has(run({"info", path}), "pitch    none found, under 2 cycles"));

    CHECK(run({"sine", path, "100", "0.05"}).code == 0);
    const Run rough = run({"info", path});
    CHECK(has(rough, "pitch    about 100 Hz, level 0.49"));
    CHECK(has(rough, " of full scale, rough: only 5.0 cycles to measure\n"));

    // Only the first 1048576 samples are measured: 21.85 s at 48000.
    CHECK(run({"sine", path, "440", "22", "0.3"}).code == 0);
    const Run r = run({"info", path});
    CHECK(has(r, "length   22 s, 1056000 samples\n"));
    CHECK(has(r, "pitch    440.00 Hz, level 0.3000 of full scale, measured over the first 21.85 s\n"));
}

void test_info_of_unreadable_files(const std::string& path, const std::string& dir) {
    Run r = run({"info", dir + "/no-such-file.wav"});
    CHECK(r.code == 1);
    CHECK(r.out.empty());
    CHECK(r.err.find("could not read") != std::string::npos);

    {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file << "not a wav file at all\n";
    }
    r = run({"info", path});
    CHECK(r.code == 1);
    CHECK(r.out.empty());
    CHECK(r.err.find("not a WAV file") != std::string::npos);
    std::filesystem::remove(path);

    CHECK(run({"info"}).code == 2);
    CHECK(run({"info", path, "extra"}).code == 2);
}

void test_wrong_arguments(const std::string& path) {
    CHECK(run({"sine"}).code == 2);
    CHECK(run({"sine", path, "440", "1", "0.5", "48000", "extra"}).code == 2);
    CHECK(run({"bogus"}).code == 2);
    CHECK(run({"bogus"}).err.find("usage") != std::string::npos);
    CHECK(!std::filesystem::exists(path));
}

void test_unwritable_path(const std::string& dir) {
    const Run r = run({"sine", dir + "/no-such-folder/out.wav"});
    CHECK(r.code == 1);
    CHECK(r.err.find("could not write") != std::string::npos);
}

}  // namespace

int main() {
    const std::string dir = SCRATCH_DIR;
    std::filesystem::create_directories(dir);
    const std::string path = dir + "/test_cli.wav";
    const std::string other_path = dir + "/test_cli_other.wav";

    test_no_arguments();
    test_defaults_are_440_hz_for_1_second(path, other_path);
    test_chosen_pitch(path);
    test_chosen_length(path);
    test_longer_file_extends_shorter(path, other_path);
    test_no_click_at_either_end(path);
    test_bad_length_writes_nothing(path);
    test_chosen_loudness(path, other_path);
    test_loudness_0_is_silence(path);
    test_bad_loudness_writes_nothing(path);
    test_chosen_sample_rate(path);
    test_highest_pitch_follows_sample_rate(path);
    test_bad_sample_rate_writes_nothing(path);
    test_bad_pitch_writes_nothing(path);
    for (const WaveCommand& wave : kWaveCommands) {
        test_wave_defaults_and_chosen_values(wave, path, other_path);
        test_wave_shape_and_fades(wave, path);
        test_wave_refuses_what_sine_refuses(wave, path);
        test_info_of_a_wave(wave, path);
    }
    test_pitch_as_a_note_name(path, other_path);
    test_attack_shapes_the_start_sample_by_sample(path);
    test_attack_measured_for_each_wave(path);
    test_attack_can_go_anywhere_and_be_any_allowed_length(path, other_path);
    test_bad_attack_writes_nothing(path);
    test_info_of_a_tone(path);
    test_info_says_when_pitch_is_unsure(path);
    test_info_of_unreadable_files(path, dir);
    test_wrong_arguments(path);
    test_unwritable_path(dir);

    std::filesystem::remove(path);
    std::filesystem::remove(other_path);
    return check_result();
}
