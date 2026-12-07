#include "wav.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iterator>

namespace {

void put_u16(std::vector<unsigned char>& out, std::uint32_t value) {
    out.push_back(static_cast<unsigned char>(value & 0xff));
    out.push_back(static_cast<unsigned char>((value >> 8) & 0xff));
}

void put_u32(std::vector<unsigned char>& out, std::uint32_t value) {
    put_u16(out, value & 0xffff);
    put_u16(out, value >> 16);
}

void put_tag(std::vector<unsigned char>& out, const char* tag) {
    out.insert(out.end(), tag, tag + 4);
}

std::int16_t to_pcm16(float sample) {
    if (std::isnan(sample)) return 0;
    if (sample > 1.0f) sample = 1.0f;
    if (sample < -1.0f) sample = -1.0f;
    return static_cast<std::int16_t>(std::lround(sample * 32767.0f));
}

std::uint32_t get_u16(const std::vector<unsigned char>& bytes, std::size_t offset) {
    return bytes[offset] | (static_cast<std::uint32_t>(bytes[offset + 1]) << 8);
}

std::uint32_t get_u32(const std::vector<unsigned char>& bytes, std::size_t offset) {
    return get_u16(bytes, offset) | (get_u16(bytes, offset + 2) << 16);
}

bool has_tag(const std::vector<unsigned char>& bytes, std::size_t offset, const char* tag) {
    return std::equal(tag, tag + 4, bytes.begin() + static_cast<std::ptrdiff_t>(offset));
}

}  // namespace

bool read_wav(const std::string& path, Wav& wav, std::string& error) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        error = "the file could not be opened";
        return false;
    }
    std::vector<unsigned char> bytes;
    try {
        bytes.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    } catch (const std::ios_base::failure&) {
        // Reading a folder opens but throws here.
        error = "the file could not be read";
        return false;
    }

    if (bytes.size() < 12 || !has_tag(bytes, 0, "RIFF") || !has_tag(bytes, 8, "WAVE")) {
        error = "it is not a WAV file";
        return false;
    }

    bool have_format = false;
    std::uint32_t format = 0;
    std::uint32_t channels = 0;
    std::uint32_t rate = 0;
    std::uint32_t bits = 0;

    // After the 12-byte start, the file is a row of chunks: a 4-letter name,
    // a 4-byte size, then that many bytes, padded to an even length.
    std::size_t offset = 12;
    while (bytes.size() - offset >= 8) {
        const std::size_t size = get_u32(bytes, offset + 4);
        const std::size_t body = offset + 8;
        if (size > bytes.size() - body) {
            error = "the file is cut short";
            return false;
        }

        if (has_tag(bytes, offset, "fmt ")) {
            if (size < 16) {
                error = "its format description is too short";
                return false;
            }
            format = get_u16(bytes, body);
            channels = get_u16(bytes, body + 2);
            rate = get_u32(bytes, body + 4);
            bits = get_u16(bytes, body + 14);
            have_format = true;
        } else if (has_tag(bytes, offset, "data")) {
            if (!have_format) {
                error = "it has no format description before the samples";
                return false;
            }
            if (format != 1 || bits != 16 || channels != 1) {
                error = "only 16-bit PCM mono is understood, and this file is " + std::to_string(bits) +
                        "-bit with " + std::to_string(channels) + " channel" + (channels == 1 ? "" : "s") +
                        (format == 1 ? "" : ", not plain PCM");
                return false;
            }
            if (rate == 0 || rate > 0x7fffffff) {
                error = "its sample rate is not usable";
                return false;
            }
            wav.sample_rate = static_cast<int>(rate);
            wav.samples.clear();
            wav.samples.reserve(size / 2);
            for (std::size_t i = 0; i + 1 < size; i += 2) {
                const auto value = static_cast<std::int16_t>(get_u16(bytes, body + i));
                wav.samples.push_back(static_cast<float>(value) / 32767.0f);
            }
            return true;
        }

        offset = body + size + (size & 1);
        if (offset > bytes.size()) break;
    }

    error = "it has no samples";
    return false;
}

bool write_wav(const std::string& path, const std::vector<float>& samples, int sample_rate) {
    const std::uint32_t channels = 1;
    const std::uint32_t bytes_per_sample = 2;
    const std::uint32_t block_align = channels * bytes_per_sample;
    const std::uint32_t data_bytes = static_cast<std::uint32_t>(samples.size()) * block_align;
    const std::uint32_t rate = static_cast<std::uint32_t>(sample_rate);

    std::vector<unsigned char> bytes;
    bytes.reserve(44 + data_bytes);

    put_tag(bytes, "RIFF");
    put_u32(bytes, 36 + data_bytes);  // everything after this field
    put_tag(bytes, "WAVE");

    put_tag(bytes, "fmt ");
    put_u32(bytes, 16);  // size of the fields below
    put_u16(bytes, 1);   // 1 = uncompressed PCM
    put_u16(bytes, channels);
    put_u32(bytes, rate);
    put_u32(bytes, rate * block_align);  // bytes per second
    put_u16(bytes, block_align);
    put_u16(bytes, bytes_per_sample * 8);

    put_tag(bytes, "data");
    put_u32(bytes, data_bytes);
    for (float sample : samples) {
        put_u16(bytes, static_cast<std::uint16_t>(to_pcm16(sample)));
    }

    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    file.close();
    return !file.fail();
}
