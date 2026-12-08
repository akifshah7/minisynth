#include "check.h"
#include "delay.h"
#include "filter.h"
#include "measure.h"
#include "note.h"
#include "oscillator.h"
#include "render.h"
#include "reverb.h"
#include "tune.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace {

const double kPi = 3.14159265358979323846;

// The lines every tune needs around its notes and knobs.
std::string tune_text(const std::string& instrument_lines, const std::string& tempo = "120",
                      const std::string& bars = "2") {
    return "minisynth 1\ntempo " + tempo + "\nbars " + bars + "\ninstrument\n" + instrument_lines +
           "end\n";
}

Tune parsed(const std::string& text) {
    Tune tune;
    std::string error;
    CHECK(parse_tune(text, tune, error));
    CHECK(error.empty());
    // A tune that was read has an instrument. One that was not gets one
    // here, so that the checks which look at it fail and do not crash.
    if (tune.instruments.empty()) tune.instruments.resize(1);
    return tune;
}

// The first instrument of a tune file, which is the only one of most.
Instrument parsed_instrument(const std::string& text) {
    return parsed(text).instruments[0];
}

// Checks that the text is refused with a reason that begins with `where`
// and mentions `what`, and that the tune passed in is left alone.
void check_refused(const std::string& text, const std::string& where, const std::string& what) {
    Tune tune;
    tune.bars = 1234;
    std::string error;
    const bool read = parse_tune(text, tune, error);
    CHECK(!read);
    CHECK(tune.bars == 1234);
    CHECK(tune.instruments.empty());
    const bool as_expected = error.compare(0, where.size(), where) == 0 &&
                             error.find(what) != std::string::npos;
    CHECK(as_expected);
    if (read || !as_expected) {
        std::fprintf(stderr, "  for the tune:\n%s  expected \"%s\" ... \"%s\", got \"%s\"\n",
                     text.c_str(), where.c_str(), what.c_str(), error.c_str());
    }
}

void test_reads_tempo_bars_knobs_and_notes() {
    const Tune tune = parsed("minisynth 1\n"
                             "tempo 90\n"
                             "bars 3\n"
                             "\n"
                             "instrument\n"
                             "  osc1_wave square\n"
                             "  highpass 150\n"
                             "  cutoff 1200.5\n"
                             "  resonance 0.3\n"
                             "  amp_attack 0.25\n"
                             "  amp_release 0.4\n"
                             "\n"
                             "  # note  start  length  pitch  velocity\n"
                             "  note 0   96  C4 0.8\n"
                             "  note 96  48  F#3 0.25\n"
                             "  note 1056 96 A4 1\n"
                             "end\n");
    CHECK(tune.tempo == 90.0);
    CHECK(tune.bars == 3);
    CHECK(loop_ticks(tune) == 1152);
    CHECK(tune.instruments.size() == 1);
    const Instrument& instrument = tune.instruments[0];
    CHECK(instrument.osc1_wave == Wave::Square);
    CHECK(instrument.cutoff && *instrument.cutoff == 1200.5);
    CHECK(instrument.resonance == 0.3);
    CHECK(instrument.highpass && *instrument.highpass == 150.0);
    CHECK(instrument.amp_attack == 0.25);
    CHECK(instrument.amp_release == 0.4);
    const std::vector<TuneNote>& notes = instrument.notes;
    CHECK(notes.size() == 3);
    if (notes.size() != 3) return;
    CHECK(notes[0].start == 0 && notes[0].length == 96);
    CHECK(notes[0].pitch == 60 && notes[0].velocity == 0.8);
    CHECK(notes[1].start == 96 && notes[1].length == 48);
    CHECK(notes[1].pitch == 54 && notes[1].velocity == 0.25);
    // The last note ends exactly at the end of the loop.
    CHECK(notes[2].start == 1056 && notes[2].length == 96);
    CHECK(notes[2].pitch == 69 && notes[2].velocity == 1.0);
    // Each note remembers the line it was written on.
    CHECK(notes[0].line == 14 && notes[1].line == 15 && notes[2].line == 16);
}

void test_each_wave_name() {
    CHECK(parsed_instrument(tune_text("osc1_wave saw\n")).osc1_wave == Wave::Saw);
    CHECK(parsed_instrument(tune_text("osc1_wave square\n")).osc1_wave == Wave::Square);
    CHECK(parsed_instrument(tune_text("osc1_wave triangle\n")).osc1_wave == Wave::Triangle);
    CHECK(parsed_instrument(tune_text("osc1_wave sine\n")).osc1_wave == Wave::Sine);
}

void test_missing_knobs_take_their_defaults() {
    const Tune tune = parsed(tune_text("note 0 96 C4 0.8\n"));
    CHECK(tune.instruments[0].osc1_wave == Wave::Saw);
    CHECK(tune.instruments[0].amp_attack == 0.005);
    CHECK(tune.instruments[0].amp_release == 0.3);
    // There is no cutoff unless the file gives one: the tune is not filtered.
    CHECK(!tune.instruments[0].cutoff);
    CHECK(tune.instruments[0].resonance == 0.0);
    CHECK(tune.instruments[0].notes.size() == 1);
    // There is no delay and no reverb unless the file gives one.
    CHECK(!tune.delay);
    CHECK(!tune.reverb);
    // A cutoff alone has no resonance.
    CHECK(parsed_instrument(tune_text("cutoff 800\n")).resonance == 0.0);
    // There is no high-pass unless the file gives one, with a cutoff or
    // without, and a high-pass brings no low-pass with it.
    CHECK(!tune.instruments[0].highpass);
    CHECK(!parsed_instrument(tune_text("cutoff 800\n")).highpass);
    CHECK(!parsed_instrument(tune_text("highpass 200\n")).cutoff);

    // An instrument may have no notes at all.
    CHECK(parsed_instrument(tune_text("")).notes.empty());
}

void test_layout_is_free() {
    // Tabs, spaces at either end, blank lines, comments, Windows line ends
    // and no line end after the last line.
    const Tune tune = parsed("minisynth 1\r\n"
                             "# a comment\r\n"
                             "   \t  # an indented comment\r\n"
                             "\r\n"
                             "\ttempo\t\t150  \r\n"
                             "instrument\r\n"
                             "note   0\t24   C#5   0.5\r\n"
                             "#note 24 24 D5 0.5\r\n"
                             "  end  \r\n"
                             "bars 1");
    CHECK(tune.tempo == 150.0);
    CHECK(tune.bars == 1);
    CHECK(tune.instruments[0].notes.size() == 1);
    CHECK(!tune.instruments[0].notes.empty() && tune.instruments[0].notes[0].pitch == 73);

    // Tempo and bars may come after the instrument, and in either order.
    const Tune late = parsed("minisynth 1\ninstrument\nnote 700 68 C4 1\nend\nbars 2\ntempo 60.5\n");
    CHECK(late.tempo == 60.5);
    CHECK(late.bars == 2);
    CHECK(late.instruments[0].notes.size() == 1);
}

void test_notes_come_out_in_playing_order() {
    const Tune tune = parsed(tune_text("note 192 96 E4 0.3\nnote 0 96 C4 0.1\nnote 96 96 D4 0.2\n"));
    CHECK(tune.instruments[0].notes.size() == 3);
    if (tune.instruments[0].notes.size() != 3) return;
    CHECK(tune.instruments[0].notes[0].pitch == 60 && tune.instruments[0].notes[0].velocity == 0.1);
    CHECK(tune.instruments[0].notes[1].pitch == 62 && tune.instruments[0].notes[1].velocity == 0.2);
    CHECK(tune.instruments[0].notes[2].pitch == 64 && tune.instruments[0].notes[2].velocity == 0.3);
}

void test_limits_of_the_values() {
    CHECK(parsed(tune_text("", "20")).tempo == 20.0);
    CHECK(parsed(tune_text("", "400")).tempo == 400.0);
    CHECK(parsed(tune_text("", "120", "1")).bars == 1);
    CHECK(parsed(tune_text("", "120", "64")).bars == 64);
    CHECK(parsed_instrument(tune_text("amp_attack 0.001\n")).amp_attack == 0.001);
    CHECK(parsed_instrument(tune_text("amp_attack 5\n")).amp_attack == 5.0);
    CHECK(parsed_instrument(tune_text("amp_release 0.001\n")).amp_release == 0.001);
    CHECK(parsed_instrument(tune_text("amp_release 5\n")).amp_release == 5.0);
    CHECK(parsed_instrument(tune_text("cutoff 20\n")).cutoff == 20.0);
    CHECK(parsed_instrument(tune_text("cutoff 18000\n")).cutoff == 18000.0);
    CHECK(parsed_instrument(tune_text("cutoff 800\nresonance 0\n")).resonance == 0.0);
    CHECK(parsed_instrument(tune_text("cutoff 800\nresonance 1\n")).resonance == 1.0);
    CHECK(parsed_instrument(tune_text("highpass 20\n")).highpass == 20.0);
    CHECK(parsed_instrument(tune_text("highpass 18000\n")).highpass == 18000.0);
    // The high-pass may be above the low-pass, though little is then left.
    const Tune crossed = parsed(tune_text("cutoff 200\nhighpass 4000.5\n"));
    CHECK(crossed.instruments[0].cutoff == 200.0 && crossed.instruments[0].highpass == 4000.5);
    // The two may come in either order.
    const Tune swapped = parsed(tune_text("resonance 0.75\nnote 0 96 C4 0.8\ncutoff 440\n"));
    CHECK(swapped.instruments[0].resonance == 0.75 && swapped.instruments[0].cutoff == 440.0);

    // The delay, before the instrument or after it.
    const Tune echoed = parsed("minisynth 1\ntempo 120\ndelay 0.375 0.45\nbars 2\ninstrument\nend\n");
    CHECK(echoed.delay && echoed.delay->seconds == 0.375 && echoed.delay->feedback == 0.45);
    const Tune late = parsed(tune_text("note 0 96 C4 0.8\n") + "  delay 2 0.9\n");
    CHECK(late.delay && late.delay->seconds == 2.0 && late.delay->feedback == 0.9);
    const Tune least = parsed(tune_text("") + "delay 0.001 0\n");
    CHECK(least.delay && least.delay->seconds == 0.001 && least.delay->feedback == 0.0);

    // The reverb, before the instrument or after it, with a delay or
    // without.
    const Tune roomy = parsed("minisynth 1\ntempo 120\nreverb 2.5\nbars 2\ninstrument\nend\n");
    CHECK(roomy.reverb == 2.5 && !roomy.delay);
    const Tune both = parsed(tune_text("note 0 96 C4 0.8\n") + "reverb 10\ndelay 0.25 0.5\n");
    CHECK(both.reverb == 10.0 && both.delay);
    CHECK(parsed(tune_text("") + "reverb 0.2\n").reverb == 0.2);

    const std::vector<TuneNote> notes = parsed_instrument(tune_text("note 0 1 C0 0\nnote 1 767 B9 1\n")).notes;
    CHECK(notes.size() == 2);
    if (notes.size() != 2) return;
    CHECK(notes[0].length == 1 && notes[0].pitch == 12 && notes[0].velocity == 0.0);
    CHECK(notes[1].length == 767 && notes[1].pitch == 131 && notes[1].velocity == 1.0);
}

void test_first_line_must_be_the_format() {
    check_refused("", "the file is empty", "");
    check_refused("\nminisynth 1\ntempo 120\n", "line 1: ", "begins with the line \"minisynth 1\"");
    check_refused("# my tune\nminisynth 1\n", "line 1: ", "begins with the line \"minisynth 1\"");
    check_refused("tempo 120\nbars 2\n", "line 1: ", "begins with the line \"minisynth 1\"");
    check_refused("minisynth\n", "line 1: ", "begins with the line \"minisynth 1\"");
    check_refused("minisynth 1 2\n", "line 1: ", "begins with the line \"minisynth 1\"");
    check_refused("Minisynth 1\n", "line 1: ", "begins with the line \"minisynth 1\"");
    check_refused("minisynth 2\ntempo 120\n", "line 1: ", "only format 1 is understood");
    check_refused("minisynth 1.0\ntempo 120\n", "line 1: ", "only format 1 is understood");
}

// Editors on Windows often begin a UTF-8 file with a byte-order mark, three
// bytes that are not shown. Without skipping it the first word would be
// read as those bytes and "minisynth", and line 1 refused.
void test_a_byte_order_mark_at_the_start_is_skipped() {
    const std::string mark = "\xEF\xBB\xBF";
    const std::string text = tune_text("amp_release 0.1\nnote 0 96 C4 0.8\nnote 96 96 F#3 0.5\n");
    std::string windows = text;  // with Windows line ends as well
    for (std::size_t at = windows.find('\n'); at != std::string::npos; at = windows.find('\n', at + 2)) {
        windows.insert(at, "\r");
    }
    const Tune plain = parsed(text);
    for (const std::string& marked : {mark + text, mark + windows}) {
        const Tune tune = parsed(marked);
        CHECK(tune.tempo == plain.tempo && tune.bars == plain.bars && tune.instruments[0].amp_release == 0.1);
        const std::vector<TuneNote>& notes = tune.instruments[0].notes;
        const std::vector<TuneNote>& plain_notes = plain.instruments[0].notes;
        CHECK(notes.size() == 2);
        if (notes.size() != 2) continue;
        for (std::size_t k = 0; k < 2; ++k) {
            CHECK(notes[k].start == plain_notes[k].start && notes[k].pitch == plain_notes[k].pitch &&
                  notes[k].length == plain_notes[k].length &&
                  notes[k].velocity == plain_notes[k].velocity &&
                  notes[k].line == plain_notes[k].line);
        }
    }

    // The lines are counted as without it, and what follows it must still
    // be the format line.
    check_refused(mark + tune_text("note 0 96 H4 0.8\n"), "line 5: ", "the pitch of a note");
    check_refused(mark, "the file is empty", "");
    check_refused(mark + "\nminisynth 1\ntempo 120\n", "line 1: ", "begins with the line \"minisynth 1\"");
    check_refused(mark + "minisynth 2\ntempo 120\n", "line 1: ", "only format 1 is understood");
    // Only one, and only at the very start of the file.
    check_refused(mark + mark + text, "line 1: ", "begins with the line \"minisynth 1\"");
    check_refused(" " + mark + text, "line 1: ", "begins with the line \"minisynth 1\"");
    check_refused("minisynth 1\n" + mark + "tempo 120\nbars 1\ninstrument\nend\n", "line 2: ",
                  "is not a word of the tune file");
    // Part of one is not one.
    check_refused("\xEF\xBB" + text, "line 1: ", "begins with the line \"minisynth 1\"");
}

