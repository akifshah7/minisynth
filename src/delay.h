#pragma once

#include <cstddef>
#include <vector>

// The range of the time of the delay, in seconds, and of its feedback.
constexpr double kMinDelaySeconds = 0.001;
constexpr double kMaxDelaySeconds = 2.0;
constexpr double kMinDelayFeedback = 0.0;
constexpr double kMaxDelayFeedback = 0.9;

// How many samples the delay time is: the nearest whole number of them.
std::size_t delay_samples(double seconds, int sample_rate);

// A delay that feeds back into itself: one sample in, one sample out per
// call. What comes out is what went in, plus what came out one delay time
// ago turned down by the feedback. So a sound is followed by echoes one
// delay time apart, the first at the feedback times the level of the sound
// and each one after at the feedback times the level of the one before. A
// feedback of 0 gives no echoes and leaves the sound as it is.
//
// The time must be at least one sample, and the feedback under 1, where
// the echoes would never die away.
class Delay {
public:
    Delay(double seconds, double feedback, int sample_rate);

    float next(float sample);

private:
    double feedback_;
    std::vector<float> line_;  // what came out over the last delay time
    std::size_t at_ = 0;       // where in the line the oldest of it is
};

// How many echoes of a sound are played before what is left of them is too
// quiet for a 16-bit file to hold: the echoes after that many, added up,
// are under half a step of such a file for a sound at full scale. None for
// a feedback of 0.
int echoes_played(double feedback);
