#include "cli.h"

#include "delay.h"
#include "envelope.h"
#include "filter.h"
#include "measure.h"
#include "note.h"
#include "number.h"
#include "oscillator.h"
#include "render.h"
#include "reverb.h"
#include "roll.h"
#include "tone.h"
#include "tune.h"
#include "wav.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <ostream>
#include <sstream>

namespace {

constexpr int kDefaultSampleRate = 48000;
constexpr int kMinSampleRate = 8000;
constexpr int kMaxSampleRate = 192000;
constexpr double kDefaultPitchHz = 440.0;
constexpr double kDefaultSeconds = 1.0;
constexpr double kMinSeconds = 0.001;
// The whole tone is held in memory while it is written. Ten minutes at the
// default rate is a 58 MB file; at the highest rate, 230 MB.
constexpr double kMaxSeconds = 600.0;
// Loudness is the peak of the wave as a fraction of full scale.
constexpr double kDefaultLoudness = 0.5;
// The most samples `info` looks at to find the pitch: 21.8 s at 48000.
constexpr std::size_t kMaxPitchSamples = std::size_t{1} << 20;

// The test tones: each is a command of its own name that takes the same values.
struct Tone {
    const char* name;
    Wave wave;
};
constexpr Tone kTones[] = {
    {"sine", Wave::Sine}, {"square", Wave::Square}, {"saw", Wave::Saw}, {"triangle", Wave::Triangle}};

bool parse_sample_rate(const std::string& text, int& sample_rate) {
    double value = 0.0;
    if (!parse_number(text, value) || value < kMinSampleRate || value > kMaxSampleRate) return false;
    if (value != std::floor(value)) return false;
    sample_rate = static_cast<int>(value);
    return true;
}

// A pitch is a note name or a number of Hz. `named` says which it was.
bool parse_pitch(const std::string& text, double& hz, bool& named) {
    int note = 0;
    named = parse_note(text, note);
    if (named) {
        hz = note_hz(note);
        return true;
    }
    return parse_number(text, hz);
}

bool parse_seconds(const std::string& text, double& seconds) {
    double value = 0.0;
    if (!parse_number(text, value) || value < kMinSeconds || value > kMaxSeconds) return false;
    seconds = value;
    return true;
}

// Above 1 the wave would be clipped flat at full scale, so it is refused.
bool parse_loudness(const std::string& text, double& loudness) {
    double value = 0.0;
    if (!parse_number(text, value) || value < 0.0 || value > 1.0) return false;
    loudness = value;
    return true;
}

// The commands and what each takes, as the usage and the help both list
// them.
void print_commands(std::ostream& out) {
    const char* indent = "usage: ";
    for (const Tone& kind : kTones) {
        out << indent << "minisynth " << kind.name
            << " <file.wav> [pitch] [seconds] [loudness] [rate] [--attack <seconds>]\n";
        indent = "       ";
    }
    out << "           writes that wave, faded in and out over " << kFadeSeconds * 1000.0
        << " ms: " << kDefaultPitchHz << " Hz, " << kDefaultSeconds
        << " second, loudness " << kDefaultLoudness << " (of 0 to 1) and " << kDefaultSampleRate
        << " samples per second unless given\n"
        << "           the pitch is a number of Hz or a note name such as A4 or C#3\n"
        << "           --attack makes the start climb in a straight line over that time, "
        << kMinAttackSeconds << " to " << kMaxAttackSeconds << " seconds, in place of the fade in\n"
        << "       minisynth render <tune.txt> <file.wav>\n"
        << "           plays a tune file once through into a WAV file, all its instruments together\n"
        << "       minisynth open <tune.txt>\n"
        << "           shows the notes of a tune file as a piano roll in a window, those of its first instrument\n"
        << "           if it has more than one, to be changed with the mouse and saved with Ctrl+S\n"
        << "       minisynth info <file.wav>\n"
        << "           prints the length, peak and strongest pitch of a WAV file\n"
        << "       minisynth --help\n"
        << "           prints all of this, what is in a tune file and what the mouse and the keys do in the window\n";
}

// What is printed for a command line that is wrong.
int usage(std::ostream& err) {
    print_commands(err);
    return 2;
}

// One row of the help: what is written or done, and what it means, in two
// columns. A meaning too long for its line goes on under itself, and
// something too long for the first column has the second under it.
void print_row(std::ostream& out, const std::string& what, const std::string& meaning) {
    constexpr std::size_t kColumn = 34;
    constexpr std::size_t kWidth = 76;  // of the second column
    const std::string under = "\n    " + std::string(kColumn, ' ');
    out << "    " << what;
    if (what.size() + 2 > kColumn) {
        out << under;
    } else {
        out << std::string(kColumn - what.size(), ' ');
    }
    std::istringstream words(meaning);
    std::size_t used = 0;
    for (std::string word; words >> word;) {
        if (used > 0 && used + 1 + word.size() > kWidth) {
            out << under;
            used = 0;
        }
        if (used > 0) {
            out << ' ';
            ++used;
        }
        out << word;
        used += word.size();
    }
    out << "\n";
}

std::string range(double low, double high) {
    std::ostringstream text;
    text << low << " to " << high;
    return text.str();
}

int help(std::ostream& out) {
    const Instrument defaults;
    std::ostringstream attack;
    attack << defaults.amp_attack;
    std::ostringstream release;
    release << defaults.amp_release;
    std::ostringstream resonance;
    resonance << defaults.resonance;

    out << "minisynth " << MINISYNTH_VERSION
        << ": plays a tune file into a WAV file, and shows it as a piano roll to be changed with the mouse\n\n";
    print_commands(out);

    out << "\nthe tune file: plain text, one of these to a line\n";
    print_row(out, "minisynth 1", "the first line of every tune file: its format, not the version of the program");
    print_row(out, "tempo <beats per minute>", range(kMinTempo, kMaxTempo));
    print_row(out, "bars <count>",
              "the length of the loop: " + range(kMinBars, kMaxBars) + " bars of " +
                  std::to_string(kBeatsPerBar) + " beats");
    print_row(out, "delay <seconds> <feedback>",
              "echoes of everything the tune plays, " + range(kMinDelaySeconds, kMaxDelaySeconds) +
                  " seconds apart, each at " + range(kMinDelayFeedback, kMaxDelayFeedback) +
                  " of the level of the one before; none unless given");
    print_row(out, "reverb <seconds>",
              "a reverb over everything, echoes included, that takes " +
                  range(kMinReverbSeconds, kMaxReverbSeconds) + " seconds to die away; none unless given");
    print_row(out, "instrument", "begins an instrument; a tune has one or more, and they play together");
    print_row(out, "  osc1_wave <wave>", "its wave: saw, square, triangle or sine; saw unless given");
    print_row(out, "  highpass <Hz>",
              "a high-pass filter at " + range(kMinCutoffHz, kMaxCutoffHz) + " Hz; none unless given");
    print_row(out, "  cutoff <Hz>",
              "a low-pass filter at " + range(kMinCutoffHz, kMaxCutoffHz) + " Hz; none unless given");
    print_row(out, "  resonance <amount>",
              "how far the low-pass raises what lies near its cutoff, " + range(kMinResonance, kMaxResonance) +
                  "; only with a cutoff, and " + resonance.str() + " unless given");
    print_row(out, "  amp_attack <seconds>",
              "how long each note takes to reach its level, " + range(kMinAttackSeconds, kMaxAttackSeconds) +
                  "; " + attack.str() + " unless given");
    print_row(out, "  amp_release <seconds>",
              "how long each note takes to die away after its length, " +
                  range(kMinReleaseSeconds, kMaxReleaseSeconds) + "; " + release.str() + " unless given");
    print_row(out, "  note <start> <length> <pitch> <velocity>",
              "a note: its start and length in ticks, " + std::to_string(kTicksPerBeat) + " to a beat and " +
                  std::to_string(kTicksPerBeat / 4) + " to a sixteenth; its pitch as a name from C0 to B9 such as "
                  "A4 or C#3; its velocity, which is its loudness, 0 to 1");
    print_row(out, "end", "ends the instrument");
    out << "  the first line, the tempo, the bars and an instrument are needed; after the first line the order is free,\n"
        << "  with the knobs and notes of an instrument between its \"instrument\" and its \"end\" and the rest outside\n"
        << "  a note starts before the end of the loop, and one that lasts beyond it is cut off there\n"
        << "  an instrument sounds up to " << kVoices
        << " notes at once, counting those still dying away; render refuses a tune with more\n"
        << "  a line that begins with # is a comment and an empty line is skipped; anything else is refused, with the\n"
        << "  number of its line\n";

    out << "\nthe window of open: the notes of the first instrument, time to the right and pitch upward\n";
    std::ostringstream velocity;
    velocity << kRollNewVelocity;
    print_row(out, "left click on an empty place", "adds a note a sixteenth long, at velocity " + velocity.str());
    print_row(out, "drag a note", "moves it, by sixteenths and from row to row");
    print_row(out, "drag the right end of a note", "makes it longer or shorter, by sixteenths");
    print_row(out, "right click on a note", "deletes it");
    print_row(out, "Ctrl+S", "writes the tune back to its file, without its comments");
    print_row(out, "Escape, or closing the window", "quits without asking: changes that are not saved are lost");
    out << "  a " << (kUnsavedMark + 1)
        << " at the end of the title says there are changes that are not saved\n"
        << "  each change and each save is printed; the window makes no sound, so render the tune to hear it\n";
    return 0;
}

// What the options of a wave command asked for.
struct ToneOptions {
    bool has_attack = false;
    double attack_seconds = 0.0;
};

// Moves the plain values of a wave command into `values` in their order and
// reads the options, which begin with two dashes and may come anywhere among
// them. Returns false after reporting an option that is wrong.
bool read_tone_options(const std::vector<std::string>& args, std::vector<std::string>& values,
                       ToneOptions& options, std::ostream& err) {
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (arg.compare(0, 2, "--") != 0) {
            values.push_back(arg);
            continue;
        }
        if (arg != "--attack") {
            err << "minisynth: there is no option \"" << arg << "\"; the only one is --attack\n";
            return false;
        }
        if (options.has_attack) {
            err << "minisynth: --attack is given twice\n";
            return false;
        }
        const bool has_value = i + 1 < args.size();
        double value = 0.0;
        if (!has_value || !parse_number(args[i + 1], value) || value < kMinAttackSeconds ||
            value > kMaxAttackSeconds) {
            err << "minisynth: --attack must be followed by the attack time, a number of seconds from "
                << kMinAttackSeconds << " to " << kMaxAttackSeconds;
            if (has_value) err << ", not \"" << args[i + 1] << "\"";
            err << "\n";
            return false;
        }
        options.has_attack = true;
        options.attack_seconds = value;
        ++i;
    }
    return true;
}

