#pragma once

#include <string>
#include <vector>

// Writes mono samples as a 16-bit PCM WAV file. Samples are expected in
// -1..1; anything outside is clipped and NaN is written as silence.
// Returns false if the file could not be written.
bool write_wav(const std::string& path, const std::vector<float>& samples, int sample_rate);

struct Wav {
    int sample_rate = 0;
    std::vector<float> samples;  // -1..1, where 1 is the sample value 32767
};

// Reads a 16-bit PCM mono WAV file, the kind write_wav makes. Chunks other
// than the format and the samples are skipped. On failure returns false and
// puts the reason in `error`.
bool read_wav(const std::string& path, Wav& wav, std::string& error);
