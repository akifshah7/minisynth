#pragma once

#include "delay.h"
#include "envelope.h"
#include "filter.h"
#include "oscillator.h"
#include "render.h"
#include "reverb.h"
#include "tune.h"

#include <cstddef>
#include <optional>
#include <vector>

// Plays a tune a block of samples at a time, at kEngineSampleRate: each
// call to fill() makes the samples that follow those of the call before.
// What the samples are is described at render_tune in render.h, which is
// this engine run over the whole tune in one block.
//
// The samples do not depend on the blocks. However the tune is cut up into
// calls, in blocks of one sample or of a million or of a different size
// every time, each sample comes out with the same value, bit for bit.
//
// The tune is played from the start of its loop, once through or round and
// round. Once through, the engine goes on after the last note with what is
// left of the echoes and the reverb, and then with silence.
//
// Round and round, each pass of the loop begins loop_length samples after
// the one before, with no gap, and never ends. Every pass plays the notes
// again from the start of their waves. What rings on after the end of a
// pass sounds over the start of the next: a release goes on falling, unless
// its pitch is repeated there, which stops it as Sounding in render.h
// describes; the echoes of the delay and the tail of the reverb go on as if
// the tune had not come round. So the first pass begins in silence and is
// the tune once through, sample for sample, and every later pass begins
// with the end of the one before still sounding.
//
// Notes are not checked against the voices an instrument has: can_play
// does that.
class Engine {
public:
    // Takes what it needs from the tune. The tune may change or be gone by
    // the time the engine is used: a note that sounds has its own copy of
    // its pitch, its velocity and when it ends.
    explicit Engine(const Tune& tune, Play play = Play::Once);

    // Makes the next `count` samples into `samples`, replacing what was
    // there. A count of 0 does nothing.
    void fill(float* samples, std::size_t count);

    // How many samples have been made so far: the place in the tune the
    // next call begins at.
    std::size_t position() const { return position_; }

    // How many samples one pass of the loop is. Round and round, the tune
    // is `position() % loop_length()` samples into its loop.
    std::size_t loop_length() const { return loop_length_; }

private:
    // A note that is waiting for its first sample.
    struct Start {
        std::size_t index;  // where it is among the notes of its instrument
        Sounding at;        // in the first pass
        int pitch;
        double velocity;
    };

    // A note that sounds.
    struct Voice {
        std::size_t pass;   // which pass of the loop it began in, from 0
        std::size_t index;
        Sounding at;        // in samples from the start of the first pass
        double velocity;
        Oscillator oscillator;
        Envelope envelope;
        // Each note has filters of its own, between its wave and its
        // envelope, so the note is silent once its release is over. The
        // high-pass comes first.
        std::optional<HighPass> highpass;
        std::optional<LowPass> lowpass;
    };

    // One instrument: its knobs, the notes it has still to play and the
    // ones it is playing.
    struct Part {
        Wave osc1_wave;
        double amp_attack;
        double amp_release;
        std::optional<double> cutoff;
        double resonance;
        std::optional<double> highpass;
        double stop_seconds;
        std::vector<Start> starts;  // in the order they begin
        std::size_t next = 0;       // the first of `starts` that has not begun in this pass
        std::size_t pass = 0;       // the pass `next` is in
        // Those of an earlier pass first, and those of one pass in the
        // order the notes are in in the instrument, whenever they began:
        // samples are added up in that order, and the last bits of a sum
        // depend on it.
        std::vector<Voice> voices;
    };

    void play(Part& part, float* samples, std::size_t from, std::size_t to);

    std::vector<Part> parts_;
    std::optional<Delay> delay_;
    std::optional<Reverb> reverb_;
    bool looped_ = false;
    std::size_t loop_length_ = 0;
    std::size_t position_ = 0;
};
