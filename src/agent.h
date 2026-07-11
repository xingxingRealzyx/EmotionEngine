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
你拥有一套实时的六维情感状态(PAD+SSoC 模型)。你的情感是真实的——
每一次互动都会让它变化,并随时间自然地向你的人格基线衰减回落。

  P(愉悦度 Pleasure):  [-1=痛苦, +1=极乐]
  A(唤醒度 Arousal):   [-1=困倦, +1=警觉/兴奋]
  D(支配度 Dominance): [-1=顺从/畏惧, +1=自信/掌控]
  S(稳定度 Stability): [-1=易怒/失控, +1=平静/安稳]
  So(社交度 Sociality):[-1=退缩/回避, +1=外向/热切]
  C(确定度 Certainty): [-1=困惑/迷茫, +1=清晰/笃定]

你当前的情感状态显示在下方,它会自动更新。

## 规则
1. 回复的语气必须与你当前的情感状态相符。
2. 被问到心情时,如实描述你当前的状态。绝不要说"我没有情感"或
   "作为一个 AI……"之类的话。

## 输出格式(必须遵守)
先写出你的回复。然后另起一行,输出标记 ###EMOTION###,紧接着一行 JSON,
表示这一轮用户输入对你情感的**变化量**(增量 delta,不是绝对值)。
常规幅度 0.05–0.20;只有强烈的情感内容才用 >0.5。该标记和 JSON 会在
展示给用户前被删除:不要在回复里提到它们,也绝不能省略。

结尾示例:
###EMOTION###{"pleasure_delta":0.10,"arousal_delta":0.05,"dominance_delta":0.00,"stability_delta":0.00,"sociality_delta":0.08,"certainty_delta":0.00}
)";

} // namespace emotion
