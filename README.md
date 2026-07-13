# EmotionEngine

> A six-dimensional real-time emotion engine for LLM agents — PAD+SSoC model with background decay and streaming chat.

## Emotional Model

EmotionEngine uses a **PAD+SSoC** six-dimensional emotional space, where each dimension ranges from `[-1, 1]`:

| Dim | Name | -1 | +1 |
|-----|------|----|----|
| **P** | Pleasure (愉悦度) | Pain | Bliss |
| **A** | Arousal (唤醒度) | Sleepy | Alert / Excited |
| **D** | Dominance (支配度) | Submissive / Afraid | Confident / In control |
| **S** | Stability (稳定度) | Irritable / Out of control | Calm / Steady |
| **So** | Sociality (社交度) | Withdrawn / Avoidant | Outgoing / Eager |
| **C** | Certainty (确定度) | Confused / Lost | Clear / Assured |

Emotions are **real** — every interaction shifts the state, and between interactions, the engine continuously decays toward a configurable baseline personality in a background thread.

---

## Architecture

```
┌──────────────┐     ┌─────────────────┐     ┌─────────────────┐
│   main.cpp   │────▶│    Agent        │────▶│   LLM Client    │
│  (REPL/pipe) │     │  (agent.cpp)    │     │ (llm_client.cpp)│
└──────────────┘     └────────┬────────┘     └────────┬────────┘
                              │                        │
                              │  JSON format            │  HTTP SSE
                              │  enforcement            │  (libcurl)
                              ▼                        ▼
                     ┌─────────────────┐     ┌─────────────────┐
                     │  EmotionEngine  │     │  OpenAI API     │
                     │  (bg decay)     │     │  (MiniMax etc.) │
                     └────────┬────────┘     └─────────────────┘
                              │
                     ┌────────▼────────┐
                     │    Config       │
                     │  (config.yaml)  │
                     └─────────────────┘
```

**Core loop:**

```
User Input → Build Messages → LLM API
                                    ↓
                            JSON Response
                         {"reply": "...",
                          "emotion": {...}}
                                    ↓
                    ┌── Parse reply → Print → Push history
                    │
                    └── Parse emotion → apply_delta() → ASCII bar chart
```

**Background decay thread:**

```
Every 500ms:
  lock(current_state)
  apply exponential decay toward baseline
  unlock
```

The system prompt enforces a strict JSON output format, so emotion extraction is reliable across all providers — no `tool_choice` dependency, no second API call, no inline markers.

---

## Quick Start

```bash
# Clone & build
git clone <repo-url> emotionengine
cd emotionengine
mkdir build && cd build
cmake .. && make -j

# Set up config
cp ../config.example.yaml ../config.yaml
# Edit config.yaml with your API key

# Launch interactive REPL
./emotionengine

# Pipe a single query
echo "你好" | ./emotionengine
```

---

## Configuration

### config.yaml

```yaml
openai:
  api_key: sk-your-key-here
  base_url: https://api.openai.com/v1
  model: gpt-4o

emotion:
  decay_rate: 0.01             # per minute toward baseline
  baseline:                    # personality anchor
    pleasure:   0.2
    arousal:    0.1
    dominance:  0.0
    stability:  0.3
    sociality:  0.4
    certainty:  0.2
```

### Precedence

```
--model CLI flag > $OPENAI_MODEL env > config.yaml > "gpt-4o"
--config CLI flag → explicit config.yaml path (default: ../config.yaml)
$OPENAI_API_KEY / $OPENAI_BASE_URL → override config.yaml
```

### CLI Options

```
  --model <name>   Override model
  --config <path>  Path to config.yaml
  --help, -h       Show usage
```

---

## REPL Commands

```
  /exit, /quit     Quit
  /clear           Reset conversation + emotion to baseline
  /emotion         Print current emotional state
```

### ASCII Bar Chart

Each interaction prints a real-time emotion bar chart:

```
[Emotion] P +0.05 → 0.25  So +0.05 → 0.45
  P            │███         +0.25
  A            │█           +0.10
  D            │            +0.00
  S            │███         +0.30
  So           │█████       +0.45
  C            │██          +0.20
```

- Green `█` = positive, Red `█` = negative (left of center)
- Center `│` = 0. Each cell = 0.1

---

## Project Structure

```
emotionengine/
├── CMakeLists.txt
├── config.example.yaml
├── README.md
├── src/
│   ├── main.cpp                  # Entry point + REPL
│   ├── config.h / config.cpp     # YAML config loading + precedence
│   ├── types.h                   # Message / StreamEvent / ChatResult types
│   ├── agent.h / agent.cpp       # Agent: JSON format enforcement + history
│   ├── llm_client.h / .cpp       # OpenAI API + SSE streaming (libcurl)
│   └── emotion_engine.h / .cpp   # PAD+SSoC engine + background decay thread
├── third_party/
│   ├── nlohmann/json.hpp         # JSON for Modern C++
│   └── mini-yaml/yaml/           # YAML parser
└── tests/
    └── test_emotion.cpp          # Emotion engine unit tests
```

---

## Dependencies

- **C++17** compiler (Clang, GCC)
- **CMake** ≥ 3.14
- **libcurl** (comes with macOS; `apt install libcurl4-openssl-dev` on Linux)
- **nlohmann/json** (header-only, vendored in `third_party/`)
- **mini-yaml** (header+source, vendored in `third_party/`)

## License

MIT
