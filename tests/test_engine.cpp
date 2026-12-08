#include "check.h"
#include "delay.h"
#include "engine.h"
#include "envelope.h"
#include "filter.h"
#include "note.h"
#include "oscillator.h"
#include "render.h"
#include "reverb.h"
#include "tune.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

// One note written into a row of samples the plain way: from its first
// sample to its last, or to the end of the row, added to what is there.
void write_note(std::vector<float>& samples, const Instrument& instrument, const TuneNote& note,
                const Sounding& at) {
    Oscillator oscillator(instrument.osc1_wave, note_hz(note.pitch), kEngineSampleRate);
    Envelope envelope(instrument.amp_attack, instrument.amp_release, kEngineSampleRate);
    std::optional<HighPass> highpass;
    std::optional<LowPass> lowpass;
    if (instrument.highpass) highpass.emplace(*instrument.highpass, kEngineSampleRate);
    if (instrument.cutoff) lowpass.emplace(*instrument.cutoff, instrument.resonance, kEngineSampleRate);
    for (std::size_t n = at.begin; n < std::min(at.end, samples.size()); ++n) {
        if (n == at.release) envelope.release();
        if (at.stopped && n == *at.stopped) envelope.stop(stop_seconds(instrument));
        if (highpass || lowpass) {
            double wave = note.velocity * oscillator.next();
            if (highpass) wave = highpass->next(wave);
            if (lowpass) wave = lowpass->next(wave);
            samples[n] += static_cast<float>(wave * envelope.next());
            continue;
        }
        const auto wave = static_cast<float>(note.velocity * oscillator.next());
        samples[n] += static_cast<float>(wave * envelope.next());
    }
}

// The delay and the reverb of the tune over a whole row of samples.
void add_echoes_and_reverb(const Tune& tune, std::vector<float>& samples) {
    if (tune.delay && echoes_played(tune.delay->feedback) > 0) {
        Delay delay(tune.delay->seconds, tune.delay->feedback, kEngineSampleRate);
        for (float& sample : samples) sample = delay.next(sample);
    }
    if (tune.reverb) {
        Reverb reverb(*tune.reverb, kEngineSampleRate);
        for (float& sample : samples) sample = reverb.next(sample);
    }
}

// A tune played once through the plain way, with no engine: every note in
// turn written from its first sample to its last into one long row of
// samples, and then the delay and the reverb over the whole row. This is
// how render_tune made a tune before there was an engine, kept here to
// hold the engine against.
std::vector<float> played_plainly(const Tune& tune) {
    const std::size_t echoes =
        tune.delay ? echoes_played(tune.delay->feedback) *
                         delay_samples(tune.delay->seconds, kEngineSampleRate)
                   : 0;
    const std::size_t tail = tune.reverb ? reverb_tail_samples(*tune.reverb, kEngineSampleRate) : 0;
    std::vector<std::vector<Sounding>> sounds;
    std::size_t length = loop_samples(tune);
    for (const Instrument& instrument : tune.instruments) {
        sounds.push_back(soundings(tune, instrument));
        for (const Sounding& at : sounds.back()) length = std::max(length, at.end + echoes + tail);
    }

    std::vector<float> samples(length, 0.0f);
    for (std::size_t i = 0; i < tune.instruments.size(); ++i) {
        const Instrument& instrument = tune.instruments[i];
        for (std::size_t k = 0; k < instrument.notes.size(); ++k) {
            write_note(samples, instrument, instrument.notes[k], sounds[i][k]);
        }
    }
    add_echoes_and_reverb(tune, samples);
    return samples;
}

// The first `length` samples of a tune played round and round, the plain
// way: the loop written out as one long tune. Every note of every pass in
// turn, a loop later in each pass than in the one before and running on
// into the passes after it as far as it sounds, and then the delay and the
// reverb over the whole row.
std::vector<float> played_plainly_round_and_round(const Tune& tune, std::size_t length) {
    const std::size_t loop = loop_samples(tune);
    std::vector<float> samples(length, 0.0f);
    for (const Instrument& instrument : tune.instruments) {
        const std::vector<Sounding> sounds = soundings(tune, instrument, Play::Looped);
        for (std::size_t pass = 0; pass * loop < length; ++pass) {
            for (std::size_t k = 0; k < instrument.notes.size(); ++k) {
                Sounding at = sounds[k];
                at.begin += pass * loop;
                at.release += pass * loop;
                if (at.stopped) *at.stopped += pass * loop;
                at.end += pass * loop;
                write_note(samples, instrument, instrument.notes[k], at);
            }
        }
    }
    add_echoes_and_reverb(tune, samples);
    return samples;
}

