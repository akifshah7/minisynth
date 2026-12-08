#include "engine.h"

#include "note.h"

#include <algorithm>

Engine::Engine(const Tune& tune, Play play) : loop_length_(loop_samples(tune)) {
    // A loop with no samples in it cannot be gone round.
    looped_ = play == Play::Looped && loop_length_ > 0;
    for (const Instrument& instrument : tune.instruments) {
        Part part{instrument.osc1_wave, instrument.amp_attack, instrument.amp_release,
                  instrument.cutoff,    instrument.resonance,  instrument.highpass,
                  stop_seconds(instrument), {}, 0, 0, {}};
        const std::vector<Sounding> sounds = soundings(tune, instrument, looped_ ? Play::Looped : Play::Once);
        for (std::size_t k = 0; k < instrument.notes.size(); ++k) {
            part.starts.push_back({k, sounds[k], instrument.notes[k].pitch, instrument.notes[k].velocity});
        }
        // The notes of a tune that was read are in this order already.
        std::stable_sort(part.starts.begin(), part.starts.end(),
                         [](const Start& a, const Start& b) { return a.at.begin < b.at.begin; });
        parts_.push_back(std::move(part));
    }

    // The delay takes the instruments added up. One whose echoes are none
    // is left out.
    if (tune.delay && echoes_played(tune.delay->feedback) > 0 &&
        delay_samples(tune.delay->seconds, kEngineSampleRate) > 0) {
        delay_.emplace(tune.delay->seconds, tune.delay->feedback, kEngineSampleRate);
    }
    // The reverb takes what comes out of the delay, so echoes ring too.
    if (tune.reverb) reverb_.emplace(*tune.reverb, kEngineSampleRate);
}

void Engine::fill(float* samples, std::size_t count) {
    const std::size_t from = position_;
    const std::size_t to = from + count;
    std::fill(samples, samples + count, 0.0f);
    // The instruments are added up as the notes of one are.
    for (Part& part : parts_) play(part, samples, from, to);
    if (delay_) {
        for (std::size_t n = 0; n < count; ++n) samples[n] = delay_->next(samples[n]);
    }
    if (reverb_) {
        for (std::size_t n = 0; n < count; ++n) samples[n] = reverb_->next(samples[n]);
    }
    position_ = to;
}

// Adds what the instrument plays from sample `from` up to `to` to `samples`,
// whose first is the sample `from`.
void Engine::play(Part& part, float* samples, std::size_t from, std::size_t to) {
    // The notes that begin in this block start to sound. Round and round,
    // the first note follows the last, a loop later.
    while (true) {
        if (part.next == part.starts.size()) {
            if (!looped_ || part.starts.empty()) break;
            part.next = 0;
            ++part.pass;
        }
        const Start& start = part.starts[part.next];
        const std::size_t later = part.pass * loop_length_;
        if (start.at.begin + later >= to) break;
        ++part.next;

        Sounding at = start.at;
        at.begin += later;
        at.release += later;
        if (at.stopped) *at.stopped += later;
        at.end += later;
        Voice voice{part.pass,
                    start.index,
                    at,
                    start.velocity,
                    Oscillator(part.osc1_wave, note_hz(start.pitch), kEngineSampleRate),
                    Envelope(part.amp_attack, part.amp_release, kEngineSampleRate),
                    std::nullopt,
                    std::nullopt};
        if (part.highpass) voice.highpass.emplace(*part.highpass, kEngineSampleRate);
        if (part.cutoff) voice.lowpass.emplace(*part.cutoff, part.resonance, kEngineSampleRate);
        const auto after = std::find_if(part.voices.rbegin(), part.voices.rend(), [&](const Voice& other) {
            return other.pass < voice.pass || (other.pass == voice.pass && other.index < voice.index);
        });
        part.voices.insert(after.base(), std::move(voice));
    }

    for (Voice& voice : part.voices) {
        const Sounding& at = voice.at;
        const std::size_t begin = std::max(at.begin, from);
        const std::size_t end = std::min(at.end, to);
        for (std::size_t n = begin; n < end; ++n) {
            if (n == at.release) voice.envelope.release();
            if (at.stopped && n == *at.stopped) voice.envelope.stop(part.stop_seconds);
            if (voice.highpass || voice.lowpass) {
                double wave = voice.velocity * voice.oscillator.next();
                if (voice.highpass) wave = voice.highpass->next(wave);
                if (voice.lowpass) wave = voice.lowpass->next(wave);
                samples[n - from] += static_cast<float>(wave * voice.envelope.next());
                continue;
            }
            // Unfiltered, the wave at its height is rounded to a float
            // before the envelope, as in the test tones, so the two agree
            // exactly.
            const auto wave = static_cast<float>(voice.velocity * voice.oscillator.next());
            samples[n - from] += static_cast<float>(wave * voice.envelope.next());
        }
    }

    // The notes that are over by the end of this block are gone.
    part.voices.erase(std::remove_if(part.voices.begin(), part.voices.end(),
                                     [to](const Voice& voice) { return voice.at.end <= to; }),
                      part.voices.end());
}
