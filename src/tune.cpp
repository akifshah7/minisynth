#include "tune.h"

#include "delay.h"
#include "envelope.h"
#include "filter.h"
#include "note.h"
#include "number.h"
#include "reverb.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <sstream>

namespace {

// The 18 knobs of the design, in the order of its table.
const char* const kKnobs[] = {
    "osc1_wave",   "osc2_wave",     "osc2_pitch",   "osc2_detune",    "mix",            "highpass",
    "cutoff",      "resonance",     "env_amount",   "amp_attack",     "amp_decay",      "amp_sustain",
    "amp_release", "filter_attack", "filter_decay", "filter_sustain", "filter_release", "volume"};

struct WaveName {
    const char* name;
    Wave wave;
};
constexpr WaveName kWaveNames[] = {
    {"saw", Wave::Saw}, {"square", Wave::Square}, {"triangle", Wave::Triangle}, {"sine", Wave::Sine}};

bool is_knob(const std::string& word) {
    return std::any_of(std::begin(kKnobs), std::end(kKnobs),
                       [&word](const char* knob) { return word == knob; });
}

std::vector<std::string> words_of(const std::string& line) {
    std::vector<std::string> words;
    std::istringstream stream(line);
    for (std::string word; stream >> word;) words.push_back(word);
    return words;
}

// Reads a number written with digits only. One too large to be a tick or a
// bar count comes out as a billion.
bool parse_whole(const std::string& text, long long& value) {
    if (text.empty()) return false;
    long long parsed = 0;
    for (char c : text) {
        if (c < '0' || c > '9') return false;
        parsed = std::min(parsed * 10 + (c - '0'), 1000000000LL);
    }
    value = parsed;
    return true;
}

std::string quoted(const std::string& text) {
    return "\"" + text + "\"";
}

std::string number_text(double value) {
    std::ostringstream text;
    text << value;
    return text.str();
}

// Reads one tune. A reading function returns false after putting the reason
// in `error_`, without the line number, which parse() adds.
class Reader {
public:
    bool parse(const std::string& text, Tune& tune, std::string& error) {
        // Some editors, most of them on Windows, begin a UTF-8 file with a
        // byte-order mark: three bytes that no editor shows, and that would
        // otherwise be read as part of the first word.
        const std::string mark = "\xEF\xBB\xBF";
        std::istringstream stream(text.compare(0, mark.size(), mark) == 0 ? text.substr(mark.size()) : text);
        std::string line;
        while (std::getline(stream, line)) {
            ++line_;
            if (!read_line(words_of(line))) {
                error = "line " + std::to_string(line_) + ": " + error_;
                return false;
            }
        }
        if (!finish()) {
            error = error_;
            return false;
        }
        tune = tune_;
        return true;
    }

private:
    bool fail(const std::string& reason) {
        error_ = reason;
        return false;
    }

    // Fails if the word was already given on an earlier line, and otherwise
    // remembers this line for it.
    bool first_time(const std::string& word, int& given_on) {
        if (given_on != 0) {
            return fail(quoted(word) + " is already given on line " + std::to_string(given_on));
        }
        given_on = line_;
        return true;
    }

