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
    CHECK(r.out == std::string("minisynth ") + MINISYNTH_VERSION + "\nminisynth --help lists the commands\n");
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

    // A folder in place of a file.
    r = run({"info", dir});
    CHECK(r.code == 1);
    CHECK(r.out.empty());
    CHECK(r.err == "minisynth: could not read " + dir + ": the file could not be read\n");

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

void write_text(const std::string& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file << text;
}

// The scaled samples of a file from one sample position up to another.
std::vector<float> stretch_of(const std::vector<int>& samples, std::size_t from, std::size_t to) {
    std::vector<float> stretch;
    for (std::size_t n = from; n < to; ++n) stretch.push_back(static_cast<float>(samples[n]) / 32767.0f);
    return stretch;
}

void test_render_the_example_tune(const std::string& path) {
    const Run r = run({"render", std::string(TUNES_DIR) + "/scale.txt", path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());  // nothing over full scale, so no warning
    CHECK(r.out == "wrote " + path +
                       ": 8 notes, 2 bars at 120 beats per minute, 4.1 s with 0.1 s of release after "
                       "the loop, 196800 samples at 48000 per second, 16-bit mono\n");

    // A C major scale of saws at 0.5, a beat of 24000 samples each, with
    // 4800 samples of release. Every note is measured from the end of the
    // release of the one before to the end of its own length.
    const std::vector<int> samples = check_header(path, 196800, 48000);
    if (samples.size() != 196800) return;
    const double scale[] = {261.626, 293.665, 329.628, 349.228, 391.995, 440.0, 493.883, 523.251};
    for (std::size_t k = 0; k < 8; ++k) {
        const std::vector<float> note = stretch_of(samples, 24000 * k + 5280, 24000 * (k + 1));
        const Pitch pitch = strongest_frequency(note.data(), note.size(), 48000);
        CHECK(pitch.found);
        CHECK(std::fabs(pitch.hz - scale[k]) <= 0.05);
        CHECK(std::fabs(pitch.level - 0.5 * 2.0 / 3.14159265358979323846) <= 0.005);
    }
    // It starts at zero, has faded to next to nothing by its last sample,
    // and two notes together stay under full scale.
    CHECK(samples.front() == 0);
    CHECK(std::abs(samples.back()) <= 5);
    CHECK(*std::max_element(samples.begin(), samples.end()) < 32767);
    CHECK(*std::min_element(samples.begin(), samples.end()) > -32767);

    Run info = run({"info", path});
    CHECK(info.code == 0);
    CHECK(has(info, "length   4.1 s, 196800 samples\n"));
}

// How far the release in a tune file is from a test tone of the same note
// that goes on sounding, turned down along a straight line: the largest
// difference in sample values. `tone_at` is where in the tone the release
// begins, `tune_at` where in the tune, and it lasts `release` samples.
double release_error(const std::vector<int>& tune, std::size_t tune_at, const std::vector<int>& tone,
                     std::size_t tone_at, std::size_t release) {
    double furthest = 0.0;
    for (std::size_t j = 0; j < release; ++j) {
        const double level = 1.0 - static_cast<double>(j) / static_cast<double>(release);
        furthest = std::max(furthest, std::fabs(tune[tune_at + j] - tone[tone_at + j] * level));
    }
    return furthest;
}

bool silent(const std::vector<int>& samples, std::size_t from, std::size_t to) {
    return std::all_of(samples.begin() + static_cast<std::ptrdiff_t>(from),
                       samples.begin() + static_cast<std::ptrdiff_t>(to),
                       [](int sample) { return sample == 0; });
}

// A tune with one note is that note's test tone with the same attack for
// the length of the note, sample for sample. Then, where the test tone goes
// on, the note falls away along a straight line over amp_release, and the
// rest of the loop is silent.
void test_render_of_one_note_is_the_test_tone_then_its_release(const std::string& path,
                                                               const std::string& other_path,
                                                               const std::string& tune_path) {
    for (const char* wave : {"sine", "square", "saw", "triangle"}) {
        // At 120 beats per minute 192 ticks are one second, and the release
        // is 4800 samples.
        write_text(tune_path, std::string("minisynth 1\ntempo 120\nbars 1\ninstrument\n  osc1_wave ") +
                                  wave + "\n  amp_attack 0.05\n  amp_release 0.1\n  note 0 192 C#3 0.7\nend\n");
        const Run r = run({"render", tune_path, path});
        CHECK(r.code == 0);
        CHECK(r.err.empty());
        CHECK(r.out == "wrote " + path + ": 1 note, 1 bar at 120 beats per minute, 2 s, 96000 samples at "
                                         "48000 per second, 16-bit mono\n");
        CHECK(run({wave, other_path, "C#3", "2", "0.7", "--attack", "0.05"}).code == 0);

        const std::vector<int> tune = check_header(path, 96000, 48000);
        const std::vector<int> tone = check_header(other_path, 96000, 48000);
        if (tune.size() != 96000 || tone.size() != 96000) continue;
        CHECK(std::equal(tone.begin(), tone.begin() + 48000, tune.begin()));
        // Each file is rounded to whole sample values on its own.
        CHECK(release_error(tune, 48000, tone, 48000, 4800) <= 1.0);
        CHECK(!silent(tune, 49000, 51000));
        CHECK(silent(tune, 52800, 96000));
    }

    // The same note later in the loop is the same samples, later.
    write_text(tune_path, "minisynth 1\ntempo 120\nbars 1\ninstrument\n  osc1_wave sine\n"
                          "  amp_attack 0.05\n  amp_release 0.1\n  note 100 192 C#3 0.7\nend\n");
    CHECK(run({"render", tune_path, path}).code == 0);
    const std::vector<int> tune = samples_in(read_file(path));
    CHECK(run({"sine", other_path, "C#3", "2", "0.7", "--attack", "0.05"}).code == 0);
    const std::vector<int> sine = samples_in(read_file(other_path));
    CHECK(tune.size() == 96000 && sine.size() == 96000);
    if (tune.size() == 96000 && sine.size() == 96000) {
        CHECK(silent(tune, 0, 25000));
        CHECK(std::equal(sine.begin(), sine.begin() + 48000, tune.begin() + 25000));
        CHECK(release_error(tune, 73000, sine, 48000, 4800) <= 1.0);
        CHECK(silent(tune, 77800, 96000));
    }
    std::filesystem::remove(tune_path);
}

void test_render_the_example_chords(const std::string& path) {
    const Run r = run({"render", std::string(TUNES_DIR) + "/chords.txt", path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());  // nothing over full scale, so no warning
    CHECK(r.out == "wrote " + path +
                       ": 16 notes, 2 bars at 100 beats per minute, 5.1 s with 0.3 s of release after "
                       "the loop, 244800 samples at 48000 per second, 16-bit mono\n");

    // At 100 beats per minute a tick is 300 samples, so the first chord,
    // C3 C4 E4 G4, fills the first 57600. A triangle's pitch is at 8/pi^2 of
    // its height. G4 is left out: it sits on the third overtone of C3.
    const std::vector<int> samples = check_header(path, 244800, 48000);
    if (samples.size() != 244800) return;
    const std::vector<float> chord = stretch_of(samples, 1200, 57600);
    const double of_height = 8.0 / (3.14159265358979323846 * 3.14159265358979323846);
    CHECK(std::fabs(level_at(chord.data(), chord.size(), 48000, 130.813) - 0.18 * of_height) <= 0.003);
    CHECK(std::fabs(level_at(chord.data(), chord.size(), 48000, 261.626) - 0.1 * of_height) <= 0.003);
    CHECK(std::fabs(level_at(chord.data(), chord.size(), 48000, 329.628) - 0.1 * of_height) <= 0.003);
    CHECK(level_at(chord.data(), chord.size(), 48000, 293.665) <= 0.001);  // no D4 in it

    // The notes add up to more than any one of them and stay under full
    // scale, also where one chord fades out under the next.
    const int highest = *std::max_element(samples.begin(), samples.end());
    CHECK(highest > 0.25 * 32767.0);
    CHECK(highest <= 0.96 * 32767.0);
}

// A chord in a file is the test tones of its notes added up, and its
// release is theirs turned down along a straight line. Each file is rounded
// to whole sample values on its own, so they agree to within 2.5.
void test_render_of_a_chord_is_its_test_tones_added(const std::string& path,
                                                    const std::string& other_path,
                                                    const std::string& tune_path) {
    write_text(tune_path, "minisynth 1\ntempo 120\nbars 1\ninstrument\n  osc1_wave saw\n"
                          "  amp_attack 0.05\n  amp_release 0.1\n  note 0 192 G4 0.25\n  note 0 192 C4 0.3\n"
                          "  note 0 192 E4 0.2\n  note 96 96 C5 0.2\nend\n");
    const Run r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    const std::vector<int> tune = check_header(path, 96000, 48000);
    if (tune.size() != 96000) return;

    // All four notes end at sample 48000 and fade out over the next 4800.
    struct Sounded {
        const char* pitch;
        const char* loudness;
        std::size_t begin;
    };
    std::vector<double> added(96000, 0.0);
    for (const Sounded& note : {Sounded{"C4", "0.3", 0}, Sounded{"E4", "0.2", 0}, Sounded{"G4", "0.25", 0},
                                Sounded{"C5", "0.2", 24000}}) {
        CHECK(run({"saw", other_path, note.pitch, "2", note.loudness, "--attack", "0.05"}).code == 0);
        const std::vector<int> tone = samples_in(read_file(other_path));
        CHECK(tone.size() == 96000);
        if (tone.size() != 96000) return;
        for (std::size_t n = note.begin; n < 52800; ++n) {
            const double level = n < 48000 ? 1.0 : 1.0 - static_cast<double>(n - 48000) / 4800.0;
            added[n] += tone[n - note.begin] * level;
        }
    }
    double furthest = 0.0;
    for (std::size_t n = 0; n < 96000; ++n) furthest = std::max(furthest, std::fabs(tune[n] - added[n]));
    CHECK(furthest <= 2.5);
    CHECK(*std::max_element(tune.begin(), tune.end()) > 0.5 * 32767.0);  // a chord, not one note
    CHECK(!silent(tune, 50000, 52000));
    CHECK(silent(tune, 52800, 96000));
    std::filesystem::remove(tune_path);
}

void test_render_warns_when_a_chord_is_clipped(const std::string& path, const std::string& tune_path) {
    // Three squares of height 0.8 at one pitch stand 2.4 tall.
    write_text(tune_path, "minisynth 1\ntempo 120\nbars 1\ninstrument\n  osc1_wave square\n"
                          "  note 0 96 A4 0.8\n  note 0 96 A4 0.8\n  note 0 96 A4 0.8\nend\n");
    Run r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.out.find("wrote " + path + ": 3 notes, ") == 0);
    CHECK(r.err.find("minisynth: warning: the notes add up to 2.4 of full scale at their loudest, and ") == 0);
    CHECK(r.err.find(" samples were clipped; lower the velocities of the notes that sound together\n") !=
          std::string::npos);
    const std::vector<int> clipped = check_header(path, 96000, 48000);
    if (clipped.size() != 96000) return;
    CHECK(*std::max_element(clipped.begin(), clipped.end()) == 32767);
    CHECK(*std::min_element(clipped.begin(), clipped.end()) == -32767);

    // Two that reach full scale exactly are not clipped.
    write_text(tune_path, "minisynth 1\ntempo 120\nbars 1\ninstrument\n  osc1_wave square\n"
                          "  note 0 96 A4 0.5\n  note 0 96 A4 0.5\nend\n");
    r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    const std::vector<int> full = samples_in(read_file(path));
    CHECK(!full.empty() && *std::max_element(full.begin(), full.end()) == 32767);

    // A note that begins under the release of another can clip too: the
    // first is still near 0.8 when the second reaches 0.8.
    write_text(tune_path, "minisynth 1\ntempo 120\nbars 1\ninstrument\n  osc1_wave square\n"
                          "  amp_release 0.5\n  note 0 96 A4 0.8\n  note 96 96 E5 0.8\nend\n");
    r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.err.find("minisynth: warning: the notes add up to 1.59") == 0);

    // Not under the release of the same note: the repeat stops it, and the
    // two are no taller than one.
    write_text(tune_path, "minisynth 1\ntempo 120\nbars 1\ninstrument\n  osc1_wave square\n"
                          "  amp_release 0.5\n  note 0 96 A4 0.8\n  note 96 96 A4 0.8\nend\n");
    r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    const std::vector<int> repeated = samples_in(read_file(path));
    CHECK(!repeated.empty() && *std::max_element(repeated.begin(), repeated.end()) == 26214);
    CHECK(!repeated.empty() && *std::min_element(repeated.begin(), repeated.end()) == -26214);
    std::filesystem::remove(tune_path);
}