void test_bad_lines_are_refused_with_their_line_number() {
    // Words that are not in the format, and words in the wrong place.
    check_refused(tune_text("vibrato 3\n"), "line 5: ", "\"vibrato\" is not a word of the tune file");
    check_refused(tune_text("Note 0 96 C4 0.8\n"), "line 5: ", "\"Note\" is not a word");
    check_refused(tune_text("note 0 96 C4 0.8 # the first\n"), "line 5: ", "with 4 values, not 7");
    check_refused("minisynth 1\ntempo 120\nnote 0 96 C4 0.8\n", "line 3: ",
                  "\"note\" belongs between \"instrument\" and \"end\"");
    check_refused("minisynth 1\nosc1_wave saw\n", "line 2: ", "\"osc1_wave\" belongs between");
    check_refused("minisynth 1\ncutoff 800\n", "line 2: ", "\"cutoff\" belongs between");
    check_refused("minisynth 1\n\nend\n", "line 3: ", "\"end\" belongs between");
    check_refused(tune_text("tempo 100\n"), "line 5: ", "\"tempo\" belongs outside the instrument");
    check_refused(tune_text("bars 4\n"), "line 5: ", "\"bars\" belongs outside the instrument");

    // Tempo and bars.
    for (const char* bad : {"19.9", "400.5", "0", "-120", "fast", "120bpm", "nan", "inf"}) {
        check_refused(tune_text("", bad), "line 2: ", "the tempo must be a number of beats per minute from 20 to 400");
    }
    check_refused(tune_text("", ""), "line 2: ", "\"tempo\" is followed by one value, not none");
    check_refused(tune_text("", "120 4"), "line 2: ", "\"tempo\" is followed by one value, not 2");
    for (const char* bad : {"0", "65", "1.5", "2.0", "-1", "+2", "two", "99999999999999999999"}) {
        check_refused(tune_text("", "120", bad), "line 3: ", "bars must be a whole number from 1 to 64");
    }
    check_refused(tune_text("", "120", ""), "line 3: ", "\"bars\" is followed by one value, not none");
    check_refused("minisynth 1\ntempo 120\nbars 2\n\ntempo 120\n", "line 5: ",
                  "\"tempo\" is already given on line 2");
    check_refused("minisynth 1\ntempo 120\nbars 2\ninstrument\nend\nbars 2\n", "line 6: ",
                  "\"bars\" is already given on line 3");

    // The delay.
    for (const char* bad : {"0", "0.0009", "2.001", "-0.25", "long", "0.25s", "nan", "inf"}) {
        check_refused("minisynth 1\ndelay " + std::string(bad) + " 0.5\n", "line 2: ",
                      "the time of a delay must be a number of seconds from 0.001 to 2, not \"" +
                          std::string(bad) + "\"");
    }
    for (const char* bad : {"-0.1", "0.91", "1", "50%", "half", "nan"}) {
        check_refused("minisynth 1\ndelay 0.25 " + std::string(bad) + "\n", "line 2: ",
                      "the feedback of a delay must be a number from 0 to 0.9, not \"" +
                          std::string(bad) + "\"");
    }
    check_refused("minisynth 1\ndelay\n", "line 2: ",
                  "a delay is written \"delay <seconds> <feedback>\", with 2 values, not none");
    check_refused("minisynth 1\ndelay 0.25\n", "line 2: ", "with 2 values, not 1");
    check_refused("minisynth 1\ndelay 0.25 0.5 0.5\n", "line 2: ", "with 2 values, not 3");
    check_refused("minisynth 1\ndelay 0.25 0.5\ntempo 120\ndelay 0.25 0.5\n", "line 4: ",
                  "\"delay\" is already given on line 2");
    check_refused(tune_text("delay 0.25 0.5\n"), "line 5: ", "\"delay\" belongs outside the instrument");

    // The reverb.
    for (const char* bad : {"0", "0.19", "10.01", "-2", "long", "2s", "nan", "inf"}) {
        check_refused("minisynth 1\nreverb " + std::string(bad) + "\n", "line 2: ",
                      "the time of a reverb must be a number of seconds from 0.2 to 10, not \"" +
                          std::string(bad) + "\"");
    }
    check_refused("minisynth 1\nreverb\n", "line 2: ", "\"reverb\" is followed by one value, not none");
    check_refused("minisynth 1\nreverb 2 0.5\n", "line 2: ", "\"reverb\" is followed by one value, not 2");
    check_refused("minisynth 1\nreverb 2\ntempo 120\nreverb 2\n", "line 4: ",
                  "\"reverb\" is already given on line 2");
    check_refused(tune_text("reverb 2\n"), "line 5: ", "\"reverb\" belongs outside the instrument");

    // The instrument and its end.
    check_refused("minisynth 1\ninstrument 1\n", "line 2: ", "\"instrument\" stands alone");
    check_refused(tune_text("end now\n"), "line 5: ", "\"end\" stands alone");
    check_refused(tune_text("instrument\n"), "line 5: ", "the instrument that begins on line 4 has no \"end\" yet");

    // The six knobs that are built.
    for (const char* bad : {"Saw", "sin", "noise", "0", "saw,"}) {
        check_refused(tune_text(std::string("osc1_wave ") + bad + "\n"), "line 5: ",
                      "osc1_wave must be saw, square, triangle or sine");
    }
    check_refused(tune_text("osc1_wave\n"), "line 5: ", "\"osc1_wave\" is followed by one value, not none");
    check_refused(tune_text("osc1_wave saw square\n"), "line 5: ", "is followed by one value, not 2");
    for (const char* bad : {"0", "0.0009", "5.001", "-0.1", "quick", "0.1s"}) {
        check_refused(tune_text(std::string("amp_attack ") + bad + "\n"), "line 5: ",
                      "amp_attack must be a number of seconds from 0.001 to 5");
    }
    for (const char* bad : {"0", "0.0009", "5.001", "-0.1", "slow", "0.1s"}) {
        check_refused(tune_text(std::string("amp_release ") + bad + "\n"), "line 5: ",
                      "amp_release must be a number of seconds from 0.001 to 5");
    }
    check_refused(tune_text("amp_release\n"), "line 5: ", "\"amp_release\" is followed by one value, not none");
    for (const char* bad : {"19.9", "18000.5", "0", "-800", "low", "800Hz", "nan", "inf", "A4"}) {
        check_refused(tune_text(std::string("cutoff ") + bad + "\n"), "line 5: ",
                      "cutoff must be a number of Hz from 20 to 18000, not \"" + std::string(bad) + "\"");
    }
    check_refused(tune_text("cutoff\n"), "line 5: ", "\"cutoff\" is followed by one value, not none");
    check_refused(tune_text("cutoff 800 0.3\n"), "line 5: ", "\"cutoff\" is followed by one value, not 2");
    check_refused(tune_text("cutoff 800\nnote 0 96 C4 0.8\ncutoff 800\n"), "line 7: ",
                  "\"cutoff\" is already given on line 5");
    for (const char* bad : {"19.9", "18000.5", "0", "-200", "on", "200Hz", "nan", "inf", "A3"}) {
        check_refused(tune_text(std::string("highpass ") + bad + "\n"), "line 5: ",
                      "highpass must be a number of Hz from 20 to 18000, not \"" + std::string(bad) + "\"");
    }
    check_refused(tune_text("highpass\n"), "line 5: ", "\"highpass\" is followed by one value, not none");
    check_refused(tune_text("highpass 200 12\n"), "line 5: ", "\"highpass\" is followed by one value, not 2");
    check_refused(tune_text("highpass 200\ncutoff 800\nhighpass 300\n"), "line 7: ",
                  "\"highpass\" is already given on line 5");
    check_refused("minisynth 1\nhighpass 200\n", "line 2: ", "\"highpass\" belongs between");
    // The resonance is the low-pass filter's: a high-pass does not stand
    // in for the cutoff it needs.
    check_refused(tune_text("highpass 200\nresonance 0.3\n"), "line 6: ",
                  "\"resonance\" needs a \"cutoff\" line");
    for (const char* bad : {"-0.1", "1.01", "2", "high", "50%", "nan", "inf"}) {
        check_refused(tune_text(std::string("cutoff 800\nresonance ") + bad + "\n"), "line 6: ",
                      "resonance must be a number from 0 to 1, not \"" + std::string(bad) + "\"");
    }
    check_refused(tune_text("cutoff 800\nresonance\n"), "line 6: ",
                  "\"resonance\" is followed by one value, not none");
    check_refused(tune_text("cutoff 800\nresonance 0.3\nresonance 0.3\n"), "line 7: ",
                  "\"resonance\" is already given on line 6");
    // A tune with no cutoff is not filtered, so it can have no resonance:
    // not even one of 0.
    check_refused(tune_text("osc1_wave saw\nresonance 0.3\nnote 0 96 C4 0.8\n"), "line 6: ",
                  "\"resonance\" needs a \"cutoff\" line in the same instrument: one without a cutoff "
                  "is not filtered");
    check_refused(tune_text("resonance 0\n"), "line 5: ", "\"resonance\" needs a \"cutoff\" line");
    check_refused(tune_text("amp_release 0.1\nnote 0 96 C4 0.8\namp_release 0.1\n"), "line 7: ",
                  "\"amp_release\" is already given on line 5");
    check_refused(tune_text("osc1_wave saw\nnote 0 96 C4 0.8\nosc1_wave saw\n"), "line 7: ",
                  "\"osc1_wave\" is already given on line 5");
    check_refused(tune_text("amp_attack 0.1\namp_attack 0.2\n"), "line 6: ",
                  "\"amp_attack\" is already given on line 5");

    // The values of a note.
    check_refused(tune_text("note\n"), "line 5: ", "with 4 values, not none");
    check_refused(tune_text("note 0 96 C4\n"), "line 5: ", "with 4 values, not 3");
    check_refused(tune_text("note 0 96 C4 0.8 1\n"), "line 5: ", "with 4 values, not 5");
    for (const char* bad : {"-1", "0.5", "1e2", "+0", "C4", "0x10"}) {
        check_refused(tune_text(std::string("note ") + bad + " 96 C4 0.8\n"), "line 5: ",
                      "the start of a note must be a whole number of ticks, 0 or more");
    }
    for (const char* bad : {"0", "-96", "47.5", "long"}) {
        check_refused(tune_text(std::string("note 0 ") + bad + " C4 0.8\n"), "line 5: ",
                      "the length of a note must be a whole number of ticks, 1 or more");
    }
    for (const char* bad : {"c4", "Bb3", "E#4", "C10", "60", "261.63", "C"}) {
        check_refused(tune_text(std::string("note 0 96 ") + bad + " 0.8\n"), "line 5: ",
                      "the pitch of a note must be a name from C0 to B9");
    }
    for (const char* bad : {"-0.1", "1.01", "127", "loud", "nan"}) {
        check_refused(tune_text(std::string("note 0 96 C4 ") + bad + "\n"), "line 5: ",
                      "the velocity of a note must be a number from 0 to 1");
    }
    // The line is counted through blank lines and comments.
    check_refused(tune_text("\n# a comment\n\nnote 0 96 C4 0.8\nnote 96 96 H4 0.8\n"), "line 9: ",
                  "not \"H4\"");
}

void test_knobs_not_built_yet_are_refused_by_name() {
    for (const char* knob :
         {"osc2_wave", "osc2_pitch", "osc2_detune", "mix", "env_amount",
          "amp_decay", "amp_sustain", "filter_attack", "filter_decay", "filter_sustain",
          "filter_release", "volume"}) {
        check_refused(tune_text("osc1_wave saw\n" + std::string(knob) + " 0.5\n"), "line 6: ",
                      "the knob \"" + std::string(knob) +
                          "\" is not built yet; only osc1_wave, highpass, cutoff, resonance, "
                          "amp_attack and amp_release are");
    }
}

void test_what_is_missing_is_refused() {
    check_refused("minisynth 1\n", "there is no \"tempo\" line", "");
    check_refused("minisynth 1\nbars 2\ninstrument\nend\n", "there is no \"tempo\" line", "");
    check_refused("minisynth 1\ntempo 120\ninstrument\nend\n", "there is no \"bars\" line", "");
    check_refused("minisynth 1\ntempo 120\nbars 2\n", "there is no \"instrument\"", "");
    check_refused("minisynth 1\ntempo 120\nbars 2\n\ninstrument\n  note 0 96 C4 0.8\n", "line 5: ",
                  "this \"instrument\" has no \"end\"");
}

void test_a_note_may_run_past_the_end_of_the_loop() {
    // It keeps the length it was written with. The loop is 768 ticks.
    const Tune tune = parsed(tune_text("note 0 96 C4 0.8\nnote 672 97 C4 0.8\nnote 767 5000 E4 0.8\n"));
    CHECK(tune.instruments[0].notes.size() == 3);
    if (tune.instruments[0].notes.size() == 3) {
        CHECK(!runs_past_loop(tune, tune.instruments[0].notes[0]));
        CHECK(tune.instruments[0].notes[1].length == 97 && runs_past_loop(tune, tune.instruments[0].notes[1]));
        CHECK(tune.instruments[0].notes[2].length == 5000 && runs_past_loop(tune, tune.instruments[0].notes[2]));
    }
    // One that ends exactly with the loop does not run past it.
    const Tune exact = parsed(tune_text("note 672 96 C4 0.8\nnote 0 768 E4 0.1\n"));
    CHECK(exact.instruments[0].notes.size() == 2);
    for (const TuneNote& note : exact.instruments[0].notes) CHECK(!runs_past_loop(exact, note));
    // A length far too large to be ticks is still only a long note.
    const Tune huge = parsed(tune_text("note 0 4294967297 C4 0.8\nnote 5 99999999999999999999999 D4 0.1\n"));
    CHECK(huge.instruments[0].notes.size() == 2);
    for (const TuneNote& note : huge.instruments[0].notes) CHECK(runs_past_loop(huge, note));
}

