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

// Checks the size and header of a tone file, then measures the pitch and
// loudness of what is in it.
void check_tone(const std::string& path, std::size_t expected_samples, double expected_hz,
                int expected_peak = 16384, std::uint32_t expected_rate = 48000) {
    const std::vector<unsigned char> bytes = read_file(path);
    CHECK(bytes.size() == 44 + 2 * expected_samples);
    if (bytes.size() < 46) return;
    CHECK(u32_at(bytes, 4) == bytes.size() - 8);
    CHECK(u32_at(bytes, 40) == 2 * expected_samples);
    CHECK(u32_at(bytes, 24) == expected_rate);
    CHECK(u32_at(bytes, 28) == 2 * expected_rate);  // bytes per second

    const std::vector<int> samples = samples_in(bytes);
    CHECK(samples.size() == expected_samples);
    CHECK(*std::max_element(samples.begin(), samples.end()) == expected_peak);
    CHECK(*std::min_element(samples.begin(), samples.end()) == -expected_peak);

    std::vector<float> scaled;
    for (int sample : samples) scaled.push_back(static_cast<float>(sample) / 32767.0f);
    const Pitch pitch = strongest_frequency(scaled.data(), scaled.size(), static_cast<int>(expected_rate));
    CHECK(pitch.found);
    CHECK(std::fabs(pitch.hz - expected_hz) <= 0.01);
    CHECK(std::fabs(pitch.level - expected_peak / 32767.0) <= 0.002 * expected_peak / 32767.0);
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
    for (const char* bad : {"abc", "440hz", "", "0", "-440", "24000", "30000", "nan", "inf"}) {
        const Run r = run({"sine", path, bad});
        CHECK(r.code == 2);
        CHECK(r.err.find("pitch") != std::string::npos);
        CHECK(r.out.empty());
        CHECK(!std::filesystem::exists(path));
    }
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
    test_info_of_a_tone(path);
    test_info_says_when_pitch_is_unsure(path);
    test_info_of_unreadable_files(path, dir);
    test_wrong_arguments(path);
    test_unwritable_path(dir);

    std::filesystem::remove(path);
    std::filesystem::remove(other_path);
    return check_result();
}