// A note written to last beyond the loop is cut off at its end: it sounds
// to the end of the loop like its test tone and is released there, and the
// file is the same as for a note written to end with the loop.
void test_render_cuts_a_note_off_at_the_end_of_the_loop(const std::string& path,
                                                        const std::string& other_path,
                                                        const std::string& tune_path) {
    for (const char* wave : {"sine", "square", "saw", "triangle"}) {
        // One bar at 120 beats per minute is 96000 samples. The note starts
        // at sample 72000, so half a second of it fits, and its release of
        // 480 samples follows the loop.
        const std::string head = std::string("minisynth 1\ntempo 120\nbars 1\ninstrument\n  osc1_wave ") +
                                 wave + "\n  amp_attack 0.05\n  amp_release 0.01\n  note 0 96 C4 0.3\n";
        write_text(tune_path, head + "  note 288 400 A4 0.5\nend\n");
        const Run r = run({"render", tune_path, path});
        CHECK(r.code == 0);
        CHECK(r.err.empty());
        CHECK(r.out == "wrote " + path +
                           ": 2 notes, 1 cut off at the end of the loop, 1 bar at 120 beats per minute, "
                           "2.01 s with 0.01 s of release after the loop, 96480 samples at 48000 per "
                           "second, 16-bit mono\n");
        CHECK(run({wave, other_path, "A4", "2", "0.5", "--attack", "0.05"}).code == 0);

        const std::vector<int> tune = check_header(path, 96480, 48000);
        const std::vector<int> tone = check_header(other_path, 96000, 48000);
        if (tune.size() != 96480 || tone.size() != 96000) continue;
        CHECK(std::equal(tone.begin(), tone.begin() + 24000, tune.begin() + 72000));
        CHECK(release_error(tune, 96000, tone, 24000, 480) <= 1.0);

        write_text(tune_path, head + "  note 288 96 A4 0.5\nend\n");
        const Run exact = run({"render", tune_path, other_path});
        CHECK(exact.code == 0);
        CHECK(exact.out.find("cut off") == std::string::npos);
        CHECK(read_file(path) == read_file(other_path));
    }
    std::filesystem::remove(tune_path);
}

// How many dB louder one level is than another.
double db_between(double level, double other) {
    return 20.0 * std::log10(level / other);
}

// A tune with a cutoff against the same tune without one, both in files.
// The note is a saw on A2, 110 Hz, for a bar of 2 seconds, and the cutoff
// sits on its 8th overtone: the overtones under it keep their level and
// those over it fall by 12 dB an octave.
void test_render_with_a_cutoff(const std::string& path, const std::string& other_path,
                               const std::string& tune_path) {
    const std::string head = "minisynth 1\ntempo 120\nbars 1\ninstrument\n  osc1_wave saw\n";
    const std::string tail = "  amp_attack 0.005\n  amp_release 0.1\n  note 0 384 A2 0.5\nend\n";
    const std::string wrote = ": 1 note, 1 bar at 120 beats per minute, 2.1 s with 0.1 s of release after "
                              "the loop, 100800 samples at 48000 per second, 16-bit mono\n";

    write_text(tune_path, head + tail);
    Run r = run({"render", tune_path, other_path});
    CHECK(r.code == 0 && r.err.empty());
    CHECK(r.out == "wrote " + other_path + wrote);
    write_text(tune_path, head + "  cutoff 880\n" + tail);
    r = run({"render", tune_path, path});
    CHECK(r.code == 0 && r.err.empty());
    CHECK(r.out == "wrote " + path + wrote);

    const std::vector<int> plain = check_header(other_path, 100800, 48000);
    const std::vector<int> filtered = check_header(path, 100800, 48000);
    if (plain.size() != 100800 || filtered.size() != 100800) return;
    const auto change = [&](int overtone) {
        return db_between(level_in(filtered, 48000, 110.0 * overtone, 1.0, 2.0),
                          level_in(plain, 48000, 110.0 * overtone, 1.0, 2.0));
    };
    CHECK(std::fabs(level_in(filtered, 48000, 110.0, 1.0, 2.0) - 0.5 * 2.0 / 3.14159265358979323846) <= 0.001);
    CHECK(std::fabs(change(1)) <= 0.01);
    CHECK(std::fabs(change(2)) <= 0.03);
    CHECK(std::fabs(change(4) + 0.26) <= 0.02);
    CHECK(std::fabs(change(8) + 3.01) <= 0.02);
    CHECK(std::fabs(change(16) + 12.4) <= 0.1);
    CHECK(std::fabs(change(32) + 24.4) <= 0.2);
    // Both start at zero and are silent when the release is over, and the
    // filtered file does not reach as high: a saw's tip is made of its
    // overtones.
    CHECK(filtered.front() == 0 && plain.front() == 0);
    CHECK(std::abs(filtered.back()) <= 5 && std::abs(plain.back()) <= 5);
    CHECK(*std::max_element(filtered.begin(), filtered.end()) <
          *std::max_element(plain.begin(), plain.end()));

    // The lowest and highest cutoffs are played, and one outside is not.
    for (const char* cutoff : {"20", "18000"}) {
        write_text(tune_path, head + "  cutoff " + cutoff + "\n" + tail);
        r = run({"render", tune_path, path});
        CHECK(r.code == 0 && r.err.empty());
        const std::vector<int> samples = check_header(path, 100800, 48000);
        CHECK(samples != plain);
    }
    std::filesystem::remove(tune_path);
}