    bool read_line(const std::vector<std::string>& words) {
        if (line_ == 1) {
            if (words.size() == 2 && words[0] == "minisynth" && words[1] != "1") {
                return fail("this is tune format " + quoted(words[1]) + "; only format 1 is understood");
            }
            if (words.size() != 2 || words[0] != "minisynth") {
                return fail("a tune file begins with the line \"minisynth 1\"");
            }
            return true;
        }
        if (words.empty() || words[0][0] == '#') return true;

        const std::string& word = words[0];
        const bool outside_word =
            word == "tempo" || word == "bars" || word == "delay" || word == "reverb" ||
            word == "instrument";
        const bool inside_word = word == "note" || word == "end" || is_knob(word);
        if (!outside_word && !inside_word) {
            return fail(quoted(word) + " is not a word of the tune file");
        }
        if (inside_word && !in_instrument_) {
            return fail(quoted(word) + " belongs between \"instrument\" and \"end\"");
        }
        if (outside_word && in_instrument_) {
            if (word == "instrument") {
                return fail("the instrument that begins on line " + std::to_string(instrument_line_) +
                            " has no \"end\" yet");
            }
            return fail(quoted(word) + " belongs outside the instrument, before \"instrument\" or after \"end\"");
        }

        if (word == "note") return read_note(words);
        if (word == "delay") return read_delay(words);

        const std::size_t values = word == "instrument" || word == "end" ? 0 : 1;
        if (words.size() != 1 + values) {
            if (values == 0) return fail(quoted(word) + " stands alone on its line");
            return fail(quoted(word) + " is followed by one value, not " +
                        (words.size() == 1 ? "none" : std::to_string(words.size() - 1)));
        }

        if (word == "instrument") {
            if (instrument_line_ != 0) {
                return fail("there is already an instrument on line " +
                            std::to_string(instrument_line_) + "; a tune has only one");
            }
            instrument_line_ = line_;
            in_instrument_ = true;
            return true;
        }
        if (word == "end") {
            in_instrument_ = false;
            return true;
        }

        const std::string& value = words[1];
        if (word == "tempo") {
            if (!first_time(word, tempo_line_)) return false;
            double tempo = 0.0;
            if (!parse_number(value, tempo) || tempo < kMinTempo || tempo > kMaxTempo) {
                return fail("the tempo must be a number of beats per minute from " +
                            number_text(kMinTempo) + " to " + number_text(kMaxTempo) + ", not " +
                            quoted(value));
            }
            tune_.tempo = tempo;
            return true;
        }
        if (word == "bars") {
            if (!first_time(word, bars_line_)) return false;
            long long bars = 0;
            if (!parse_whole(value, bars) || bars < kMinBars || bars > kMaxBars) {
                return fail("bars must be a whole number from " + std::to_string(kMinBars) + " to " +
                            std::to_string(kMaxBars) + ", not " + quoted(value));
            }
            tune_.bars = static_cast<int>(bars);
            return true;
        }
        if (word == "reverb") {
            if (!first_time(word, reverb_line_)) return false;
            double seconds = 0.0;
            if (!parse_number(value, seconds) || seconds < kMinReverbSeconds ||
                seconds > kMaxReverbSeconds) {
                return fail("the time of a reverb must be a number of seconds from " +
                            number_text(kMinReverbSeconds) + " to " + number_text(kMaxReverbSeconds) +
                            ", not " + quoted(value));
            }
            tune_.reverb = seconds;
            return true;
        }
        if (word == "osc1_wave") {
            if (!first_time(word, wave_line_)) return false;
            for (const WaveName& known : kWaveNames) {
                if (value == known.name) {
                    tune_.osc1_wave = known.wave;
                    return true;
                }
            }
            return fail("osc1_wave must be saw, square, triangle or sine, not " + quoted(value));
        }
        if (word == "highpass") {
            if (!first_time(word, highpass_line_)) return false;
            double cutoff = 0.0;
            if (!parse_number(value, cutoff) || cutoff < kMinCutoffHz || cutoff > kMaxCutoffHz) {
                return fail("highpass must be a number of Hz from " + number_text(kMinCutoffHz) +
                            " to " + number_text(kMaxCutoffHz) + ", not " + quoted(value));
            }
            tune_.highpass = cutoff;
            return true;
        }
        if (word == "cutoff") {
            if (!first_time(word, cutoff_line_)) return false;
            double cutoff = 0.0;
            if (!parse_number(value, cutoff) || cutoff < kMinCutoffHz || cutoff > kMaxCutoffHz) {
                return fail("cutoff must be a number of Hz from " + number_text(kMinCutoffHz) +
                            " to " + number_text(kMaxCutoffHz) + ", not " + quoted(value));
            }
            tune_.cutoff = cutoff;
            return true;
        }
        if (word == "resonance") {
            if (!first_time(word, resonance_line_)) return false;
            double resonance = 0.0;
            if (!parse_number(value, resonance) || resonance < kMinResonance ||
                resonance > kMaxResonance) {
                return fail("resonance must be a number from " + number_text(kMinResonance) +
                            " to " + number_text(kMaxResonance) + ", not " + quoted(value));
            }
            tune_.resonance = resonance;
            return true;
        }
        if (word == "amp_attack") {
            if (!first_time(word, attack_line_)) return false;
            double attack = 0.0;
            if (!parse_number(value, attack) || attack < kMinAttackSeconds ||
                attack > kMaxAttackSeconds) {
                return fail("amp_attack must be a number of seconds from " +
                            number_text(kMinAttackSeconds) + " to " +
                            number_text(kMaxAttackSeconds) + ", not " + quoted(value));
            }
            tune_.amp_attack = attack;
            return true;
        }
        if (word == "amp_release") {
            if (!first_time(word, release_line_)) return false;
            double release = 0.0;
            if (!parse_number(value, release) || release < kMinReleaseSeconds ||
                release > kMaxReleaseSeconds) {
                return fail("amp_release must be a number of seconds from " +
                            number_text(kMinReleaseSeconds) + " to " +
                            number_text(kMaxReleaseSeconds) + ", not " + quoted(value));
            }
            tune_.amp_release = release;
            return true;
        }
        return fail("the knob " + quoted(word) +
                    " is not built yet; only osc1_wave, highpass, cutoff, resonance, amp_attack and amp_release are");
    }