void test_a_note_must_start_inside_the_loop() {
    CHECK(parsed_instrument(tune_text("note 767 1 C4 0.8\n")).notes.size() == 1);
    check_refused(tune_text("note 0 96 C4 0.8\nnote 768 1 C4 0.8\n"), "line 6: ",
                  "the note starts at or after the end of the loop, which is at tick 768 (2 bars)");
    check_refused(tune_text("note 900 96 C4 0.8\n"), "line 5: ", "starts at or after the end of the loop");
    check_refused(tune_text("note 384 1 C4 0.8\n", "120", "1"), "line 5: ", "at tick 384 (1 bar)");
    // The loop length counts even when it is given after the notes.
    check_refused("minisynth 1\ntempo 120\ninstrument\nnote 384 96 C4 0.8\nend\nbars 1\n", "line 4: ",
                  "starts at or after the end of the loop");
    // Numbers far too large to be ticks.
    check_refused(tune_text("note 99999999999999999999999 96 C4 0.8\n"), "line 5: ", "starts at or after");
    check_refused(tune_text("note 2147483647 2147483647 C4 0.8\n"), "line 5: ", "starts at or after");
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

void test_notes_may_sound_together() {
    // A chord: three notes on one tick. They come out by start, then pitch.
    const std::vector<TuneNote> chord =
        parsed_instrument(tune_text("note 384 384 G4 0.9\nnote 0 96 C4 0.8\nnote 384 384 C4 0.7\n"
                                    "note 384 384 E4 0.6\n"))
            .notes;
    CHECK(chord.size() == 4);
    if (chord.size() == 4) {
        CHECK(chord[0].start == 0 && chord[0].pitch == 60);
        CHECK(chord[1].start == 384 && chord[1].pitch == 60 && chord[1].velocity == 0.7);
        CHECK(chord[2].start == 384 && chord[2].pitch == 64 && chord[2].velocity == 0.6);
        CHECK(chord[3].start == 384 && chord[3].pitch == 67 && chord[3].velocity == 0.9);
        CHECK(chord[0].line == 6 && chord[1].line == 7 && chord[2].line == 8 && chord[3].line == 5);
    }

    // A note may also start while another is sounding, or lie inside one.
    CHECK(parsed_instrument(tune_text("note 0 96 C4 0.8\nnote 95 96 E4 0.8\n")).notes.size() == 2);
    CHECK(parsed_instrument(tune_text("note 0 384 C4 0.8\nnote 96 24 E4 0.8\nnote 200 24 G4 0.8\n")).notes.size() == 3);
    // The same note twice is two notes.
    CHECK(parsed_instrument(tune_text("note 0 96 C4 0.4\nnote 0 96 C4 0.4\n")).notes.size() == 2);
}

// --- Playing a tune ---

// A tune with the given release and notes, which begin on line 6.
std::string voices_text(const std::string& release, const std::string& note_lines) {
    return tune_text("amp_release " + release + "\n" + note_lines);
}

bool playable(const std::string& text) {
    std::string error;
    const bool can = can_play(parsed(text), error);
    CHECK(can == error.empty());
    return can;
}

// Checks that the text is read but cannot be played, for a reason that
// begins with `where` and mentions `what`.
void check_unplayable(const std::string& text, const std::string& where, const std::string& what) {
    std::string error;
    const bool can = can_play(parsed(text), error);
    CHECK(!can);
    const bool as_expected = error.compare(0, where.size(), where) == 0 &&
                             error.find(what) != std::string::npos;
    CHECK(as_expected);
    if (can || !as_expected) {
        std::fprintf(stderr, "  for the tune:\n%s  expected \"%s\" ... \"%s\", got \"%s\"\n",
                     text.c_str(), where.c_str(), what.c_str(), error.c_str());
    }
}

// At 120 beats per minute a tick is 250 samples, and a release of 0.001
// seconds is 48.
void test_only_16_notes_may_sound_at_once() {
    CHECK(playable(voices_text("0.001", chord_lines(16, 0, 96))));
    // The 17th is refused: lines 6 to 21 hold the first 16.
    check_unplayable(voices_text("0.001", chord_lines(17, 0, 96)), "line 22: ",
                     "this is the 17th note sounding at once, counting those still fading out; "
                     "the instrument has 16 voices");
    check_unplayable(voices_text("0.001", chord_lines(16, 0, 96) + "note 95 96 C6 0.5\n"), "line 22: ",
                     "the 17th note");

    // Notes are counted in the order they start, not the order they are
    // written: the long note on line 22 starts first, so the last of the 16
    // on lines 6 to 21 is the 17th.
    check_unplayable(voices_text("0.001", chord_lines(16, 96, 96) + "note 0 192 C6 0.5\n"), "line 21: ",
                     "the 17th note");
    // 15 held notes leave one voice for a run of short ones with a tick
    // between them.
    CHECK(playable(voices_text("0.001", chord_lines(15, 0, 768) + "note 0 96 C6 0.5\nnote 97 95 D6 0.5\n"
                                                                 "note 193 95 E6 0.5\n")));

    // A tune that was not read from a file has no line to name.
    Tune tune;
    tune.instruments.resize(1);
    tune.instruments[0].amp_release = 0.001;
    for (int k = 0; k < 17; ++k) tune.instruments[0].notes.push_back({0, 96, 48 + k, 0.05});
    std::string error;
    CHECK(!can_play(tune, error));
    CHECK(error.find("this is the 17th note sounding at once") == 0);
    tune.instruments[0].notes.pop_back();
    CHECK(can_play(tune, error));
}

void test_a_note_keeps_its_voice_until_its_release_is_over() {
    // The 16 notes end on tick 96, sample 24000, and fade out over 48
    // samples. A note on that tick starts while they do; one a tick later,
    // at sample 24250, does not.
    check_unplayable(voices_text("0.001", chord_lines(16, 0, 96) + "note 96 96 C6 0.5\n"), "line 22: ",
                     "the 17th note");
    CHECK(playable(voices_text("0.001", chord_lines(16, 0, 96) + "note 97 96 C6 0.5\n")));
    CHECK(playable(voices_text("0.001", chord_lines(16, 0, 96) + chord_lines(16, 97, 96))));
    check_unplayable(voices_text("0.001", chord_lines(15, 0, 768) + "note 0 96 C6 0.5\nnote 97 95 D6 0.5\n"
                                                                     "note 192 96 E6 0.5\n"),
                     "line 23: ", "the 17th note");

    // A release of 0.25 seconds is 12000 samples, 48 ticks: the voices are
    // free again on tick 144 and not on tick 143.
    check_unplayable(voices_text("0.25", chord_lines(16, 0, 96) + "note 143 96 C6 0.5\n"), "line 22: ",
                     "the 17th note");
    CHECK(playable(voices_text("0.25", chord_lines(16, 0, 96) + "note 144 96 C6 0.5\n")));

    // Without an amp_release line the release is 0.3 seconds, 14400
    // samples, which is over by sample 38400: after tick 153, before 154.
    check_unplayable(tune_text(chord_lines(16, 0, 96) + "note 153 96 C6 0.5\n"), "line 21: ", "the 17th note");
    CHECK(playable(tune_text(chord_lines(16, 0, 96) + "note 154 96 C6 0.5\n")));

    // Releases that run past the end of the loop are in nobody's way.
    CHECK(playable(voices_text("5", chord_lines(16, 0, 768))));

    // A note stopped by a repeat of its pitch gives its voice up once it is
    // silent, 240 samples after the repeat starts: 17 C4s in a row, each
    // with 5 seconds of release, take two voices. 17 notes up the scale
    // take 17.
    std::string repeats;
    std::string scale;
    const char* names[] = {"C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5", "D5",
                           "E5", "F5", "G5", "A5", "B5", "C6", "D6", "E6"};
    for (int k = 0; k < 17; ++k) {
        repeats += "note " + std::to_string(24 * k) + " 24 C4 0.5\n";
        scale += "note " + std::to_string(24 * k) + " 24 " + names[k] + " 0.5\n";
    }
    CHECK(playable(voices_text("5", repeats)));
    check_unplayable(voices_text("5", scale), "line 22: ", "the 17th note");
    // It still has its voice while it falls silent: 15 held notes, a C6 in
    // its release and a second C6 are 17 for those 240 samples.
    check_unplayable(voices_text("5", chord_lines(15, 0, 768) + "note 0 96 C6 0.5\nnote 96 96 C6 0.5\n"),
                     "line 22: ", "the 17th note");
}

Tune one_bar_of(Wave wave, double tempo = 120.0) {
    Tune tune;
    tune.tempo = tempo;
    tune.bars = 1;
    tune.instruments.resize(1);
    tune.instruments[0].osc1_wave = wave;
    tune.instruments[0].amp_attack = 0.005;
    tune.instruments[0].amp_release = 0.001;  // 48 samples
    return tune;
}

// The strongest pitch between two sample positions.
Pitch pitch_between(const std::vector<float>& samples, std::size_t from, std::size_t to) {
    return strongest_frequency(samples.data() + from, to - from, kEngineSampleRate);
}

double peak_between(const std::vector<float>& samples, std::size_t from, std::size_t to) {
    double peak = 0.0;
    for (std::size_t n = from; n < to; ++n) peak = std::max(peak, std::fabs(static_cast<double>(samples[n])));
    return peak;
}

bool silent_between(const std::vector<float>& samples, std::size_t from, std::size_t to) {
    return std::all_of(samples.begin() + static_cast<std::ptrdiff_t>(from),
                       samples.begin() + static_cast<std::ptrdiff_t>(to),
                       [](float sample) { return sample == 0.0f; });
}

void test_length_is_the_loop() {
    struct Case {
        double tempo;
        int bars;
        std::size_t samples;
    };
    // A bar is 4 beats, and a beat at 120 is half a second.
    for (const Case& c : {Case{120.0, 1, 96000}, Case{120.0, 2, 192000}, Case{60.0, 1, 192000},
                          Case{90.0, 3, 384000}, Case{400.0, 1, 28800}, Case{20.0, 1, 576000},
                          Case{133.0, 1, 86617}}) {
        Tune tune = one_bar_of(Wave::Sine, c.tempo);
        tune.bars = c.bars;
        CHECK(loop_samples(tune) == c.samples);
        const std::vector<float> samples = render_tune(tune);
        CHECK(samples.size() == c.samples);
        CHECK(silent_between(samples, 0, samples.size()));  // no notes
    }
}

// One bar at 120 beats per minute is 96000 samples. The sound is that long,
// or as much longer as the last release needs.
void test_the_last_release_rings_out_past_the_loop() {
    struct Case {
        int start;
        int length;
        double release;
        std::size_t samples;
    };
    for (const Case& c : {
             Case{288, 96, 0.3, 96000 + 14400},  // ends with the loop: the whole release follows
             Case{0, 96, 0.3, 96000},            // over long before the end
             Case{0, 326, 0.3, 96000},           // over 100 samples before the end
             Case{0, 327, 0.3, 96150},           // 150 samples past it
             Case{288, 96, 0.001, 96048},
             Case{288, 96, 5.0, 96000 + 240000},
             Case{288, 96, 0.00101, 96049},        // 48.48 samples
             Case{288, 5000, 0.25, 96000 + 12000}, // cut off at the end of the loop
         }) {
        Tune tune = one_bar_of(Wave::Sine);
        tune.instruments[0].amp_release = c.release;
        tune.instruments[0].notes.push_back({c.start, c.length, 69, 0.5});
        const std::vector<float> samples = render_tune(tune);
        CHECK(samples.size() == c.samples);
        if (c.samples > 96000 && samples.size() == c.samples) {
            CHECK(peak_between(samples, 96000, samples.size()) > 0.0);
            CHECK(std::fabs(samples.back()) < 0.5 * 0.03);  // nearly silent by the last sample
        }
    }
}

// At 120 beats per minute a tick is 250 samples and a beat 24000.
void test_each_note_sounds_at_its_pitch_in_its_place(Wave wave, double level_of_height) {
    Tune tune = one_bar_of(wave);
    const int pitches[] = {60, 64, 67, 72};  // C4 E4 G4 C5
    for (int k = 0; k < 4; ++k) tune.instruments[0].notes.push_back({96 * k, 96, pitches[k], 0.5});

    const std::vector<float> samples = render_tune(tune);
    CHECK(samples.size() == 96048);
    if (samples.size() != 96048) return;
    for (std::size_t k = 0; k < 4; ++k) {
        // Measured clear of the attack and of the release of the note before.
        const Pitch pitch = pitch_between(samples, 24000 * k + 480, 24000 * (k + 1) - 480);
        CHECK(pitch.found);
        CHECK(std::fabs(pitch.hz - note_hz(pitches[k])) <= 0.02);
        CHECK(std::fabs(pitch.level - 0.5 * level_of_height) <= 0.005 * level_of_height);
    }
}

void test_gaps_are_silent() {
    Tune tune = one_bar_of(Wave::Saw);
    tune.instruments[0].notes.push_back({48, 48, 69, 0.8});   // samples 12000 to 24000, then 48 of release
    tune.instruments[0].notes.push_back({240, 24, 57, 0.8});  // samples 60000 to 66000, then 48 of release

    const std::vector<float> samples = render_tune(tune);
    CHECK(samples.size() == 96000);
    if (samples.size() != 96000) return;
    CHECK(silent_between(samples, 0, 12001));  // a note begins at zero
    CHECK(samples[12001] != 0.0f);
    CHECK(samples[24047] != 0.0f);
    CHECK(silent_between(samples, 24048, 60001));
    CHECK(samples[60001] != 0.0f);
    CHECK(samples[66047] != 0.0f);
    CHECK(silent_between(samples, 66048, 96000));
    CHECK(std::fabs(pitch_between(samples, 12480, 23520).hz - 440.0) <= 0.02);
    CHECK(std::fabs(pitch_between(samples, 60480, 65520).hz - 220.0) <= 0.05);
}

void test_velocity_is_the_height_of_the_note() {
    Tune tune = one_bar_of(Wave::Sine);
    const double velocities[] = {0.25, 1.0, 0.0, 0.6};
    for (int k = 0; k < 4; ++k) tune.instruments[0].notes.push_back({96 * k, 96, 69, velocities[k]});

    const std::vector<float> samples = render_tune(tune);
    CHECK(samples.size() == 96048);
    if (samples.size() != 96048) return;
    for (std::size_t k = 0; k < 4; ++k) {
        const std::size_t from = 24000 * k + 480;
        const std::size_t to = 24000 * (k + 1) - 480;
        CHECK(std::fabs(peak_between(samples, from, to) - velocities[k]) <= 1e-4);
        CHECK(std::fabs(level_at(samples.data() + from, to - from, kEngineSampleRate, 440.0) -
                        velocities[k]) <= 0.002);
    }
    CHECK(silent_between(samples, 48048, 72000));  // velocity 0, after the release of the note before
    // Nothing is louder than the loudest velocity.
    CHECK(peak_between(samples, 0, samples.size()) <= 1.0);
}

// What one note should be, worked out here from the oscillator and the two
// straight lines: the wave at its height, times a climb from 0 to 1 over
// the attack, then 1 to the end of the note's length, then a fall to 0 over
// the release from wherever the climb had got to.
std::vector<float> note_by_hand(Wave wave, int pitch, double velocity, std::size_t held,
                                double attack_samples, double release_samples, std::size_t count) {
    std::vector<float> samples(count);
    Oscillator oscillator(wave, note_hz(pitch), kEngineSampleRate);
    const double reached = std::min(1.0, static_cast<double>(held) / attack_samples);
    for (std::size_t n = 0; n < count; ++n) {
        double level = std::min(1.0, static_cast<double>(n) / attack_samples);
        if (n >= held) {
            level = std::max(0.0, reached * (1.0 - static_cast<double>(n - held) / release_samples));
        }
        samples[n] = static_cast<float>(static_cast<float>(velocity * oscillator.next()) * level);
    }
    return samples;
}

void test_a_note_is_its_wave_with_attack_hold_and_release(Wave wave) {
    struct Case {
        double attack;
        double release;
        int length;  // ticks of 250 samples
    };
    for (const Case& c : {
             Case{0.005, 0.1, 96},  // 240 samples up, held to 24000, 4800 down
             Case{1.0, 0.05, 96},   // released halfway up its climb, from 0.5
             Case{0.001, 0.001, 1},
             Case{0.02, 5.0, 48},   // a release far longer than the loop
             Case{5.0, 5.0, 384},
             Case{0.3, 0.0125, 100},
         }) {
        Tune tune = one_bar_of(wave);
        tune.instruments[0].amp_attack = c.attack;
        tune.instruments[0].amp_release = c.release;
        tune.instruments[0].notes.push_back({0, c.length, 61, 0.7});

        const std::vector<float> samples = render_tune(tune);
        const auto held = static_cast<std::size_t>(250 * c.length);
        const auto release = static_cast<std::size_t>(std::lround(c.release * 48000.0));
        CHECK(samples.size() == std::max<std::size_t>(96000, held + release));
        if (samples.size() < held + release) continue;

        const std::vector<float> expected =
            note_by_hand(wave, 61, 0.7, held, c.attack * 48000.0, c.release * 48000.0, held + release);
        double furthest = 0.0;
        for (std::size_t n = 0; n < expected.size(); ++n) {
            furthest = std::max(furthest, std::fabs(static_cast<double>(samples[n]) - expected[n]));
        }
        CHECK(furthest <= 1e-6);
        CHECK(silent_between(samples, held + release, samples.size()));
        CHECK(peak_between(samples, held, held + release) > 0.0);
    }
}

// The release read off a square, whose flat parts show the level directly.
// The note is A4 at 0.8 for 24000 samples with 4800 samples of release.
void test_release_is_a_straight_fall_after_the_notes_length() {
    Tune tune = one_bar_of(Wave::Square);
    tune.instruments[0].amp_release = 0.1;
    tune.instruments[0].notes.push_back({0, 96, 69, 0.8});

    const std::vector<float> samples = render_tune(tune);
    CHECK(samples.size() == 96000);
    if (samples.size() != 96000) return;
    const auto height = [&samples](std::size_t n) { return std::fabs(static_cast<double>(samples[n])); };

    // The note is at its full height right up to the end of its length:
    // nothing fades inside it.
    CHECK(std::fabs(peak_between(samples, 23760, 24000) - 0.8) <= 1e-6);
    CHECK(std::fabs(height(23990) - 0.8) <= 1e-6);
    // Then it comes down by the same amount every sample, to nothing 4800
    // samples later. These samples are on flat parts of the square.
    CHECK(std::fabs(height(24000 + 10) - 0.8 * 4790.0 / 4800.0) <= 1e-6);
    CHECK(std::fabs(height(24000 + 1210) - 0.8 * 3590.0 / 4800.0) <= 1e-6);
    CHECK(std::fabs(height(24000 + 2410) - 0.8 * 2390.0 / 4800.0) <= 1e-6);
    CHECK(std::fabs(height(24000 + 3610) - 0.8 * 1190.0 / 4800.0) <= 1e-6);
    CHECK(std::fabs(height(24000 + 4790) - 0.8 * 10.0 / 4800.0) <= 1e-6);
    double worst_over = 0.0;
    for (std::size_t j = 0; j < 4800; ++j) {
        worst_over = std::max(worst_over, height(24000 + j) - 0.8 * (4800.0 - static_cast<double>(j)) / 4800.0);
    }
    CHECK(worst_over <= 1e-6);
    CHECK(silent_between(samples, 28800, 96000));
}

// The largest difference between neighbouring samples from `from` up to `to`.
double largest_step(const std::vector<float>& samples, std::size_t from, std::size_t to) {
    double largest = 0.0;
    for (std::size_t n = from + 1; n < to; ++n) {
        largest = std::max(largest, std::fabs(static_cast<double>(samples[n]) - samples[n - 1]));
    }
    return largest;
}

// With the fastest attack and the fastest release, 48 samples each, one
// note fades out while the next fades in. None of these notes ends where
// its wave crosses zero, so without the release each would stop with a
// step of up to its height.
void test_no_click_where_notes_meet_or_end() {
    Tune tune = one_bar_of(Wave::Sine);
    tune.instruments[0].amp_attack = 0.001;
    const int pitches[] = {76, 67, 74, 60};  // E5 G4 D5 C4
    for (int k = 0; k < 3; ++k) tune.instruments[0].notes.push_back({96 * k, 96, pitches[k], 1.0});
    tune.instruments[0].notes.push_back({288, 50, pitches[3], 1.0});  // ends in the open, at sample 84500

    const std::vector<float> samples = render_tune(tune);
    CHECK(samples.size() == 96000);
    if (samples.size() != 96000) return;
    CHECK(peak_between(samples, 23990, 24000) > 0.3);
    CHECK(peak_between(samples, 84490, 84500) > 0.3);
    // A sine never moves faster than this from one sample to the next. The
    // climb and the fall each add at most a 48th of the height.
    const double sine_step = 2.0 * kPi * note_hz(76) / kEngineSampleRate;
    CHECK(largest_step(samples, 0, samples.size()) <= sine_step + 2.0 / 48.0);
    CHECK(largest_step(samples, 84400, 84600) <= 2.0 * kPi * note_hz(60) / kEngineSampleRate + 1.0 / 48.0);
    CHECK(silent_between(samples, 84548, 96000));
}

void test_every_note_gets_the_attack() {
    Tune tune = one_bar_of(Wave::Sine);
    tune.instruments[0].amp_attack = 0.1;  // 4800 samples
    tune.instruments[0].notes.push_back({0, 96, 69, 0.8});
    tune.instruments[0].notes.push_back({192, 96, 81, 0.4});

    const std::vector<float> samples = render_tune(tune);
    CHECK(samples.size() == 96000);
    if (samples.size() != 96000) return;
    struct Sounded {
        std::size_t begin;
        double velocity;
    };
    for (const Sounded& note : {Sounded{0, 0.8}, Sounded{48000, 0.4}}) {
        // The climb is a straight line: a quarter of the height a quarter of
        // the way through, and so on, then the full height.
        for (int quarter = 1; quarter <= 4; ++quarter) {
            const double peak =
                peak_between(samples, note.begin + 1200 * (quarter - 1), note.begin + 1200 * quarter);
            CHECK(peak <= note.velocity * quarter / 4.0);
            CHECK(peak >= note.velocity * (quarter / 4.0 - 0.03));
        }
        CHECK(std::fabs(peak_between(samples, note.begin + 4800, note.begin + 24000) - note.velocity) <= 1e-4);
    }
}

// Three sines on one tick. Each is in the sound at its own height, and a
// pitch that was not asked for is not.
void test_a_chord_holds_all_its_notes() {
    Tune tune = one_bar_of(Wave::Sine);
    tune.instruments[0].notes.push_back({0, 192, 60, 0.3});   // C4
    tune.instruments[0].notes.push_back({0, 192, 64, 0.2});   // E4
    tune.instruments[0].notes.push_back({0, 192, 67, 0.25});  // G4
    tune.instruments[0].notes.push_back({288, 96, 67, 0.5});  // a single G4 afterwards

    const std::vector<float> samples = render_tune(tune);
    CHECK(samples.size() == 96048);
    if (samples.size() != 96048) return;
    const auto level = [&samples](std::size_t from, std::size_t to, int pitch) {
        return level_at(samples.data() + from, to - from, kEngineSampleRate, note_hz(pitch));
    };
    CHECK(std::fabs(level(480, 47520, 60) - 0.3) <= 0.001);
    CHECK(std::fabs(level(480, 47520, 64) - 0.2) <= 0.001);
    CHECK(std::fabs(level(480, 47520, 67) - 0.25) <= 0.001);
    CHECK(level(480, 47520, 62) <= 0.0005);  // D4
    CHECK(level(480, 47520, 72) <= 0.0005);  // C5
    // The three never line up to more than their heights added.
    CHECK(peak_between(samples, 0, 48048) <= 0.75);
    CHECK(peak_between(samples, 0, 48048) >= 0.55);
    CHECK(silent_between(samples, 48048, 72001));
    CHECK(std::fabs(level(72480, 95520, 67) - 0.5) <= 0.001);
    CHECK(level(72480, 95520, 60) <= 0.0005);
}

// Notes that start together, overlap, lie inside one another or begin in
// the release of another: the sound is each note as it would be alone,
// added up, sample for sample.
void test_notes_together_are_each_alone_added_up(Wave wave, double tempo) {
    Tune tune = one_bar_of(wave, tempo);
    tune.instruments[0].amp_attack = 0.03;
    tune.instruments[0].amp_release = 0.2;
    tune.instruments[0].notes.push_back({0, 192, 60, 0.3});
    tune.instruments[0].notes.push_back({96, 48, 64, 0.2});    // inside the first
    tune.instruments[0].notes.push_back({96, 200, 67, 0.25});  // starts with the second, outlasts the first
    tune.instruments[0].notes.push_back({288, 96, 55, 0.15});  // starts 8 ticks before the third ends
    tune.instruments[0].notes.push_back({300, 84, 72, 0.4});   // starts in the release of the third
    tune.instruments[0].notes.push_back({300, 84, 72, 0.4});   // the same note twice

    const std::vector<float> together = render_tune(tune);
    CHECK(together.size() == loop_samples(tune) + 9600);  // the last three end with the loop
    std::vector<float> added(together.size(), 0.0f);
    for (const TuneNote& note : tune.instruments[0].notes) {
        Tune alone = tune;
        alone.instruments[0].notes = {note};
        const std::vector<float> samples = render_tune(alone);
        CHECK(samples.size() <= added.size());
        if (samples.size() > added.size()) return;
        for (std::size_t n = 0; n < samples.size(); ++n) added[n] += samples[n];
    }
    CHECK(together == added);
    CHECK(peak_between(together, 0, together.size()) > 0.5);  // louder than any one note
}

void test_the_order_in_the_file_does_not_change_the_sound() {
    const std::string head = "osc1_wave saw\namp_attack 0.01\namp_release 0.2\n";
    const Tune one = parsed(tune_text(head + "note 0 192 C4 0.3\nnote 0 192 E4 0.2\nnote 0 192 G4 0.25\n"
                                             "note 96 300 C5 0.2\n"));
    const Tune other = parsed(tune_text(head + "note 96 300 C5 0.2\nnote 0 192 G4 0.25\nnote 0 192 C4 0.3\n"
                                               "note 0 192 E4 0.2\n"));
    CHECK(render_tune(one) == render_tune(other));
}

// Nothing turns a chord down: three squares of height 0.8 at one pitch
// stand 2.4 tall.
void test_a_chord_can_be_taller_than_full_scale() {
    Tune tune = one_bar_of(Wave::Square);
    for (int k = 0; k < 3; ++k) tune.instruments[0].notes.push_back({0, 96, 69, 0.8});
    const std::vector<float> samples = render_tune(tune);
    CHECK(std::fabs(peak_between(samples, 0, samples.size()) - 2.4) <= 1e-6);
}

// The tune with only the note at `index`.
std::vector<float> render_alone(const Tune& tune, std::size_t index) {
    Tune alone = tune;
    alone.instruments[0].notes = {tune.instruments[0].notes[index]};
    return render_tune(alone);
}

// Whether the tune sounds like each of its notes alone, added up.
bool is_each_alone_added_up(const Tune& tune) {
    const std::vector<float> together = render_tune(tune);
    std::vector<float> added(together.size(), 0.0f);
    for (std::size_t k = 0; k < tune.instruments[0].notes.size(); ++k) {
        const std::vector<float> samples = render_alone(tune, k);
        if (samples.size() > added.size()) return false;
        for (std::size_t n = 0; n < samples.size(); ++n) added[n] += samples[n];
    }
    return together == added;
}

// The same note twice, the second on the tick the first ends on, with a
// release of 0.3 seconds: the first would ring on under the second for
// 14400 samples and the two would stand up to twice as tall as one. The
// second stops it instead, over the 240 samples of the 5 ms attack. At 120
// beats per minute the two A3s are in step, at 97 they are not.
void test_a_repeated_note_stops_the_release_of_the_one_before(Tune tune) {
    tune.instruments[0].amp_attack = 0.005;
    tune.instruments[0].amp_release = 0.3;
    tune.instruments[0].notes.push_back({0, 96, 57, 0.8});
    tune.instruments[0].notes.push_back({96, 96, 57, 0.8});

    const Sounding first = sounding(tune, tune.instruments[0], tune.instruments[0].notes[0]);
    const Sounding second = sounding(tune, tune.instruments[0], tune.instruments[0].notes[1]);
    const std::size_t begin = second.begin;
    CHECK(first.release == begin);
    CHECK(first.stopped && *first.stopped == begin);
    CHECK(first.end == begin + 240);
    CHECK(!second.stopped && second.end == second.release + 14400);

    const std::vector<float> together = render_tune(tune);
    const std::vector<float> first_alone = render_alone(tune, 0);
    const std::vector<float> second_alone = render_alone(tune, 1);
    CHECK(together.size() == second_alone.size());
    CHECK(first_alone.size() >= begin + 14400);
    if (together.size() != second_alone.size() || first_alone.size() < begin + 14400) return;

    // Up to the repeat it is the first note, and from 240 samples after it
    // the second and nothing else.
    CHECK(std::equal(together.begin(), together.begin() + static_cast<std::ptrdiff_t>(begin),
                     first_alone.begin()));
    CHECK(std::equal(together.begin() + static_cast<std::ptrdiff_t>(begin + 240), together.end(),
                     second_alone.begin() + static_cast<std::ptrdiff_t>(begin + 240)));
    CHECK(peak_between(first_alone, begin + 240, begin + 14400) > 0.5);  // it would have rung on

    // Between, the first falls in a straight line from the level it had to
    // nothing, where its release alone would have taken it down by a 60th.
    double worst = 0.0;
    for (std::size_t k = 0; k < 240; ++k) {
        const double stopped = 1.0 - static_cast<double>(k) / 240.0;
        const double released = 1.0 - static_cast<double>(k) / 14400.0;
        const double expected = first_alone[begin + k] * stopped / released + second_alone[begin + k];
        worst = std::max(worst, std::fabs(together[begin + k] - expected));
    }
    CHECK(worst <= 1e-6);
}

// The second climbs no faster than the first falls, so the two are never
// taller than one, where they were up to 1.6.
void test_a_repeated_note_is_no_taller_than_one(Wave wave, double tempo, double attack) {
    Tune tune = one_bar_of(wave, tempo);
    tune.instruments[0].amp_attack = attack;
    tune.instruments[0].amp_release = 0.3;
    for (int k = 0; k < 4; ++k) tune.instruments[0].notes.push_back({96 * k, 96, 57, 0.8});
    const std::vector<float> samples = render_tune(tune);
    CHECK(peak_between(samples, 0, samples.size()) <= 0.8 + 1e-6);
    CHECK(peak_between(samples, 0, samples.size()) >= 0.75);
}

// At 90 beats per minute the first A3 is two thirds of the way through a
// cycle when the second starts, so stopping it at once would be a step of
// most of its height.
void test_no_click_where_a_repeated_note_stops_the_one_before() {
    struct Case {
        double attack;
        std::size_t stop;  // samples
    };
    for (const Case& c : {Case{0.005, 240}, Case{0.001, 48}, Case{0.05, 240}}) {
        Tune tune = one_bar_of(Wave::Sine, 90.0);
        tune.instruments[0].amp_attack = c.attack;
        tune.instruments[0].amp_release = 0.3;
        tune.instruments[0].notes.push_back({0, 96, 57, 0.8});
        tune.instruments[0].notes.push_back({96, 96, 57, 0.8});
        const std::size_t begin = sounding(tune, tune.instruments[0], tune.instruments[0].notes[1]).begin;
        CHECK(sounding(tune, tune.instruments[0], tune.instruments[0].notes[0]).end == begin + c.stop);

        const std::vector<float> samples = render_tune(tune);
        CHECK(std::fabs(samples[begin - 1]) > 0.5);
        // A sine of height 0.8 never moves faster than this. The fall of the
        // first adds at most its height over the samples of the stop, and
        // the climb of the second no more.
        const double sine_step = 0.8 * 2.0 * kPi * note_hz(57) / kEngineSampleRate;
        CHECK(largest_step(samples, begin - 100, begin + c.stop + 100) <=
              sine_step + 2.0 * 0.8 / static_cast<double>(c.stop));
    }
}

void test_which_note_a_repeat_stops() {
    Tune tune = one_bar_of(Wave::Saw);
    tune.instruments[0].amp_attack = 0.005;
    tune.instruments[0].amp_release = 0.3;  // 14400 samples, 57.6 ticks
    const auto stopped_at = [&tune](std::size_t index) {
        return sounding(tune, tune.instruments[0], tune.instruments[0].notes[index]).stopped;
    };

    // Three in a row: each is stopped by the next, and the last rings out.
    tune.instruments[0].notes = {{0, 96, 57, 0.4}, {96, 96, 57, 0.4}, {192, 96, 57, 0.4}};
    CHECK(stopped_at(0) && *stopped_at(0) == 24000);
    CHECK(stopped_at(1) && *stopped_at(1) == 48000);
    CHECK(!stopped_at(2));
    CHECK(render_tune(tune).size() == 96000);

    // Partway through the release, by the first repeat of two, and with a
    // velocity of its own.
    tune.instruments[0].notes = {{0, 96, 57, 0.4}, {126, 20, 57, 0.7}, {116, 20, 57, 0.2}};
    CHECK(stopped_at(0) && *stopped_at(0) == 29000);
    CHECK(sounding(tune, tune.instruments[0], tune.instruments[0].notes[0]).end == 29240);

    // A note of another pitch stops nothing, and nor does a repeat once the
    // release is over: on tick 154 it is, on tick 153 it has 150 samples left,
    // fewer than the stop would take.
    tune.instruments[0].notes = {{0, 96, 57, 0.4}, {96, 96, 58, 0.4}, {120, 96, 69, 0.4}, {154, 20, 57, 0.4}};
    for (std::size_t k = 0; k < 4; ++k) CHECK(!stopped_at(k));
    CHECK(is_each_alone_added_up(tune));
    tune.instruments[0].notes.back().start = 153;
    CHECK(!stopped_at(0));
    CHECK(is_each_alone_added_up(tune));
    // On tick 152 it has 400 left and is stopped, 160 samples sooner.
    tune.instruments[0].notes.back().start = 152;
    CHECK(stopped_at(0) && *stopped_at(0) == 38000);
    CHECK(sounding(tune, tune.instruments[0], tune.instruments[0].notes[0]).end == 38240);
    CHECK(!is_each_alone_added_up(tune));

    // A note that is still held is not stopped: one that starts a tick
    // before the first ends, one inside it, and the same note twice.
    tune.instruments[0].notes = {{0, 96, 57, 0.4}, {95, 96, 57, 0.4}};
    CHECK(!stopped_at(0) && !stopped_at(1));
    CHECK(is_each_alone_added_up(tune));
    tune.instruments[0].notes = {{0, 192, 57, 0.4}, {48, 24, 57, 0.4}, {100, 96, 57, 0.4}, {100, 96, 57, 0.4}};
    CHECK(!stopped_at(0));
    CHECK(stopped_at(1) && *stopped_at(1) == 25000);  // the one inside is, by the two after it
    CHECK(!stopped_at(2) && !stopped_at(3));

    // The stop takes the attack time when that is under 5 ms, so a release
    // as short is left alone.
    tune.instruments[0].amp_attack = 0.001;
    tune.instruments[0].notes = {{0, 96, 57, 0.4}, {96, 96, 57, 0.4}};
    CHECK(sounding(tune, tune.instruments[0], tune.instruments[0].notes[0]).end == 24048);
    tune.instruments[0].amp_release = 0.001;
    CHECK(!stopped_at(0));
    CHECK(is_each_alone_added_up(tune));
}

// Each filtered note has filters of its own, so the stop of one leaves the
// other as it was.
void test_a_repeated_filtered_note_stops_the_one_before() {
    Tune tune = one_bar_of(Wave::Square, 97.0);
    tune.instruments[0].cutoff = 900.0;
    tune.instruments[0].resonance = 0.4;
    tune.instruments[0].highpass = 150.0;
    test_a_repeated_note_stops_the_release_of_the_one_before(tune);
}

// A note written to last beyond the loop sounds exactly like one written to
// end with it: held to the end of the loop, then released.
void test_a_note_past_the_loop_end_is_cut_off_there(Wave wave, double tempo) {
    Tune past = one_bar_of(wave, tempo);
    past.instruments[0].amp_attack = 0.02;
    past.instruments[0].amp_release = 0.05;  // 2400 samples
    past.instruments[0].notes.push_back({0, 96, 60, 0.5});
    past.instruments[0].notes.push_back({200, 185, 64, 0.3});         // one tick too long
    past.instruments[0].notes.push_back({288, 5000, 69, 0.4});        // far too long
    past.instruments[0].notes.push_back({383, 1000000000, 72, 0.2});  // starts on the last tick

    Tune exact = past;
    exact.instruments[0].notes[1].length = 184;
    exact.instruments[0].notes[2].length = 96;
    exact.instruments[0].notes[3].length = 1;

    const std::vector<float> samples = render_tune(past);
    CHECK(samples == render_tune(exact));
    // The sound is the loop and the release of the notes that end with it.
    const std::size_t loop = loop_samples(past);
    CHECK(samples.size() == loop + 2400);
    for (std::size_t k = 1; k < 4; ++k) {
        CHECK(sounding(past, past.instruments[0], past.instruments[0].notes[k]).release == loop);
        CHECK(sounding(past, past.instruments[0], past.instruments[0].notes[k]).end == loop + 2400);
    }
    CHECK(sounding(past, past.instruments[0], past.instruments[0].notes[0]).release < loop);
}

// The same on a square, whose flat parts show the level directly. One bar
// at 120 beats per minute is 96000 samples, and the release is 480.
void test_a_cut_note_holds_to_the_end_of_the_loop_and_then_releases() {
    Tune tune = one_bar_of(Wave::Square);
    tune.instruments[0].amp_release = 0.01;
    tune.instruments[0].notes.push_back({288, 500, 69, 0.8});  // from sample 72000, written to 197000

    const std::vector<float> samples = render_tune(tune);
    CHECK(samples.size() == 96480);
    if (samples.size() != 96480) return;
    const auto height = [&samples](std::size_t n) { return std::fabs(static_cast<double>(samples[n])); };
    CHECK(std::fabs(height(95900) - 0.8) <= 1e-6);  // full height up to the end of the loop
    CHECK(std::fabs(peak_between(samples, 95760, 96000) - 0.8) <= 1e-6);
    CHECK(std::fabs(height(96000 + 120) - 0.6) <= 1e-6);  // a quarter of the way down
    CHECK(std::fabs(height(96000 + 240) - 0.4) <= 1e-6);
    CHECK(std::fabs(height(96000 + 360) - 0.2) <= 1e-6);
    CHECK(std::fabs(height(96000 + 479) - 0.8 / 480.0) <= 1e-6);
    CHECK(largest_step(samples, 95000, 96480) <= 1.5 * 0.8 + 1e-6);  // an edge of the square, no more
}

void test_tempo_sets_where_the_ticks_fall() {
    // At 60 beats per minute everything takes twice as long as at 120.
    Tune slow = one_bar_of(Wave::Sine, 60.0);
    slow.instruments[0].notes.push_back({96, 96, 69, 0.5});
    const std::vector<float> samples = render_tune(slow);
    CHECK(samples.size() == 192000);
    if (samples.size() != 192000) return;
    CHECK(silent_between(samples, 0, 48001));
    CHECK(samples[48001] != 0.0f);
    CHECK(samples[96047] != 0.0f);
    CHECK(silent_between(samples, 96048, 192000));
    CHECK(std::fabs(pitch_between(samples, 48480, 95520).hz - 440.0) <= 0.01);

    // At 133 a tick is 225.56 samples, and each tick goes to its nearest
    // sample: tick 1 to 226, tick 3 to 677, tick 6 to 1353. Each note is
    // followed by 48 samples of release.
    Tune odd = one_bar_of(Wave::Sine, 133.0);
    odd.instruments[0].amp_attack = 0.001;
    odd.instruments[0].notes.push_back({1, 2, 69, 0.5});
    odd.instruments[0].notes.push_back({3, 3, 69, 0.5});
    const Sounding first = sounding(odd, odd.instruments[0], odd.instruments[0].notes[0]);
    const Sounding second = sounding(odd, odd.instruments[0], odd.instruments[0].notes[1]);
    CHECK(first.begin == 226 && first.release == 677 && first.end == 725);
    CHECK(second.begin == 677 && second.release == 1353 && second.end == 1401);

    const std::vector<float> uneven = render_tune(odd);
    CHECK(uneven.size() == 86617);
    if (uneven.size() != 86617) return;
    CHECK(silent_between(uneven, 0, 227));
    CHECK(uneven[227] != 0.0f);
    CHECK(uneven[1400] != 0.0f);
    CHECK(silent_between(uneven, 1401, uneven.size()));
    // The second note alone is silent until its first sample, 677.
    odd.instruments[0].notes.erase(odd.instruments[0].notes.begin());
    const std::vector<float> alone = render_tune(odd);
    CHECK(silent_between(alone, 0, 678));
    CHECK(alone[678] != 0.0f);
}

void test_same_tune_same_samples() {
    Tune tune = one_bar_of(Wave::Triangle, 97.0);
    tune.instruments[0].amp_release = 0.15;
    for (int k = 0; k < 8; ++k) tune.instruments[0].notes.push_back({48 * k, 40, 50 + 3 * k, 0.1 * (k + 1)});
    CHECK(render_tune(tune) == render_tune(tune));
}

void test_extremes_give_valid_numbers() {
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        for (double attack : {0.001, 5.0}) {
            for (double release : {0.001, 5.0}) {
                // The shortest notes there can be, 75 samples each, at the
                // lowest and highest pitches, then one long note.
                Tune tune = one_bar_of(wave, 400.0);
                tune.instruments[0].amp_attack = attack;
                tune.instruments[0].amp_release = release;
                tune.instruments[0].notes.push_back({0, 1, 12, 1.0});
                tune.instruments[0].notes.push_back({1, 1, 131, 1.0});
                tune.instruments[0].notes.push_back({2, 1, 69, 0.0});
                tune.instruments[0].notes.push_back({3, 381, 131, 1.0});

                const std::vector<float> samples = render_tune(tune);
                CHECK(samples.size() == 28800 + static_cast<std::size_t>(std::lround(release * 48000.0)));
                // Three notes of height 1 can sound together, and no more.
                bool in_range = true;
                for (float sample : samples) in_range = in_range && sample >= -3.0f && sample <= 3.0f;
                CHECK(in_range);  // false for an invalid number too
                CHECK(std::fabs(samples.back()) <= 1.0 / (release * 48000.0) + 1e-6);
            }
        }
    }
}

