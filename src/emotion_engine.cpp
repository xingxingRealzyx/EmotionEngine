#include "emotion_engine.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace emotion {

EmotionEngine::EmotionEngine(const EmotionConfig& config)
    : baseline_(config.baseline)
    , current_(config.baseline)
    , decay_rate_(config.decay_rate)
    , last_updated_(std::chrono::steady_clock::now())
{
}

void EmotionEngine::apply_delta(const EmotionVector& delta) {
    bool changed = delta.pleasure != 0.0 || delta.arousal != 0.0 ||
                   delta.dominance != 0.0 || delta.stability != 0.0 ||
                   delta.sociality != 0.0 || delta.certainty != 0.0;

    if (!changed) {
        std::cout << "\n\n\033[35m[Emotion]\033[0m —\n" << std::flush;
        return;
    }

    last_updated_ = std::chrono::steady_clock::now();

    auto clamp = [](double v) {
        return std::max(-1.0, std::min(1.0, v));
    };

    // Print delta for each changed dimension
    std::ostringstream oss;
    oss << "\n\n\033[35m[Emotion]\033[0m ";

    auto apply = [&](const char* label, double& current, double d) {
        if (d == 0.0) return;
        current = clamp(current + d);
        oss << label << " " << std::showpos << std::fixed << std::setprecision(2)
            << d << std::noshowpos << " → " << std::setprecision(2)
            << current << "  ";
    };

    apply("P", current_.pleasure,  delta.pleasure);
    apply("A", current_.arousal,   delta.arousal);
    apply("D", current_.dominance, delta.dominance);
    apply("S", current_.stability, delta.stability);
    apply("So", current_.sociality, delta.sociality);
    apply("C", current_.certainty, delta.certainty);

    std::cout << oss.str() << "\n" << std::flush;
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

} // namespace emotion
