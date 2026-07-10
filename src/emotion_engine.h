#pragma once

#include "config.h"

#include <chrono>
#include <string>

namespace visionagent {

class EmotionEngine {
public:
    explicit EmotionEngine(const EmotionConfig& config);

    // Apply a delta (partial update) to the current emotional state.
    // Only non-zero fields in `delta` are applied; others are ignored.
    // All values are clamped to [-1, 1]. Updates the internal timestamp.
    void apply_delta(const EmotionVector& delta);

    // Get the current emotional state, applying decay toward baseline
    // based on elapsed time since the last update.
    EmotionVector get_state() const;

    // Build a human-readable suffix for injection into the system prompt,
    // including timestamp of last update.
    std::string prompt_suffix() const;

    // Direct access to current raw state (no decay applied)
    const EmotionVector& current() const { return current_; }

    // Reset to baseline
    void reset();

private:
    EmotionVector baseline_;
    EmotionVector current_;
    double decay_rate_;
    std::chrono::steady_clock::time_point last_updated_;

    // Apply exponential decay toward baseline
    static double decay(double current, double baseline, double rate, double minutes);
};

} // namespace visionagent