    bool read_delay(const std::vector<std::string>& words) {
        if (words.size() != 3) {
            return fail("a delay is written \"delay <seconds> <feedback>\", with 2 values, not " +
                        (words.size() == 1 ? "none" : std::to_string(words.size() - 1)));
        }
        if (!first_time(words[0], delay_line_)) return false;
        TuneDelay delay;
        if (!parse_number(words[1], delay.seconds) || delay.seconds < kMinDelaySeconds ||
            delay.seconds > kMaxDelaySeconds) {
            return fail("the time of a delay must be a number of seconds from " +
                        number_text(kMinDelaySeconds) + " to " + number_text(kMaxDelaySeconds) +
                        ", not " + quoted(words[1]));
        }
        if (!parse_number(words[2], delay.feedback) || delay.feedback < kMinDelayFeedback ||
            delay.feedback > kMaxDelayFeedback) {
            return fail("the feedback of a delay must be a number from " +
                        number_text(kMinDelayFeedback) + " to " + number_text(kMaxDelayFeedback) +
                        ", not " + quoted(words[2]));
        }
        tune_.delay = delay;
        return true;
    }

    bool read_note(const std::vector<std::string>& words) {
        if (words.size() != 5) {
            return fail("a note is written \"note <start> <length> <pitch> <velocity>\", with 4 values, not " +
                        (words.size() == 1 ? "none" : std::to_string(words.size() - 1)));
        }
        long long start = 0;
        if (!parse_whole(words[1], start)) {
            return fail("the start of a note must be a whole number of ticks, 0 or more, not " +
                        quoted(words[1]));
        }
        long long length = 0;
        if (!parse_whole(words[2], length) || length < 1) {
            return fail("the length of a note must be a whole number of ticks, 1 or more, not " +
                        quoted(words[2]));
        }
        int pitch = 0;
        if (!parse_note(words[3], pitch)) {
            return fail("the pitch of a note must be a name from C0 to B9 such as A4 or C#3 "
                        "(capital letter, sharps only), not " + quoted(words[3]));
        }
        double velocity = 0.0;
        if (!parse_number(words[4], velocity) || velocity < 0.0 || velocity > 1.0) {
            return fail("the velocity of a note must be a number from 0 to 1, not " +
                        quoted(words[4]));
        }
        tune_.notes.push_back({static_cast<int>(start), static_cast<int>(length), pitch, velocity, line_});
        return true;
    }

    // What can only be checked with the whole file read. These name the line
    // themselves, where there is one.
    bool finish() {
        if (line_ == 0) return fail("the file is empty");
        if (in_instrument_) {
            return fail("line " + std::to_string(instrument_line_) +
                        ": this \"instrument\" has no \"end\"");
        }
        if (tempo_line_ == 0) return fail("there is no \"tempo\" line");
        if (bars_line_ == 0) return fail("there is no \"bars\" line");
        if (instrument_line_ == 0) return fail("there is no \"instrument\"");
        if (resonance_line_ != 0 && cutoff_line_ == 0) {
            return fail("line " + std::to_string(resonance_line_) +
                        ": \"resonance\" needs a \"cutoff\" line: a tune without one is not filtered");
        }

        const int loop = loop_ticks(tune_);
        for (const TuneNote& note : tune_.notes) {
            if (note.start >= loop) {
                return fail("line " + std::to_string(note.line) +
                            ": the note starts at or after the end of the loop, which is at tick " +
                            std::to_string(loop) + " (" + std::to_string(tune_.bars) +
                            (tune_.bars == 1 ? " bar)" : " bars)"));
            }
        }

        std::stable_sort(tune_.notes.begin(), tune_.notes.end(), [](const TuneNote& a, const TuneNote& b) {
            return a.start != b.start ? a.start < b.start : a.pitch < b.pitch;
        });
        return true;
    }

    Tune tune_;
    std::string error_;
    int line_ = 0;
    bool in_instrument_ = false;
    // The line each of these was given on, or 0 if it has not been.
    int tempo_line_ = 0;
    int bars_line_ = 0;
    int delay_line_ = 0;
    int reverb_line_ = 0;
    int instrument_line_ = 0;
    int wave_line_ = 0;
    int highpass_line_ = 0;
    int cutoff_line_ = 0;
    int resonance_line_ = 0;
    int attack_line_ = 0;
    int release_line_ = 0;
};

}  // namespace

int loop_ticks(const Tune& tune) {
    return tune.bars * kBeatsPerBar * kTicksPerBeat;
}

bool runs_past_loop(const Tune& tune, const TuneNote& note) {
    // Compared this way round because a length too large to be a number of
    // ticks was read as a billion.
    return note.length > loop_ticks(tune) - note.start;
}

bool parse_tune(const std::string& text, Tune& tune, std::string& error) {
    return Reader().parse(text, tune, error);
}

bool read_tune(const std::string& path, Tune& tune, std::string& error) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        error = "the file could not be opened";
        return false;
    }
    std::string text;
    try {
        text.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    } catch (const std::ios_base::failure&) {
        // Reading a folder opens but throws here.
        error = "the file could not be read";
        return false;
    }
    return parse_tune(text, tune, error);
}