// Whether two rows of samples are the same bit for bit. Comparing them as
// numbers would let a 0 pass for a -0.
bool same_bits(const std::vector<float>& one, const std::vector<float>& other) {
    return one.size() == other.size() &&
           (one.empty() || std::memcmp(one.data(), other.data(), one.size() * sizeof(float)) == 0);
}

// The first `length` samples of a tune from the engine, asked for in blocks
// of `block` samples, the last one shorter if need be.
std::vector<float> in_blocks(const Tune& tune, std::size_t length, std::size_t block,
                             Play play = Play::Once) {
    Engine engine(tune, play);
    std::vector<float> samples(length);
    for (std::size_t done = 0; done < length;) {
        const std::size_t count = std::min(block, length - done);
        engine.fill(samples.data() + done, count);
        done += count;
    }
    CHECK(engine.position() == length);
    return samples;
}

// The same in blocks of a different size every time, from none to 700
// samples: the same sizes on every run.
std::vector<float> in_uneven_blocks(const Tune& tune, std::size_t length, std::uint32_t seed,
                                    Play play = Play::Once) {
    Engine engine(tune, play);
    std::vector<float> samples(length);
    for (std::size_t done = 0; done < length;) {
        seed = seed * 1664525u + 1013904223u;
        const std::size_t count = std::min<std::size_t>((seed >> 16) % 701, length - done);
        engine.fill(samples.data() + done, count);
        done += count;
        CHECK(engine.position() == done);
    }
    return samples;
}

Tune read(const std::string& name) {
    Tune tune;
    std::string error;
    CHECK(read_tune(std::string(TUNES_DIR) + "/" + name, tune, error));
    return tune;
}

// Three instruments with a sound each, at a tempo where ticks fall between
// samples. The first plays chords, repeats a note in its release so that
// the repeat stops it, and has a note that is cut off at the end of the
// loop. Its notes are not in the order they begin in.
Tune three_instruments(Wave wave) {
    Tune tune;
    tune.tempo = 133.0;
    tune.bars = 1;

    Instrument chords;
    chords.osc1_wave = wave;
    chords.cutoff = 900.0;
    chords.resonance = 0.4;
    chords.amp_attack = 0.01;
    chords.amp_release = 0.2;
    chords.notes = {{200, 300, 60, 0.1}, {0, 96, 45, 0.2}, {96, 200, 57, 0.15}, {0, 96, 52, 0.15}, {96, 96, 45, 0.2}};

    Instrument lead;
    lead.osc1_wave = Wave::Saw;
    lead.highpass = 500.0;
    lead.amp_attack = 0.002;
    lead.amp_release = 0.05;
    lead.notes = {{0, 40, 69, 0.2}, {96, 40, 45, 0.2}, {200, 40, 76, 0.2}, {300, 20, 69, 0.2}};

    Instrument bell;
    bell.osc1_wave = Wave::Sine;
    bell.amp_attack = 0.001;
    bell.amp_release = 0.4;
    bell.notes = {{48, 12, 84, 0.25}, {340, 44, 88, 0.25}, {341, 1, 12, 1.0}, {342, 1, 131, 1.0}};

    tune.instruments = {chords, lead, bell};
    return tune;
}

// The tunes the engine is tried on: the examples in tunes/, and tunes made
// here with every wave, both filters, repeats, a delay and a reverb.
struct Tried {
    std::string name;
    Tune tune;
};

