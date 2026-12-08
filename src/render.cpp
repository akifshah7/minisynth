#include "render.h"

#include "engine.h"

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
std::size_t release_samples(const Instrument& instrument) {
    return static_cast<std::size_t>(std::ceil(instrument.amp_release * kEngineSampleRate - 1e-6));
}

// How many samples a note stopped by a repeat of its pitch takes to fall
// silent, counted as a release is.
std::size_t stop_samples(const Instrument& instrument) {
    return static_cast<std::size_t>(std::ceil(stop_seconds(instrument) * kEngineSampleRate - 1e-6));
}

// The first sample of every note of the instrument, sorted, for each pitch.
using Begins = std::map<int, std::vector<std::size_t>>;

Begins begins_by_pitch(const Tune& tune, const Instrument& instrument) {
    Begins begins;
    for (const TuneNote& note : instrument.notes) begins[note.pitch].push_back(sample_at(tune, note.start));
    for (auto& pitch : begins) std::sort(pitch.second.begin(), pitch.second.end());
    return begins;
}

Sounding place(const Tune& tune, const Instrument& instrument, const TuneNote& note, const Begins& begins,
               Play play) {
    Sounding at;
    at.begin = sample_at(tune, note.start);
    at.release = runs_past_loop(tune, note) ? loop_samples(tune)
                                            : sample_at(tune, note.start + note.length);
    at.end = at.release + release_samples(instrument);

    // The first note of the same pitch to start during the release stops
    // it, unless the release is over as soon as the stop would be. The note
    // itself starts before its release, so it is not found.
    const auto same_pitch = begins.find(note.pitch);
    if (same_pitch == begins.end()) return at;
    const std::vector<std::size_t>& starts = same_pitch->second;
    const auto in_this_pass = std::lower_bound(starts.begin(), starts.end(), at.release);
    std::optional<std::size_t> repeat;
    if (in_this_pass != starts.end()) {
        repeat = *in_this_pass;
    } else if (play == Play::Looped && starts.front() + loop_samples(tune) >= at.release) {
        // Round and round, the first note of the pitch in the next pass
        // follows: the note itself, if no other.
        repeat = starts.front() + loop_samples(tune);
    }
    if (repeat && *repeat + stop_samples(instrument) < at.end) {
        at.stopped = *repeat;
        at.end = *repeat + stop_samples(instrument);
    }
    return at;
}

}  // namespace

double stop_seconds(const Instrument& instrument) {
    return std::min(instrument.amp_attack, kMaxStopSeconds);
}

Sounding sounding(const Tune& tune, const Instrument& instrument, const TuneNote& note, Play play) {
    return place(tune, instrument, note, begins_by_pitch(tune, instrument), play);
}

std::vector<Sounding> soundings(const Tune& tune, const Instrument& instrument, Play play) {
    const Begins begins = begins_by_pitch(tune, instrument);
    std::vector<Sounding> placed;
    placed.reserve(instrument.notes.size());
    for (const TuneNote& note : instrument.notes) {
        placed.push_back(place(tune, instrument, note, begins, play));
    }
    return placed;
}

std::size_t loop_samples(const Tune& tune) {
    return sample_at(tune, loop_ticks(tune));
}

std::size_t once_through_samples(const Tune& tune) {
    // Every echo that is played comes whole: the last one of the last note
    // ends with the samples.
    const std::size_t echoes =
        tune.delay ? echoes_played(tune.delay->feedback) *
                         delay_samples(tune.delay->seconds, kEngineSampleRate)
                   : 0;
    // The reverb rings on after the last echo.
    const std::size_t tail = tune.reverb ? reverb_tail_samples(*tune.reverb, kEngineSampleRate) : 0;
    std::size_t length = loop_samples(tune);
    for (const Instrument& instrument : tune.instruments) {
        for (const Sounding& at : soundings(tune, instrument)) length = std::max(length, at.end + echoes + tail);
    }
    return length;
}

namespace {

// Whether one instrument has the voices for its notes.
bool has_voices(const Tune& tune, const Instrument& instrument, std::string& error, Play play) {
    struct Placed {
        Sounding at;
        int line;
        int pass;
    };
    std::vector<Placed> placed;
    const std::vector<Sounding> sounds = soundings(tune, instrument, play);
    // Round and round, a note rings on for no more than a loop and a stop
    // after it began, so into the pass after the next at the furthest: by
    // the third pass every pass is like the one before.
    const int passes = play == Play::Looped ? 3 : 1;
    for (int pass = 0; pass < passes; ++pass) {
        const std::size_t later = pass * loop_samples(tune);
        for (std::size_t k = 0; k < instrument.notes.size(); ++k) {
            Sounding at = sounds[k];
            at.begin += later;
            at.end += later;
            placed.push_back({at, instrument.notes[k].line, pass});
        }
    }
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
            error += "this is the " + std::to_string(kVoices + 1) + "th note sounding at once";
            // Notes of other instruments are not counted, which only needs
            // saying where there are any.
            if (tune.instruments.size() > 1) error += " in its instrument";
            // In a first pass with a note too many nothing rings on from a
            // pass before: the tune cannot be played once through either.
            error += note.pass == 0 ? ", counting those still fading out"
                                    : " when the loop comes round, counting those still fading out from "
                                      "the pass before";
            error += "; the instrument has " + std::to_string(kVoices) +
                     " voices, and which note gives way to a new one is not decided yet";
            return false;
        }
        ends.push_back(note.at.end);
    }
    return true;
}

}  // namespace

bool can_play(const Tune& tune, std::string& error, Play play) {
    for (const Instrument& instrument : tune.instruments) {
        if (!has_voices(tune, instrument, error, play)) return false;
    }
    return true;
}

std::vector<float> render_tune(const Tune& tune) {
    Engine engine(tune);
    std::vector<float> samples(once_through_samples(tune));
    engine.fill(samples.data(), samples.size());
    return samples;
}