int run_tone(const Tone& kind, const std::vector<std::string>& all_args, std::ostream& out,
             std::ostream& err) {
    std::vector<std::string> args;
    ToneOptions options;
    if (!read_tone_options(all_args, args, options, err)) return 2;
    if (args.size() < 2 || args.size() > 6) return usage(err);

    const std::string& path = args[1];

    // The rate is read first because the highest allowed pitch depends on it.
    int sample_rate = kDefaultSampleRate;
    if (args.size() >= 6 && !parse_sample_rate(args[5], sample_rate)) {
        err << "minisynth: the sample rate must be a whole number of samples per second from "
            << kMinSampleRate << " to " << kMaxSampleRate << ", not \"" << args[5] << "\"\n";
        return 2;
    }
    // A pitch at or above half the sample rate cannot be represented and
    // would come out as a different, lower tone, so it is refused.
    double pitch_hz = kDefaultPitchHz;
    bool named = false;
    if (args.size() >= 3) {
        const bool read = parse_pitch(args[2], pitch_hz, named);
        if (!read || pitch_hz <= 0.0 || pitch_hz >= sample_rate / 2.0) {
            err << "minisynth: the pitch must be a number of Hz above 0 and below "
                << sample_rate / 2.0 << ", which is half the sample rate, or a note from C0 to B9"
                << " such as A4 or C#3 (capital letter, sharps only), not \"" << args[2] << "\"";
            if (read && named) err << ", which is " << pitch_hz << " Hz";
            err << "\n";
            return 2;
        }
    }
    double seconds = kDefaultSeconds;
    if (args.size() >= 4 && !parse_seconds(args[3], seconds)) {
        err << "minisynth: the length must be a number of seconds from " << kMinSeconds << " to "
            << kMaxSeconds << ", not \"" << args[3] << "\"\n";
        return 2;
    }
    double loudness = kDefaultLoudness;
    if (args.size() >= 5 && !parse_loudness(args[4], loudness)) {
        err << "minisynth: the loudness must be a number from 0 (silent) to 1 (full scale), not \""
            << args[4] << "\"\n";
        return 2;
    }

    const auto count = static_cast<std::size_t>(std::lround(seconds * sample_rate));
    std::vector<float> samples = tone(kind.wave, pitch_hz, count, loudness, sample_rate);
    if (options.has_attack) apply_attack(samples, options.attack_seconds, sample_rate);
    fade_ends(samples, sample_rate, !options.has_attack);
    if (!write_wav(path, samples, sample_rate)) {
        err << "minisynth: could not write " << path << "\n";
        return 1;
    }
    out << "wrote " << path << ": ";
    if (named) {
        out << args[2] << " (" << pitch_hz << " Hz)";
    } else {
        out << pitch_hz << " Hz";
    }
    out << " " << kind.name << ", "
        << static_cast<double>(samples.size()) / sample_rate << " s, loudness " << loudness << ", ";
    if (options.has_attack) out << "attack " << options.attack_seconds << " s, ";
    out << samples.size() << " samples at " << sample_rate << " per second, 16-bit mono\n";
    return 0;
}