std::vector<Tried> tunes_to_try() {
    std::vector<Tried> tried;
    for (const char* name : {"scale.txt", "chords.txt", "bass.txt", "octaves.txt", "echo.txt", "room.txt",
                             "duet.txt"}) {
        tried.push_back({name, read(name)});
    }
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        const std::string number = std::to_string(static_cast<int>(wave));
        Tune tune = three_instruments(wave);
        tried.push_back({"three instruments, wave " + number, tune});
        tune.delay = TuneDelay{0.0401, 0.7};
        tried.push_back({"with a delay, wave " + number, tune});
        tune.reverb = 0.3;
        tried.push_back({"with a delay and a reverb, wave " + number, tune});
        tune.delay.reset();
        tried.push_back({"with a reverb, wave " + number, tune});
    }
    // A delay with no feedback, which is no delay.
    Tune dry = three_instruments(Wave::Saw);
    dry.delay = TuneDelay{0.3, 0.0};
    tried.push_back({"a delay with no feedback", dry});
    // 16 notes at once, each a sample apart from the next.
    Tune crowd;
    crowd.tempo = 400.0;
    crowd.instruments.resize(1);
    crowd.instruments[0].amp_release = 0.001;
    for (int k = 0; k < 16; ++k) crowd.instruments[0].notes.push_back({k, 1, 40 + 5 * k, 0.05});
    tried.push_back({"16 short notes", crowd});
    // Nothing to play.
    Tune empty;
    empty.bars = 2;
    tried.push_back({"no instrument", empty});
    empty.instruments.resize(2);
    empty.reverb = 0.2;
    tried.push_back({"instruments without notes", empty});
    return tried;
}

void report(const Tried& tried, const char* what) {
    std::fprintf(stderr, "  for the tune \"%s\", %s\n", tried.name.c_str(), what);
}

// The engine's samples are those of the tune played plainly, bit for bit,
// in one block and in blocks of any size.
void test_any_block_size_gives_the_same_samples() {
    for (const Tried& tried : tunes_to_try()) {
        const std::vector<float> plain = played_plainly(tried.tune);
        const std::size_t length = plain.size();
        CHECK(once_through_samples(tried.tune) == length);
        CHECK(length >= loop_samples(tried.tune));

        const bool whole = same_bits(in_blocks(tried.tune, length, length == 0 ? 1 : length), plain);
        CHECK(whole);
        if (!whole) report(tried, "in one block");
        const bool rendered = same_bits(render_tune(tried.tune), plain);
        CHECK(rendered);
        if (!rendered) report(tried, "from render_tune");

        for (std::size_t block : {1u, 2u, 37u, 64u, 512u, 4096u, 48000u}) {
            const bool same = same_bits(in_blocks(tried.tune, length, block), plain);
            CHECK(same);
            if (!same) report(tried, ("in blocks of " + std::to_string(block)).c_str());
        }
        for (std::uint32_t seed : {1u, 2u, 3u}) {
            const bool same = same_bits(in_uneven_blocks(tried.tune, length, seed), plain);
            CHECK(same);
            if (!same) report(tried, "in uneven blocks");
        }
    }
}

// A block may end on any sample of a note: its first, the first of its
// release, the one it is stopped on, its last. Two A3s, the second on the
// tick the first ends on, so that it stops the first.
void test_blocks_cut_where_a_note_changes() {
    Tune tune;
    tune.tempo = 97.0;
    tune.instruments.resize(1);
    tune.instruments[0].osc1_wave = Wave::Square;
    tune.instruments[0].cutoff = 2000.0;
    tune.instruments[0].amp_release = 0.3;
    tune.instruments[0].notes = {{10, 96, 57, 0.4}, {106, 96, 57, 0.4}};
    const Instrument& instrument = tune.instruments[0];
    const Sounding first = sounding(tune, instrument, instrument.notes[0]);
    const Sounding second = sounding(tune, instrument, instrument.notes[1]);
    CHECK(first.stopped && *first.stopped == second.begin && first.release == second.begin);

    const std::vector<float> plain = played_plainly(tune);
    std::vector<std::size_t> edges;
    for (const Sounding& at : {first, second}) {
        for (std::size_t edge : {at.begin, at.release, at.end}) {
            for (std::size_t near : {edge - 1, edge, edge + 1}) edges.push_back(near);
        }
    }
    edges.push_back(plain.size());
    std::sort(edges.begin(), edges.end());

    Engine engine(tune);
    std::vector<float> samples(plain.size());
    std::size_t done = 0;
    for (std::size_t edge : edges) {
        engine.fill(samples.data() + done, edge - done);
        done = edge;
    }
    CHECK(done == plain.size());
    CHECK(same_bits(samples, plain));
}

