#pragma once

#include <cstddef>
#include <vector>

// The range of the time of the reverb, in seconds.
constexpr double kMinReverbSeconds = 0.2;
constexpr double kMaxReverbSeconds = 10.0;

// How loud the reverb is against the sound it is added to.
constexpr double kReverbLevel = 0.25;

// How many samples after a sound its reverb is played for: twice the
// reverb time, by when the tail is 120 dB down.
std::size_t reverb_tail_samples(double seconds, int sample_rate);

// A simple reverb: one sample in, one sample out per call. What comes out
// is what went in plus a tail that rings on after it. The time is how long
// the tail takes to fall by 60 dB once the sound has stopped.
//
// The tail is made the way Schroeder's first reverbs were. The sound goes
// into four delays of 30 to 44 ms that each feed back into themselves, and
// their echoes are added up; each feeds back just so much that its echoes
// fall by 60 dB over the reverb time. Two short all-pass delays after them
// break each echo into several. The tail begins when the shortest of the
// four delays first comes round, 30 ms after the sound.
//
// With so few delays the tail of a short sound can be heard to flutter and
// has a tone of its own, which is what makes it simple.
class Reverb {
public:
    Reverb(double seconds, int sample_rate);

    float next(float sample);

private:
    // A delay that plays back what went in, and feeds it back in.
    struct Line {
        std::vector<double> held;
        std::size_t at = 0;
        double feedback = 0.0;
    };
    std::vector<Line> combs_;
    std::vector<Line> all_passes_;
};
