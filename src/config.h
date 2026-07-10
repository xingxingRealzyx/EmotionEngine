#pragma once

#include <string>

namespace visionagent {

// Six-dimensional emotion vector
struct EmotionVector {
    double pleasure = 0.0;
    double arousal = 0.0;
    double dominance = 0.0;
    double stability = 0.0;
    double sociality = 0.0;
    double certainty = 0.0;
};

// Emotion-specific configuration
struct EmotionConfig {
    EmotionVector baseline;
    double decay_rate = 0.01;  // per minute toward baseline
};

// Resolved runtime configuration for the LLM client.
struct Config {
    std::string api_key;
    std::string base_url;
    std::string model;
    EmotionConfig emotion;
};

// Resolves the final config by precedence: --model flag > env vars >
// config.yaml > built-in default ("gpt-4o").
Config resolve_config(const char* argv0,
                      const std::string& explicit_config_path,
                      const std::string& model_override);

} // namespace visionagent