// A call writes the samples it was asked for and no others, whatever was
// there, and a call for none writes nothing.
void test_fill_writes_its_block_and_nothing_else() {
    const Tune tune = three_instruments(Wave::Saw);
    const std::vector<float> plain = played_plainly(tune);

    Engine engine(tune);
    CHECK(engine.position() == 0);
    std::vector<float> row(1000, 123.0f);
    engine.fill(row.data() + 100, 0);
    CHECK(engine.position() == 0);
    CHECK(std::all_of(row.begin(), row.end(), [](float sample) { return sample == 123.0f; }));

    engine.fill(row.data() + 100, 800);
    CHECK(engine.position() == 800);
    CHECK(std::equal(row.begin() + 100, row.begin() + 900, plain.begin()));
    CHECK(std::all_of(row.begin(), row.begin() + 100, [](float sample) { return sample == 123.0f; }));
    CHECK(std::all_of(row.begin() + 900, row.end(), [](float sample) { return sample == 123.0f; }));

    // The next call goes on from there, into the same place.
    engine.fill(row.data() + 100, 800);
    CHECK(engine.position() == 1600);
    CHECK(std::equal(row.begin() + 100, row.begin() + 900, plain.begin() + 800));
}

// The engine keeps nothing of the tune it was made from, and two engines
// do not share anything.
void test_the_engine_has_its_own_copy_of_the_tune() {
    auto tune = std::make_unique<Tune>(three_instruments(Wave::Triangle));
    tune->delay = TuneDelay{0.1, 0.5};
    const std::vector<float> plain = played_plainly(*tune);

    Engine engine(*tune);
    Engine other(*tune);
    std::vector<float> samples(plain.size());
    engine.fill(samples.data(), 5000);
    // The tune is changed, and then gone.
    tune->tempo = 60.0;
    tune->instruments[0].osc1_wave = Wave::Sine;
    tune->instruments[1].notes.clear();
    tune->delay.reset();
    engine.fill(samples.data() + 5000, 5000);
    tune.reset();
    engine.fill(samples.data() + 10000, plain.size() - 10000);
    CHECK(same_bits(samples, plain));

    std::vector<float> again(plain.size());
    other.fill(again.data(), again.size());
    CHECK(same_bits(again, plain));
}

// After the last sample of the tune the engine goes on. A tune with no
// delay or reverb is silent from there. One with them has what is left of
// the echoes and the tail, which is too quiet for a 16-bit file.
void test_the_engine_goes_on_after_the_tune() {
    Tune tune = three_instruments(Wave::Square);
    const std::size_t length = once_through_samples(tune);
    Engine engine(tune);
    std::vector<float> samples(length);
    engine.fill(samples.data(), samples.size());
    std::vector<float> after(48000, 1.0f);
    engine.fill(after.data(), after.size());
    CHECK(engine.position() == length + 48000);
    CHECK(std::all_of(after.begin(), after.end(), [](float sample) { return sample == 0.0f; }));

    tune.delay = TuneDelay{0.3, 0.5};
    tune.reverb = 1.0;
    const std::size_t wet_length = once_through_samples(tune);
    CHECK(wet_length > length);
    Engine wet(tune);
    samples.assign(wet_length, 0.0f);
    wet.fill(samples.data(), samples.size());
    wet.fill(after.data(), after.size());
    CHECK(std::all_of(after.begin(), after.end(),
                      [](float sample) { return sample > -0.5f / 32767.0f && sample < 0.5f / 32767.0f; }));
}

// --- Round and round ---

// The samples of one tune from one place up to another.
std::vector<float> stretch(const std::vector<float>& samples, std::size_t from, std::size_t to) {
    return std::vector<float>(samples.begin() + static_cast<std::ptrdiff_t>(from),
                              samples.begin() + static_cast<std::ptrdiff_t>(to));
}

double peak(const std::vector<float>& samples, std::size_t from, std::size_t to) {
    double highest = 0.0;
    for (std::size_t n = from; n < to; ++n) highest = std::max(highest, std::fabs(static_cast<double>(samples[n])));
    return highest;
}

