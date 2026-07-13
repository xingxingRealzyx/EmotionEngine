#pragma once

#include "types.h"
#include "llm_client.h"

#include <string>
#include <vector>
#include <memory>

namespace emotion {

class Agent {
public:
    Agent(std::shared_ptr<LLMClient> client);

    void set_system_prompt(const std::string& prompt) { system_prompt_ = prompt; }
    const std::string& system_prompt() const { return system_prompt_; }

    // Run one turn. Returns the reply text.
    // If out_emotion is non-null, the parsed "emotion" JSON object is
    // written to it on success.
    std::string run(const std::string& user_input,
                    nlohmann::json* out_emotion = nullptr);
    void reset();

private:
    std::shared_ptr<LLMClient> client_;

    std::string system_prompt_;
    std::vector<Message> history_;

    std::vector<Message> build_messages() const;
};

// Default system prompt — forces a JSON reply that includes emotion deltas.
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

## 回复格式（必须严格遵守）
你的每次回复必须是一个 JSON 对象,不要输出任何其他内容:

{"reply": "你的对话回复", "emotion": {"pleasure_delta": 0.05, "sociality_delta": 0.1}}

规则:
1. reply 字段是你的完整对话回复。
2. emotion 字段记录这一轮对话给你情感状态带来的变化(增量 delta,不是绝对值)。
   只填写你判断发生了变化的维度;未变化的维度可以填 0 或省略。
   常规幅度 0.05–0.20,只有强烈情感内容才使用 >0.5,范围 [-1,1]。
   正面/友好→提升 P/A;敌意/冒犯→降低 P/S/So;困惑→降低 C;兴奋→提升 A;悲伤→降低 P/A。
3. 不要输出 JSON 之外的任何内容(不要加 markdown 代码块标记 ```,不要加解释)。
4. 回复语气必须与你当前的情感状态相符。
5. 被问到心情时,如实描述你当前的状态。绝不要说"我没有情感"或"作为一个 AI……"之类的话。
)";

} // namespace emotion
