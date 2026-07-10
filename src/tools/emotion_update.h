#pragma once

#include "../tool.h"
#include "../emotion_engine.h"

namespace visionagent {

class EmotionUpdateTool : public Tool {
public:
    explicit EmotionUpdateTool(EmotionEngine& engine) : engine_(engine) {}

    std::string name() const override { return "emotion_update"; }
    std::string description() const override;
    nlohmann::json parameters_schema() const override;
    std::string execute(const nlohmann::json& args) override;

private:
    EmotionEngine& engine_;
};

} // namespace visionagent