// Three passes and a bit of a tune that goes round and round are the loop
// written out as one long tune and played plainly, bit for bit, in one
// block and in blocks of any size. The first pass is the tune once through.
void test_round_and_round_any_block_size_gives_the_same_samples() {
    for (const Tried& tried : tunes_to_try()) {
        const std::size_t loop = loop_samples(tried.tune);
        const std::size_t length = 3 * loop + 1234;
        const std::vector<float> plain = played_plainly_round_and_round(tried.tune, length);
        CHECK(Engine(tried.tune, Play::Looped).loop_length() == loop);

        const bool whole = same_bits(in_blocks(tried.tune, length, length, Play::Looped), plain);
        CHECK(whole);
        if (!whole) report(tried, "round and round in one block");
        for (std::size_t block : {1u, 37u, 64u, 512u, 4096u, 48000u}) {
            const bool same = same_bits(in_blocks(tried.tune, length, block, Play::Looped), plain);
            CHECK(same);
            if (!same) report(tried, ("round and round in blocks of " + std::to_string(block)).c_str());
        }
        for (std::uint32_t seed : {4u, 5u}) {
            const bool same = same_bits(in_uneven_blocks(tried.tune, length, seed, Play::Looped), plain);
            CHECK(same);
            if (!same) report(tried, "round and round in uneven blocks");
        }

        // Blocks that end on the last sample of a pass, on the first of the
        // next and on the one after.
        Engine engine(tried.tune, Play::Looped);
        std::vector<float> cut(length);
        std::size_t done = 0;
        for (std::size_t edge : {loop - 1, loop, loop + 1, 2 * loop - 1, 2 * loop, 2 * loop + 1, length}) {
            engine.fill(cut.data() + done, edge - done);
            done = edge;
        }
        const bool at_the_loop_point = same_bits(cut, plain);
        CHECK(at_the_loop_point);
        if (!at_the_loop_point) report(tried, "round and round in blocks cut at the loop point");
        CHECK(engine.position() == length);

        const bool first_pass = same_bits(stretch(plain, 0, loop), stretch(played_plainly(tried.tune), 0, loop));
        CHECK(first_pass);
        if (!first_pass) report(tried, "the first pass against the tune once through");
    }
}

Tune one_bar(Wave wave) {
    Tune tune;
    tune.tempo = 120.0;  // a tick is 250 samples and the bar 96000
    tune.bars = 1;
    tune.instruments.resize(1);
    tune.instruments[0].osc1_wave = wave;
    tune.instruments[0].amp_attack = 0.005;
    return tune;
}

// A square that is held from the second beat to the end of the loop, with
// a release of 0.3 seconds, 14400 samples. Once through, the release
// follows the loop. Round and round it is there as well, over the start of
// the next pass, which is silent for its first beat.
void test_a_release_rings_over_the_start_of_the_next_pass() {
    Tune tune = one_bar(Wave::Square);
    tune.instruments[0].amp_release = 0.3;
    tune.instruments[0].notes = {{96, 288, 57, 0.4}};
    const std::vector<float> once = played_plainly(tune);
    CHECK(once.size() == 96000 + 14400);
    const std::vector<float> round = in_blocks(tune, 3 * 96000, 512, Play::Looped);

    // The first pass is the tune once through, and begins in silence.
    CHECK(same_bits(stretch(round, 0, 96000), stretch(once, 0, 96000)));
    CHECK(peak(round, 0, 24000) == 0.0);
    // The second begins with the release of the first, sample for sample
    // what follows the loop once through, and falls silent when it is over.
    CHECK(same_bits(stretch(round, 96000, 110400), stretch(once, 96000, 110400)));
    CHECK(peak(round, 96000, 96480) > 0.35);
    CHECK(peak(round, 110400, 120000) == 0.0);
    // Then the note again, as in the first pass.
    CHECK(same_bits(stretch(round, 120000, 192000), stretch(once, 24000, 96000)));
    // And the third pass is the second.
    CHECK(same_bits(stretch(round, 192000, 288000), stretch(round, 96000, 192000)));
}

// One short saw at the start of the bar, over after 6480 samples, with a
// delay of 1.5 seconds and a feedback of a half. The bar is 2 seconds, so
// the second echo of each note lands a second into the next pass, where
// the first pass has silence.
void test_echoes_ring_over_into_the_next_pass() {
    Tune tune = one_bar(Wave::Saw);
    tune.instruments[0].amp_release = 0.01;
    tune.instruments[0].notes = {{0, 24, 69, 0.5}};
    const std::vector<float> note = played_plainly(tune);
    CHECK(note.size() == 96000 && peak(note, 6480, 96000) == 0.0);
    tune.delay = TuneDelay{1.5, 0.5};
    const std::vector<float> round = in_blocks(tune, 3 * 96000, 512, Play::Looped);

    // The first pass: the note, silence, and its first echo at 1.5 seconds.
    CHECK(same_bits(stretch(round, 0, 6480), stretch(note, 0, 6480)));
    CHECK(peak(round, 6480, 72000) == 0.0);
    // The second: the note again, and a second into it the second echo of
    // the first note, a quarter as tall, where the first pass was silent.
    CHECK(same_bits(stretch(round, 96000, 102480), stretch(note, 0, 6480)));
    bool quarter = true;
    bool half = true;
    for (std::size_t n = 0; n < 6480; ++n) {
        quarter = quarter && round[144000 + n] == 0.25f * note[n];
        half = half && round[72000 + n] == 0.5f * note[n] && round[168000 + n] == 0.5f * note[n];
    }
    CHECK(quarter);
    CHECK(half);
    CHECK(peak(round, 144000, 150480) > 0.1);
    CHECK(peak(round, 150480, 168000) == 0.0);
}