int run_render(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    if (args.size() != 3) return usage(err);

    const std::string& tune_path = args[1];
    const std::string& path = args[2];
    Tune tune;
    std::string error;
    if (!read_tune(tune_path, tune, error)) {
        err << "minisynth: could not read " << tune_path << ": " << error << "\n";
        return 1;
    }
    if (!can_play(tune, error)) {
        err << "minisynth: cannot play " << tune_path << ": " << error << "\n";
        return 1;
    }

    const std::vector<float> samples = render_tune(tune);
    if (!write_wav(path, samples, kEngineSampleRate)) {
        err << "minisynth: could not write " << path << "\n";
        return 1;
    }
    std::size_t notes = 0;
    std::ptrdiff_t cut = 0;
    bool resonant = false;
    for (const Instrument& instrument : tune.instruments) {
        notes += instrument.notes.size();
        cut += std::count_if(instrument.notes.begin(), instrument.notes.end(), [&tune](const TuneNote& note) {
            return runs_past_loop(tune, note);
        });
        resonant = resonant || instrument.resonance > 0.0;
    }
    out << "wrote " << path << ": " << notes << (notes == 1 ? " note" : " notes");
    if (tune.instruments.size() > 1) out << " in " << tune.instruments.size() << " instruments";
    out << ", ";
    if (cut > 0) out << cut << " cut off at the end of the loop, ";
    out << tune.bars << (tune.bars == 1 ? " bar at " : " bars at ") << tune.tempo
        << " beats per minute, " << static_cast<double>(samples.size()) / kEngineSampleRate << " s";
    // The file is longer than the loop when the last release runs past it.
    const std::size_t loop = loop_samples(tune);
    if (samples.size() > loop) {
        const bool echoes = tune.delay && tune.delay->feedback > 0.0;
        out << " with " << static_cast<double>(samples.size() - loop) / kEngineSampleRate << " s of release"
            << (echoes && tune.reverb ? ", echoes and reverb" : echoes ? " and echoes" : tune.reverb ? " and reverb" : "")
            << " after the loop";
    }
    out << ", " << samples.size() << " samples at " << kEngineSampleRate << " per second, 16-bit mono\n";

    // The WAV writer clips what is over full scale, which notes added up
    // can be.
    double peak = 0.0;
    std::size_t clipped = 0;
    for (float sample : samples) {
        const double height = std::fabs(static_cast<double>(sample));
        peak = std::max(peak, height);
        if (height > 1.0) ++clipped;
    }
    if (clipped > 0) {
        err << "minisynth: warning: the notes add up to " << peak << " of full scale at their loudest, and "
            << clipped << (clipped == 1 ? " sample was" : " samples were")
            << " clipped; lower the velocities of the notes that sound together"
            // Resonance makes a note taller than its velocity on its own.
            << (resonant ? ", or the resonance" : "")
            // Echoes add to whatever sounds when they land.
            << (tune.delay && tune.delay->feedback > 0.0 ? ", or the feedback of the delay" : "")
            // And so does the tail of a reverb, the more the longer it is.
            << (tune.reverb ? ", or the time of the reverb" : "") << "\n";
    }
    return 0;
}