// Resonance in files. The same saw on A2 with the cutoff on its 8th
// overtone, 880 Hz, against the tune without a filter: with the resonance at
// a half the 8th overtone is 11.9 dB louder than unfiltered, and the 7th
// and 9th beside it are up as well.
void test_render_with_resonance(const std::string& path, const std::string& other_path,
                                const std::string& tune_path) {
    const std::string head = "minisynth 1\ntempo 120\nbars 1\ninstrument\n  osc1_wave saw\n";
    const std::string tail = "  amp_attack 0.005\n  amp_release 0.1\n  note 0 384 A2 0.4\nend\n";
    write_text(tune_path, head + tail);
    Run r = run({"render", tune_path, other_path});
    CHECK(r.code == 0 && r.err.empty());
    write_text(tune_path, head + "  cutoff 880\n  resonance 0.5\n" + tail);
    r = run({"render", tune_path, path});
    CHECK(r.code == 0 && r.err.empty());
    CHECK(r.out == "wrote " + path +
                       ": 1 note, 1 bar at 120 beats per minute, 2.1 s with 0.1 s of release after "
                       "the loop, 100800 samples at 48000 per second, 16-bit mono\n");

    const std::vector<int> plain = check_header(other_path, 100800, 48000);
    const std::vector<int> resonant = check_header(path, 100800, 48000);
    if (plain.size() != 100800 || resonant.size() != 100800) return;
    const auto change = [&](int overtone) {
        return db_between(level_in(resonant, 48000, 110.0 * overtone, 1.0, 2.0),
                          level_in(plain, 48000, 110.0 * overtone, 1.0, 2.0));
    };
    CHECK(std::fabs(change(8) - 11.93) <= 0.03);
    CHECK(std::fabs(change(7) - 9.82) <= 0.05);
    CHECK(std::fabs(change(9) - 8.18) <= 0.05);
    CHECK(change(1) >= 0.0 && change(1) <= 0.15);
    CHECK(std::fabs(change(32) + 23.85) <= 0.2);
    // The note is taller than without a filter, where it was no taller
    // than its velocity, and still ends in silence.
    const auto tallest = [](const std::vector<int>& samples) {
        return std::max(*std::max_element(samples.begin(), samples.end()),
                        -*std::min_element(samples.begin(), samples.end()));
    };
    CHECK(tallest(plain) <= 0.4 * 32767.0);
    CHECK(tallest(resonant) > 0.85 * 32767.0 && tallest(resonant) < 0.92 * 32767.0);
    CHECK(std::abs(resonant.back()) <= 5);

    // All the way up, the same note at velocity 0.5 is 1.57 tall and is
    // clipped. The warning names the resonance.
    write_text(tune_path, head + "  resonance 1\n  cutoff 880\n  amp_attack 0.005\n  amp_release 0.1\n"
                                 "  note 0 384 A2 0.5\nend\n");
    r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.err.find("minisynth: warning: the notes add up to 1.57") == 0);
    CHECK(r.err.find(" clipped; lower the velocities of the notes that sound together, or the resonance\n") !=
          std::string::npos);
    const std::vector<int> clipped = samples_in(read_file(path));
    CHECK(!clipped.empty() && tallest(clipped) == 32767);
    std::filesystem::remove(tune_path);
}

// A high-pass in files. A saw on A1, 55 Hz, with the high-pass at 220 Hz,
// two octaves over it, against the tune without: the pitch is 24.1 dB down,
// the 2nd overtone 12.3 dB, the 4th, on the cutoff, 3 dB, and the 8th
// hardly at all.
void test_render_with_a_highpass(const std::string& path, const std::string& other_path,
                                 const std::string& tune_path) {
    const std::string head = "minisynth 1\ntempo 120\nbars 1\ninstrument\n  osc1_wave saw\n";
    const std::string tail = "  amp_attack 0.005\n  amp_release 0.1\n  note 0 384 A1 0.4\nend\n";
    const std::string wrote = ": 1 note, 1 bar at 120 beats per minute, 2.1 s with 0.1 s of release after "
                              "the loop, 100800 samples at 48000 per second, 16-bit mono\n";
    write_text(tune_path, head + tail);
    Run r = run({"render", tune_path, other_path});
    CHECK(r.code == 0 && r.err.empty());
    write_text(tune_path, head + "  highpass 220\n" + tail);
    r = run({"render", tune_path, path});
    CHECK(r.code == 0 && r.err.empty());
    CHECK(r.out == "wrote " + path + wrote);

    const std::vector<int> plain = check_header(other_path, 100800, 48000);
    const std::vector<int> thinned = check_header(path, 100800, 48000);
    if (plain.size() != 100800 || thinned.size() != 100800) return;
    const auto change = [&](int overtone) {
        return db_between(level_in(thinned, 48000, 55.0 * overtone, 1.0, 2.0),
                          level_in(plain, 48000, 55.0 * overtone, 1.0, 2.0));
    };
    CHECK(std::fabs(change(1) + 24.10) <= 0.05);
    CHECK(std::fabs(change(2) + 12.31) <= 0.03);
    CHECK(std::fabs(change(4) + 3.01) <= 0.02);
    CHECK(std::fabs(change(8) + 0.26) <= 0.02);
    CHECK(std::fabs(change(64)) <= 0.02);
    // It starts at zero and ends in silence, and is nearly twice as tall
    // as the unfiltered note though it is quieter.
    const auto tallest = [](const std::vector<int>& samples) {
        return std::max(*std::max_element(samples.begin(), samples.end()),
                        -*std::min_element(samples.begin(), samples.end()));
    };
    CHECK(thinned.front() == 0 && std::abs(thinned.back()) <= 5);
    CHECK(tallest(plain) <= 0.4 * 32767.0);
    CHECK(tallest(thinned) > 0.75 * 32767.0 && tallest(thinned) < 0.78 * 32767.0);

    // With a low-pass and resonance as well, in any order, it is played
    // and is another file again.
    write_text(tune_path, head + "  resonance 0.3\n  cutoff 1500\n  highpass 220\n" + tail);
    r = run({"render", tune_path, other_path});
    CHECK(r.code == 0 && r.err.empty());
    const std::vector<int> band = check_header(other_path, 100800, 48000);
    CHECK(band != thinned && band != plain);
    std::filesystem::remove(tune_path);
}

// The note A in six octaves through a high-pass on the fourth of them.
void test_render_the_example_octaves(const std::string& path) {
    const Run r = run({"render", std::string(TUNES_DIR) + "/octaves.txt", path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());  // nothing over full scale, so no warning
    CHECK(r.out == "wrote " + path +
                       ": 6 notes, 2 bars at 120 beats per minute, 4 s, 192000 samples at 48000 per "
                       "second, 16-bit mono\n");

    // A beat is 24000 samples. Each note is a saw at 0.4, whose pitch
    // without the high-pass would be at 0.4 times 2/pi. With it at 220 Hz
    // the pitch of A0 is 36.1 dB under that, and each octave up brings it
    // 12 dB nearer, until A3 on the cutoff is 3 dB under and A5 is whole.
    const std::vector<int> samples = check_header(path, 192000, 48000);
    if (samples.size() != 192000) return;
    const double whole = 0.4 * 2.0 / 3.14159265358979323846;
    const double down[] = {-36.13, -24.10, -12.31, -3.01, -0.26, -0.02};
    for (std::size_t k = 0; k < 6; ++k) {
        const std::vector<float> note = stretch_of(samples, 24000 * k + 1000, 24000 * k + 21000);
        const double hz = 27.5 * static_cast<double>(1 << k);
        CHECK(std::fabs(db_between(level_at(note.data(), note.size(), 48000, hz), whole) - down[k]) <= 0.1);
    }
    // The saws are nearly twice as tall as their velocity and stay under
    // full scale, and each note is over before the next begins.
    const int highest = *std::max_element(samples.begin(), samples.end());
    const int lowest = *std::min_element(samples.begin(), samples.end());
    CHECK(std::max(highest, -lowest) > 0.75 * 32767.0);
    CHECK(highest < 0.8 * 32767.0 && lowest > -0.8 * 32767.0);
    CHECK(silent(samples, 23500, 24000));
    CHECK(silent(samples, 143500, 192000));
}

// A delay in files. One short note, a square on A4 at 0.5 that is over
// after 6480 samples, with a delay of 0.3 seconds, 14400 samples, and a
// feedback of 0.5: against the file of the same tune without the delay,
// each echo is the note again 14400 samples after the one before, half as
// tall.
void test_render_with_a_delay(const std::string& path, const std::string& other_path,
                              const std::string& tune_path) {
    const std::string head = "minisynth 1\ntempo 120\nbars 1\n";
    const std::string instrument = "instrument\n  osc1_wave square\n  amp_attack 0.005\n  amp_release 0.01\n"
                                   "  note 0 24 A4 0.5\nend\n";
    write_text(tune_path, head + instrument);
    Run r = run({"render", tune_path, other_path});
    CHECK(r.code == 0 && r.err.empty());
    CHECK(r.out == "wrote " + other_path +
                       ": 1 note, 1 bar at 120 beats per minute, 2 s, 96000 samples at 48000 per "
                       "second, 16-bit mono\n");
    write_text(tune_path, head + "delay 0.3 0.5\n" + instrument);
    r = run({"render", tune_path, path});
    CHECK(r.code == 0 && r.err.empty());
    // 16 echoes are played: 6480 samples of note and 16 times 14400.
    CHECK(r.out == "wrote " + path +
                       ": 1 note, 1 bar at 120 beats per minute, 4.935 s with 2.935 s of release and "
                       "echoes after the loop, 236880 samples at 48000 per second, 16-bit mono\n");

    const std::vector<int> note = check_header(other_path, 96000, 48000);
    const std::vector<int> echoed = check_header(path, 236880, 48000);
    if (note.size() != 96000 || echoed.size() != 236880) return;
    CHECK(std::equal(echoed.begin(), echoed.begin() + 14400, note.begin()));
    CHECK(*std::max_element(note.begin(), note.begin() + 6480) == 16384);
    for (std::size_t k = 1; k <= 16; ++k) {
        const std::size_t lands = 14400 * k;
        // The echo against the note turned down, each rounded to whole
        // sample values on its own.
        const double height = std::pow(0.5, static_cast<double>(k));
        double furthest = 0.0;
        for (std::size_t n = 0; n < 6480; ++n) {
            furthest = std::max(furthest, std::fabs(echoed[lands + n] - height * note[n]));
        }
        CHECK(furthest <= 1.0);
        CHECK(silent(echoed, lands - 7920, lands + 1));
        // The 14th echo is one sample value tall, and the 15th and 16th
        // are too quiet for the file.
        const int tallest = *std::max_element(echoed.begin() + static_cast<std::ptrdiff_t>(lands),
                                              echoed.begin() + static_cast<std::ptrdiff_t>(lands + 6480));
        CHECK(tallest == (k <= 14 ? 16384 >> k : 0));
    }
    CHECK(echoed.back() == 0);

    // Echoes that land on later notes can clip a tune that fitted without
    // them, and the warning names the feedback.
    write_text(tune_path, head + "delay 0.25 0.9\ninstrument\n  osc1_wave square\n  note 0 384 A4 0.5\nend\n");
    r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.err.find("minisynth: warning: the notes add up to ") == 0);
    CHECK(r.err.find(" clipped; lower the velocities of the notes that sound together, or the feedback "
                     "of the delay\n") != std::string::npos);
    std::filesystem::remove(tune_path);
}