// One short saw that ends with the bar, with a reverb of 2 seconds. Its
// tail rings over the start of the next pass exactly as it rings after the
// loop once through, until the note comes round again.
void test_the_reverb_rings_over_into_the_next_pass() {
    Tune tune = one_bar(Wave::Saw);
    tune.instruments[0].amp_release = 0.01;
    tune.instruments[0].notes = {{360, 24, 69, 0.5}};
    tune.reverb = 2.0;
    const std::vector<float> once = played_plainly(tune);
    CHECK(once.size() == 96480 + 192000);
    const std::vector<float> round = in_blocks(tune, 3 * 96000, 512, Play::Looped);

    CHECK(peak(round, 0, 90000) == 0.0);  // the first pass begins in silence
    CHECK(same_bits(stretch(round, 96000, 186000), stretch(once, 96000, 186000)));
    CHECK(peak(round, 97000, 120000) > 0.01);  // and the second does not
    // From the second note on, the tail of the first is under it.
    CHECK(!same_bits(stretch(round, 186000, 192000), stretch(round, 90000, 96000)));
}

// Round and round, a release that rings past the end of the loop is
// stopped by a repeat of its pitch in the next pass.
void test_a_repeat_in_the_next_pass_stops_a_release() {
    Tune tune = one_bar(Wave::Square);
    Instrument& instrument = tune.instruments[0];
    instrument.amp_release = 0.3;
    // An A3 on the first beat and another on the last, which ends with the
    // loop. Once through the last rings out for 14400 samples.
    instrument.notes = {{0, 96, 57, 0.4}, {288, 96, 57, 0.4}};
    Sounding last = sounding(tune, instrument, instrument.notes[1]);
    CHECK(last.release == 96000 && !last.stopped && last.end == 110400);
    // Round and round the first A3 of the next pass stops it, over the 240
    // samples of the 5 ms attack.
    last = sounding(tune, instrument, instrument.notes[1], Play::Looped);
    CHECK(last.begin == 72000 && last.release == 96000);
    CHECK(last.stopped && *last.stopped == 96000 && last.end == 96240);
    // The first A3 is as it was: its release is over before the second.
    const Sounding first = sounding(tune, instrument, instrument.notes[0], Play::Looped);
    CHECK(first.begin == 0 && first.release == 24000 && !first.stopped && first.end == 38400);
    const std::vector<Sounding> both = soundings(tune, instrument, Play::Looped);
    CHECK(both.size() == 2 && both[1].stopped && both[1].end == 96240 && both[0].end == 38400);

    // So the two are no taller than one where the loop comes round, and the
    // first is gone 240 samples into the next pass.
    const std::vector<float> round = in_blocks(tune, 2 * 96000, 512, Play::Looped);
    CHECK(peak(round, 96000, 110400) <= 0.4 + 1e-6);
    const std::vector<float> once = played_plainly(tune);
    CHECK(same_bits(stretch(round, 96240, 110400), stretch(once, 240, 14400)));
    CHECK(peak(once, 96240, 98400) > 0.35);  // where once through it rings on

    // A note of another pitch at the start of the loop stops nothing.
    instrument.notes[0].pitch = 64;
    last = sounding(tune, instrument, instrument.notes[1], Play::Looped);
    CHECK(!last.stopped && last.end == 110400);
    // Nor does a repeat that comes after the release is over.
    instrument.notes[0] = {96, 96, 57, 0.4};
    last = sounding(tune, instrument, instrument.notes[1], Play::Looped);
    CHECK(!last.stopped && last.end == 110400);
    // A repeat in the same pass comes first.
    instrument.amp_release = 2.5;
    instrument.notes = {{0, 96, 57, 0.4}, {96, 96, 57, 0.4}, {288, 96, 60, 0.4}};
    CHECK(*sounding(tune, instrument, instrument.notes[0], Play::Looped).stopped == 24000);
    // The second A3 has none after it in its pass: the first A3 of the
    // next pass stops it. And the C4 is stopped by itself.
    CHECK(*sounding(tune, instrument, instrument.notes[1], Play::Looped).stopped == 96000);
    CHECK(*sounding(tune, instrument, instrument.notes[2], Play::Looped).stopped == 96000 + 72000);
    CHECK(!sounding(tune, instrument, instrument.notes[1]).stopped);

    // A release that is over as soon as the stop would be is left alone.
    instrument.amp_release = 0.001;
    instrument.notes = {{0, 96, 57, 0.4}, {288, 96, 57, 0.4}};
    last = sounding(tune, instrument, instrument.notes[1], Play::Looped);
    CHECK(!last.stopped && last.end == 96048);
}