int run_open(const std::vector<std::string>& args, std::ostream& out, std::ostream& err,
             const ShowTune& show_tune) {
    if (args.size() != 2) return usage(err);

    const std::string& tune_path = args[1];
    Tune tune;
    std::string error;
    if (!read_tune(tune_path, tune, error)) {
        err << "minisynth: could not read " << tune_path << ": " << error << "\n";
        return 1;
    }
    if (!show_tune) {
        err << "minisynth: could not open a window: this program has none\n";
        return 1;
    }

    // The window shows the notes of the first instrument only.
    const std::size_t notes = tune.instruments.front().notes.size();
    // Each line is flushed, to be read while the window is open.
    WindowEvents events;
    events.opened = [&] {
        out << "showing " << tune_path << ": ";
        if (tune.instruments.size() > 1) {
            out << "the first of its " << tune.instruments.size() << " instruments, ";
        }
        out << notes << (notes == 1 ? " note, " : " notes, ") << tune.bars
            << (tune.bars == 1 ? " bar at " : " bars at ") << tune.tempo
            << " beats per minute; click on the grid to add a note, drag a note to move it or its right edge"
               " to stretch it, right-click a note to delete it, press Ctrl+S to save, close the window or"
               " press Escape to quit"
            << std::endl;
    };
    // A note as a line of a tune file.
    const auto as_line = [](const TuneNote& note) {
        std::ostringstream line;
        line << "note " << note.start << " " << note.length << " " << note_name(note.pitch) << " " << note.velocity;
        return line.str();
    };
    events.note_added = [&](const TuneNote& note) { out << "added " << as_line(note) << std::endl; };
    events.note_moved = [&](const TuneNote& from, const TuneNote& to) {
        out << "moved " << as_line(from) << " to " << as_line(to) << std::endl;
    };
    events.note_stretched = [&](const TuneNote& from, const TuneNote& to) {
        out << "stretched " << as_line(from) << " to " << as_line(to) << std::endl;
    };
    events.note_deleted = [&](const TuneNote& note, std::size_t notes_left) {
        out << "deleted " << as_line(note) << ", " << notes_left << (notes_left == 1 ? " note" : " notes")
            << " left" << std::endl;
    };
    // The tune goes back to the file it was read from, whole: the notes of
    // the first instrument as the window has them and the rest as it was.
    events.save_asked = [&](const Tune& edited) {
        std::string reason;
        if (!write_tune(tune_path, edited, reason)) {
            err << "minisynth: could not save " << tune_path << ": " << reason << std::endl;
            return false;
        }
        std::size_t saved = 0;
        for (const Instrument& instrument : edited.instruments) saved += instrument.notes.size();
        out << "saved " << tune_path << ": " << saved << (saved == 1 ? " note" : " notes");
        if (edited.instruments.size() > 1) out << " in " << edited.instruments.size() << " instruments";
        out << std::endl;
        return true;
    };
    if (!show_tune(tune, "minisynth - " + tune_path, events, error)) {
        err << "minisynth: could not open a window: " << error << "\n";
        return 1;
    }
    return 0;
}

