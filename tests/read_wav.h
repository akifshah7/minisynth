#pragma once

#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

// Reading a WAV file back by hand, independently of the writer in src/wav.cpp.

inline std::vector<unsigned char> read_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    return std::vector<unsigned char>(std::istreambuf_iterator<char>(file),
                                      std::istreambuf_iterator<char>());
}

inline std::uint32_t u16_at(const std::vector<unsigned char>& bytes, std::size_t offset) {
    return bytes[offset] | (static_cast<std::uint32_t>(bytes[offset + 1]) << 8);
}

inline std::uint32_t u32_at(const std::vector<unsigned char>& bytes, std::size_t offset) {
    return u16_at(bytes, offset) | (u16_at(bytes, offset + 2) << 16);
}

inline std::string tag_at(const std::vector<unsigned char>& bytes, std::size_t offset) {
    return std::string(bytes.begin() + static_cast<std::ptrdiff_t>(offset),
                       bytes.begin() + static_cast<std::ptrdiff_t>(offset + 4));
}

// The 16-bit samples after the 44-byte header.
inline std::vector<int> samples_in(const std::vector<unsigned char>& bytes) {
    std::vector<int> samples;
    for (std::size_t offset = 44; offset + 1 < bytes.size(); offset += 2) {
        samples.push_back(static_cast<std::int16_t>(u16_at(bytes, offset)));
    }
    return samples;
}