// A note is repeated by itself a loop later. With a release of 5 seconds
// in a bar of 2, a single note would be under itself two and three times
// over. It is stopped when it comes round, so it never is.
void test_a_note_is_stopped_by_itself_a_loop_later() {
    Tune tune = one_bar(Wave::Square);
    Instrument& instrument = tune.instruments[0];
    instrument.amp_release = 5.0;
    instrument.notes = {{0, 96, 57, 0.4}};
    CHECK(sounding(tune, instrument, instrument.notes[0]).end == 24000 + 240000);
    const Sounding at = sounding(tune, instrument, instrument.notes[0], Play::Looped);
    CHECK(at.stopped && *at.stopped == 96000 && at.end == 96240);

    const std::vector<float> round = in_blocks(tune, 4 * 96000, 4096, Play::Looped);
    CHECK(peak(round, 0, round.size()) <= 0.4 + 1e-6);
    // Still ringing at the end of each pass, and every pass after the first
    // is the same.
    CHECK(peak(round, 95000, 96000) > 0.25);
    CHECK(same_bits(stretch(round, 2 * 96000, 3 * 96000), stretch(round, 96000, 2 * 96000)));
    CHECK(same_bits(stretch(round, 3 * 96000, 4 * 96000), stretch(round, 96000, 2 * 96000)));
    std::string error;
    CHECK(can_play(tune, error, Play::Looped));
}

Tune parsed(const std::string& text) {
    Tune tune;
    std::string error;
    CHECK(parse_tune(text, tune, error));
    return tune;
}

// The lines of `count` notes that start on the same tick, a semitone apart.
std::string chord_lines(int count, int start, int length) {
    const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    std::string lines;
    for (int k = 0; k < count; ++k) {
        lines += "note " + std::to_string(start) + " " + std::to_string(length) + " " + names[k % 12] +
                 std::to_string(3 + k / 12) + " 0.05\n";
    }
    return lines;
}

