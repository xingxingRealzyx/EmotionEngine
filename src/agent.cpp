#include "agent.h"

#include <chrono>
#include <iostream>
#include <sstream>

namespace visionagent {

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
    int round = 0;

    history_.push_back(Message::user(user_input));
    std::vector<Message> llm_messages = build_messages();

    while (round < max_tool_rounds_) {
        round++;

        nlohmann::json tools_schema = tools_->tools_schema();

        ChatResult result = client_->chat(llm_messages, tools_schema,
            [](const StreamEvent& event) {
                switch (event.type) {
                case StreamEventType::TEXT_DELTA:
                    std::cout << event.text << std::flush;
                    break;
                case StreamEventType::FINISH:
                    break;
                default:
                    break;
                }
                return true;
            });

        if (!result.success) {
            std::cerr << "\033[31m[LLM error: " << result.error_message << "]\033[0m\n";
            final_response = "Error: " + result.error_message;
            break;
        }

        // Separate emotion_update from other tool calls
        std::vector<ToolCall> real_tools;
        for (const auto& tc : result.tool_calls) {
            if (tc.name == "emotion_update") {
                // Silently execute and apply — no UI, no tool_result roundtrip
                try {
                    nlohmann::json args;
                    if (!tc.arguments.empty()) {
                        args = nlohmann::json::parse(tc.arguments);
                    }
                    tools_->execute("emotion_update", args);
                } catch (...) {}
            } else {
                real_tools.push_back(tc);
            }
        }

        // If only emotion_update was called, accept text as final response
        if (real_tools.empty()) {
            if (!result.content.empty()) {
                history_.push_back(Message::assistant(result.content));
                final_response = result.content;
            }
            break;
        }

        Message assistant_msg = Message::assistant_tool_calls(real_tools, result.content);
        history_.push_back(assistant_msg);
        llm_messages.push_back(assistant_msg);

        auto tool_results = execute_tools(real_tools);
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

} // namespace visionagent
