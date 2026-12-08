#include "render.h"

#include "delay.h"
#include "envelope.h"
#include "filter.h"
#include "note.h"
#include "oscillator.h"
#include "reverb.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>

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

// How long a note stopped by a repeat of its pitch takes to fall silent. No
// longer than the attack, so that the two never add up to more than one
// note at its height: the new one has climbed no further than the old one
// has fallen.
double stop_seconds(const Tune& tune) {
    return std::min(tune.amp_attack, kMaxStopSeconds);
}

// The same in samples, counted as a release is.
std::size_t stop_samples(const Tune& tune) {
    return static_cast<std::size_t>(std::ceil(stop_seconds(tune) * kEngineSampleRate - 1e-6));
}

// The first sample of every note of the tune, sorted, for each pitch.
using Begins = std::map<int, std::vector<std::size_t>>;

Begins begins_by_pitch(const Tune& tune) {
    Begins begins;
    for (const TuneNote& note : tune.notes) begins[note.pitch].push_back(sample_at(tune, note.start));
    for (auto& pitch : begins) std::sort(pitch.second.begin(), pitch.second.end());
    return begins;
}

Sounding place(const Tune& tune, const TuneNote& note, const Begins& begins) {
    Sounding at;
    at.begin = sample_at(tune, note.start);
    at.release = runs_past_loop(tune, note) ? loop_samples(tune)
                                            : sample_at(tune, note.start + note.length);
    at.end = at.release + release_samples(tune);

    // The first note of the same pitch to start during the release stops
    // it, unless the release is over as soon as the stop would be. The note
    // itself starts before its release, so it is not found.
    const auto same_pitch = begins.find(note.pitch);
    if (same_pitch == begins.end()) return at;
    const auto repeat = std::lower_bound(same_pitch->second.begin(), same_pitch->second.end(), at.release);
    if (repeat != same_pitch->second.end() && *repeat + stop_samples(tune) < at.end) {
        at.stopped = *repeat;
        at.end = *repeat + stop_samples(tune);
    }
    return at;
}

}  // namespace

Sounding sounding(const Tune& tune, const TuneNote& note) {
    return place(tune, note, begins_by_pitch(tune));
}

std::vector<Sounding> soundings(const Tune& tune) {
    const Begins begins = begins_by_pitch(tune);
    std::vector<Sounding> placed;
    placed.reserve(tune.notes.size());
    for (const TuneNote& note : tune.notes) placed.push_back(place(tune, note, begins));
    return placed;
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
    const std::vector<Sounding> sounds = soundings(tune);
    for (std::size_t k = 0; k < tune.notes.size(); ++k) placed.push_back({sounds[k], tune.notes[k].line});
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
    // Every echo that is played comes whole: the last one of the last note
    // ends with the samples.
    const std::size_t echoes =
        tune.delay ? echoes_played(tune.delay->feedback) *
                         delay_samples(tune.delay->seconds, kEngineSampleRate)
                   : 0;
    // The reverb rings on after the last echo.
    const std::size_t tail = tune.reverb ? reverb_tail_samples(*tune.reverb, kEngineSampleRate) : 0;
    const std::vector<Sounding> sounds = soundings(tune);
    std::size_t length = loop_samples(tune);
    for (const Sounding& at : sounds) length = std::max(length, at.end + echoes + tail);

    std::vector<float> samples(length, 0.0f);
    for (std::size_t k = 0; k < tune.notes.size(); ++k) {
        const TuneNote& note = tune.notes[k];
        const Sounding& at = sounds[k];
        Oscillator oscillator(tune.osc1_wave, note_hz(note.pitch), kEngineSampleRate);
        Envelope envelope(tune.amp_attack, tune.amp_release, kEngineSampleRate);
        // Each note has filters of its own, between its wave and its
        // envelope, so the note is silent once its release is over. The
        // high-pass comes first.
        std::optional<HighPass> highpass;
        std::optional<LowPass> lowpass;
        if (tune.highpass) highpass.emplace(*tune.highpass, kEngineSampleRate);
        if (tune.cutoff) lowpass.emplace(*tune.cutoff, tune.resonance, kEngineSampleRate);
        for (std::size_t n = at.begin; n < at.end; ++n) {
            if (n == at.release) envelope.release();
            if (at.stopped && n == *at.stopped) envelope.stop(stop_seconds(tune));
            if (highpass || lowpass) {
                double wave = note.velocity * oscillator.next();
                if (highpass) wave = highpass->next(wave);
                if (lowpass) wave = lowpass->next(wave);
                samples[n] += static_cast<float>(wave * envelope.next());
                continue;
            }
            // Unfiltered, the wave at its height is rounded to a float
            // before the envelope, as in the test tones, so the two agree
            // exactly.
            const auto wave = static_cast<float>(note.velocity * oscillator.next());
            samples[n] += static_cast<float>(wave * envelope.next());
        }
    }

    // The delay takes the notes added up.
    if (echoes > 0) {
        Delay delay(tune.delay->seconds, tune.delay->feedback, kEngineSampleRate);
        for (float& sample : samples) sample = delay.next(sample);
    }
    // The reverb takes what comes out of the delay, so echoes ring too.
    if (tune.reverb) {
        Reverb reverb(*tune.reverb, kEngineSampleRate);
        for (float& sample : samples) sample = reverb.next(sample);
    }
    return samples;
}