std::string fixed(double value, int decimals) {
    std::ostringstream text;
    text << std::fixed << std::setprecision(decimals) << value;
    return text.str();
}

std::string describe_pitch(const Wav& wav, double peak) {
    const std::size_t count = wav.samples.size();
    if (count == 0) return "none, the file has no samples";
    if (peak == 0.0) return "none, the file is silent";

    const std::size_t measured = std::min(count, kMaxPitchSamples);
    const double measured_seconds = static_cast<double>(measured) / wav.sample_rate;
    const Pitch pitch = strongest_frequency(wav.samples.data(), measured, wav.sample_rate);
    if (!pitch.found) return "none found";

    // With few cycles to go on the measurement drifts: within 0.001 % of the
    // true pitch from 10 cycles, within 1 % from 2, and meaningless below.
    const double cycles = pitch.hz * measured_seconds;
    if (cycles < 2.0) return "none found, under 2 cycles of anything to measure";

    std::string text;
    if (cycles >= 10.0) {
        text = fixed(pitch.hz, 2) + " Hz";
    } else {
        text = "about " + fixed(pitch.hz, pitch.hz >= 100.0 ? 0 : 1) + " Hz";
    }
    text += ", level " + fixed(pitch.level, 4) + " of full scale";
    if (cycles < 10.0) text += ", rough: only " + fixed(cycles, 1) + " cycles to measure";
    if (measured < count) text += ", measured over the first " + fixed(measured_seconds, 2) + " s";
    return text;
}