// One short note and its echoes.
void test_render_the_example_echo(const std::string& path) {
    const Run r = run({"render", std::string(TUNES_DIR) + "/echo.txt", path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    CHECK(r.out == "wrote " + path +
                       ": 1 note, 2 bars at 120 beats per minute, 4.175 s with 0.175 s of release and "
                       "echoes after the loop, 200400 samples at 48000 per second, 16-bit mono\n");

    // The note is a saw on A4 at 0.5 that is over after 8400 samples. The
    // delay is a quarter of a second, 12000 samples, with a feedback of a
    // half. So echo k begins at sample 12000 k and its pitch is at the
    // level of the note's, 0.5 times 2/pi, halved k times.
    const std::vector<int> samples = check_header(path, 200400, 48000);
    if (samples.size() != 200400) return;
    const double note_level = 0.5 * 2.0 / 3.14159265358979323846;
    for (std::size_t k = 0; k <= 10; ++k) {
        const std::size_t lands = 12000 * k;
        const std::vector<float> echo = stretch_of(samples, lands + 240, lands + 6000);
        const double level = level_at(echo.data(), echo.size(), 48000, 440.0);
        CHECK(std::fabs(db_between(level, note_level) + 6.0206 * static_cast<double>(k)) <= 0.1);
        // Each begins on its sample, after silence.
        if (k > 0) CHECK(silent(samples, lands - 3600, lands + 1));
        CHECK(!silent(samples, lands + 1, lands + 60));
    }
    CHECK(samples.back() == 0);
}

// The scaled samples of a whole file.
std::vector<float> scaled(const std::vector<int>& samples) {
    return stretch_of(samples, 0, samples.size());
}

// A reverb in files. One short note, a saw on A4 at 0.5 that is over after
// 8400 samples, with a reverb of 1 second, against the file of the same
// tune without it.
void test_render_with_a_reverb(const std::string& path, const std::string& other_path,
                               const std::string& tune_path) {
    const std::string head = "minisynth 1\ntempo 120\nbars 1\n";
    const std::string instrument = "instrument\n  osc1_wave saw\n  amp_attack 0.005\n  amp_release 0.05\n"
                                   "  note 0 24 A4 0.5\nend\n";
    write_text(tune_path, head + instrument);
    Run r = run({"render", tune_path, other_path});
    CHECK(r.code == 0 && r.err.empty());
    write_text(tune_path, head + "reverb 1\n" + instrument);
    r = run({"render", tune_path, path});
    CHECK(r.code == 0 && r.err.empty());
    // The tail is played for 2 seconds after the note, 0.175 seconds past
    // the loop.
    CHECK(r.out == "wrote " + path +
                       ": 1 note, 1 bar at 120 beats per minute, 2.175 s with 0.175 s of release and "
                       "reverb after the loop, 104400 samples at 48000 per second, 16-bit mono\n");

    const std::vector<int> note = check_header(other_path, 96000, 48000);
    const std::vector<int> roomy = check_header(path, 104400, 48000);
    if (note.size() != 96000 || roomy.size() != 104400) return;
    // The note is itself until its tail begins, and the file ends in
    // silence.
    CHECK(std::equal(roomy.begin(), roomy.begin() + 1427, note.begin()));
    CHECK(!std::equal(roomy.begin() + 1427, roomy.begin() + 8400, note.begin() + 1427));
    CHECK(silent(note, 8400, 96000));
    CHECK(!silent(roomy, 8400, 48000));
    CHECK(silent(roomy, 100000, 104400));
    // The tail takes 0.95 seconds to fall by 60 dB after the note.
    const std::vector<float> samples = scaled(roomy);
    const double fall = seconds_to_fall(samples.data(), samples.size(), 48000, 8400, 60.0);
    CHECK(std::fabs(fall - 0.954) <= 0.01);

    // With a delay as well the echoes ring too, and the line says so.
    write_text(tune_path, head + "delay 0.25 0.5\nreverb 1\n" + instrument);
    r = run({"render", tune_path, path});
    CHECK(r.code == 0 && r.err.empty());
    CHECK(r.out == "wrote " + path +
                       ": 1 note, 1 bar at 120 beats per minute, 6.175 s with 4.175 s of release, echoes "
                       "and reverb after the loop, 296400 samples at 48000 per second, 16-bit mono\n");

    // A held note builds the reverb up, and a tune that fitted is clipped.
    // The warning names the reverb.
    write_text(tune_path, head + "reverb 10\ninstrument\n  osc1_wave square\n  note 0 384 A4 0.9\nend\n");
    r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.err.find("minisynth: warning: the notes add up to ") == 0);
    CHECK(r.err.find(" clipped; lower the velocities of the notes that sound together, or the time of "
                     "the reverb\n") != std::string::npos);
    std::filesystem::remove(tune_path);
}

// One short note in a room.
void test_render_the_example_room(const std::string& path) {
    const Run r = run({"render", std::string(TUNES_DIR) + "/room.txt", path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    CHECK(r.out == "wrote " + path +
                       ": 1 note, 2 bars at 120 beats per minute, 4.175 s with 0.175 s of release and "
                       "reverb after the loop, 200400 samples at 48000 per second, 16-bit mono\n");

    // The note is a saw on A4 at 0.5 that is over after 8400 samples, and
    // the reverb is 2 seconds. Its tail takes 1.91 seconds to fall by
    // 60 dB after the note, is 20 dB down after half a second and 40 dB
    // down after 1.4, and the file ends in silence.
    const std::vector<int> file = check_header(path, 200400, 48000);
    if (file.size() != 200400) return;
    const std::vector<float> samples = scaled(file);
    CHECK(std::fabs(seconds_to_fall(samples.data(), samples.size(), 48000, 8400, 60.0) - 1.91) <= 0.01);
    CHECK(std::fabs(seconds_to_fall(samples.data(), samples.size(), 48000, 8400, 20.0) - 0.515) <= 0.01);
    CHECK(std::fabs(seconds_to_fall(samples.data(), samples.size(), 48000, 8400, 40.0) - 1.372) <= 0.01);
    CHECK(silent(file, 190000, 200400));
    // The note is taller for the start of its own tail, and under full
    // scale.
    const int highest = *std::max_element(file.begin(), file.end());
    const int lowest = *std::min_element(file.begin(), file.end());
    CHECK(std::max(highest, -lowest) > 0.55 * 32767.0);
    CHECK(highest < 0.65 * 32767.0 && lowest > -0.65 * 32767.0);
}

void test_render_the_example_bass(const std::string& path) {
    const Run r = run({"render", std::string(TUNES_DIR) + "/bass.txt", path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());  // nothing over full scale, so no warning
    CHECK(r.out == "wrote " + path +
                       ": 16 notes, 2 bars at 125 beats per minute, 3.84 s, 184320 samples at 48000 "
                       "per second, 16-bit mono\n");

    // At 125 beats per minute a tick is 240 samples. The first note is a
    // saw on E2, 82.407 Hz, at 0.4, held for 8640 samples, through a cutoff
    // of 500 Hz with the resonance at a half. Its pitch is at the level of
    // an unfiltered saw's. Its 6th overtone, 494 Hz, would be a 6th of
    // that, and is 12 dB up, at the top of the peak. Its 12th, an octave
    // over the cutoff, would be a 12th, and is 9.7 dB down.
    const std::vector<int> samples = check_header(path, 184320, 48000);
    if (samples.size() != 184320) return;
    const std::vector<float> note = stretch_of(samples, 480, 8640);
    const double pitch = level_at(note.data(), note.size(), 48000, 82.407);
    const double sixth = level_at(note.data(), note.size(), 48000, 6 * 82.407);
    const double twelfth = level_at(note.data(), note.size(), 48000, 12 * 82.407);
    CHECK(std::fabs(pitch - 0.4 * 2.0 / 3.14159265358979323846) <= 0.01);
    CHECK(std::fabs(db_between(sixth, pitch / 6.0) - 11.8) <= 0.5);
    CHECK(std::fabs(db_between(twelfth, pitch / 12.0) + 9.7) <= 0.5);

    // The resonance makes the notes taller than their velocity, and they
    // stay under full scale.
    CHECK(samples.front() == 0 && samples.back() == 0);
    const int highest = *std::max_element(samples.begin(), samples.end());
    const int lowest = *std::min_element(samples.begin(), samples.end());
    CHECK(std::max(highest, -lowest) > 0.8 * 32767.0);
    CHECK(highest < 0.9 * 32767.0 && lowest > -0.9 * 32767.0);
}

// A tune with two instruments in a file: a saw on A2 through a low-pass
// and a square on F5 with a release of its own, and then both again in the
// second half of the bar. The file is the files of the two instruments
// alone, added up. Each file is rounded to whole sample values on its own,
// so they agree to within 1.5.
void test_render_adds_up_the_instruments(const std::string& path, const std::string& other_path,
                                         const std::string& tune_path) {
    const std::string head = "minisynth 1\ntempo 120\nbars 1\n";
    const std::string low = "instrument\n  osc1_wave saw\n  cutoff 600\n  amp_release 0.05\n"
                            "  note 0 96 A2 0.4\n  note 192 96 A2 0.4\nend\n";
    const std::string high = "instrument\n  osc1_wave square\n  amp_release 0.4\n"
                             "  note 0 96 F5 0.2\n  note 192 300 F5 0.2\nend\n";
    write_text(tune_path, head + low + high);
    const Run r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    // The notes of both are counted, and the file is as long as the one
    // that rings longest: the square, cut off at the end of the loop.
    CHECK(r.out == "wrote " + path +
                       ": 4 notes in 2 instruments, 1 cut off at the end of the loop, 1 bar at 120 beats "
                       "per minute, 2.4 s with 0.4 s of release after the loop, 115200 samples at 48000 "
                       "per second, 16-bit mono\n");
    const std::vector<int> both = check_header(path, 115200, 48000);
    if (both.size() != 115200) return;

    std::vector<int> added(115200, 0);
    for (const std::string& one : {low, high}) {
        write_text(tune_path, head + one);
        const Run alone = run({"render", tune_path, other_path});
        CHECK(alone.code == 0);
        // A tune with one instrument does not count its instruments.
        CHECK(has(alone, one == low ? ": 2 notes, 1 bar at " : ": 2 notes, 1 cut off at "));
        const std::vector<int> samples = samples_in(read_file(other_path));
        CHECK(samples.size() == (one == low ? 96000u : 115200u));
        for (std::size_t n = 0; n < std::min<std::size_t>(samples.size(), 115200); ++n) added[n] += samples[n];
    }
    int furthest = 0;
    for (std::size_t n = 0; n < 115200; ++n) furthest = std::max(furthest, std::abs(both[n] - added[n]));
    CHECK(furthest <= 1);

    // Both are in it: the pitch of the saw at 2/pi of its height, and of
    // the square at 4/pi of its own.
    const std::vector<float> first = stretch_of(both, 1200, 24000);
    CHECK(std::fabs(level_at(first.data(), first.size(), 48000, 110.0) - 0.4 * 2.0 / 3.14159265358979323846) <=
          0.005);
    CHECK(std::fabs(level_at(first.data(), first.size(), 48000, 698.456) - 0.2 * 4.0 / 3.14159265358979323846) <=
          0.005);
    // Between the two halves the saw is gone after 0.05 seconds and the
    // square after 0.4.
    CHECK(!silent(both, 40000, 43000));
    CHECK(silent(both, 43200, 48000));

    // The order of the two in the file is not heard.
    write_text(tune_path, head + high + low);
    CHECK(run({"render", tune_path, other_path}).code == 0);
    const std::vector<int> turned = samples_in(read_file(other_path));
    CHECK(turned.size() == 115200);
    if (turned.size() != 115200) return;
    int apart = 0;
    for (std::size_t n = 0; n < 115200; ++n) apart = std::max(apart, std::abs(both[n] - turned[n]));
    CHECK(apart <= 1);
    std::filesystem::remove(tune_path);
}

void test_render_warns_when_instruments_together_are_clipped(const std::string& path,
                                                             const std::string& tune_path) {
    // A square of height 0.6 in each of two instruments, on one pitch:
    // neither is clipped alone, and together they stand 1.2 tall.
    const std::string head = "minisynth 1\ntempo 120\nbars 1\n";
    const std::string square = "instrument\n  osc1_wave square\n  note 0 96 A4 0.6\nend\n";
    write_text(tune_path, head + square);
    CHECK(run({"render", tune_path, path}).err.empty());
    write_text(tune_path, head + square + square);
    Run r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.out.find("wrote " + path + ": 2 notes in 2 instruments, ") == 0);
    CHECK(r.err.find("minisynth: warning: the notes add up to 1.2 of full scale at their loudest, and ") == 0);
    CHECK(r.err.find(" samples were clipped; lower the velocities of the notes that sound together\n") !=
          std::string::npos);
    const std::vector<int> clipped = samples_in(read_file(path));
    CHECK(!clipped.empty() && *std::max_element(clipped.begin(), clipped.end()) == 32767);

    // The warning names the resonance when any instrument has one.
    const std::string resonant = "instrument\n  osc1_wave square\n  cutoff 440\n  resonance 1\n"
                                 "  note 0 96 A4 0.6\nend\n";
    for (const std::string& text : {head + square + resonant, head + resonant + square}) {
        write_text(tune_path, text);
        r = run({"render", tune_path, path});
        CHECK(r.code == 0);
        CHECK(r.err.find("lower the velocities of the notes that sound together, or the resonance\n") !=
              std::string::npos);
    }

    // Each instrument has its own 16 voices: 16 notes at once in both are
    // played, and a 17th in the second is refused with its line.
    std::string sixteen = "instrument\n  osc1_wave sine\n";
    for (int k = 0; k < 16; ++k) sixteen += "  note 0 96 C4 0.01\n";
    write_text(tune_path, head + sixteen + "end\n" + sixteen + "end\n");
    r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.out.find("wrote " + path + ": 32 notes in 2 instruments, ") == 0);
    std::filesystem::remove(path);
    write_text(tune_path, head + sixteen + "end\n" + sixteen + "  note 48 96 E4 0.01\nend\n");
    r = run({"render", tune_path, path});
    CHECK(r.code == 1);
    CHECK(r.err.find("minisynth: cannot play " + tune_path +
                     ": line 41: this is the 17th note sounding at once in its instrument, counting") == 0);
    CHECK(!std::filesystem::exists(path));
    std::filesystem::remove(tune_path);
}

// A bass and a lead.
void test_render_the_example_duet(const std::string& path) {
    const Run r = run({"render", std::string(TUNES_DIR) + "/duet.txt", path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());  // nothing over full scale, so no warning
    CHECK(r.out == "wrote " + path +
                       ": 15 notes in 2 instruments, 2 bars at 110 beats per minute, 6.26365 s with 1.9 s "
                       "of release and reverb after the loop, 300655 samples at 48000 per second, 16-bit "
                       "mono\n");

    // At 110 beats per minute a tick is 272.7 samples. On the fourth beat
    // of the first bar, from sample 78545, the bass holds a saw on E3 at
    // 0.3 for 22909 samples and the lead a triangle on D5 at 0.2 for
    // longer. Each is there with the pitch of its own wave: 2/pi of the
    // height for a saw and 8/pi^2 for a triangle. The resonance of the
    // bass raises its pitch to 1.18 times that, the low-pass of the bass
    // does not touch the lead, and the reverb takes about a twentieth off
    // both.
    const std::vector<int> samples = check_header(path, 300655, 48000);
    if (samples.size() != 300655) return;
    const std::vector<float> beat = stretch_of(samples, 80000, 101000);
    const double pi = 3.14159265358979323846;
    const double bass = level_at(beat.data(), beat.size(), 48000, 164.814);
    const double lead = level_at(beat.data(), beat.size(), 48000, 587.330);
    CHECK(std::fabs(bass / (0.3 * 2.0 / pi) - 1.125) <= 0.03);
    CHECK(std::fabs(lead / (0.2 * 8.0 / (pi * pi)) - 0.945) <= 0.03);

    CHECK(samples.front() == 0 && samples.back() == 0);
    const int highest = *std::max_element(samples.begin(), samples.end());
    const int lowest = *std::min_element(samples.begin(), samples.end());
    CHECK(std::max(highest, -lowest) > 0.5 * 32767.0);
    CHECK(highest < 0.9 * 32767.0 && lowest > -0.9 * 32767.0);
}

// A tune saved by an editor that begins the file with a UTF-8 byte-order
// mark and ends its lines the Windows way plays like the same tune without.
void test_render_reads_a_tune_with_a_byte_order_mark(const std::string& path, const std::string& other_path,
                                                     const std::string& tune_path) {
    const std::string plain = "minisynth 1\ntempo 125\nbars 1\n\ninstrument\n  osc1_wave saw\n"
                              "  note 0 96 A3 0.5\n  note 96 96 C#4 0.5\nend\n";
    std::string windows = "\xEF\xBB\xBF";
    for (char c : plain) windows += c == '\n' ? std::string("\r\n") : std::string(1, c);

    write_text(tune_path, plain);
    CHECK(run({"render", tune_path, other_path}).code == 0);
    write_text(tune_path, windows);
    const Run r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    CHECK(r.out.find("wrote " + path + ": 2 notes, 1 bar at 125 beats per minute") == 0);
    CHECK(!read_file(path).empty() && read_file(path) == read_file(other_path));
    std::filesystem::remove(tune_path);
}

void test_render_refuses_a_bad_tune_and_writes_nothing(const std::string& path,
                                                       const std::string& tune_path,
                                                       const std::string& dir) {
    struct Bad {
        const char* text;
        const char* reason;
    };
    for (const Bad& bad : {
             Bad{"minisynth 1\ntempo 120\nbars 2\ninstrument\n  note 0 96 H4 0.8\nend\n",
                 ": line 5: the pitch of a note must be a name from C0 to B9"},
             Bad{"minisynth 1\ntempo 120\nbars 2\ninstrument\n  env_amount 3\nend\n",
                 ": line 5: the knob \"env_amount\" is not built yet"},
             Bad{"minisynth 1\ntempo 120\nbars 2\ninstrument\n  cutoff 800\n  resonance 1.5\nend\n",
                 ": line 6: resonance must be a number from 0 to 1, not \"1.5\""},
             Bad{"minisynth 1\ntempo 120\nbars 2\ndelay 0.25 0.95\ninstrument\nend\n",
                 ": line 4: the feedback of a delay must be a number from 0 to 0.9, not \"0.95\""},
             Bad{"minisynth 1\ntempo 120\nbars 2\ndelay 3 0.5\ninstrument\nend\n",
                 ": line 4: the time of a delay must be a number of seconds from 0.001 to 2, not \"3\""},
             Bad{"minisynth 1\ntempo 120\nbars 2\ninstrument\n  delay 0.25 0.5\nend\n",
                 ": line 5: \"delay\" belongs outside the instrument"},
             Bad{"minisynth 1\ntempo 120\nbars 2\nreverb 11\ninstrument\nend\n",
                 ": line 4: the time of a reverb must be a number of seconds from 0.2 to 10, not \"11\""},
             Bad{"minisynth 1\ntempo 120\nbars 2\ninstrument\n  reverb 2\nend\n",
                 ": line 5: \"reverb\" belongs outside the instrument"},
             Bad{"minisynth 1\ntempo 120\nbars 2\ninstrument\n  highpass 19000\nend\n",
                 ": line 5: highpass must be a number of Hz from 20 to 18000, not \"19000\""},
             Bad{"minisynth 1\ntempo 120\nbars 2\ninstrument\n  resonance 0.3\nend\n",
                 ": line 5: \"resonance\" needs a \"cutoff\" line in the same instrument: one without a "
                 "cutoff is not filtered"},
             Bad{"minisynth 1\ntempo 120\nbars 2\ninstrument\n  cutoff 19\nend\n",
                 ": line 5: cutoff must be a number of Hz from 20 to 18000, not \"19\""},
             Bad{"minisynth 1\ntempo 120\nbars 2\ninstrument\n  note 768 96 C4 0.8\nend\n",
                 ": line 5: the note starts at or after the end of the loop"},
             Bad{"minisynth 1\nbars 2\ninstrument\nend\n", ": there is no \"tempo\" line"},
             Bad{"RIFF....WAVE", ": line 1: a tune file begins with the line \"minisynth 1\""},
             Bad{"", ": the file is empty"},
         }) {
        write_text(tune_path, bad.text);
        const Run r = run({"render", tune_path, path});
        CHECK(r.code == 1);
        CHECK(r.out.empty());
        CHECK(r.err.find("minisynth: could not read " + tune_path + bad.reason) == 0);
        CHECK(!std::filesystem::exists(path));
    }

    // A tune that is read but needs more voices than there are.
    std::string crowd = "minisynth 1\ntempo 120\nbars 1\ninstrument\n";
    for (int k = 0; k < 17; ++k) crowd += "  note 0 96 C" + std::to_string(k % 10) + " 0.05\n";
    write_text(tune_path, crowd + "end\n");
    const Run crowded = run({"render", tune_path, path});
    CHECK(crowded.code == 1);
    CHECK(crowded.out.empty());
    CHECK(crowded.err.find("minisynth: cannot play " + tune_path +
                           ": line 21: this is the 17th note sounding at once") == 0);
    CHECK(!std::filesystem::exists(path));
    std::filesystem::remove(tune_path);

    // A tune file that is not there, and a folder in place of one.
    for (const std::string& missing : {tune_path, dir}) {
        const Run r = run({"render", missing, path});
        CHECK(r.code == 1);
        CHECK(r.out.empty());
        CHECK(r.err.find("could not read " + missing + ": the file could not be ") != std::string::npos);
        CHECK(!std::filesystem::exists(path));
    }

    const std::string good = std::string(TUNES_DIR) + "/scale.txt";
    Run r = run({"render", good, dir + "/no-such-folder/out.wav"});
    CHECK(r.code == 1);
    CHECK(r.err.find("could not write") != std::string::npos);

    // Exactly a tune file and a WAV file, and no options.
    CHECK(run({"render"}).code == 2);
    CHECK(run({"render", good}).code == 2);
    CHECK(run({"render", good, path, "extra"}).code == 2);
    CHECK(run({"render", good, path, "--attack", "0.05"}).code == 2);
    CHECK(run({"render", good}).err.find("minisynth render <tune.txt> <file.wav>") != std::string::npos);
    CHECK(!std::filesystem::exists(path));
}

// Stands in for the window: notes what `open` asked it to show, and opens
// nothing.
struct FakeWindow {
    int times = 0;
    Tune tune;
    std::string title;
    std::string fail_with;  // if not empty, there is no window to be had
    std::vector<TuneNote> clicked;  // notes it says were added once it is open
    std::vector<std::pair<TuneNote, TuneNote>> dragged;  // and notes it then says were moved
    std::vector<std::pair<TuneNote, TuneNote>> pulled;   // and notes it then says were stretched
    std::vector<std::pair<TuneNote, std::size_t>> removed;  // and notes it then says were deleted
    // And what it does after that, with the tune it was shown.
    std::function<void(const Tune& shown, const WindowEvents& events)> then;

    Run run(const std::vector<std::string>& args) {
        std::ostringstream out;
        std::ostringstream err;
        const ShowTune show = [this](const Tune& shown, const std::string& shown_title,
                                     const WindowEvents& events, std::string& error) {
            ++times;
            tune = shown;
            title = shown_title;
            if (fail_with.empty()) {
                events.opened();
                for (const TuneNote& note : clicked) events.note_added(note);
                for (const auto& [from, to] : dragged) events.note_moved(from, to);
                for (const auto& [from, to] : pulled) events.note_stretched(from, to);
                for (const auto& [note, left] : removed) events.note_deleted(note, left);
                if (then) then(shown, events);
                return true;
            }
            error = fail_with;
            return false;
        };
        const int code = run_command_line(args, out, err, show);
        return {code, out.str(), err.str()};
    }
};

void test_open_shows_the_tune_in_a_window(const std::string& tune_path) {
    const std::string scale = std::string(TUNES_DIR) + "/scale.txt";
    FakeWindow window;
    const Run r = window.run({"open", scale});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    CHECK(r.out == "showing " + scale +
                       ": 8 notes, 2 bars at 120 beats per minute; click on the grid to add a note, "
                       "drag a note to move it or its right edge to stretch it, right-click a note to delete "
                       "it, press Ctrl+S to save, close the window or press Escape to quit\n");
    CHECK(window.times == 1);
    CHECK(window.title == "minisynth - " + scale);
    CHECK(window.tune.bars == 2);
    CHECK(window.tune.instruments[0].notes.size() == 8);
    if (window.tune.instruments[0].notes.size() == 8) {
        CHECK(window.tune.instruments[0].notes[0].start == 0 && window.tune.instruments[0].notes[0].pitch == 60);
        CHECK(window.tune.instruments[0].notes[7].start == 672 && window.tune.instruments[0].notes[7].pitch == 72);
    }

    // A note added in the window is printed as the line of a tune file it
    // would be, after the line that says the window is open.
    FakeWindow clicking;
    clicking.clicked = {{504, 24, 74, 0.8, 0}, {0, 24, 49, 0.8, 0}, {744, 24, 131, 0.8, 0}};
    const Run clicks = clicking.run({"open", scale});
    CHECK(clicks.code == 0);
    CHECK(clicks.err.empty());
    CHECK(clicks.out == r.out + "added note 504 24 D5 0.8\nadded note 0 24 C#3 0.8\nadded note 744 24 B9 0.8\n");

    // A note moved in the window is printed as the line it was and the line
    // it is now.
    FakeWindow dragging;
    dragging.clicked = {{504, 24, 74, 0.8, 0}};
    dragging.dragged = {{{504, 24, 74, 0.8, 0}, {552, 24, 70, 0.8, 0}}, {{0, 96, 60, 0.5, 14}, {672, 96, 12, 0.5, 14}}};
    const Run drags = dragging.run({"open", scale});
    CHECK(drags.code == 0);
    CHECK(drags.err.empty());
    CHECK(drags.out == r.out + "added note 504 24 D5 0.8\n"
                               "moved note 504 24 D5 0.8 to note 552 24 A#4 0.8\n"
                               "moved note 0 96 C4 0.5 to note 672 96 C0 0.5\n");

    // And a note stretched in the window likewise.
    FakeWindow pulling;
    pulling.pulled = {{{552, 24, 70, 0.8, 0}, {552, 96, 70, 0.8, 0}}, {{480, 96, 69, 0.5, 19}, {480, 24, 69, 0.5, 19}}};
    const Run pulls = pulling.run({"open", scale});
    CHECK(pulls.code == 0);
    CHECK(pulls.err.empty());
    CHECK(pulls.out == r.out + "stretched note 552 24 A#4 0.8 to note 552 96 A#4 0.8\n"
                               "stretched note 480 96 A4 0.5 to note 480 24 A4 0.5\n");

    // A note deleted in the window is printed as the line it was, with the
    // number of notes the window says are left.
    FakeWindow removing;
    removing.removed = {{{552, 96, 70, 0.8, 0}, 8}, {{0, 96, 60, 0.5, 14}, 1}, {{672, 96, 72, 0.5, 21}, 0}};
    const Run removes = removing.run({"open", scale});
    CHECK(removes.code == 0);
    CHECK(removes.err.empty());
    CHECK(removes.out == r.out + "deleted note 552 96 A#4 0.8, 8 notes left\n"
                                 "deleted note 0 96 C4 0.5, 1 note left\n"
                                 "deleted note 672 96 C5 0.5, 0 notes left\n");

    // Of a tune with more than one instrument the window is given all of,
    // and `open` says that only the first is shown: the bass of the duet.
    const std::string duet = std::string(TUNES_DIR) + "/duet.txt";
    FakeWindow two;
    const Run first = two.run({"open", duet});
    CHECK(first.code == 0);
    CHECK(first.err.empty());
    CHECK(first.out.find("showing " + duet + ": the first of its 2 instruments, 8 notes, 2 bars at 110 "
                                             "beats per minute; click on the grid") == 0);
    CHECK(two.tune.instruments.size() == 2);
    if (two.tune.instruments.size() == 2) {
        CHECK(two.tune.instruments[0].notes.size() == 8 && two.tune.instruments[1].notes.size() == 7);
    }

    // A tune that cannot be played, with 17 notes at once, can be looked at.
    std::string crowded = "minisynth 1\ntempo 90\nbars 1\ninstrument\n";
    for (int k = 0; k < 17; ++k) crowded += "  note 0 96 C4 0.05\n";
    write_text(tune_path, crowded + "end\n");
    CHECK(run({"render", tune_path, tune_path + ".wav"}).code == 1);
    FakeWindow crowded_window;
    const Run many = crowded_window.run({"open", tune_path});
    CHECK(many.code == 0);
    CHECK(has(many, "17 notes, 1 bar at 90 beats per minute"));
    CHECK(crowded_window.tune.instruments[0].notes.size() == 17);
    CHECK(!std::filesystem::exists(tune_path + ".wav"));
    std::filesystem::remove(tune_path);

    const std::string usage = run({"bogus"}).err;
    CHECK(usage.find("minisynth open <tune.txt>") != std::string::npos);
    CHECK(usage.find("to be changed with the mouse and saved with Ctrl+S") != std::string::npos);
}

std::string text_of(const std::string& path) {
    const std::vector<unsigned char> bytes = read_file(path);
    return std::string(bytes.begin(), bytes.end());
}

void test_open_saves_the_tune_to_its_file(const std::string& path, const std::string& other_path,
                                          const std::string& tune_path) {
    // A window that asks for the tune to be saved as it was shown writes it
    // back to the file it came from: the same tune, without its comments.
    const std::string duet = std::string(TUNES_DIR) + "/duet.txt";
    std::filesystem::copy_file(duet, tune_path, std::filesystem::copy_options::overwrite_existing);
    FakeWindow unchanged;
    // The window is told that the tune was saved.
    unchanged.then = [](const Tune& shown, const WindowEvents& events) { CHECK(events.save_asked(shown)); };
    Run r = unchanged.run({"open", tune_path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    CHECK(r.out.find("showing " + tune_path + ": the first of its 2 instruments, 8 notes") == 0);
    CHECK(r.out.find(" to quit\nsaved " + tune_path + ": 15 notes in 2 instruments\n") != std::string::npos);
    const std::string saved = text_of(tune_path);
    CHECK(saved != text_of(duet));
    CHECK(saved.find("minisynth 1\ntempo 110\nbars 2\nreverb 0.8\n\ninstrument\n  osc1_wave saw\n"
                     "  cutoff 400\n  resonance 0.3\n  amp_attack 0.005\n  amp_release 0.08\n\n  note ") == 0);
    CHECK(saved.find("\n#") == std::string::npos);
    // It plays as the file that was typed does.
    CHECK(run({"render", duet, path}).code == 0);
    CHECK(run({"render", tune_path, other_path}).code == 0);
    CHECK(read_file(path) == read_file(other_path));

    // Opened and saved again, the file the program wrote is the same bytes.
    r = unchanged.run({"open", tune_path});
    CHECK(r.code == 0);
    CHECK(text_of(tune_path) == saved);

    // What was changed in the window is in the file: a note added to the
    // first instrument and one taken from it, the second left alone. Saved
    // twice, it is written twice.
    FakeWindow edited;
    edited.then = [](const Tune& shown, const WindowEvents& events) {
        Tune tune = shown;
        std::vector<TuneNote>& notes = tune.instruments[0].notes;
        notes.erase(notes.begin());
        events.save_asked(tune);
        notes.insert(notes.begin(), {0, 24, 49, 0.8, 0});
        events.save_asked(tune);
    };
    r = edited.run({"open", tune_path});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    CHECK(r.out.find(" to quit\nsaved " + tune_path + ": 14 notes in 2 instruments\nsaved " + tune_path +
                     ": 15 notes in 2 instruments\n") != std::string::npos);
    FakeWindow reopened;
    CHECK(reopened.run({"open", tune_path}).code == 0);
    CHECK(reopened.tune.instruments.size() == 2);
    if (reopened.tune.instruments.size() == 2) {
        const std::vector<TuneNote>& notes = reopened.tune.instruments[0].notes;
        CHECK(notes.size() == 8 && reopened.tune.instruments[1].notes.size() == 7);
        if (!notes.empty()) {
            CHECK(notes[0].start == 0 && notes[0].length == 24 && notes[0].pitch == 49 && notes[0].velocity == 0.8);
        }
        CHECK(reopened.tune.instruments[0].cutoff == 400.0 && !reopened.tune.instruments[1].cutoff);
        CHECK(reopened.tune.instruments[1].osc1_wave == Wave::Triangle);
        CHECK(reopened.tune.instruments[1].amp_attack == 0.02);
        CHECK(reopened.tune.reverb == 0.8 && reopened.tune.tempo == 110.0 && !reopened.tune.delay);
    }

    // Every tune in tunes/ saved as it is plays as it did, to the byte.
    for (const char* name : {"bass", "chords", "duet", "echo", "octaves", "room", "scale"}) {
        const std::string typed = std::string(TUNES_DIR) + "/" + name + ".txt";
        std::filesystem::copy_file(typed, tune_path, std::filesystem::copy_options::overwrite_existing);
        CHECK(unchanged.run({"open", tune_path}).code == 0);
        const std::string written = text_of(tune_path);
        CHECK(written != text_of(typed));
        CHECK(run({"render", typed, path}).code == 0);
        CHECK(run({"render", tune_path, other_path}).code == 0);
        CHECK(read_file(path) == read_file(other_path));
        CHECK(unchanged.run({"open", tune_path}).code == 0);
        CHECK(text_of(tune_path) == written);
    }

    // A tune of one note says so.
    write_text(tune_path, "minisynth 1\ntempo 120\nbars 1\ninstrument\n  note 0 96 C4 0.5\nend\n");
    r = unchanged.run({"open", tune_path});
    CHECK(r.out.find(" to quit\nsaved " + tune_path + ": 1 note\n") != std::string::npos);
    CHECK(text_of(tune_path) == "minisynth 1\ntempo 120\nbars 1\n\ninstrument\n  osc1_wave saw\n"
                                "  amp_attack 0.005\n  amp_release 0.3\n\n  note 0 96 C4 0.5\nend\n");

    // Where the file cannot be written it says why, and the window stays
    // open: here a folder has taken the place of the file.
    FakeWindow in_the_way;
    in_the_way.then = [&tune_path](const Tune& shown, const WindowEvents& events) {
        std::filesystem::remove(tune_path);
        std::filesystem::create_directory(tune_path);
        CHECK(!events.save_asked(shown));
        events.note_added({0, 24, 60, 0.8, 0});
    };
    r = in_the_way.run({"open", tune_path});
    CHECK(r.code == 0);
    CHECK(r.err == "minisynth: could not save " + tune_path + ": the file could not be opened for writing\n");
    CHECK(r.out.find("\nsaved ") == std::string::npos);
    CHECK(r.out.find("added note 0 24 C4 0.8\n") != std::string::npos);
    CHECK(std::filesystem::is_directory(tune_path));
    std::filesystem::remove(tune_path);
    std::filesystem::remove(path);
    std::filesystem::remove(other_path);
}

void test_open_refuses_what_it_cannot_show(const std::string& tune_path, const std::string& dir) {
    // A bad tune is refused with its line before any window is opened.
    write_text(tune_path, "minisynth 1\ntempo 120\nbars 2\ninstrument\n  note 0 96 H4 0.8\nend\n");
    FakeWindow window;
    Run r = window.run({"open", tune_path});
    CHECK(r.code == 1);
    CHECK(r.out.empty());
    CHECK(r.err.find("could not read " + tune_path + ": line 5: the pitch of a note") != std::string::npos);
    std::filesystem::remove(tune_path);
    r = window.run({"open", dir + "/no-such-tune.txt"});
    CHECK(r.code == 1);
    CHECK(r.err.find("could not read " + dir + "/no-such-tune.txt") != std::string::npos);
    r = window.run({"open", dir});
    CHECK(r.code == 1);
    CHECK(r.err.find("could not read " + dir) != std::string::npos);

    // It takes the tune file and nothing else.
    const std::string scale = std::string(TUNES_DIR) + "/scale.txt";
    r = window.run({"open"});
    CHECK(r.code == 2);
    CHECK(r.err.find("usage") != std::string::npos);
    r = window.run({"open", scale, "extra"});
    CHECK(r.code == 2);
    CHECK(r.err.find("usage") != std::string::npos);
    CHECK(window.times == 0);

    // Where no window can be opened it says why.
    window.fail_with = "no screen";
    r = window.run({"open", scale});
    CHECK(r.code == 1);
    CHECK(r.err == "minisynth: could not open a window: no screen\n");
    CHECK(r.out.empty());  // it does not say it is showing what it is not
    CHECK(window.times == 1);
    // The command line alone, as the other tests run it, has no window.
    r = run({"open", scale});
    CHECK(r.code == 1);
    CHECK(r.err == "minisynth: could not open a window: this program has none\n");
}

bool has_line(const std::string& text, const std::string& line) {
    return ("\n" + text).find("\n" + line + "\n") != std::string::npos;
}

void test_help() {
    const Run r = run({"--help"});
    CHECK(r.code == 0);
    CHECK(r.err.empty());
    const Run short_form = run({"-h"});
    CHECK(short_form.code == 0 && short_form.out == r.out && short_form.err.empty());

    // The version is the one the build file gives the project: three
    // numbers with dots between.
    const std::string version = MINISYNTH_VERSION;
    CHECK(std::count(version.begin(), version.end(), '.') == 2);
    CHECK(version.find_first_not_of("0123456789.") == std::string::npos);
    CHECK(r.out.find("minisynth " + version + ": ") == 0);

    // Every command, as the usage lists them, and the help itself.
    const std::string usage = run({"bogus"}).err;
    CHECK(!usage.empty() && r.out.find(usage) != std::string::npos);
    for (const char* command : {"sine <file.wav>", "square <file.wav>", "saw <file.wav>", "triangle <file.wav>",
                                "render <tune.txt> <file.wav>", "open <tune.txt>", "info <file.wav>", "--help"}) {
        CHECK(usage.find(std::string("minisynth ") + command) != std::string::npos);
    }
    // The usage alone says nothing of the tune file or the mouse.
    CHECK(usage.find("tempo") == std::string::npos && usage.find("right click") == std::string::npos);

    // Every word of the tune file, with its range and what it is without
    // the line.
    for (const char* row : {
             "    minisynth 1  ", "    tempo <beats per minute>          20 to 400\n",
             "    bars <count>                      the length of the loop: 1 to 64 bars of 4 beats\n",
             "    delay <seconds> <feedback>  ", "0.001 to 2 seconds apart, each at 0 to\n", "0.9 of the level of the one before; none unless given\n",
             "    reverb <seconds>  ", "takes 0.2 to 10 seconds to\n", "die away; none unless given\n",
             "    instrument  ", "      osc1_wave <wave>                its wave: saw, square, triangle or sine; saw unless given\n",
             "      highpass <Hz>                   a high-pass filter at 20 to 18000 Hz; none unless given\n",
             "      cutoff <Hz>                     a low-pass filter at 20 to 18000 Hz; none unless given\n",
             "      resonance <amount>  ", "0 to 1; only with a\n", "cutoff, and 0 unless given\n",
             "      amp_attack <seconds>  ", "0.001 to 5; 0.005 unless given",
             "      amp_release <seconds>  ", "0.001 to 5; 0.3\n",
             "      note <start> <length> <pitch> <velocity>\n", "96 to a beat and 24 to a sixteenth",
             "from C0 to B9 such as A4 or C#3", "    end  ", "up to 16 notes at once", "begins with # is a comment"}) {
        CHECK(r.out.find(row) != std::string::npos);
    }

    // What the mouse and the keys do in the window.
    CHECK(has_line(r.out, "    left click on an empty place      adds a note a sixteenth long, at velocity 0.8"));
    CHECK(has_line(r.out, "    drag a note                       moves it, by sixteenths and from row to row"));
    CHECK(has_line(r.out, "    drag the right end of a note      makes it longer or shorter, by sixteenths"));
    CHECK(has_line(r.out, "    right click on a note             deletes it"));
    CHECK(has_line(r.out, "    Ctrl+S                            writes the tune back to its file, without its comments"));
    CHECK(has_line(r.out, "    Escape, or closing the window     quits without asking: changes that are not saved are lost"));
    CHECK(has_line(r.out, "  a * at the end of the title says there are changes that are not saved"));

    // No line is wider than a wide terminal, and none ends in a space.
    std::istringstream lines(r.out);
    for (std::string line; std::getline(lines, line);) {
        CHECK(line.size() <= 150);
        CHECK(line.empty() || line.back() != ' ');
    }
}

// The tune file the help describes is the one the reader reads: a tune
// with every line it lists, in an order of its own, is played.
void test_a_tune_with_every_line_of_the_help_is_played(const std::string& path, const std::string& tune_path) {
    write_text(tune_path, "minisynth 1\n# a comment\n\ninstrument\n  note 0 96 C4 0.5\n  amp_release 0.1\n"
                          "  amp_attack 0.01\n  resonance 0.5\n  cutoff 900\n  highpass 60\n  osc1_wave square\n"
                          "end\nreverb 0.5\nbars 1\ndelay 0.1 0.2\ntempo 100\n"
                          "instrument\n  note 383 500 B9 1\n  note 0 1 C0 0\nend\n");
    const Run r = run({"render", tune_path, path});
    CHECK(r.code == 0);
    CHECK(r.out.find("3 notes in 2 instruments, 1 cut off at the end of the loop, 1 bar at 100 beats per minute") !=
          std::string::npos);
    std::filesystem::remove(tune_path);
    std::filesystem::remove(path);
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
    const std::string tune_path = dir + "/test_cli_tune.txt";

    test_no_arguments();
    test_help();
    test_a_tune_with_every_line_of_the_help_is_played(path, tune_path);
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
    test_render_the_example_tune(path);
    test_render_of_one_note_is_the_test_tone_then_its_release(path, other_path, tune_path);
    test_render_the_example_chords(path);
    test_render_of_a_chord_is_its_test_tones_added(path, other_path, tune_path);
    test_render_warns_when_a_chord_is_clipped(path, tune_path);
    test_render_cuts_a_note_off_at_the_end_of_the_loop(path, other_path, tune_path);
    test_render_with_a_cutoff(path, other_path, tune_path);
    test_render_with_resonance(path, other_path, tune_path);
    test_render_with_a_highpass(path, other_path, tune_path);
    test_render_the_example_octaves(path);
    test_render_with_a_delay(path, other_path, tune_path);
    test_render_the_example_echo(path);
    test_render_with_a_reverb(path, other_path, tune_path);
    test_render_the_example_room(path);
    test_render_the_example_bass(path);
    test_render_adds_up_the_instruments(path, other_path, tune_path);
    test_render_warns_when_instruments_together_are_clipped(path, tune_path);
    test_render_the_example_duet(path);
    test_render_reads_a_tune_with_a_byte_order_mark(path, other_path, tune_path);
    std::filesystem::remove(path);
    test_render_refuses_a_bad_tune_and_writes_nothing(path, tune_path, dir);
    test_open_shows_the_tune_in_a_window(tune_path);
    test_open_saves_the_tune_to_its_file(path, other_path, tune_path);
    test_open_refuses_what_it_cannot_show(tune_path, dir);
    test_wrong_arguments(path);
    test_unwritable_path(dir);

    std::filesystem::remove(path);
    std::filesystem::remove(other_path);
    return check_result();
}
