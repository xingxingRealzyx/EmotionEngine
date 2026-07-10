cmake_minimum_required(VERSION 3.14)
project(emotionengine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(CURL REQUIRED)

set(SOURCES
    src/main.cpp
    src/config.cpp
    src/agent.cpp
    src/emotion_engine.cpp
    src/llm_client.cpp
    src/tool.cpp
    src/tools/emotion_update.cpp
    third_party/mini-yaml/yaml/Yaml.cpp
)

add_executable(emotionengine ${SOURCES})

target_include_directories(emotionengine PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/third_party
    ${CMAKE_SOURCE_DIR}/third_party/mini-yaml/yaml
)

target_link_libraries(emotionengine PRIVATE CURL::libcurl)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    target_compile_options(emotionengine PRIVATE -Wall -Wextra -Wpedantic)
    set_source_files_properties(third_party/mini-yaml/yaml/Yaml.cpp
        PROPERTIES COMPILE_OPTIONS "-w")
endif()

# Tests
add_executable(test_emotion tests/test_emotion.cpp src/emotion_engine.cpp)
target_include_directories(test_emotion PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/third_party
)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    target_compile_options(test_emotion PRIVATE -Wall -Wextra -Wpedantic)
endif()
