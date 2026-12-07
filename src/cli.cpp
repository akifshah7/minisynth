#include "cli.h"

#include "envelope.h"
#include "measure.h"
#include "note.h"
#include "oscillator.h"
#include "wav.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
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
constexpr double kFadeSeconds = 0.005;
// The range of the amp attack knob in the design.
constexpr double kMinAttackSeconds = 0.001;
constexpr double kMaxAttackSeconds = 5.0;
// The most samples `info` looks at to find the pitch: 21.8 s at 48000.
constexpr std::size_t kMaxPitchSamples = std::size_t{1} << 20;

// The test tones: each is a command of its own name that takes the same values.
struct Tone {
    const char* name;
    Wave wave;
};
constexpr Tone kTones[] = {
    {"sine", Wave::Sine}, {"square", Wave::Square}, {"saw", Wave::Saw}, {"triangle", Wave::Triangle}};

std::vector<float> tone(Wave wave, double frequency, double seconds, double amplitude, int sample_rate) {
    const long count = std::lround(seconds * sample_rate);
    std::vector<float> samples(static_cast<std::size_t>(count));
    Oscillator oscillator(wave, frequency, sample_rate);
    for (float& sample : samples) sample = static_cast<float>(amplitude * oscillator.next());
    return samples;
}

// Shapes the start of the tone with the envelope's attack.
void apply_attack(std::vector<float>& samples, double attack_seconds, int sample_rate) {
    Envelope envelope(attack_seconds, sample_rate);
    for (float& sample : samples) sample = static_cast<float>(sample * envelope.next());
}

// Fades the start and the end to silence along a smooth S-curve, so the tone
// neither starts nor stops with a click. The first and last samples become
// exactly zero. A tone too short for two full fades gets two shorter ones.
// With `fade_in` false the start is left alone.
void fade_ends(std::vector<float>& samples, int sample_rate, bool fade_in) {
    const double pi = 3.14159265358979323846;
    const std::size_t wanted = static_cast<std::size_t>(std::lround(kFadeSeconds * sample_rate));
    const std::size_t fade = std::min(wanted, samples.size() / 2);
    for (std::size_t k = 0; k < fade; ++k) {
        const auto gain = static_cast<float>(
            0.5 - 0.5 * std::cos(pi * static_cast<double>(k) / static_cast<double>(fade)));
        if (fade_in) samples[k] *= gain;
        samples[samples.size() - 1 - k] *= gain;
    }
}

bool parse_number(const std::string& text, double& value) {
    if (text.empty()) return false;
    char* end = nullptr;
    const double parsed = std::strtod(text.c_str(), &end);
    if (end != text.c_str() + text.size() || !std::isfinite(parsed)) return false;
    value = parsed;
    return true;
}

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

int usage(std::ostream& err) {
    const char* indent = "usage: ";
    for (const Tone& kind : kTones) {
        err << indent << "minisynth " << kind.name
            << " <file.wav> [pitch] [seconds] [loudness] [rate] [--attack <seconds>]\n";
        indent = "       ";
    }
    err << "           writes that wave, faded in and out over " << kFadeSeconds * 1000.0
        << " ms: " << kDefaultPitchHz << " Hz, " << kDefaultSeconds
        << " second, loudness " << kDefaultLoudness << " (of 0 to 1) and " << kDefaultSampleRate
        << " samples per second unless given\n"
        << "           the pitch is a number of Hz or a note name such as A4 or C#3\n"
        << "           --attack makes the start climb in a straight line over that time, "
        << kMinAttackSeconds << " to " << kMaxAttackSeconds << " seconds, in place of the fade in\n"
        << "       minisynth info <file.wav>\n"
        << "           prints the length, peak and strongest pitch of a WAV file\n";
    return 2;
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

    std::vector<float> samples = tone(kind.wave, pitch_hz, seconds, loudness, sample_rate);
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

int run_command_line(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    if (args.empty()) {
        out << "minisynth\n";
        return 0;
    }
    for (const Tone& kind : kTones) {
        if (args[0] == kind.name) return run_tone(kind, args, out, err);
    }
    if (args[0] == "info") return run_info(args, out, err);
    return usage(err);
}