// Round and round, the notes that ring on from the pass before count
// against the 16 voices. In these the notes begin on line 6.
void test_notes_that_ring_over_count_against_the_voices() {
    const std::string head = "minisynth 1\ntempo 120\nbars 1\ninstrument\n";
    std::string error;

    // 16 notes on the first beat and one on the last, which ends with the
    // loop and rings for 0.3 seconds: 16 at once, once through. Round and
    // round it is still ringing when the 16 begin again, and the last of
    // them written is the 17th.
    const Tune ringing = parsed(head + "amp_release 0.3\n" + chord_lines(16, 0, 96) + "note 288 96 C6 0.05\nend\n");
    CHECK(can_play(ringing, error));
    CHECK(!can_play(ringing, error, Play::Looped));
    CHECK(error == "line 21: this is the 17th note sounding at once when the loop comes round, counting "
                   "those still fading out from the pass before; the instrument has 16 voices, and which "
                   "note gives way to a new one is not decided yet");

    // With a release that is over by the end of the loop there are 16.
    const Tune over = parsed(head + "amp_release 0.3\n" + chord_lines(16, 0, 96) + "note 200 96 C6 0.05\nend\n");
    CHECK(can_play(over, error, Play::Looped));
    // A release of 48 samples that begins with the end of the loop is 48
    // samples too long. A tick earlier it is over in time.
    CHECK(!can_play(parsed(head + "amp_release 0.001\n" + chord_lines(16, 0, 96) + "note 288 96 C6 0.05\nend\n"),
                    error, Play::Looped));
    CHECK(can_play(parsed(head + "amp_release 0.001\n" + chord_lines(16, 0, 96) + "note 288 95 C6 0.05\nend\n"),
                   error, Play::Looped));
    // 15 on the first beat leave a voice for it.
    CHECK(can_play(parsed(head + "amp_release 0.3\n" + chord_lines(15, 0, 96) + "note 288 96 C6 0.05\nend\n"),
                   error, Play::Looped));
    // A note that is stopped where the loop comes round has its voice for
    // the 240 samples it takes to fall silent: a C3 that rings into the 16,
    // of which the first is a C3.
    CHECK(!can_play(parsed(head + "amp_release 0.3\n" + chord_lines(16, 0, 96) + "note 288 96 C3 0.05\nend\n"),
                    error, Play::Looped));
    CHECK(error.find("line 21: this is the 17th note sounding at once when the loop comes round") == 0);

    // The voices of another instrument are its own, round and round too.
    const std::string other = "instrument\namp_release 0.3\nnote 288 96 C6 0.05\nend\n";
    CHECK(can_play(parsed(head + "amp_release 0.3\n" + chord_lines(16, 0, 96) + "end\n" + other), error,
                   Play::Looped));
    CHECK(!can_play(parsed(head + "amp_release 0.3\n" + chord_lines(16, 0, 96) + "note 288 96 C6 0.05\nend\n" +
                           other),
                    error, Play::Looped));
    CHECK(error.find("line 21: this is the 17th note sounding at once in its instrument when the loop "
                     "comes round, counting") == 0);

    // A tune with a note too many once through has it round and round as
    // well, and is told so in the same words.
    const Tune crowded = parsed(head + "amp_release 0.001\n" + chord_lines(17, 0, 96) + "end\n");
    std::string once;
    CHECK(!can_play(crowded, once));
    CHECK(!can_play(crowded, error, Play::Looped));
    CHECK(error == once && error.find("line 22: this is the 17th note sounding at once, counting") == 0);

    // A tune that was not read from a file has no line to name.
    Tune built = one_bar(Wave::Sine);
    built.instruments[0].amp_release = 0.3;
    for (int k = 0; k < 16; ++k) built.instruments[0].notes.push_back({0, 96, 48 + k, 0.05});
    built.instruments[0].notes.push_back({288, 96, 84, 0.05});
    CHECK(can_play(built, error));
    CHECK(!can_play(built, error, Play::Looped));
    CHECK(error.find("this is the 17th note sounding at once when the loop comes round") == 0);
}

// The engine counts on through the passes, and a tune with nothing to play
// goes round in silence.
void test_position_counts_on_through_the_passes() {
    Engine engine(three_instruments(Wave::Saw), Play::Looped);
    const std::size_t loop = engine.loop_length();
    CHECK(loop == loop_samples(three_instruments(Wave::Saw)));
    std::vector<float> samples(5 * loop + 17);
    engine.fill(samples.data(), samples.size());
    CHECK(engine.position() == 5 * loop + 17);
    CHECK(engine.position() % engine.loop_length() == 17);
    // The fifth pass sounds, where the tune once through has long ended.
    CHECK(peak(samples, 4 * loop, 5 * loop) > 0.1);

    Tune empty;
    empty.instruments.resize(2);
    Engine silent(empty, Play::Looped);
    std::vector<float> nothing(3 * silent.loop_length() + 5, 1.0f);
    silent.fill(nothing.data(), nothing.size());
    CHECK(peak(nothing, 0, nothing.size()) == 0.0);
    CHECK(silent.position() == nothing.size());

    // Once through, the engine knows the loop as well.
    CHECK(Engine(three_instruments(Wave::Saw)).loop_length() == loop);
}

}  // namespace

int main() {
    test_any_block_size_gives_the_same_samples();
    test_blocks_cut_where_a_note_changes();
    test_fill_writes_its_block_and_nothing_else();
    test_the_engine_has_its_own_copy_of_the_tune();
    test_the_engine_goes_on_after_the_tune();

    test_round_and_round_any_block_size_gives_the_same_samples();
    test_a_release_rings_over_the_start_of_the_next_pass();
    test_echoes_ring_over_into_the_next_pass();
    test_the_reverb_rings_over_into_the_next_pass();
    test_a_repeat_in_the_next_pass_stops_a_release();
    test_a_note_is_stopped_by_itself_a_loop_later();
    test_notes_that_ring_over_count_against_the_voices();
    test_position_counts_on_through_the_passes();
    return check_result();
}
