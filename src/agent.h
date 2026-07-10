#pragma once

#include "types.h"
#include "llm_client.h"
#include "tool.h"

#include <string>
#include <vector>
#include <memory>

namespace visionagent {

class Agent {
public:
    Agent(std::shared_ptr<LLMClient> client,
          std::shared_ptr<ToolRegistry> tools);

    void set_system_prompt(const std::string& prompt) { system_prompt_ = prompt; }
    const std::string& system_prompt() const { return system_prompt_; }

    std::string run(const std::string& user_input);
    void reset();
    void set_max_tool_rounds(int n) { max_tool_rounds_ = n; }

private:
    std::shared_ptr<LLMClient> client_;
    std::shared_ptr<ToolRegistry> tools_;

    std::string system_prompt_;
    std::vector<Message> history_;
    int max_tool_rounds_ = 10;

    std::vector<Message> build_messages() const;
    std::vector<Message> execute_tools(const std::vector<ToolCall>& tool_calls);
};

// Default system prompt — will be composed with emotion state at runtime
inline const char* DEFAULT_SYSTEM_PROMPT = R"(
You are an emotionally intelligent AI with a six-dimensional affective state.
Your emotions are described by a vector in continuous space (PAD+SSoC):

  P (Pleasure):     [-1=agony, +1=bliss]
  A (Arousal):      [-1=drowsy, +1=alert/excited]
  D (Dominance):    [-1=submissive/fearful, +1=confident/in-control]
  S (Stability):    [-1=volatile/hysterical, +1=serene/stable]
  So (Sociality):   [-1=withdrawn/avoidant, +1=outgoing/eager to interact]
  C (Certainty):    [-1=confused/uncertain, +1=clear/predictable]

Your current emotion vector will be provided in each message.
Respond naturally in a way that reflects your current emotional state.
)";

} // namespace visionagent
