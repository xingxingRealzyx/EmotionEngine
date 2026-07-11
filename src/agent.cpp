#include "agent.h"

#include <chrono>
#include <iostream>
#include <sstream>

namespace emotion {

Agent::Agent(std::shared_ptr<LLMClient> client,
             std::shared_ptr<ToolRegistry> tools)
    : client_(std::move(client))
    , tools_(std::move(tools))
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

std::vector<Message> Agent::execute_tools(const std::vector<ToolCall>& tool_calls) {
    std::vector<Message> results;
    for (const auto& tc : tool_calls) {
        std::cout << "\n\033[36m[Tool: " << tc.name << "]\033[0m ";

        nlohmann::json args;
        try {
            if (!tc.arguments.empty()) {
                args = nlohmann::json::parse(tc.arguments);
            }
        } catch (const nlohmann::json::exception& e) {
            results.push_back(Message::tool_result(tc.id,
                "Error: failed to parse arguments: " + std::string(e.what())));
            continue;
        }

        std::string output = tools_->execute(tc.name, args);

        std::istringstream stream(output);
        std::string line;
        int preview_lines = 0;
        while (std::getline(stream, line) && preview_lines < 3) {
            std::cout << "  " << line << "\n";
            preview_lines++;
        }

        results.push_back(Message::tool_result(tc.id, output));
    }
    return results;
}

std::string Agent::run(const std::string& user_input) {
    if (user_input.empty()) return "";

    auto start_time = std::chrono::steady_clock::now();
    std::string final_response;
    last_emotion_json_.clear();
    int round = 0;

    history_.push_back(Message::user(user_input));
    std::vector<Message> llm_messages = build_messages();

    const std::string kSentinel = EMOTION_SENTINEL;

    while (round < max_tool_rounds_) {
        round++;

        nlohmann::json tools_schema = tools_->tools_schema();

        // Stream text to the terminal, but suppress the emotion marker and
        // everything after it. We hold back the last (sentinel-1) chars so a
        // partial marker split across deltas is never printed.
        std::string vis_acc;   // visible-region accumulator
        size_t shown = 0;      // chars already flushed to stdout
        bool hit_sentinel = false;

        ChatResult result = client_->chat(llm_messages, tools_schema,
            [&](const StreamEvent& event) {
                if (event.type == StreamEventType::TEXT_DELTA) {
                    if (hit_sentinel) return true;
                    vis_acc += event.text;
                    size_t p = vis_acc.find(kSentinel);
                    size_t printable;
                    if (p != std::string::npos) {
                        printable = p;
                        hit_sentinel = true;
                    } else {
                        size_t hold = kSentinel.size() - 1;
                        printable = vis_acc.size() > hold ? vis_acc.size() - hold : 0;
                    }
                    if (printable > shown) {
                        std::cout << vis_acc.substr(shown, printable - shown) << std::flush;
                        shown = printable;
                    }
                }
                return true;
            });

        if (!result.success) {
            std::cerr << "\033[31m[LLM error: " << result.error_message << "]\033[0m\n";
            final_response = "Error: " + result.error_message;
            break;
        }

        // Split the full text at the marker: visible reply vs emotion JSON.
        const std::string& full = result.content;
        size_t sp = full.find(kSentinel);
        std::string visible = (sp == std::string::npos) ? full : full.substr(0, sp);
        std::string emo_json = (sp == std::string::npos)
            ? std::string() : full.substr(sp + kSentinel.size());

        // Flush any held-back visible tail the streaming loop didn't emit.
        if (visible.size() > shown) {
            std::cout << visible.substr(shown) << std::flush;
        }

        // No tool calls → accept the text as the final response
        if (result.tool_calls.empty()) {
            while (!visible.empty() &&
                   (visible.back() == '\n' || visible.back() == '\r' ||
                    visible.back() == ' '  || visible.back() == '\t')) {
                visible.pop_back();
            }
            if (!visible.empty()) {
                history_.push_back(Message::assistant(visible));
                final_response = visible;
            }
            last_emotion_json_ = emo_json;
            break;
        }

        Message assistant_msg = Message::assistant_tool_calls(result.tool_calls, visible);
        history_.push_back(assistant_msg);
        llm_messages.push_back(assistant_msg);

        auto tool_results = execute_tools(result.tool_calls);
        for (const auto& tr : tool_results) {
            history_.push_back(tr);
            llm_messages.push_back(tr);
        }

        std::cout << "\n";
    }

    if (round >= max_tool_rounds_ && final_response.empty()) {
        final_response = "[Max tool call rounds reached]";
    }

    auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start_time).count();
    std::cout << "\n\033[2m[" << elapsed_ms << "ms]\033[0m";

    return final_response;
}

} // namespace emotion
