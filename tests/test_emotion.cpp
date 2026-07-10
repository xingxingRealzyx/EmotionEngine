#include "../src/emotion_engine.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <thread>

// Floating-point approximate comparison
static bool approx(double a, double b, double eps = 1e-6) {
    return std::abs(a - b) < eps;
}

int main() {
    // Set up config with a known baseline
    visionagent::EmotionConfig config;
    config.baseline.pleasure  = 0.2;
    config.baseline.arousal   = 0.1;
    config.baseline.dominance = 0.0;
    config.baseline.stability = 0.3;
    config.baseline.sociality = 0.4;
    config.baseline.certainty = 0.2;
    config.decay_rate = 0.01;

    visionagent::EmotionEngine engine(config);

    // Test 1: initial state equals baseline
    {
        auto state = engine.get_state();
        assert(approx(state.pleasure,  0.2));
        assert(approx(state.arousal,   0.1));
        assert(approx(state.dominance, 0.0));
        assert(approx(state.stability, 0.3));
        assert(approx(state.sociality, 0.4));
        assert(approx(state.certainty, 0.2));
        std::cout << "[PASS] initial state == baseline\n";
    }

    // Test 2: apply positive delta
    {
        visionagent::EmotionVector delta;
        delta.pleasure = 0.3;
        delta.arousal  = 0.2;
        engine.apply_delta(delta);

        auto state = engine.get_state();
        assert(approx(state.pleasure,  0.5));
        assert(approx(state.arousal,   0.3));
        assert(approx(state.dominance, 0.0));
        std::cout << "[PASS] positive delta applied\n";
    }

    // Test 3: apply negative delta
    {
        visionagent::EmotionVector delta;
        delta.sociality = -0.3;
        delta.certainty = -0.1;
        engine.apply_delta(delta);

        auto state = engine.get_state();
        assert(approx(state.sociality, 0.1));
        assert(approx(state.certainty, 0.1));
        std::cout << "[PASS] negative delta applied\n";
    }

    // Test 4: clamp to [-1, 1]
    {
        visionagent::EmotionVector delta;
        delta.pleasure = -2.0;
        engine.apply_delta(delta);

        auto state = engine.get_state();
        assert(approx(state.pleasure, -1.0));
        std::cout << "[PASS] value clamped to [-1, 1]\n";
    }

    // Test 5: zero delta does not change values
    {
        visionagent::EmotionVector delta;
        auto before = engine.get_state();
        engine.apply_delta(delta);
        auto after = engine.get_state();
        assert(approx(after.pleasure,  before.pleasure));
        assert(approx(after.arousal,   before.arousal));
        std::cout << "[PASS] zero delta is no-op\n";
    }

    // Test 6: decay toward baseline
    {
        engine.reset();
        auto at_start = engine.get_state();
        assert(approx(at_start.pleasure, 0.2));

        visionagent::EmotionVector delta;
        delta.pleasure = 0.6;
        engine.apply_delta(delta);

        auto peaked = engine.get_state();
        assert(approx(peaked.pleasure, 0.8));

        std::this_thread::sleep_for(std::chrono::seconds(1));
        auto decayed = engine.get_state();
        assert(decayed.pleasure < 0.8);
        assert(decayed.pleasure > 0.2);
        std::cout << "[PASS] decay toward baseline (1s: 0.8 → "
                  << decayed.pleasure << ")\n";
    }

    // Test 7: prompt_suffix contains all dimensions
    {
        auto suffix = engine.prompt_suffix();
        assert(suffix.find("P(Pleasure)")  != std::string::npos);
        assert(suffix.find("A(Arousal)")   != std::string::npos);
        assert(suffix.find("D(Dominance)") != std::string::npos);
        assert(suffix.find("S(Stability)") != std::string::npos);
        assert(suffix.find("So(Sociality)") != std::string::npos);
        assert(suffix.find("C(Certainty)") != std::string::npos);
        assert(suffix.find("Last updated:") != std::string::npos);
        std::cout << "[PASS] prompt_suffix contains all 6 dimensions\n";
    }

    // Test 8: reset restores baseline
    {
        engine.reset();
        auto state = engine.get_state();
        assert(approx(state.pleasure,  0.2));
        assert(approx(state.arousal,   0.1));
        assert(approx(state.dominance, 0.0));
        assert(approx(state.stability, 0.3));
        assert(approx(state.sociality, 0.4));
        assert(approx(state.certainty, 0.2));
        std::cout << "[PASS] reset restores baseline\n";
    }

    std::cout << "\nAll tests passed!\n";
    return 0;
}
