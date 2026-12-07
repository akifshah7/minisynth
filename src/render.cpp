#include "render.h"

#include "envelope.h"
#include "note.h"
#include "oscillator.h"

#include <algorithm>
#include <cmath>

namespace {

std::size_t sample_at(const Tune& tune, int tick) {
    const double samples_per_tick = kEngineSampleRate * 60.0 / (tune.tempo * kTicksPerBeat);
    return static_cast<std::size_t>(std::llround(tick * samples_per_tick));
}

// How many samples a release lasts: all those before the envelope is at 0.
// A time that is a whole number of samples, give or take the rounding of
// the multiplication, lasts that many.
std::size_t release_samples(const Tune& tune) {
    return static_cast<std::size_t>(std::ceil(tune.amp_release * kEngineSampleRate - 1e-6));
}

}  // namespace

Sounding sounding(const Tune& tune, const TuneNote& note) {
    Sounding at;
    at.begin = sample_at(tune, note.start);
    at.release = runs_past_loop(tune, note) ? loop_samples(tune)
                                            : sample_at(tune, note.start + note.length);
    at.end = at.release + release_samples(tune);
    return at;
}

std::size_t loop_samples(const Tune& tune) {
    return sample_at(tune, loop_ticks(tune));
}

bool can_play(const Tune& tune, std::string& error) {
    struct Placed {
        Sounding at;
        int line;
    };
    std::vector<Placed> placed;
    for (const TuneNote& note : tune.notes) placed.push_back({sounding(tune, note), note.line});
    // In the order they start, and for those that start together the order
    // they were written in, so the one refused is the last of them written.
    std::stable_sort(placed.begin(), placed.end(), [](const Placed& a, const Placed& b) {
        return a.at.begin != b.at.begin ? a.at.begin < b.at.begin : a.line < b.line;
    });

    std::vector<std::size_t> ends;  // of the notes still sounding
    for (const Placed& note : placed) {
        const std::size_t begin = note.at.begin;
        ends.erase(std::remove_if(ends.begin(), ends.end(),
                                  [begin](std::size_t end) { return end <= begin; }),
                   ends.end());
        if (static_cast<int>(ends.size()) == kVoices) {
            error = note.line > 0 ? "line " + std::to_string(note.line) + ": " : "";
            error += "this is the " + std::to_string(kVoices + 1) +
                     "th note sounding at once, counting those still fading out; the instrument has " +
                     std::to_string(kVoices) +
                     " voices, and which note gives way to a new one is not decided yet";
            return false;
        }
        ends.push_back(note.at.end);
    }
    return true;
}

std::vector<float> render_tune(const Tune& tune) {
    std::size_t length = loop_samples(tune);
    for (const TuneNote& note : tune.notes) length = std::max(length, sounding(tune, note).end);

    std::vector<float> samples(length, 0.0f);
    for (const TuneNote& note : tune.notes) {
        const Sounding at = sounding(tune, note);
        Oscillator oscillator(tune.osc1_wave, note_hz(note.pitch), kEngineSampleRate);
        Envelope envelope(tune.amp_attack, tune.amp_release, kEngineSampleRate);
        for (std::size_t n = at.begin; n < at.end; ++n) {
            if (n == at.release) envelope.release();
            // The wave at its height is rounded to a float before the
            // envelope, as in the test tones, so the two agree exactly.
            const auto wave = static_cast<float>(note.velocity * oscillator.next());
            samples[n] += static_cast<float>(wave * envelope.next());
        }
    }
    return samples;
}