double db(double ratio) {
    return 20.0 * std::log10(ratio);
}

// A tune with a cutoff: each note is its wave at its height, through a
// low-pass filter of its own that starts from silence with the note, times
// the same attack, hold and release as without one. Worked out here sample
// for sample.
void test_a_filtered_note_is_its_filtered_wave_with_attack_hold_and_release(Wave wave,
                                                                            double resonance) {
    for (double cutoff : {kMinCutoffHz, 300.0, 2500.0, kMaxCutoffHz}) {
        Tune tune = one_bar_of(wave);
        tune.instruments[0].cutoff = cutoff;
        tune.instruments[0].resonance = resonance;
        tune.instruments[0].amp_attack = 0.02;
        tune.instruments[0].amp_release = 0.1;
        tune.instruments[0].notes.push_back({24, 96, 61, 0.7});  // samples 6000 to 30000, then 4800 of release

        const std::vector<float> samples = render_tune(tune);
        CHECK(samples.size() == 96000);
        if (samples.size() != 96000) continue;

        Oscillator oscillator(wave, note_hz(61), kEngineSampleRate);
        LowPass filter(cutoff, resonance, kEngineSampleRate);
        double furthest = 0.0;
        for (std::size_t n = 0; n < 28800; ++n) {
            double level = std::min(1.0, static_cast<double>(n) / 960.0);
            if (n >= 24000) level = 1.0 - static_cast<double>(n - 24000) / 4800.0;
            const double expected = filter.next(0.7 * oscillator.next()) * level;
            furthest = std::max(furthest, std::fabs(samples[6000 + n] - expected));
        }
        // With resonance the samples can be several times as large, and so
        // can their rounding.
        CHECK(furthest <= (resonance > 0.0 ? 4e-6 : 1e-6));
        // Nothing before the note, and nothing after its release: the filter
        // does not ring on past the envelope, however high the resonance.
        CHECK(silent_between(samples, 0, 6001));
        CHECK(silent_between(samples, 34800, 96000));
        CHECK(peak_between(samples, 30000, 34800) > 0.0);
    }
}

