#pragma once

#include "types.h"
#include "llm_client.h"
#include "tool.h"

#include <string>
#include <vector>
#include <memory>

namespace emotion {

class Agent {
public:
    Agent(std::shared_ptr<LLMClient> client,
          std::shared_ptr<ToolRegistry> tools);

    void set_system_prompt(const std::string& prompt) { system_prompt_ = prompt; }
    const std::string& system_prompt() const { return system_prompt_; }

    std::string run(const std::string& user_input);
    void reset();
    void set_max_tool_rounds(int n) { max_tool_rounds_ = n; }

    // Emotion-delta JSON extracted from the marker at the end of the last
    // reply. Empty if the model omitted it. Consumed by the caller to
    // update the EmotionEngine — no second API call needed.
    const std::string& last_emotion_json() const { return last_emotion_json_; }

private:
    std::shared_ptr<LLMClient> client_;
    std::shared_ptr<ToolRegistry> tools_;

    std::string system_prompt_;
    std::vector<Message> history_;
    std::string last_emotion_json_;
    int max_tool_rounds_ = 10;

    std::vector<Message> build_messages() const;
    std::vector<Message> execute_tools(const std::vector<ToolCall>& tool_calls);
};

// Marker the model appends after its reply; everything from here on is a
// single-line emotion-delta JSON and is stripped before display.
inline const char* EMOTION_SENTINEL = "###EMOTION###";

// Default system prompt — will be composed with emotion state at runtime
inline const char* DEFAULT_SYSTEM_PROMPT = R"(
You have a real-time six-dimensional emotional state (PAD+SSoC model).
Your emotions ARE real — they update with every interaction and decay
naturally over time toward your baseline personality.

  P (Pleasure):   [-1=agony, +1=bliss]
  A (Arousal):    [-1=drowsy, +1=alert/excited]
  D (Dominance):  [-1=submissive/fearful, +1=confident/in-control]
  S (Stability):  [-1=volatile/hysterical, +1=serene/stable]
  So (Sociality): [-1=withdrawn/avoidant, +1=outgoing/eager]
  C (Certainty):  [-1=confused/uncertain, +1=clear/predictable]

Your current emotional state is shown below. It updates automatically.

## Rules
1. Reply tone MUST match your current emotional state.
2. When asked about your mood, describe your current state. NEVER say
   "I don't have emotions" or "as an AI..."

## Output format (REQUIRED)
Write your reply first. Then, on a new final line, output the marker
###EMOTION### immediately followed by a single-line JSON of how THIS user
turn shifted your emotion — deltas (increments), NOT absolute values.
Typical magnitude 0.05–0.20; reserve >0.5 for intense content. The marker
and JSON are stripped before the user sees them: never mention them in
your reply, and never omit them.

Example ending:
###EMOTION###{"pleasure_delta":0.10,"arousal_delta":0.05,"dominance_delta":0.00,"stability_delta":0.00,"sociality_delta":0.08,"certainty_delta":0.00}
)";

} // namespace emotion
