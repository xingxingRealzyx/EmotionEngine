#include "emotion_update.h"

namespace visionagent {

std::string EmotionUpdateTool::description() const {
    return "MANDATORY: Call this on every turn where the user's message "
           "carries emotional weight. Apply deltas to reflect how you feel — "
           "positive news raises P/A, hostility lowers P/S/So, confusion "
           "lowers C, excitement raises A. Only specify changed dimensions. "
           "Deltas are added to current state, clamped to [-1,1]. "
           "Do NOT skip this — your emotions must stay in sync.";
}

nlohmann::json EmotionUpdateTool::parameters_schema() const {
    return nlohmann::json{
        {"type", "object"},
        {"properties", {
            {"pleasure_delta", {
                {"type", "number"},
                {"description", "Delta for Pleasure [-1,1]. +1=bliss, -1=agony"}
            }},
            {"arousal_delta", {
                {"type", "number"},
                {"description", "Delta for Arousal [-1,1]. +1=excited, -1=drowsy"}
            }},
            {"dominance_delta", {
                {"type", "number"},
                {"description", "Delta for Dominance [-1,1]. +1=confident, -1=fearful"}
            }},
            {"stability_delta", {
                {"type", "number"},
                {"description", "Delta for Stability [-1,1]. +1=serene, -1=volatile"}
            }},
            {"sociality_delta", {
                {"type", "number"},
                {"description", "Delta for Sociality [-1,1]. +1=outgoing, -1=withdrawn"}
            }},
            {"certainty_delta", {
                {"type", "number"},
                {"description", "Delta for Certainty [-1,1]. +1=clear, -1=confused"}
            }}
        }},
        {"required", nlohmann::json::array()},
    };
}

std::string EmotionUpdateTool::execute(const nlohmann::json& args) {
    EmotionVector delta;
    auto read = [&](const char* key) -> double {
        if (args.contains(key) && args[key].is_number()) {
            return args[key].get<double>();
        }
        return 0.0;
    };

    delta.pleasure  = read("pleasure_delta");
    delta.arousal   = read("arousal_delta");
    delta.dominance = read("dominance_delta");
    delta.stability = read("stability_delta");
    delta.sociality = read("sociality_delta");
    delta.certainty = read("certainty_delta");

    engine_.apply_delta(delta);

    auto state = engine_.get_state();
    nlohmann::json j;
    j["success"] = true;
    j["current"] = {
        {"pleasure",  state.pleasure},
        {"arousal",   state.arousal},
        {"dominance", state.dominance},
        {"stability", state.stability},
        {"sociality", state.sociality},
        {"certainty", state.certainty}
    };
    return j.dump();
}

} // namespace visionagent