// The check the design asks for, in a tune: the overtones of a saw under
// the cutoff keep their level and those well over it fall by 12 dB an
// octave. The note is A2, 110 Hz, and the cutoff sits on its 8th overtone.
void test_cutoff_turns_down_the_overtones_above_it() {
    Tune plain = one_bar_of(Wave::Saw);
    plain.instruments[0].notes.push_back({0, 384, 45, 0.5});
    Tune filtered = plain;
    filtered.instruments[0].cutoff = 880.0;

    const std::vector<float> before = render_tune(plain);
    const std::vector<float> after = render_tune(filtered);
    CHECK(before.size() == 96048 && after.size() == 96048);
    if (before.size() != 96048 || after.size() != 96048) return;

    // Measured over the second half of the bar.
    const auto level = [](const std::vector<float>& samples, int overtone) {
        return level_at(samples.data() + 48000, 48000, kEngineSampleRate, 110.0 * overtone);
    };
    const auto change = [&](int overtone) { return db(level(after, overtone) / level(before, overtone)); };
    CHECK(std::fabs(level(before, 1) - 0.5 * 2.0 / kPi) <= 0.001);
    CHECK(std::fabs(level(after, 1) - 0.5 * 2.0 / kPi) <= 0.001);
    CHECK(std::fabs(change(1)) <= 0.01);
    CHECK(std::fabs(change(2)) <= 0.03);
    CHECK(std::fabs(change(4) + 0.26) <= 0.02);
    CHECK(std::fabs(change(8) + 3.01) <= 0.02);
    CHECK(std::fabs(change(16) + 12.4) <= 0.1);
    CHECK(std::fabs(change(32) + 24.4) <= 0.1);
    CHECK(std::fabs(change(64) + 37.4) <= 0.2);

    // The note is still at its pitch, and a lower cutoff is duller still.
    const Pitch pitch = pitch_between(after, 48000, 96000);
    CHECK(pitch.found && std::fabs(pitch.hz - 110.0) <= 0.01);
    filtered.instruments[0].cutoff = 440.0;
    const std::vector<float> duller = render_tune(filtered);
    CHECK(level(duller, 16) < 0.3 * level(after, 16));
    CHECK(std::fabs(db(level(duller, 4) / level(before, 4)) + 3.01) <= 0.02);
}

// Resonance raises the overtones nearest the cutoff. The same saw on A2
// with the cutoff on its 8th overtone, 880 Hz: with the resonance at a
// half that overtone comes out 11.9 dB louder than it went in, and with it
// all the way up 24 dB louder. No resonance leaves it 3 dB quieter.
void test_resonance_turns_up_the_overtones_at_the_cutoff() {
    Tune plain = one_bar_of(Wave::Saw);
    plain.instruments[0].notes.push_back({0, 384, 45, 0.5});
    const std::vector<float> before = render_tune(plain);
    const auto level = [](const std::vector<float>& samples, int overtone) {
        return level_at(samples.data() + 48000, 48000, kEngineSampleRate, 110.0 * overtone);
    };

    struct Case {
        double resonance;
        double at_cutoff_db;  // the 8th overtone against the unfiltered saw
        double beside_db;     // the 7th, 770 Hz
    };
    double last_peak = 0.0;
    for (const Case& c : {Case{0.0, -3.01, -2.00}, Case{0.25, 5.70, 5.83}, Case{0.5, 11.93, 9.82},
                          Case{0.75, 17.98, 11.72}, Case{1.0, 24.0, 12.35}}) {
        Tune filtered = plain;
        filtered.instruments[0].cutoff = 880.0;
        filtered.instruments[0].resonance = c.resonance;
        const std::vector<float> after = render_tune(filtered);
        CHECK(after.size() == before.size());
        if (after.size() != before.size()) return;
        const auto change = [&](int overtone) { return db(level(after, overtone) / level(before, overtone)); };
        CHECK(std::fabs(change(8) - c.at_cutoff_db) <= 0.03);
        CHECK(std::fabs(change(7) - c.beside_db) <= 0.05);
        // The pitch itself, three octaves under the cutoff, hardly changes,
        // and far over the cutoff the overtones still fall by 12 dB an
        // octave.
        CHECK(change(1) >= -0.005 && change(1) <= 0.15);
        CHECK(change(32) - change(64) >= 12.0 && change(32) - change(64) <= 13.5);
        CHECK(change(32) <= -23.5);
        // The note is taller the higher the resonance.
        const double peak = peak_between(after, 48000, 96000);
        CHECK(peak > last_peak);
        last_peak = peak;
    }
    // From 0.49 with no resonance to 1.57 with it all the way up, at a
    // velocity of 0.5.
    CHECK(std::fabs(last_peak - 1.574) <= 0.01);

    // A resonance of 0 is the tune with a cutoff and nothing more.
    Tune without = plain;
    without.instruments[0].cutoff = 880.0;
    Tune with_none = without;
    with_none.instruments[0].resonance = 0.0;
    CHECK(render_tune(without) == render_tune(with_none));
    CHECK(render_tune(parsed(tune_text("cutoff 880\nnote 0 384 A2 0.5\n", "120", "1"))) ==
          render_tune(parsed(tune_text("cutoff 880\nresonance 0\nnote 0 384 A2 0.5\n", "120", "1"))));
}

// A cutoff changes the sound wherever it is, also at the top of its range:
// only a tune without one is not filtered.
void test_no_cutoff_is_not_the_highest_cutoff() {
    Tune plain = one_bar_of(Wave::Saw);
    plain.instruments[0].notes.push_back({0, 96, 69, 0.5});
    Tune open = plain;
    open.instruments[0].cutoff = kMaxCutoffHz;

    const std::vector<float> before = render_tune(plain);
    const std::vector<float> after = render_tune(open);
    CHECK(before.size() == after.size());
    CHECK(before != after);
    // The 40th overtone of A4, 17600 Hz, is 2.4 dB down. The pitch itself
    // is as loud as it was.
    const auto level = [](const std::vector<float>& samples, double hz) {
        return level_at(samples.data() + 4800, 19200, kEngineSampleRate, hz);
    };
    CHECK(std::fabs(db(level(after, 17600.0) / level(before, 17600.0)) + 2.43) <= 0.05);
    CHECK(std::fabs(db(level(after, 440.0) / level(before, 440.0))) <= 0.001);
}

// Each note has its own filter, which starts with the note: notes together
// are each note alone, added up, and the same note later is the same
// samples later.
void test_each_filtered_note_has_its_own_filter(Wave wave, double tempo) {
    Tune tune = one_bar_of(wave, tempo);
    tune.instruments[0].highpass = 150.0;
    tune.instruments[0].cutoff = 600.0;
    tune.instruments[0].resonance = 0.6;
    tune.instruments[0].amp_attack = 0.03;
    tune.instruments[0].amp_release = 0.2;
    tune.instruments[0].notes.push_back({0, 192, 60, 0.3});
    tune.instruments[0].notes.push_back({96, 48, 64, 0.2});    // inside the first
    tune.instruments[0].notes.push_back({96, 200, 67, 0.25});  // starts with the second, outlasts the first
    tune.instruments[0].notes.push_back({288, 96, 60, 0.3});   // the first again, in the release of the third

    const std::vector<float> together = render_tune(tune);
    std::vector<float> added(together.size(), 0.0f);
    std::vector<std::vector<float>> each;
    for (const TuneNote& note : tune.instruments[0].notes) {
        Tune alone = tune;
        alone.instruments[0].notes = {note};
        each.push_back(render_tune(alone));
        CHECK(each.back().size() <= added.size());
        if (each.back().size() > added.size()) return;
        for (std::size_t n = 0; n < each.back().size(); ++n) added[n] += each.back()[n];
    }
    CHECK(together == added);

    // The fourth note against the first, up to where the fourth is let go:
    // it is half as long as the first.
    const std::size_t later = sounding(tune, tune.instruments[0], tune.instruments[0].notes[3]).begin;
    const std::size_t held = sounding(tune, tune.instruments[0], tune.instruments[0].notes[3]).release - later;
    CHECK(held > 10000 && later + held <= each[3].size());
    if (later + held > each[3].size()) return;
    CHECK(std::equal(each[0].begin(), each[0].begin() + static_cast<std::ptrdiff_t>(held),
                     each[3].begin() + static_cast<std::ptrdiff_t>(later)));
}

// A filtered note starts and ends as softly as an unfiltered one. With the
// fastest attack and release, 48 samples each, on a square, the largest
// step from one sample to the next is no larger than inside the note.
void test_no_click_at_either_end_of_a_filtered_note() {
    Tune tune = one_bar_of(Wave::Square);
    tune.instruments[0].cutoff = 1000.0;
    tune.instruments[0].amp_attack = 0.001;
    tune.instruments[0].notes.push_back({10, 101, 57, 1.0});  // A3, samples 2500 to 27750, then 48 of release

    const std::vector<float> samples = render_tune(tune);
    CHECK(samples.size() == 96000);
    if (samples.size() != 96000) return;
    CHECK(silent_between(samples, 0, 2501));
    CHECK(silent_between(samples, 27798, 96000));
    CHECK(peak_between(samples, 27700, 27750) > 0.5);
    const double inside = largest_step(samples, 10000, 20000);
    CHECK(inside > 0.1 && inside < 0.3);  // a plain square steps by up to 2
    CHECK(largest_step(samples, 2400, 2700) <= inside);
    CHECK(largest_step(samples, 27700, 27900) <= inside + 1.1 / 48.0);
}

void test_filtered_extremes_give_valid_numbers() {
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        for (double cutoff : {kMinCutoffHz, kMaxCutoffHz}) {
            for (double time : {0.001, 5.0}) {
                // As in the test above: the shortest notes there can be at
                // the lowest and highest pitches, then one long note.
                Tune tune = one_bar_of(wave, 400.0);
                tune.instruments[0].cutoff = cutoff;
                tune.instruments[0].resonance = time < 1.0 ? 0.0 : 1.0;
                // A high-pass at the other end of the range from the
                // low-pass in half of them.
                const bool high_passed = wave == Wave::Square || wave == Wave::Sine;
                if (high_passed) tune.instruments[0].highpass = cutoff == kMinCutoffHz ? kMaxCutoffHz : kMinCutoffHz;
                tune.instruments[0].amp_attack = time;
                tune.instruments[0].amp_release = time;
                tune.instruments[0].notes.push_back({0, 1, 12, 1.0});
                tune.instruments[0].notes.push_back({1, 1, 131, 1.0});
                tune.instruments[0].notes.push_back({2, 1, 69, 0.0});
                tune.instruments[0].notes.push_back({3, 381, 131, 1.0});

                const std::vector<float> samples = render_tune(tune);
                CHECK(samples.size() == 28800 + static_cast<std::size_t>(std::lround(time * 48000.0)));
                // Three notes of height 1 can sound together, each up to a
                // quarter taller for the filter, or up to 20.5 times as tall
                // with the resonance all the way up.
                // A high-pass can make a note 2.4 times as tall before that.
                const float limit =
                    (tune.instruments[0].resonance > 0.0 ? 61.5f : 3.75f) * (high_passed ? 2.4f : 1.0f);
                bool in_range = true;
                for (float sample : samples) in_range = in_range && sample >= -limit && sample <= limit;
                CHECK(in_range);  // false for an invalid number too
                CHECK(render_tune(tune) == samples);
            }
        }
    }
}

