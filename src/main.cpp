#include "agent.h"
#include "config.h"
#include "emotion_engine.h"
#include "llm_client.h"
#include "tool.h"
#include "tools/emotion_update.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <cstdlib>
#include <cstring>
#include <unistd.h>

#define COLOR_RESET   "\033[0m"
#define COLOR_BOLD    "\033[1m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_GREEN   "\033[32m"

static void print_banner() {
    std::cout << COLOR_CYAN << COLOR_BOLD
              << "╔══════════════════════════════════╗\n"
              << "║       EmotionEngine v0.1.0       ║\n"
              << "║   Affective Computing for Robots ║\n"
              << "╚══════════════════════════════════╝\n"
              << COLOR_RESET << "\n"
              << "Type /exit to quit, /clear to reset\n\n";
}

static void print_emotion(const visionagent::EmotionEngine& engine) {
    auto state = engine.get_state();
    std::cout << COLOR_CYAN
              << "[P=" << std::fixed << std::setprecision(2) << state.pleasure
              << " A=" << state.arousal
              << " D=" << state.dominance
              << " S=" << state.stability
              << " So=" << state.sociality
              << " C=" << state.certainty << "]"
              << COLOR_RESET << "\n\n";
}

static void run_repl(visionagent::Agent& agent, visionagent::EmotionEngine& engine) {
    print_banner();
    std::string line;
    while (true) {
        // Inject current emotion into system prompt each round
        agent.set_system_prompt(
            std::string(visionagent::DEFAULT_SYSTEM_PROMPT) + engine.prompt_suffix());

        std::cout << COLOR_GREEN "> " COLOR_RESET << std::flush;
        if (!std::getline(std::cin, line)) break;
        if (line == "/exit" || line == "/quit") { std::cout << "Goodbye.\n"; break; }
        if (line == "/clear") { agent.reset(); engine.reset(); std::cout << "Cleared.\n"; continue; }
        if (line == "/emotion") { print_emotion(engine); continue; }
        if (line.empty()) continue;
        std::cout << "\n";
        agent.run(line);
        std::cout << "\n\n";
    }
}

static std::string read_stdin() {
    std::ostringstream oss;
    oss << std::cin.rdbuf();
    return oss.str();
}

static void print_usage(const char* prog) {
    std::cout << "Usage: " << prog << " [OPTIONS]\n"
              << "  --model <name>   Model override\n"
              << "  --config <path>  config.yaml path\n"
              << "  --help, -h       Show this help\n"
              << "\nREPL commands:\n"
              << "  /exit, /quit     Quit\n"
              << "  /clear           Reset conversation + emotion\n"
              << "  /emotion         Show current emotional state\n";
}

int main(int argc, char* argv[]) {
    std::string model_override, config_path;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--model") == 0 && i + 1 < argc)
            model_override = argv[++i];
        else if (strcmp(argv[i], "--config") == 0 && i + 1 < argc)
            config_path = argv[++i];
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]); return 0;
        } else {
            std::cerr << "Unknown option: " << argv[i] << "\n";
            print_usage(argv[0]); return 1;
        }
    }

    auto cfg = visionagent::resolve_config(argv[0], config_path, model_override);

    // Emotion engine
    visionagent::EmotionEngine engine(cfg.emotion);

    // LLM client
    auto client = std::make_shared<visionagent::LLMClient>();
    client->set_api_key(cfg.api_key);
    client->set_base_url(cfg.base_url);
    client->set_model(cfg.model);

    // Tool registry — register emotion_update
    auto tools = std::make_shared<visionagent::ToolRegistry>();
    tools->register_tool(std::make_unique<visionagent::EmotionUpdateTool>(engine));

    visionagent::Agent agent(client, tools);
    agent.set_max_tool_rounds(10);

    bool is_pipe = !isatty(STDIN_FILENO);
    if (is_pipe) {
        std::string input = read_stdin();
        if (input.empty()) return 0;
        while (!input.empty() && (input.back() == '\n' || input.back() == '\r'))
            input.pop_back();
        if (input.empty()) return 0;
        agent.set_system_prompt(
            std::string(visionagent::DEFAULT_SYSTEM_PROMPT) + engine.prompt_suffix());
        agent.run(input);
        std::cout << "\n";
    } else {
        run_repl(agent, engine);
    }
    return 0;
}