int run_info(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    if (args.size() != 2) return usage(err);

    const std::string& path = args[1];
    Wav wav;
    std::string error;
    if (!read_wav(path, wav, error)) {
        err << "minisynth: could not read " << path << ": " << error << "\n";
        return 1;
    }

    double peak = 0.0;
    for (float sample : wav.samples) peak = std::max(peak, std::fabs(static_cast<double>(sample)));

    out << path << "\n"
        << "  format   16-bit mono, " << wav.sample_rate << " samples per second\n"
        << "  length   " << static_cast<double>(wav.samples.size()) / wav.sample_rate << " s, "
        << wav.samples.size() << " samples\n"
        << "  peak     " << fixed(peak, 4) << " of full scale, sample value "
        << std::lround(peak * 32767.0) << "\n"
        << "  pitch    " << describe_pitch(wav, peak) << "\n";
    return 0;
}

}  // namespace

int run_command_line(const std::vector<std::string>& args, std::ostream& out, std::ostream& err,
                     const ShowTune& show_tune) {
    if (args.empty()) {
        out << "minisynth " << MINISYNTH_VERSION << "\nminisynth --help lists the commands\n";
        return 0;
    }
    if (args[0] == "--help" || args[0] == "-h") return help(out);
    for (const Tone& kind : kTones) {
        if (args[0] == kind.name) return run_tone(kind, args, out, err);
    }
    if (args[0] == "render") return run_render(args, out, err);
    if (args[0] == "open") return run_open(args, out, err, show_tune);
    if (args[0] == "info") return run_info(args, out, err);
    return usage(err);
}