// A tune with a high-pass: each note is its wave at its height, through a
// high-pass filter of its own that starts from silence with the note, then
// through the low-pass if the tune has a cutoff, times the attack, hold and
// release. Worked out here sample for sample.
void test_a_high_passed_note_is_worked_out_by_hand(Wave wave) {
    struct Case {
        double highpass;
        double cutoff;  // 0 for none
        double resonance;
    };
    for (const Case& c : {Case{kMinCutoffHz, 0.0, 0.0}, Case{220.0, 0.0, 0.0}, Case{kMaxCutoffHz, 0.0, 0.0},
                          Case{220.0, 2500.0, 0.4}, Case{3000.0, 300.0, 1.0}}) {
        Tune tune = one_bar_of(wave);
        tune.instruments[0].highpass = c.highpass;
        if (c.cutoff > 0.0) tune.instruments[0].cutoff = c.cutoff;
        tune.instruments[0].resonance = c.resonance;
        tune.instruments[0].amp_attack = 0.02;
        tune.instruments[0].amp_release = 0.1;
        tune.instruments[0].notes.push_back({24, 96, 61, 0.7});  // samples 6000 to 30000, then 4800 of release

        const std::vector<float> samples = render_tune(tune);
        CHECK(samples.size() == 96000);
        if (samples.size() != 96000) continue;

        Oscillator oscillator(wave, note_hz(61), kEngineSampleRate);
        HighPass high(c.highpass, kEngineSampleRate);
        LowPass low(c.cutoff > 0.0 ? c.cutoff : 1000.0, c.resonance, kEngineSampleRate);
        double furthest = 0.0;
        for (std::size_t n = 0; n < 28800; ++n) {
            double level = std::min(1.0, static_cast<double>(n) / 960.0);
            if (n >= 24000) level = 1.0 - static_cast<double>(n - 24000) / 4800.0;
            double expected = high.next(0.7 * oscillator.next());
            if (c.cutoff > 0.0) expected = low.next(expected);
            furthest = std::max(furthest, std::fabs(samples[6000 + n] - expected * level));
        }
        CHECK(furthest <= 4e-6);
        CHECK(silent_between(samples, 0, 6001));
        CHECK(silent_between(samples, 34800, 96000));
        CHECK(peak_between(samples, 30000, 34800) > 0.0);
    }
}

// What the high-pass takes off the low notes of a saw. The note A in six
// octaves, each alone in a tune with the high-pass at 220 Hz, the pitch of
// A3, against the same tune without it.
void test_highpass_takes_the_low_part_off_low_notes() {
    struct Case {
        int pitch;
        double pitch_db;     // the change at the pitch of the note
        double overtone_db;  // at its 2nd overtone, an octave over the pitch
        double loudness_db;  // in the loudness of the whole note
    };
    for (const Case& c : {
             Case{21, -36.13, -24.10, -10.73},  // A0, 27.5 Hz
             Case{33, -24.10, -12.31, -7.79},   // A1
             Case{45, -12.31, -3.01, -4.77},    // A2
             Case{57, -3.01, -0.26, -1.66},     // A3, on the cutoff
             Case{69, -0.26, -0.02, -0.17},     // A4
             Case{81, -0.02, 0.0, -0.01},       // A5, 880 Hz
         }) {
        Tune plain = one_bar_of(Wave::Saw);
        plain.instruments[0].notes.push_back({0, 384, c.pitch, 0.5});
        Tune thinned = plain;
        thinned.instruments[0].highpass = 220.0;
        const std::vector<float> before = render_tune(plain);
        const std::vector<float> after = render_tune(thinned);
        CHECK(before.size() == 96048 && after.size() == 96048);
        if (before.size() != 96048 || after.size() != 96048) return;

        // Measured over the second half of the bar.
        const double hz = note_hz(c.pitch);
        const auto change = [&](int overtone) {
            return db(level_at(after.data() + 48000, 48000, kEngineSampleRate, hz * overtone) /
                      level_at(before.data() + 48000, 48000, kEngineSampleRate, hz * overtone));
        };
        const auto loudness = [](const std::vector<float>& samples) {
            double squares = 0.0;
            for (std::size_t n = 48000; n < 96000; ++n) squares += static_cast<double>(samples[n]) * samples[n];
            return std::sqrt(squares / 48000.0);
        };
        CHECK(std::fabs(change(1) - c.pitch_db) <= 0.03);
        CHECK(std::fabs(change(2) - c.overtone_db) <= 0.03);
        CHECK(std::fabs(db(loudness(after) / loudness(before)) - c.loudness_db) <= 0.03);
        // The overtones far over the cutoff are all still there.
        const int far = static_cast<int>(std::ceil(3520.0 / hz));
        CHECK(std::fabs(change(far)) <= 0.01);
        // Quieter, and yet taller: the edge of the saw comes through whole.
        const double tall = peak_between(after, 0, after.size());
        CHECK(tall > peak_between(before, 0, before.size()) + 0.1);
        CHECK(tall <= 2.0 * 0.5);
    }
}

// A high-pass and a low-pass in one tune each take off what they would
// alone: the change at every overtone is the two changes added. A saw on
// A2 with the high-pass on its 2nd overtone and the low-pass on its 8th.
void test_highpass_and_cutoff_together() {
    Tune plain = one_bar_of(Wave::Saw);
    plain.instruments[0].notes.push_back({0, 384, 45, 0.5});
    Tune high = plain;
    high.instruments[0].highpass = 220.0;
    Tune low = plain;
    low.instruments[0].cutoff = 880.0;
    low.instruments[0].resonance = 0.5;
    Tune both = low;
    both.instruments[0].highpass = 220.0;

    const std::vector<float> none = render_tune(plain);
    const auto change = [&none](const std::vector<float>& samples, int overtone) {
        return db(level_at(samples.data() + 48000, 48000, kEngineSampleRate, 110.0 * overtone) /
                  level_at(none.data() + 48000, 48000, kEngineSampleRate, 110.0 * overtone));
    };
    const std::vector<float> high_only = render_tune(high);
    const std::vector<float> low_only = render_tune(low);
    const std::vector<float> band = render_tune(both);
    for (int overtone : {1, 2, 4, 8, 16, 32}) {
        CHECK(std::fabs(change(band, overtone) - change(high_only, overtone) - change(low_only, overtone)) <= 0.01);
    }
    CHECK(std::fabs(change(band, 1) + 12.31 - 0.13) <= 0.05);   // under the high-pass
    CHECK(std::fabs(change(band, 8) - 11.93 + 0.02) <= 0.05);   // on the peak of the low-pass
    CHECK(std::fabs(change(band, 32) + 23.85) <= 0.05);         // over the low-pass
    CHECK(band != low_only && band != high_only);
}

// A single short note and its echoes: when each one lands and how much
// quieter it is. A sine on A4 at 0.5 that is over after 6480 samples, with
// a delay of a quarter of a second, 12000 samples, and a feedback of a
// half.
void test_echoes_of_a_short_note() {
    Tune plain = one_bar_of(Wave::Sine);
    plain.instruments[0].amp_release = 0.01;                  // 480 samples
    plain.instruments[0].notes.push_back({0, 24, 69, 0.5});   // 6000 samples
    Tune echoed = plain;
    echoed.delay = TuneDelay{0.25, 0.5};

    const std::vector<float> note = render_tune(plain);
    const std::vector<float> samples = render_tune(echoed);
    CHECK(note.size() == 96000);
    // The note, then 16 echoes, the last of which ends with the samples.
    CHECK(echoes_played(0.5) == 16);
    CHECK(samples.size() == 6480 + 16 * 12000);
    if (note.size() != 96000 || samples.size() != 6480 + 16 * 12000) return;

    // The note itself is as it was.
    CHECK(std::equal(samples.begin(), samples.begin() + 12000, note.begin()));
    const double note_level = level_at(note.data() + 240, 5760, kEngineSampleRate, 440.0);
    CHECK(std::fabs(note_level - 0.5) <= 0.001);
    for (std::size_t k = 1; k <= 16; ++k) {
        const std::size_t lands = 12000 * k;
        // Each echo is the note again, sample for sample, half as tall as
        // the one before: halving a float is exact.
        const float height = static_cast<float>(std::pow(0.5, static_cast<double>(k)));
        bool same = true;
        for (std::size_t n = 0; n < 6480; ++n) same = same && samples[lands + n] == height * note[n];
        CHECK(same);
        // It begins on the sample one delay time after the one before
        // began: a sine starts at zero, so its first sample to sound is
        // the next one.
        CHECK(samples[lands] == 0.0f && samples[lands + 1] != 0.0f);
        // Silence between one echo and the next.
        CHECK(silent_between(samples, lands - 5520, lands + 1));
        // 6.02 dB quieter each time.
        const double level = level_at(samples.data() + lands + 240, 5760, kEngineSampleRate, 440.0);
        CHECK(std::fabs(db(level / note_level) + 6.0206 * static_cast<double>(k)) <= 0.001);
    }
    CHECK(silent_between(samples, 16 * 12000 + 6480, samples.size()));

    // The first sample of sound comes back one delay time later, to the
    // sample, whatever the time.
    for (double seconds : {0.001, 0.0125, 0.3, 1.0, 2.0}) {
        echoed.delay = TuneDelay{seconds, 0.25};
        const std::vector<float> out = render_tune(echoed);
        const auto lands = static_cast<std::size_t>(std::lround(seconds * 48000.0));
        CHECK(out.size() == std::max<std::size_t>(96000, 6480 + 8 * lands));
        bool as_expected = true;
        for (std::size_t n = 0; n < out.size(); ++n) {
            const double dry = n < note.size() ? note[n] : 0.0;
            const double echo = n >= lands ? 0.25 * out[n - lands] : 0.0;
            as_expected = as_expected && out[n] == static_cast<float>(dry + echo);
        }
        CHECK(as_expected);
    }
}

// The delay takes the whole tune after its notes are added up, filters and
// all: every sample is the tune without a delay plus the feedback times
// the sample one delay time before. So echoes add to the notes they land
// on, and each note of a chord is echoed.
void test_delay_echoes_the_whole_tune(Wave wave, double seconds, double feedback) {
    Tune plain = one_bar_of(wave, 133.0);
    plain.instruments[0].cutoff = 1200.0;
    plain.instruments[0].resonance = 0.3;
    plain.instruments[0].highpass = 100.0;
    plain.instruments[0].amp_attack = 0.01;
    plain.instruments[0].amp_release = 0.2;
    plain.instruments[0].notes.push_back({0, 96, 60, 0.2});
    plain.instruments[0].notes.push_back({0, 96, 64, 0.2});
    plain.instruments[0].notes.push_back({48, 200, 67, 0.15});
    plain.instruments[0].notes.push_back({300, 500, 72, 0.2});  // cut off at the end of the loop, then released
    Tune echoed = plain;
    echoed.delay = TuneDelay{seconds, feedback};

    const std::vector<float> dry = render_tune(plain);
    const std::vector<float> samples = render_tune(echoed);
    const std::size_t time = delay_samples(seconds, kEngineSampleRate);
    // The last release ends 9600 samples after the loop, and the echoes
    // that are played follow it.
    CHECK(dry.size() == loop_samples(plain) + 9600);
    CHECK(samples.size() == dry.size() + static_cast<std::size_t>(echoes_played(feedback)) * time);
    bool as_expected = true;
    for (std::size_t n = 0; n < samples.size(); ++n) {
        const double before = n < dry.size() ? dry[n] : 0.0;
        const double echo = n >= time ? feedback * samples[n - time] : 0.0;
        as_expected = as_expected && samples[n] == static_cast<float>(before + echo);
    }
    CHECK(as_expected);
    CHECK(render_tune(echoed) == samples);

    // What is left when the samples end is too quiet for a 16-bit file:
    // going on from there, nothing reaches half a step.
    std::vector<float> on(samples.end() - static_cast<std::ptrdiff_t>(time), samples.end());
    bool quiet = true;
    for (std::size_t n = 0; n < 3 * time; ++n) {
        on.push_back(static_cast<float>(feedback * on[n]));
        quiet = quiet && std::fabs(on.back()) < 0.5f / 32767.0f;
    }
    CHECK(quiet);
}

void test_delay_changes_nothing_else() {
    Tune plain = one_bar_of(Wave::Saw);
    plain.instruments[0].amp_release = 0.1;
    for (int k = 0; k < 16; ++k) plain.instruments[0].notes.push_back({0, 96, 48 + k, 0.05});
    const std::vector<float> dry = render_tune(plain);

    // A feedback of 0 is no delay at all.
    Tune silent_delay = plain;
    silent_delay.delay = TuneDelay{0.3, 0.0};
    CHECK(render_tune(silent_delay) == dry);

    // Echoes take no voices: 16 notes at once can still be played, and
    // their echoes with them.
    Tune echoed = plain;
    echoed.delay = TuneDelay{0.3, 0.5};
    std::string error;
    CHECK(can_play(echoed, error));
    const std::vector<float> samples = render_tune(echoed);
    CHECK(samples.size() == 28800 + 16 * 14400);
    // A tune without notes has nothing to echo and is its loop.
    echoed.instruments[0].notes.clear();
    CHECK(render_tune(echoed) == std::vector<float>(96000, 0.0f));

    // Echoes that land on notes make the tune taller: with the highest
    // feedback, 16 notes of 0.05 a sixteenth apart at the delay time climb
    // well past the 0.05 of one.
    Tune climbing = one_bar_of(Wave::Square);
    climbing.delay = TuneDelay{0.125, kMaxDelayFeedback};
    for (int k = 0; k < 16; ++k) climbing.instruments[0].notes.push_back({24 * k, 20, 69, 0.05});
    const std::vector<float> tall = render_tune(climbing);
    const double peak = peak_between(tall, 0, tall.size());
    CHECK(peak > 0.4 && peak < 0.5);  // 0.05 / (1 - 0.9) would be 0.5
}

void test_delay_extremes_give_valid_numbers() {
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        for (double seconds : {kMinDelaySeconds, kMaxDelaySeconds}) {
            Tune tune = one_bar_of(wave, 400.0);
            tune.delay = TuneDelay{seconds, kMaxDelayFeedback};
            tune.instruments[0].notes.push_back({0, 1, 12, 1.0});
            tune.instruments[0].notes.push_back({1, 1, 131, 1.0});
            tune.instruments[0].notes.push_back({3, 381, 131, 1.0});
            const std::vector<float> samples = render_tune(tune);
            CHECK(samples.size() == 28848 + 127 * static_cast<std::size_t>(std::lround(seconds * 48000.0)));
            // Two notes of height 1 at once, built up to 10 times that at
            // the most.
            bool in_range = true;
            for (float sample : samples) in_range = in_range && sample >= -20.0f && sample <= 20.0f;
            CHECK(in_range);  // false for an invalid number too
            CHECK(std::fabs(samples.back()) < 0.5f / 32767.0f * 2.0f);
        }
    }
}

// A single short note in a reverb: how long its tail takes to fall by
// 60 dB. A saw on A4 at 0.5 that is over after 8400 samples, 0.175 seconds.
void test_reverb_tail_of_a_short_note() {
    Tune plain = one_bar_of(Wave::Saw);
    plain.instruments[0].amp_release = 0.05;                 // 2400 samples
    plain.instruments[0].notes.push_back({0, 24, 69, 0.5});  // 6000 samples
    const std::vector<float> note = render_tune(plain);
    CHECK(note.size() == 96000);
    if (note.size() != 96000) return;
    CHECK(silent_between(note, 8400, 96000));

    struct Case {
        double seconds;  // the time asked for
        double fall;     // the time the tail takes to fall 60 dB after the note
    };
    for (const Case& c : {Case{kMinReverbSeconds, 0.194}, Case{0.5, 0.450}, Case{1.0, 0.954}, Case{2.0, 1.909},
                          Case{3.0, 3.055}, Case{5.0, 4.911}, Case{kMaxReverbSeconds, 9.854}}) {
        Tune roomy = plain;
        roomy.reverb = c.seconds;
        const std::vector<float> samples = render_tune(roomy);
        // The tail is played for twice its time after the note.
        const std::size_t tail = static_cast<std::size_t>(std::lround(2.0 * c.seconds * 48000.0));
        CHECK(samples.size() == std::max<std::size_t>(96000, 8400 + tail));
        if (samples.size() < 96000) continue;

        // The note is itself until its tail begins, 1427 samples in.
        CHECK(std::equal(samples.begin(), samples.begin() + 1427, note.begin()));
        CHECK(samples[1428] != note[1428]);

        // Measured from the end of the note. The tail flutters, so it is
        // not the time asked for to the millisecond: between 10% under it
        // and 2% over.
        const double fall = seconds_to_fall(samples.data(), samples.size(), kEngineSampleRate, 8400, 60.0);
        CHECK(std::fabs(fall - c.fall) <= 0.002);
        CHECK(fall >= 0.89 * c.seconds && fall <= 1.03 * c.seconds);
        // On the way down: 20 dB after about a third of it and 40 dB after
        // about two thirds.
        const double a_third = seconds_to_fall(samples.data(), samples.size(), kEngineSampleRate, 8400, 20.0);
        const double two_thirds = seconds_to_fall(samples.data(), samples.size(), kEngineSampleRate, 8400, 40.0);
        CHECK(a_third >= 0.2 * c.seconds && a_third <= 0.4 * c.seconds);
        CHECK(two_thirds >= 0.55 * c.seconds && two_thirds <= 0.75 * c.seconds);

        // Nothing is left at the end that a 16-bit file could hold.
        CHECK(peak_between(samples, samples.size() - 2400, samples.size()) < 0.5 / 32767.0);
    }
}

