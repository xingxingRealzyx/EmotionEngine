#include "agent.h"

#include <chrono>
#include <iostream>

namespace emotion {

Agent::Agent(std::shared_ptr<LLMClient> client)
    : client_(std::move(client))
    , system_prompt_(DEFAULT_SYSTEM_PROMPT)
{
}

void Agent::reset() {
    history_.clear();
}

std::vector<Message> Agent::build_messages() const {
    std::vector<Message> messages;
    if (!system_prompt_.empty()) {
        messages.push_back(Message::system(system_prompt_));
    }
    for (const auto& msg : history_) {
        messages.push_back(msg);
    }
    return messages;
}

// Try to extract a JSON object from text that may have markdown fences
// or stray text around it.
static nlohmann::json extract_json(const std::string& text) {
    // 1. Try raw parse first (model complied perfectly).
    try {
        return nlohmann::json::parse(text);
    } catch (...) {}

    // 2. Strip ```json ... ``` fences.
    std::string cleaned = text;
    auto strip = [](std::string& s, const std::string& tag) {
        size_t p = s.find(tag);
        if (p != std::string::npos) s.erase(p, tag.size());
    };
    strip(cleaned, "```json");
    strip(cleaned, "```");
    try {
        return nlohmann::json::parse(cleaned);
    } catch (...) {}

    // 3. Find the first '{' / last '}' slice.
    size_t start = cleaned.find('{');
    size_t end   = cleaned.rfind('}');
    if (start != std::string::npos && end != std::string::npos && end > start) {
        try {
            return nlohmann::json::parse(cleaned.substr(start, end - start + 1));
        } catch (...) {}
    }

    // 4. Give up — return the text as the reply.
    return nlohmann::json{{"reply", text}};
}

std::string Agent::run(const std::string& user_input, nlohmann::json* out_emotion) {
    if (user_input.empty()) return "";

    auto start_time = std::chrono::steady_clock::now();

    history_.push_back(Message::user(user_input));
    std::vector<Message> llm_messages = build_messages();

    // Collect full response without streaming (JSON would look ugly).
    std::string full_text;
    auto collect = [&full_text](const StreamEvent& event) {
        if (event.type == StreamEventType::TEXT_DELTA) {
            full_text += event.text;
        }
        return true;
    };

    ChatResult result = client_->chat(llm_messages, nlohmann::json::array(), collect);

    if (!result.success) {
        // Roll back: the user message was already pushed but got no reply.
        history_.pop_back();
        std::cerr << "\033[31m[LLM error: " << result.error_message << "]\033[0m\n";
        return "Error: " + result.error_message;
    }
    // Parse JSON response.
    auto j = extract_json(full_text);
    std::string reply = j.value("reply", full_text);

    // Trim trailing whitespace.
    while (!reply.empty() &&
           (reply.back() == '\n' || reply.back() == '\r' ||
            reply.back() == ' '  || reply.back() == '\t')) {
        reply.pop_back();
    }

    // Store the RAW JSON in history so the model sees consistent
    // JSON-formatted assistant messages on subsequent turns.
    if (!full_text.empty()) {
        history_.push_back(Message::assistant(full_text));
    }

    auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start_time).count();

    // Print reply then timing.
    std::cout << reply << "\n\033[2m[" << elapsed_ms << "ms]\033[0m";

    // Return emotion delta to caller.
    if (out_emotion && j.contains("emotion") && j["emotion"].is_object()) {
        *out_emotion = j["emotion"];
    }

    return reply;
}

} // namespace emotion
