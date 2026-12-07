#pragma once

#include "oscillator.h"

#include <cstddef>
#include <vector>

// How long the fade at each end of a tone takes.
constexpr double kFadeSeconds = 0.005;

// `count` samples of a wave at a fixed pitch, with `amplitude` as its height.
std::vector<float> tone(Wave wave, double hz, std::size_t count, double amplitude, int sample_rate);

// Shapes the start of the tone with the envelope's attack.
void apply_attack(std::vector<float>& samples, double attack_seconds, int sample_rate);

// Fades the start and the end to silence along a smooth S-curve, so the tone
// neither starts nor stops with a click. The first and last samples become
// exactly zero. A tone too short for two full fades gets two shorter ones.
// With `fade_in` false the start is left alone.
void fade_ends(std::vector<float>& samples, int sample_rate, bool fade_in);