// The reverb takes the whole tune after the delay: every sample is what a
// delay and then a reverb make of the tune without either, so the echoes
// ring too.
void test_reverb_rings_after_the_whole_tune(Wave wave, double seconds) {
    Tune plain = one_bar_of(wave, 133.0);
    plain.instruments[0].cutoff = 1200.0;
    plain.instruments[0].resonance = 0.3;
    plain.instruments[0].amp_attack = 0.01;
    plain.instruments[0].amp_release = 0.2;
    plain.delay = TuneDelay{0.3, 0.5};
    plain.instruments[0].notes.push_back({0, 96, 60, 0.2});
    plain.instruments[0].notes.push_back({0, 96, 64, 0.2});
    plain.instruments[0].notes.push_back({300, 500, 72, 0.2});
    Tune roomy = plain;
    roomy.reverb = seconds;

    const std::vector<float> before = render_tune(plain);
    const std::vector<float> samples = render_tune(roomy);
    // The echoes end 9600 + 16 * 14400 samples after the loop, and the
    // reverb is played for twice its time after that.
    CHECK(before.size() == loop_samples(plain) + 9600 + 16 * 14400);
    CHECK(samples.size() == before.size() + reverb_tail_samples(seconds, kEngineSampleRate));
    Tune dry_tune = plain;
    dry_tune.delay.reset();
    const std::vector<float> dry = render_tune(dry_tune);
    Delay delay(0.3, 0.5, kEngineSampleRate);
    Reverb reverb(seconds, kEngineSampleRate);
    bool as_expected = true;
    for (std::size_t n = 0; n < samples.size(); ++n) {
        as_expected = as_expected && samples[n] == reverb.next(delay.next(n < dry.size() ? dry[n] : 0.0f));
    }
    CHECK(as_expected);
    // The start of the tune is as it was without the reverb, until the
    // tail of its first sound begins.
    CHECK(std::equal(samples.begin(), samples.begin() + 1427, before.begin()));
    CHECK(render_tune(roomy) == samples);
    CHECK(peak_between(samples, samples.size() - 2400, samples.size()) < 0.5 / 32767.0);

    // It takes no voices, and a tune without notes has nothing to ring.
    std::string error;
    CHECK(can_play(roomy, error));
    roomy.instruments[0].notes.clear();
    const std::vector<float> empty = render_tune(roomy);
    CHECK(empty.size() == loop_samples(roomy) && silent_between(empty, 0, empty.size()));
}

void test_reverb_extremes_give_valid_numbers() {
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        for (double seconds : {kMinReverbSeconds, kMaxReverbSeconds}) {
            Tune tune = one_bar_of(wave, 400.0);
            tune.reverb = seconds;
            tune.instruments[0].notes.push_back({0, 1, 12, 1.0});
            tune.instruments[0].notes.push_back({1, 1, 131, 1.0});
            tune.instruments[0].notes.push_back({3, 381, 131, 1.0});
            const std::vector<float> samples = render_tune(tune);
            CHECK(samples.size() == 28848 + static_cast<std::size_t>(std::lround(2.0 * seconds * 48000.0)));
            // Two notes of height 1 at once, and a reverb that can build a
            // held note up to 9 times its height.
            bool in_range = true;
            for (float sample : samples) in_range = in_range && sample >= -18.0f && sample <= 18.0f;
            CHECK(in_range);  // false for an invalid number too
        }
    }
}

}  // namespace

// --- More than one instrument ---

void test_a_tune_may_have_several_instruments() {
    const Tune tune = parsed("minisynth 1\n"
                             "tempo 120\n"
                             "bars 2\n"
                             "instrument\n"
                             "  osc1_wave square\n"
                             "  cutoff 400\n"
                             "  resonance 0.5\n"
                             "  amp_release 0.1\n"
                             "  note 96 96 E2 0.4\n"
                             "  note 0 96 C2 0.5\n"
                             "end\n"
                             "delay 0.25 0.5\n"
                             "instrument\n"
                             "  amp_release 0.2\n"
                             "  highpass 300\n"
                             "  note 0 48 G4 0.3\n"
                             "end\n"
                             "\n"
                             "instrument\n"
                             "end\n");
    CHECK(tune.delay && tune.delay->seconds == 0.25);
    CHECK(tune.instruments.size() == 3);
    if (tune.instruments.size() != 3) return;

    // Each has the knobs and the notes of its own block, in the order the
    // blocks are in.
    const Instrument& first = tune.instruments[0];
    CHECK(first.osc1_wave == Wave::Square && first.amp_release == 0.1);
    CHECK(first.cutoff && *first.cutoff == 400.0 && first.resonance == 0.5 && !first.highpass);
    CHECK(first.notes.size() == 2);
    if (first.notes.size() == 2) {
        // Sorted by start within the instrument, with the lines they were on.
        CHECK(first.notes[0].pitch == 36 && first.notes[0].line == 10);
        CHECK(first.notes[1].pitch == 40 && first.notes[1].line == 9);
    }

    // A knob the second does not give takes its default, not the value the
    // first gave it.
    const Instrument& second = tune.instruments[1];
    CHECK(second.osc1_wave == Wave::Saw && second.amp_release == 0.2);
    CHECK(!second.cutoff && second.resonance == 0.0);
    CHECK(second.highpass && *second.highpass == 300.0);
    CHECK(second.notes.size() == 1);
    if (second.notes.size() == 1) {
        CHECK(second.notes[0].start == 0 && second.notes[0].pitch == 67 && second.notes[0].line == 16);
    }

    // An instrument may be empty.
    const Instrument& third = tune.instruments[2];
    CHECK(third.osc1_wave == Wave::Saw && third.amp_attack == 0.005 && third.amp_release == 0.3);
    CHECK(!third.cutoff && !third.highpass && third.notes.empty());

    // A tune with one block has one instrument.
    CHECK(parsed(tune_text("note 0 96 C4 0.8\n")).instruments.size() == 1);
}

// In these the first instrument is on lines 4 to 6 or 4 and 5, and the
// second begins on the line after.
void test_each_instrument_is_checked_on_its_own() {
    // The same knob in two instruments is two knobs.
    const Tune tune = parsed(tune_text("cutoff 300\n") + "instrument\ncutoff 400\nend\n");
    CHECK(tune.instruments.size() == 2);
    if (tune.instruments.size() == 2) {
        CHECK(*tune.instruments[0].cutoff == 300.0 && *tune.instruments[1].cutoff == 400.0);
    }
    // Twice in one is still refused, in whichever instrument.
    check_refused(tune_text("") + "instrument\ncutoff 300\ncutoff 400\nend\n", "line 8: ",
                  "\"cutoff\" is already given on line 7");
    check_refused(tune_text("amp_release 0.1\n") + "instrument\namp_release 0.1\nosc1_wave sine\n"
                                                    "amp_release 0.2\nend\n",
                  "line 10: ", "\"amp_release\" is already given on line 8");

    // A resonance needs a cutoff in its own instrument: the cutoff of
    // another does not filter it.
    check_refused(tune_text("cutoff 300\n") + "instrument\nresonance 0.3\nend\n", "line 8: ",
                  "\"resonance\" needs a \"cutoff\" line in the same instrument");
    check_refused(tune_text("resonance 0.3\n") + "instrument\ncutoff 300\nend\n", "line 5: ",
                  "\"resonance\" needs a \"cutoff\" line in the same instrument");
    CHECK(parsed(tune_text("cutoff 300\nresonance 0.3\n") + "instrument\ncutoff 300\nend\n")
              .instruments.size() == 2);

    // What is refused in the first is refused in a later one, with its line.
    check_refused(tune_text("") + "instrument\nvolume 0.5\nend\n", "line 7: ",
                  "the knob \"volume\" is not built yet");
    check_refused(tune_text("") + "instrument\nnote 768 96 C4 0.8\nend\n", "line 7: ",
                  "starts at or after the end of the loop");
    check_refused(tune_text("") + "instrument\ncutoff 19\nend\n", "line 7: ", "cutoff must be");

    // A second instrument begins after the "end" of the first, and has an
    // "end" of its own. Knobs and notes belong inside one of them.
    check_refused(tune_text("") + "instrument\ninstrument\n", "line 7: ",
                  "the instrument that begins on line 6 has no \"end\" yet");
    check_refused(tune_text("") + "instrument\nnote 0 96 C4 0.8\n", "line 6: ",
                  "this \"instrument\" has no \"end\"");
    check_refused(tune_text("") + "cutoff 300\ninstrument\nend\n", "line 6: ",
                  "\"cutoff\" belongs between \"instrument\" and \"end\"");
    check_refused(tune_text("") + "note 0 96 C4 0.8\ninstrument\nend\n", "line 6: ",
                  "\"note\" belongs between \"instrument\" and \"end\"");
    check_refused(tune_text("") + "end\n", "line 6: ", "\"end\" belongs between \"instrument\" and \"end\"");
}

// Each instrument has 16 voices of its own.
void test_each_instrument_has_its_own_voices() {
    const std::string first = tune_text("amp_release 0.001\n" + chord_lines(16, 0, 96));
    const std::string second = "instrument\namp_release 0.001\n";
    CHECK(playable(first + second + chord_lines(16, 0, 96) + "end\n"));
    CHECK(playable(first + second + chord_lines(16, 0, 96) + "end\n" + second + chord_lines(16, 0, 96) +
                   "end\n"));
    // The first is on lines 4 to 22, so the 17th note of the second is on
    // line 41.
    check_unplayable(first + second + chord_lines(17, 0, 96) + "end\n", "line 41: ",
                     "this is the 17th note sounding at once in its instrument, counting those still "
                     "fading out; the instrument has 16 voices");
    // And the 17th note of the first is refused whatever the second has.
    check_unplayable(tune_text("amp_release 0.001\n" + chord_lines(17, 0, 96)) + second + "end\n",
                     "line 22: ", "the 17th note sounding at once in its instrument");

    // All 32 are played: 16 sines and 16 squares at 0.05.
    Tune tune = parsed(first + second + "osc1_wave square\n" + chord_lines(16, 0, 96) + "end\n");
    tune.instruments[0].osc1_wave = Wave::Sine;
    const std::vector<float> samples = render_tune(tune);
    CHECK(samples.size() == 192000);
    Tune squares = tune;
    squares.instruments.erase(squares.instruments.begin());
    const std::vector<float> without = render_tune(squares);
    CHECK(peak_between(samples, 0, 24048) > peak_between(without, 0, 24048) + 0.2);
}

// A tune of two or three instruments, each with a sound of its own. The
// first plays chords and repeats a note. The second and third play one
// note at a time, so that adding them to what came before rounds nothing
// that the engine does not round.
Tune three_instruments(double tempo) {
    Tune tune = one_bar_of(Wave::Square, tempo);
    Instrument& chords = tune.instruments[0];
    chords.cutoff = 900.0;
    chords.resonance = 0.4;
    chords.amp_attack = 0.01;
    chords.amp_release = 0.2;
    chords.notes = {{0, 96, 45, 0.2}, {0, 96, 52, 0.15}, {96, 96, 45, 0.2}, {96, 200, 57, 0.15}, {200, 300, 60, 0.1}};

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
    bell.notes = {{48, 12, 84, 0.25}, {340, 44, 88, 0.25}};

    tune.instruments.push_back(lead);
    tune.instruments.push_back(bell);
    return tune;
}

// The tune with only the instrument at `index`.
Tune only_instrument(const Tune& tune, std::size_t index) {
    Tune only = tune;
    only.instruments = {tune.instruments[index]};
    return only;
}

std::vector<float> added_up(const std::vector<float>& one, const std::vector<float>& other) {
    std::vector<float> added(std::max(one.size(), other.size()), 0.0f);
    for (std::size_t n = 0; n < one.size(); ++n) added[n] = one[n];
    for (std::size_t n = 0; n < other.size(); ++n) added[n] += other[n];
    return added;
}

// Instruments that play together are each alone, added up sample for
// sample: none changes the sound of another.
void test_instruments_together_are_each_alone_added_up(double tempo) {
    const Tune three = three_instruments(tempo);
    Tune two = three;
    two.instruments.pop_back();
    const std::vector<float> chords = render_tune(only_instrument(three, 0));
    const std::vector<float> lead = render_tune(only_instrument(three, 1));
    const std::vector<float> bell = render_tune(only_instrument(three, 2));
    const std::vector<float> both = render_tune(two);
    const std::vector<float> all = render_tune(three);

    CHECK(both == added_up(chords, lead));
    CHECK(all == added_up(both, bell));
    CHECK(both != chords && all != both);
    // As long as the one that rings longest: the bell, 0.4 seconds past
    // the end of the loop.
    CHECK(chords.size() == loop_samples(three) + 9600);
    CHECK(all.size() == loop_samples(three) + 19200 && all.size() == bell.size());
    CHECK(render_tune(three) == all);

    // The order of the instruments changes the last bits at the most.
    Tune turned = three;
    std::reverse(turned.instruments.begin(), turned.instruments.end());
    const std::vector<float> other = render_tune(turned);
    CHECK(other.size() == all.size());
    double furthest = 0.0;
    for (std::size_t n = 0; n < std::min(all.size(), other.size()); ++n) {
        furthest = std::max(furthest, std::fabs(static_cast<double>(all[n]) - other[n]));
    }
    CHECK(furthest <= 1e-6);

    // An instrument with no notes adds nothing, wherever it is.
    Tune padded = three;
    padded.instruments.insert(padded.instruments.begin() + 1, Instrument{});
    padded.instruments.push_back(Instrument{});
    CHECK(render_tune(padded) == all);
    CHECK(render_tune(only_instrument(padded, 1)) == std::vector<float>(loop_samples(three), 0.0f));
}

// A sine on A6 in one instrument and a square on A3 through a low-pass at
// 300 Hz in another, both for the whole bar. Each keeps its own wave, its
// own filter and its own release.
void test_each_instrument_has_its_own_sound() {
    Tune tune = one_bar_of(Wave::Sine);
    tune.instruments[0].notes = {{0, 384, 93, 0.3}};
    Instrument low;
    low.osc1_wave = Wave::Square;
    low.cutoff = 300.0;
    low.amp_attack = 0.005;
    low.amp_release = 0.5;
    low.notes = {{0, 384, 57, 0.2}};
    tune.instruments.push_back(low);

    const std::vector<float> samples = render_tune(tune);
    const std::vector<float> square = render_tune(only_instrument(tune, 1));
    CHECK(samples.size() == 96000 + 24000);
    if (samples.size() != 120000 || square.size() != 120000) return;
    const auto level = [](const std::vector<float>& from, double hz) {
        return level_at(from.data() + 4800, 86400, kEngineSampleRate, hz);
    };
    // The sine is at its height, two and a half octaves over the cutoff of
    // the other instrument: that filter is not its filter. 1760 Hz is the
    // 8th overtone of A3, which a square does not have.
    CHECK(std::fabs(level(samples, 1760.0) - 0.3) <= 0.003);
    CHECK(level(square, 1760.0) < 0.0005);
    // The square has its pitch and, far down, its 3rd overtone, which an
    // unfiltered one would have at a third: the filter takes 13.9 dB off.
    const double pitch = level(samples, 220.0);
    const double third = level(samples, 660.0);
    CHECK(pitch > 0.2 && pitch < 0.2 * 4.0 / kPi);
    CHECK(std::fabs(db(third / (0.2 * 4.0 / kPi / 3.0)) + 13.9) <= 0.5);
    CHECK(std::fabs(pitch - level(square, 220.0)) <= 1e-4);
    CHECK(std::fabs(third - level(square, 660.0)) <= 1e-4);

    // Both are held to the end of the loop. The sine is gone 48 samples
    // later and the square falls for half a second.
    const TuneNote& high_note = tune.instruments[0].notes[0];
    const TuneNote& low_note = tune.instruments[1].notes[0];
    CHECK(sounding(tune, tune.instruments[0], high_note).end == 96048);
    CHECK(sounding(tune, tune.instruments[1], low_note).end == 120000);
    CHECK(std::equal(samples.begin() + 96048, samples.end(), square.begin() + 96048));
    CHECK(level_at(samples.data() + 96048, 9600, kEngineSampleRate, 220.0) > 0.1);
}

