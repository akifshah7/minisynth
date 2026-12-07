#include "measure.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <utility>
#include <vector>

namespace {

const double kTwoPi = 6.283185307179586476925;

struct Block {
    std::vector<double> weighted;  // samples times the Hann window
    double window_sum = 0.0;
};

Block make_block(const float* samples, std::size_t count, double offset) {
    Block block;
    block.weighted.resize(count);
    for (std::size_t n = 0; n < count; ++n) {
        const double window = 0.5 - 0.5 * std::cos(kTwoPi * static_cast<double>(n) / static_cast<double>(count));
        block.weighted[n] = window * (samples[n] - offset);
        block.window_sum += window;
    }
    return block;
}

double level(const Block& block, int sample_rate, double hz) {
    if (block.window_sum <= 0.0) return 0.0;
    const std::complex<double> step = std::polar(1.0, -kTwoPi * hz / sample_rate);
    std::complex<double> turn(1.0, 0.0);
    std::complex<double> sum(0.0, 0.0);
    for (double value : block.weighted) {
        sum += value * turn;
        turn *= step;
    }
    return 2.0 * std::abs(sum) / block.window_sum;
}

// In-place FFT; the size must be a power of two.
void fft(std::vector<std::complex<double>>& a) {
    const std::size_t size = a.size();
    for (std::size_t i = 1, j = 0; i < size; ++i) {
        std::size_t bit = size >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (std::size_t length = 2; length <= size; length <<= 1) {
        const std::complex<double> step = std::polar(1.0, -kTwoPi / static_cast<double>(length));
        for (std::size_t start = 0; start < size; start += length) {
            std::complex<double> turn(1.0, 0.0);
            for (std::size_t k = 0; k < length / 2; ++k) {
                const std::complex<double> even = a[start + k];
                const std::complex<double> odd = a[start + k + length / 2] * turn;
                a[start + k] = even + odd;
                a[start + k + length / 2] = even - odd;
                turn *= step;
            }
        }
    }
}

}  // namespace

double level_at(const float* samples, std::size_t count, int sample_rate, double hz) {
    return level(make_block(samples, count, 0.0), sample_rate, hz);
}

Pitch strongest_frequency(const float* samples, std::size_t count, int sample_rate) {
    Pitch pitch;
    if (count < 16) return pitch;

    // A constant offset is not a pitch, so it is taken out first.
    double mean = 0.0;
    for (std::size_t n = 0; n < count; ++n) mean += samples[n];
    mean /= static_cast<double>(count);
    const Block block = make_block(samples, count, mean);

    // Coarse search: the largest bin of an FFT.
    std::size_t size = 1;
    while (size < count) size <<= 1;
    std::vector<std::complex<double>> spectrum(size);
    for (std::size_t n = 0; n < count; ++n) spectrum[n] = block.weighted[n];
    fft(spectrum);

    std::size_t best = 0;
    double best_power = 0.0;
    for (std::size_t k = 1; k <= size / 2; ++k) {
        const double power = std::norm(spectrum[k]);
        if (power > best_power) {
            best_power = power;
            best = k;
        }
    }
    if (best == 0) return pitch;

    // Fine search: the true peak lies within one bin either side, and the
    // level has a single maximum there. Golden-section search finds it.
    const double bin = static_cast<double>(sample_rate) / static_cast<double>(size);
    double low = (static_cast<double>(best) - 1.0) * bin;
    double high = std::min((static_cast<double>(best) + 1.0) * bin, sample_rate / 2.0);
    const double ratio = 0.6180339887498949;
    double a = high - ratio * (high - low);
    double b = low + ratio * (high - low);
    double level_a = level(block, sample_rate, a);
    double level_b = level(block, sample_rate, b);
    for (int i = 0; i < 25; ++i) {
        if (level_a < level_b) {
            low = a;
            a = b;
            level_a = level_b;
            b = low + ratio * (high - low);
            level_b = level(block, sample_rate, b);
        } else {
            high = b;
            b = a;
            level_b = level_a;
            a = high - ratio * (high - low);
            level_a = level(block, sample_rate, a);
        }
    }

    pitch.found = true;
    pitch.hz = 0.5 * (low + high);
    pitch.level = level(block, sample_rate, pitch.hz);
    return pitch;
}

double seconds_to_fall(const float* samples, std::size_t count, int sample_rate, std::size_t from,
                       double db) {
    if (from >= count) return -1.0;
    std::vector<double> to_come(count + 1, 0.0);
    for (std::size_t n = count; n-- > from;) {
        to_come[n] = to_come[n + 1] + static_cast<double>(samples[n]) * samples[n];
    }
    if (to_come[from] <= 0.0) return -1.0;
    const double fallen = to_come[from] * std::pow(10.0, -db / 10.0);
    for (std::size_t n = from; n < count; ++n) {
        if (to_come[n] < fallen) return static_cast<double>(n - from) / sample_rate;
    }
    return -1.0;
}
