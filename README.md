# VisionAgent

> A minimal general-purpose AI agent in C++17 — with vision, screenshots, and camera support.

## Why C++?

Let's be honest — when someone says "I'm building an LLM agent in C++," the first reaction is usually "...why not Python? Or Rust?"

But once you see the code, it clicks:

**The type system hits a sweet spot.** Not too bare like C, not too ceremonial like Rust. `std::variant` for content blocks, simple structs for messages, virtual dispatch for tools — every abstraction maps directly to what the program *actually does*. No `Arc<Mutex<Box<dyn Future<Output = Result<...>>>>>` — just a `while` loop you can read from top to bottom in one sitting.

**No async runtime, no problem.** The agent loop is synchronous: build messages → POST to LLM → stream back → tool calls? → execute → append to history → loop. That's four steps, no `.await` chains, no `Pin<Box<>>`. The flow is the code is the flow.

**C++ trusts you, and that's liberating during prototyping.** No borrow checker arguing with you about who owns the conversation history. No lifetime annotations threading through every callback. You want to stash a string in a struct? Just... do it. The compiler gets out of your way so you can get the architecture right first.

**The performance is a quiet flex.** Zero-copy string views, cache-friendly memory layout, and a binary that starts in milliseconds. Your GPU is doing the heavy lifting for the LLM anyway — why should your agent shell waste cycles on a JIT or GC?

Rust will give you fearless concurrency. Python will give you a one-liner `requests.post()`. But C++ gives you something rarer: **code that reads like pseudocode, runs like a native binary, and lets you focus on the architecture instead of the ceremony.** Sometimes that's exactly what you need.

---

## Architecture

```
┌──────────────┐     ┌──────────────┐     ┌─────────────────┐
│   main.cpp   │────▶│  Agent Loop  │────▶│   LLM Client    │
│  (REPL/pipe) │     │  (agent.cpp) │     │ (llm_client.cpp)│
└──────────────┘     └──────┬───────┘     └────────┬────────┘
                            │                      │
                            ▼                      ▼
                     ┌──────────────┐     ┌─────────────────┐
                     │ Tool Registry│     │  OpenAI API     │
                     │  (tool.cpp)  │     │  (HTTP SSE)     │
                     └──────────────┘     └─────────────────┘
                            │
                            ▼
                     ┌──────────────┐
                     │   Config     │
                     │ (config.cpp) │
                     └──────────────┘
```

**Core loop:**
```
User Input → Build Messages → LLM API (streaming SSE)
                                    ↓
                               Response
                                    ↓
                    ┌── Tool calls? → Execute → Append → Loop
                    │      │
                    │      └── Image tool? → Inject multimodal → Continue
                    └── Text? → Print → Done
```

## Features

- **OpenAI API standard** — works with OpenAI, MiniMax, DeepSeek, or any compatible provider
- **Vision support** — screenshot + camera tools with automatic multimodal image injection
- **Streaming SSE** — real-time text output via libcurl
- **Tool calling** — LLM can read/write/edit files, run bash, capture screen/camera
- **Config file** — `config.yaml` with precedence: `--model` CLI > env vars > config.yaml > default
- **Image compression** — auto-resize screenshots (800px PNG) and camera (640px JPEG) to stay within context limits
- **Extensible tools** — clean virtual base class, add a tool in ~30 lines
- **Interactive REPL** — default mode (auto-detects pipe input)
- **Single binary** — ~1.6MB, no runtime dependencies beyond libcurl

## Quick Start

```bash
# Clone
git clone git@github.com:xingxingRealzyx/VisionAgent.git
cd VisionAgent

# Build (requires cmake, libcurl, C++17 compiler)
mkdir build && cd build
cmake .. && make

# Set up config (copy example and fill in your key)
cp ../config.example.yaml ../config.yaml
# Edit config.yaml with your API key and model

# Launch interactive REPL
./visionagent

# Or pipe a single query
echo "Take a screenshot and describe what's on screen" | ./visionagent

# Use with other providers
# config.yaml:
#   openai:
#     api_key: sk-...
#     base_url: https://api.deepseek.com
#     model: deepseek-chat
```

## Configuration

### config.yaml (recommended)

```yaml
openai:
  api_key: sk-your-key-here
  base_url: https://api.minimaxi.com/v1
  model: MiniMax-M3          # must be a vision-capable model
```

### Precedence

```
--model CLI flag > $OPENAI_MODEL > config.yaml > "gpt-4o"
--config CLI flag → explicit config.yaml path (default: ../config.yaml)
```

### Environment variables (optional override)

| Variable | Description |
|----------|-------------|
| `OPENAI_API_KEY` | API key (overrides config.yaml) |
| `OPENAI_BASE_URL` | Base URL (overrides config.yaml) |
| `OPENAI_MODEL` | Model name (overrides config.yaml) |

### CLI options

```
  --model <name>   Override model
  --config <path>  Path to config.yaml
  --help, -h       Show usage
```

### REPL commands

```
  /exit, /quit     Quit
  /clear           Reset conversation history
```

> **Important:** Use a vision-capable model (e.g. `MiniMax-M3`, `gpt-4o`). Text-only models
> like `MiniMax-M2.7` cannot process image data from screenshot/camera tools.

## Built-in Tools

| Tool | Parameters | Description |
|------|-----------|-------------|
| `screenshot` | `region` (optional), `display` (optional) | Capture screen (auto-resized to 800px PNG) |
| `camera` | `width`, `height` (both optional) | Capture camera frame (auto-resized to 640px JPEG) |
| `read_file` | `file_path` | Read a file with line numbers |
| `write_file` | `file_path`, `content` | Create or overwrite a file |
| `edit_file` | `file_path`, `old_string`, `new_string` | Exact string replacement with uniqueness check |
| `bash` | `command` | Execute shell commands |

Screenshot and camera images are automatically injected as multimodal content
so the vision model can see them — no manual handling needed.

## Dependencies

- **C++17** compiler (Clang, GCC, MSVC)
- **CMake** ≥ 3.14
- **libcurl** (comes with macOS, `apt install libcurl4-openssl-dev` on Linux)
- **nlohmann/json** (header-only, in `third_party/`)
- **mini-yaml** (header+source, in `third_party/`)

## Project Structure

```
visionagent/
├── CMakeLists.txt
├── config.example.yaml
├── README.md
├── src/
│   ├── main.cpp              # Entry point + REPL
│   ├── config.h / config.cpp # YAML config loading + precedence
│   ├── types.h               # Message / ToolCall / ContentPart types
│   ├── agent.h / agent.cpp   # Agent core loop + image injection
│   ├── llm_client.h / .cpp   # OpenAI API + SSE streaming
│   ├── tool.h / tool.cpp     # Tool base class + registry
│   ├── base64.h              # Base64 encode/decode
│   └── tools/
│       ├── screenshot.h / .cpp
│       ├── camera.h / .cpp
│       ├── read_file.h / .cpp
│       ├── write_file.h / .cpp
│       ├── edit_file.h / .cpp
│       └── bash.h / .cpp
├── third_party/
│   ├── nlohmann/json.hpp
│   └── mini-yaml/yaml/       # YAML parser
└── tests/
    └── test_tools.cpp
```

## License

MIT