// A note is stopped by a repeat of its pitch in its own instrument only.
// Two squares on A3, the second on the tick the first ends on, with a
// release of 0.3 seconds.
void test_a_repeat_in_another_instrument_stops_nothing() {
    Tune one = one_bar_of(Wave::Square);
    one.instruments[0].amp_release = 0.3;
    one.instruments[0].notes = {{0, 96, 57, 0.4}, {96, 96, 57, 0.4}};
    Tune two = one;
    two.instruments[0].notes = {{0, 96, 57, 0.4}};
    two.instruments.push_back(two.instruments[0]);
    two.instruments[1].notes = {{96, 96, 57, 0.4}};

    // In one instrument the first is stopped where the second begins.
    const Sounding stopped = sounding(one, one.instruments[0], one.instruments[0].notes[0]);
    CHECK(stopped.stopped && *stopped.stopped == 24000 && stopped.end == 24240);
    // In two it rings out under the other.
    const Sounding ringing = sounding(two, two.instruments[0], two.instruments[0].notes[0]);
    CHECK(!ringing.stopped && ringing.release == 24000 && ringing.end == 24000 + 14400);

    const std::vector<float> together = render_tune(two);
    CHECK(together == added_up(render_tune(only_instrument(two, 0)), render_tune(only_instrument(two, 1))));
    // So the two stand taller than one note there, where one instrument
    // stays at the height of one.
    CHECK(peak_between(together, 24240, 26400) > 0.7);
    const std::vector<float> repeated = render_tune(one);
    CHECK(peak_between(repeated, 24240, 26400) <= 0.4 + 1e-6);
}

// The delay and the reverb take the instruments added up: every sample is
// the tune without them put through a delay and a reverb by hand.
void test_delay_and_reverb_take_all_the_instruments() {
    Tune plain = three_instruments(133.0);
    Tune wet = plain;
    wet.delay = TuneDelay{0.3, 0.5};
    wet.reverb = 1.5;
    const std::vector<float> dry = render_tune(plain);
    const std::vector<float> samples = render_tune(wet);
    CHECK(samples.size() == dry.size() + 16 * 14400 + reverb_tail_samples(1.5, kEngineSampleRate));
    Delay delay(0.3, 0.5, kEngineSampleRate);
    Reverb reverb(1.5, kEngineSampleRate);
    bool as_expected = true;
    for (std::size_t n = 0; n < samples.size(); ++n) {
        as_expected = as_expected && samples[n] == reverb.next(delay.next(n < dry.size() ? dry[n] : 0.0f));
    }
    CHECK(as_expected);

    // The last instrument is echoed like the first: with a delay of 0.9
    // seconds, its first note, a sine on C6 that is over within half a
    // second, comes back 0.9 seconds after it began at half its level.
    Tune echoed = plain;
    echoed.delay = TuneDelay{0.9, 0.5};
    std::vector<float> echoes = render_tune(echoed);
    for (std::size_t n = 0; n < dry.size(); ++n) echoes[n] -= dry[n];
    const Tune bell = only_instrument(plain, 2);
    const std::vector<float> note = render_tune(bell);
    const std::size_t time = delay_samples(0.9, kEngineSampleRate);
    const std::size_t begin = sounding(bell, bell.instruments[0], bell.instruments[0].notes[0]).begin;
    const double sounded = level_at(note.data() + begin, 4800, kEngineSampleRate, note_hz(84));
    const double came_back = level_at(echoes.data() + begin + time, 4800, kEngineSampleRate, note_hz(84));
    CHECK(sounded > 0.05);
    CHECK(std::fabs(came_back - 0.5 * sounded) <= 0.02 * sounded);
}

// A file with two instruments plays as the tune built by hand does.
void test_a_file_of_two_instruments_is_played() {
    const Tune read = parsed("minisynth 1\ntempo 120\nbars 1\n"
                             "instrument\n  osc1_wave square\n  cutoff 900\n  resonance 0.4\n"
                             "  amp_attack 0.01\n  amp_release 0.2\n"
                             "  note 0 96 A2 0.2\n  note 0 96 E3 0.15\n  note 96 96 A2 0.2\n"
                             "  note 96 200 A3 0.15\n  note 200 300 C4 0.1\nend\n"
                             "instrument\n  osc1_wave saw\n  highpass 500\n"
                             "  amp_attack 0.002\n  amp_release 0.05\n"
                             "  note 0 40 A4 0.2\n  note 96 40 A2 0.2\n  note 200 40 E5 0.2\n"
                             "  note 300 20 A4 0.2\nend\n");
    Tune built = three_instruments(120.0);
    built.instruments.pop_back();
    CHECK(render_tune(read) == render_tune(built));
    std::string error;
    CHECK(can_play(read, error));
}

bool same_notes(const std::vector<TuneNote>& a, const std::vector<TuneNote>& b) {
    return a.size() == b.size() &&
           std::equal(a.begin(), a.end(), b.begin(), [](const TuneNote& x, const TuneNote& y) {
               return x.start == y.start && x.length == y.length && x.pitch == y.pitch &&
                      x.velocity == y.velocity;
           });
}

// Whether two tunes are the same in everything a file holds, each number
// to its last bit. The lines the notes were read from are not compared.
bool same_tune(const Tune& a, const Tune& b) {
    if (a.tempo != b.tempo || a.bars != b.bars || a.reverb != b.reverb) return false;
    if (a.delay.has_value() != b.delay.has_value()) return false;
    if (a.delay && (a.delay->seconds != b.delay->seconds || a.delay->feedback != b.delay->feedback)) return false;
    if (a.instruments.size() != b.instruments.size()) return false;
    for (std::size_t k = 0; k < a.instruments.size(); ++k) {
        const Instrument& x = a.instruments[k];
        const Instrument& y = b.instruments[k];
        if (x.osc1_wave != y.osc1_wave || x.amp_attack != y.amp_attack || x.amp_release != y.amp_release ||
            x.cutoff != y.cutoff || x.resonance != y.resonance || x.highpass != y.highpass ||
            !same_notes(x.notes, y.notes)) {
            return false;
        }
    }
    return true;
}

void test_a_tune_is_written_as_its_file() {
    // Everything a tune can hold, typed with comments, in no order, with a
    // byte-order mark and Windows line endings.
    const Tune read = parsed("\xEF\xBB\xBFminisynth 1\r\n# a comment\r\nreverb 1.5\r\nbars 2\r\n"
                             "delay 0.375 0.4\r\ntempo 97.5\r\n"
                             "instrument\r\n    note 96 48 F#3 0.25\r\n  amp_release 0.3\r\n"
                             "  resonance 0.3\r\n  note 0 96 C4 1\r\n  cutoff 800\r\n  highpass 60\r\n"
                             "  osc1_wave square\r\n  note 0 1000 A0 0\r\n  amp_attack 0.001\r\nend\r\n"
                             "\r\ninstrument\r\nend\r\n"
                             "instrument\r\n  osc1_wave sine\r\n  note 767 1 B9 0.5\r\nend\r\n");
    const std::string written = tune_as_text(read);
    CHECK(written == "minisynth 1\n"
                     "tempo 97.5\n"
                     "bars 2\n"
                     "delay 0.375 0.4\n"
                     "reverb 1.5\n"
                     "\n"
                     "instrument\n"
                     "  osc1_wave square\n"
                     "  highpass 60\n"
                     "  cutoff 800\n"
                     "  resonance 0.3\n"
                     "  amp_attack 0.001\n"
                     "  amp_release 0.3\n"
                     "\n"
                     "  note 0 1000 A0 0\n"
                     "  note 0 96 C4 1\n"
                     "  note 96 48 F#3 0.25\n"
                     "end\n"
                     "\n"
                     "instrument\n"
                     "  osc1_wave saw\n"
                     "  amp_attack 0.005\n"
                     "  amp_release 0.3\n"
                     "end\n"
                     "\n"
                     "instrument\n"
                     "  osc1_wave sine\n"
                     "  amp_attack 0.005\n"
                     "  amp_release 0.3\n"
                     "\n"
                     "  note 767 1 B9 0.5\n"
                     "end\n");

    // What was written is read as the same tune, and written again as the
    // same bytes.
    const Tune again = parsed(written);
    CHECK(same_tune(again, read));
    CHECK(tune_as_text(again) == written);
    CHECK(render_tune(again) == render_tune(read));
}

// A line that would change the sound of a tune without it is not written.
void test_what_a_tune_lacks_is_not_written() {
    const Tune plain = parsed(tune_text("  note 0 96 C4 0.5\n"));
    const std::string written = tune_as_text(plain);
    for (const char* word : {"delay", "reverb", "highpass", "cutoff", "resonance"}) {
        CHECK(written.find(word) == std::string::npos);
    }
    CHECK(same_tune(parsed(written), plain));

    // A cutoff alone comes with the resonance it has, which is none; a
    // highpass alone brings neither.
    const std::string cut = tune_as_text(parsed(tune_text("  cutoff 18000\n")));
    CHECK(cut.find("  cutoff 18000\n  resonance 0\n") != std::string::npos);
    CHECK(cut.find("highpass") == std::string::npos);
    const std::string high = tune_as_text(parsed(tune_text("  highpass 20\n")));
    CHECK(high.find("  highpass 20\n") != std::string::npos);
    CHECK(high.find("cutoff") == std::string::npos && high.find("resonance") == std::string::npos);

    // A delay with no feedback is still a delay line.
    Tune silent_delay = plain;
    silent_delay.delay = TuneDelay{0.001, 0.0};
    CHECK(tune_as_text(silent_delay).find("bars 2\ndelay 0.001 0\n") != std::string::npos);
    CHECK(same_tune(parsed(tune_as_text(silent_delay)), silent_delay));
}

// Every number is read back as the value it was, however many digits that
// takes, and is written in no more than it takes.
void test_numbers_are_written_to_be_read_back_exactly() {
    Tune tune;
    tune.tempo = 400.0 / 3.0;
    tune.bars = 64;
    tune.delay = TuneDelay{2.0 / 3.0, 0.1 + 0.2};
    tune.reverb = 10.0 / 7.0;
    tune.instruments.resize(2);
    tune.instruments[0].osc1_wave = Wave::Triangle;
    tune.instruments[0].amp_attack = 1.0 / 300.0;
    tune.instruments[0].amp_release = 4.999999999999999;
    tune.instruments[0].cutoff = 17999.999999999996;
    tune.instruments[0].resonance = 1.0 / 3.0;
    tune.instruments[0].highpass = 20.000000000000004;
    tune.instruments[0].notes = {{0, 1, 12, 1.0 / 3.0, 0}, {24575, 1000000000, 131, 0.1 + 0.2, 0}};
    tune.instruments[1].amp_attack = 0.001;
    tune.instruments[1].amp_release = 5.0;
    tune.instruments[1].notes = {{96, 24, 69, 0.8, 0}};

    const std::string written = tune_as_text(tune);
    const Tune read = parsed(written);
    CHECK(same_tune(read, tune));
    CHECK(tune_as_text(read) == written);

    CHECK(written.find("tempo 133.33333333333334\n") != std::string::npos);
    CHECK(written.find("delay 0.6666666666666666 0.30000000000000004\n") != std::string::npos);
    CHECK(written.find("  note 24575 1000000000 B9 0.30000000000000004\n") != std::string::npos);
    CHECK(written.find("  amp_attack 0.001\n  amp_release 5\n\n  note 96 24 A4 0.8\nend\n") != std::string::npos);
}

// The notes are written by start, then pitch, whatever order they are in,
// and two that are the same in both in the order they are in.
void test_notes_are_written_in_order() {
    Tune tune = parsed(tune_text(""));
    tune.instruments[0].notes = {{96, 24, 64, 0.5, 0}, {0, 48, 72, 0.5, 0}, {96, 24, 60, 0.1, 0},
                                 {0, 96, 60, 0.5, 0},  {96, 12, 60, 0.2, 0}};
    const std::string written = tune_as_text(tune);
    CHECK(written.find("\n  note 0 96 C4 0.5\n  note 0 48 C5 0.5\n  note 96 24 C4 0.1\n"
                       "  note 96 12 C4 0.2\n  note 96 24 E4 0.5\nend\n") != std::string::npos);
    // The tune itself is left as it was.
    CHECK(tune.instruments[0].notes[0].pitch == 64);
    CHECK(tune_as_text(parsed(written)) == written);
}

int main() {
    test_reads_tempo_bars_knobs_and_notes();
    test_each_wave_name();
    test_missing_knobs_take_their_defaults();
    test_layout_is_free();
    test_notes_come_out_in_playing_order();
    test_limits_of_the_values();
    test_first_line_must_be_the_format();
    test_a_byte_order_mark_at_the_start_is_skipped();
    test_bad_lines_are_refused_with_their_line_number();
    test_knobs_not_built_yet_are_refused_by_name();
    test_what_is_missing_is_refused();
    test_a_note_may_run_past_the_end_of_the_loop();
    test_a_note_must_start_inside_the_loop();
    test_notes_may_sound_together();

    test_only_16_notes_may_sound_at_once();
    test_a_note_keeps_its_voice_until_its_release_is_over();
    test_length_is_the_loop();
    test_the_last_release_rings_out_past_the_loop();
    // The level of the pitch against the height of the wave: 1 for a sine,
    // 4/pi for a square, 2/pi for a saw and 8/pi^2 for a triangle.
    test_each_note_sounds_at_its_pitch_in_its_place(Wave::Sine, 1.0);
    test_each_note_sounds_at_its_pitch_in_its_place(Wave::Square, 4.0 / kPi);
    test_each_note_sounds_at_its_pitch_in_its_place(Wave::Saw, 2.0 / kPi);
    test_each_note_sounds_at_its_pitch_in_its_place(Wave::Triangle, 8.0 / (kPi * kPi));
    test_gaps_are_silent();
    test_velocity_is_the_height_of_the_note();
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        test_a_note_is_its_wave_with_attack_hold_and_release(wave);
    }
    test_release_is_a_straight_fall_after_the_notes_length();
    test_no_click_where_notes_meet_or_end();
    test_every_note_gets_the_attack();
    test_a_chord_holds_all_its_notes();
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        test_notes_together_are_each_alone_added_up(wave, 120.0);
        test_notes_together_are_each_alone_added_up(wave, 133.0);
    }
    test_the_order_in_the_file_does_not_change_the_sound();
    test_a_chord_can_be_taller_than_full_scale();
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        test_a_repeated_note_stops_the_release_of_the_one_before(one_bar_of(wave, 120.0));
        test_a_repeated_note_stops_the_release_of_the_one_before(one_bar_of(wave, 97.0));
        for (double attack : {0.001, 0.005, 0.2}) {
            test_a_repeated_note_is_no_taller_than_one(wave, 120.0, attack);
            test_a_repeated_note_is_no_taller_than_one(wave, 97.0, attack);
        }
    }
    test_no_click_where_a_repeated_note_stops_the_one_before();
    test_which_note_a_repeat_stops();
    test_a_repeated_filtered_note_stops_the_one_before();
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        test_a_note_past_the_loop_end_is_cut_off_there(wave, 120.0);
        test_a_note_past_the_loop_end_is_cut_off_there(wave, 133.0);
    }
    test_a_cut_note_holds_to_the_end_of_the_loop_and_then_releases();
    test_tempo_sets_where_the_ticks_fall();
    test_same_tune_same_samples();
    test_extremes_give_valid_numbers();

    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        for (double resonance : {0.0, 0.4, 1.0}) {
            test_a_filtered_note_is_its_filtered_wave_with_attack_hold_and_release(wave, resonance);
        }
        test_each_filtered_note_has_its_own_filter(wave, 120.0);
        test_each_filtered_note_has_its_own_filter(wave, 133.0);
    }
    test_cutoff_turns_down_the_overtones_above_it();
    test_resonance_turns_up_the_overtones_at_the_cutoff();
    test_no_cutoff_is_not_the_highest_cutoff();
    test_no_click_at_either_end_of_a_filtered_note();
    test_filtered_extremes_give_valid_numbers();

    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        test_a_high_passed_note_is_worked_out_by_hand(wave);
    }
    test_highpass_takes_the_low_part_off_low_notes();
    test_highpass_and_cutoff_together();

    test_echoes_of_a_short_note();
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        test_delay_echoes_the_whole_tune(wave, 0.3, 0.5);
        test_delay_echoes_the_whole_tune(wave, 0.001, 0.9);
        test_delay_echoes_the_whole_tune(wave, 0.0401, 0.7);
        test_delay_echoes_the_whole_tune(wave, 2.0, 0.25);
    }
    test_delay_changes_nothing_else();
    test_delay_extremes_give_valid_numbers();

    test_reverb_tail_of_a_short_note();
    for (Wave wave : {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle}) {
        test_reverb_rings_after_the_whole_tune(wave, 0.2);
        test_reverb_rings_after_the_whole_tune(wave, 1.5);
    }
    test_reverb_extremes_give_valid_numbers();

    test_a_tune_may_have_several_instruments();
    test_each_instrument_is_checked_on_its_own();
    test_each_instrument_has_its_own_voices();
    test_instruments_together_are_each_alone_added_up(120.0);
    test_instruments_together_are_each_alone_added_up(133.0);
    test_each_instrument_has_its_own_sound();
    test_a_repeat_in_another_instrument_stops_nothing();
    test_delay_and_reverb_take_all_the_instruments();
    test_a_file_of_two_instruments_is_played();

    test_a_tune_is_written_as_its_file();
    test_what_a_tune_lacks_is_not_written();
    test_numbers_are_written_to_be_read_back_exactly();
    test_notes_are_written_in_order();
    return check_result();
}
