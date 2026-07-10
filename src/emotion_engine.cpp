#include "emotion_engine.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace visionagent {

EmotionEngine::EmotionEngine(const EmotionConfig& config)
    : baseline_(config.baseline)
    , current_(config.baseline)
    , decay_rate_(config.decay_rate)
    , last_updated_(std::chrono::steady_clock::now())
{
}

void EmotionEngine::apply_delta(const EmotionVector& delta) {
    if (delta.pleasure != 0.0 || delta.arousal != 0.0 ||
        delta.dominance != 0.0 || delta.stability != 0.0 ||
        delta.sociality != 0.0 || delta.certainty != 0.0) {
        last_updated_ = std::chrono::steady_clock::now();
    }

    auto clamp = [](double v) {
        return std::max(-1.0, std::min(1.0, v));
    };

    if (delta.pleasure != 0.0)  current_.pleasure  = clamp(current_.pleasure  + delta.pleasure);
    if (delta.arousal != 0.0)   current_.arousal   = clamp(current_.arousal   + delta.arousal);
    if (delta.dominance != 0.0) current_.dominance = clamp(current_.dominance + delta.dominance);
    if (delta.stability != 0.0) current_.stability = clamp(current_.stability + delta.stability);
    if (delta.sociality != 0.0) current_.sociality = clamp(current_.sociality + delta.sociality);
    if (delta.certainty != 0.0) current_.certainty = clamp(current_.certainty + delta.certainty);
}

double EmotionEngine::decay(double current, double baseline, double rate, double minutes) {
    if (minutes <= 0.0) return current;
    double factor = std::exp(-rate * minutes);
    return baseline + (current - baseline) * factor;
}

EmotionVector EmotionEngine::get_state() const {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::duration<double>>(
        now - last_updated_).count();
    double minutes = elapsed / 60.0;

    EmotionVector state;
    state.pleasure  = decay(current_.pleasure,  baseline_.pleasure,  decay_rate_, minutes);
    state.arousal   = decay(current_.arousal,   baseline_.arousal,   decay_rate_, minutes);
    state.dominance = decay(current_.dominance, baseline_.dominance, decay_rate_, minutes);
    state.stability = decay(current_.stability, baseline_.stability, decay_rate_, minutes);
    state.sociality = decay(current_.sociality, baseline_.sociality, decay_rate_, minutes);
    state.certainty = decay(current_.certainty, baseline_.certainty, decay_rate_, minutes);
    return state;
}

std::string EmotionEngine::prompt_suffix() const {
    auto state = get_state();

    // Compute elapsed for display
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
        now - last_updated_).count();

    std::ostringstream oss;
    oss << "\n## Current Emotional State\n"
        << "  P(Pleasure):  " << std::fixed << std::setprecision(2) << state.pleasure
        << "  A(Arousal):   " << state.arousal
        << "  D(Dominance): " << state.dominance << "\n"
        << "  S(Stability): " << state.stability
        << "  So(Sociality):" << state.sociality
        << "  C(Certainty): " << state.certainty << "\n"
        << "  Last updated: " << elapsed << "s ago"
        << " (baseline decay: " << std::setprecision(3)
        << decay_rate_ << "/min)\n";

    return oss.str();
}

void EmotionEngine::reset() {
    current_ = baseline_;
    last_updated_ = std::chrono::steady_clock::now();
}

} // namespace visionagent
