#include "check.h"
#include "read_wav.h"
#include "wav.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

namespace {

void test_header_and_samples(const std::string& path) {
    const std::vector<float> in = {0.0f,  0.5f,  -0.5f, 0.25f, 1.0f,
                                   -1.0f, 2.0f,  -2.0f, std::numeric_limits<float>::quiet_NaN()};
    const std::vector<int> expected = {0, 16384, -16384, 8192, 32767, -32767, 32767, -32767, 0};

    CHECK(write_wav(path, in, 48000));
    const std::vector<unsigned char> bytes = read_file(path);
    CHECK(bytes.size() == 44 + 2 * in.size());
    if (bytes.size() != 44 + 2 * in.size()) return;

    CHECK(tag_at(bytes, 0) == "RIFF");
    CHECK(u32_at(bytes, 4) == bytes.size() - 8);
    CHECK(tag_at(bytes, 8) == "WAVE");
    CHECK(tag_at(bytes, 12) == "fmt ");
    CHECK(u32_at(bytes, 16) == 16);
    CHECK(u16_at(bytes, 20) == 1);      // PCM
    CHECK(u16_at(bytes, 22) == 1);      // channels
    CHECK(u32_at(bytes, 24) == 48000);  // sample rate
    CHECK(u32_at(bytes, 28) == 96000);  // bytes per second
    CHECK(u16_at(bytes, 32) == 2);      // bytes per frame
    CHECK(u16_at(bytes, 34) == 16);     // bits per sample
    CHECK(tag_at(bytes, 36) == "data");
    CHECK(u32_at(bytes, 40) == 2 * in.size());

    CHECK(samples_in(bytes) == expected);
}

void test_other_sample_rate(const std::string& path) {
    CHECK(write_wav(path, {0.0f, 0.1f}, 44100));
    const std::vector<unsigned char> bytes = read_file(path);
    CHECK(bytes.size() == 48);
    if (bytes.size() != 48) return;
    CHECK(u32_at(bytes, 24) == 44100);
    CHECK(u32_at(bytes, 28) == 88200);
}

void test_no_samples(const std::string& path) {
    CHECK(write_wav(path, {}, 48000));
    const std::vector<unsigned char> bytes = read_file(path);
    CHECK(bytes.size() == 44);
    if (bytes.size() != 44) return;
    CHECK(u32_at(bytes, 4) == 36);
    CHECK(u32_at(bytes, 40) == 0);
}

void test_overwrites_longer_file(const std::string& path) {
    CHECK(write_wav(path, std::vector<float>(100, 0.5f), 48000));
    CHECK(write_wav(path, {0.5f}, 48000));
    CHECK(read_file(path).size() == 46);
}

void test_unwritable_path(const std::string& dir) {
    CHECK(!write_wav(dir + "/no-such-folder/out.wav", {0.0f}, 48000));
}

// Building WAV files byte by byte, to give the reader files that write_wav
// would never make.

std::string u16(unsigned value) {
    return {static_cast<char>(value & 0xff), static_cast<char>((value >> 8) & 0xff)};
}

std::string u32(unsigned value) {
    return u16(value & 0xffff) + u16(value >> 16);
}

std::string chunk(const std::string& name, const std::string& body) {
    return name + u32(static_cast<unsigned>(body.size())) + body + (body.size() % 2 ? std::string(1, '\0') : "");
}

std::string format_chunk(unsigned format, unsigned channels, unsigned rate, unsigned bits) {
    const unsigned frame = channels * bits / 8;
    return chunk("fmt ", u16(format) + u16(channels) + u32(rate) + u32(rate * frame) + u16(frame) + u16(bits));
}

std::string riff(const std::string& chunks) {
    return "RIFF" + u32(static_cast<unsigned>(4 + chunks.size())) + "WAVE" + chunks;
}

void write_bytes(const std::string& path, const std::string& bytes) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

void test_read_back_what_was_written(const std::string& path, const std::string& other_path) {
    std::vector<float> in;
    for (int n = 0; n < 1000; ++n) in.push_back(static_cast<float>(std::sin(n * 0.37) * 0.9));
    in.push_back(1.0f);
    in.push_back(-1.0f);
    in.push_back(0.0f);
    CHECK(write_wav(path, in, 44100));

    Wav wav;
    std::string error;
    CHECK(read_wav(path, wav, error));
    CHECK(error.empty());
    CHECK(wav.sample_rate == 44100);
    CHECK(wav.samples.size() == in.size());
    if (wav.samples.size() != in.size()) return;

    // 16 bits cannot hold the exact values; half a step is the most lost.
    double worst = 0.0;
    for (std::size_t i = 0; i < in.size(); ++i) {
        worst = std::max(worst, std::fabs(static_cast<double>(wav.samples[i]) - in[i]));
    }
    CHECK(worst <= 0.5 / 32767.0 + 1e-7);

    // Writing what was read loses nothing more.
    CHECK(write_wav(other_path, wav.samples, wav.sample_rate));
    CHECK(read_file(path) == read_file(other_path));
}

void test_read_skips_other_chunks(const std::string& path) {
    const std::string samples = u16(0) + u16(32767) + u16(0x8001) + u16(0x8000) + u16(1);
    // An odd-sized chunk is followed by one padding byte, and the format
    // chunk may carry extra bytes after the 16 that matter.
    const std::string format = chunk("fmt ", u16(1) + u16(1) + u32(22050) + u32(44100) + u16(2) + u16(16) + u16(0));
    write_bytes(path, riff(chunk("LIST", "abc") + format + chunk("fact", "1234") + chunk("data", samples) +
                           chunk("LIST", "after")));

    Wav wav;
    std::string error;
    CHECK(read_wav(path, wav, error));
    CHECK(wav.sample_rate == 22050);
    CHECK(wav.samples.size() == 5);
    if (wav.samples.size() != 5) return;
    CHECK(wav.samples[0] == 0.0f);
    CHECK(wav.samples[1] == 1.0f);
    CHECK(wav.samples[2] == -1.0f);
    CHECK(wav.samples[3] == -32768.0f / 32767.0f);
    CHECK(wav.samples[4] == 1.0f / 32767.0f);
}

void check_refused(const std::string& path, const std::string& bytes, const std::string& reason) {
    write_bytes(path, bytes);
    Wav wav;
    std::string error;
    CHECK(!read_wav(path, wav, error));
    CHECK(error.find(reason) != std::string::npos);
    if (error.find(reason) == std::string::npos) {
        std::fprintf(stderr, "  wanted \"%s\" in \"%s\"\n", reason.c_str(), error.c_str());
    }
}

void test_read_refuses_what_it_cannot_read(const std::string& path, const std::string& dir) {
    const std::string mono16 = format_chunk(1, 1, 48000, 16);
    const std::string data = chunk("data", u16(1) + u16(2));

    Wav wav;
    std::string error;
    CHECK(!read_wav(dir + "/no-such-file.wav", wav, error));
    CHECK(error.find("could not be opened") != std::string::npos);

    // A folder in place of a file.
    error.clear();
    CHECK(!read_wav(dir, wav, error));
    CHECK(error == "the file could not be read");
    CHECK(wav.samples.empty());

    check_refused(path, "", "not a WAV file");
    check_refused(path, "hello, this is a text file\n", "not a WAV file");
    check_refused(path, "RIFF" + u32(4) + "AVI ", "not a WAV file");
    check_refused(path, riff(mono16), "no samples");
    check_refused(path, riff(data), "no format description");
    check_refused(path, riff(chunk("fmt ", u16(1) + u16(1)) + data), "too short");
    check_refused(path, riff(mono16 + "data" + u32(100) + u16(1)), "cut short");
    check_refused(path, riff(format_chunk(1, 2, 48000, 16) + data), "16-bit with 2 channels");
    check_refused(path, riff(format_chunk(1, 1, 48000, 8) + data), "8-bit with 1 channel");
    check_refused(path, riff(format_chunk(1, 1, 48000, 24) + data), "24-bit");
    check_refused(path, riff(format_chunk(3, 1, 48000, 32) + data), "not plain PCM");
    check_refused(path, riff(format_chunk(1, 1, 0, 16) + data), "sample rate");
}

}  // namespace

int main() {
    const std::string dir = SCRATCH_DIR;
    std::filesystem::create_directories(dir);
    const std::string path = dir + "/test_wav.wav";
    const std::string other_path = dir + "/test_wav_other.wav";

    test_header_and_samples(path);
    test_other_sample_rate(path);
    test_no_samples(path);
    test_overwrites_longer_file(path);
    test_unwritable_path(dir);
    test_read_back_what_was_written(path, other_path);
    test_read_skips_other_chunks(path);
    test_read_refuses_what_it_cannot_read(path, dir);

    std::filesystem::remove(path);
    std::filesystem::remove(other_path);
    return check_result();
}
