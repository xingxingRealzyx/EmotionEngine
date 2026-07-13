#pragma once

#include "config.h"

#include <nlohmann/json.hpp>

#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <thread>

namespace emotion {

class EmotionEngine {
public:
    explicit EmotionEngine(const EmotionConfig& config);
    ~EmotionEngine();

    // Non-copyable (owns a background thread)
    EmotionEngine(const EmotionEngine&) = delete;
    EmotionEngine& operator=(const EmotionEngine&) = delete;

    // Apply a delta (partial update) to the current emotional state.
    // Only non-zero fields in `delta` are applied; others are ignored.
    // All values are clamped to [-1, 1]. Resets the decay timer.
    void apply_delta(const EmotionVector& delta);

    // Apply a delta from a JSON object with keys like "pleasure_delta" etc.
    // Unknown or missing keys are treated as 0.
    void apply_json_delta(const nlohmann::json& j);

    // Get the current emotional state (already decayed by the background
    // thread — no calculation needed here).
    EmotionVector get_state() const;

    // Build a human-readable suffix for injection into the system prompt.
    std::string prompt_suffix() const;

    // Reset to baseline
    void reset();

private:
    EmotionVector baseline_;
    EmotionVector current_;
    double decay_rate_;

    // last_delta_time_: last time apply_delta() was called (for display).
    // last_decay_time_:  last time decay was applied (for the decay thread).
    std::chrono::steady_clock::time_point last_delta_time_;
    std::chrono::steady_clock::time_point last_decay_time_;

    // Background thread that continuously decays current_ toward baseline_.
    std::thread decay_thread_;
    std::atomic<bool> running_{true};
    mutable std::mutex mutex_;

    void decay_loop();

    // Exponential decay toward baseline
    static double decay(double current, double baseline, double rate, double minutes);
};

} // namespace emotion
