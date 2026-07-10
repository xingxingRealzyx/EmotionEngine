#include "tool.h"
#include "tools/read_file.h"
#include "tools/write_file.h"
#include "tools/edit_file.h"
#include "tools/bash.h"
#include "tools/screenshot.h"
#include "tools/camera.h"

#include <iostream>
#include <fstream>
#include <cassert>

int main() {
    visionagent::ToolRegistry registry;
    registry.register_tool(std::make_unique<visionagent::ReadFileTool>());
    registry.register_tool(std::make_unique<visionagent::WriteFileTool>());
    registry.register_tool(std::make_unique<visionagent::EditFileTool>());
    registry.register_tool(std::make_unique<visionagent::BashTool>());
    registry.register_tool(std::make_unique<visionagent::ScreenshotTool>());
    registry.register_tool(std::make_unique<visionagent::CameraTool>());

    assert(registry.count() == 6);

    // Test tools schema
    auto schema = registry.tools_schema();
    assert(schema.is_array());
    assert(schema.size() == 6);

    std::cout << "[PASS] Tool registry: " << registry.count() << " tools registered\n";

    // Test read_file on a file created by the test itself
    {
        std::ofstream f("/tmp/visionagent_test_read.txt");
        f << "line one\nline two\n";
    }
    auto args = nlohmann::json::object();
    args["file_path"] = "/tmp/visionagent_test_read.txt";
    std::string read_result = registry.execute("read_file", args);
    assert(read_result.find("line one") != std::string::npos);
    assert(read_result.find("line two") != std::string::npos);
    std::cout << "[PASS] read_file: " << read_result.size() << " bytes output\n";

    // read_file on a missing file must report an error
    auto missing_args = nlohmann::json::object();
    missing_args["file_path"] = "/tmp/visionagent_test_does_not_exist.txt";
    std::string missing_result = registry.execute("read_file", missing_args);
    assert(missing_result.find("cannot open file") != std::string::npos);
    std::cout << "[PASS] read_file: missing file reports error\n";

    // Test write_file
    auto write_args = nlohmann::json::object();
    write_args["file_path"] = "/tmp/visionagent_test_write.txt";
    write_args["content"] = "Hello from VisionAgent!";
    std::string write_result = registry.execute("write_file", write_args);
    assert(write_result.find("Successfully wrote") != std::string::npos);
    std::cout << "[PASS] write_file: " << write_result << "\n";

    // Test edit_file
    auto edit_args = nlohmann::json::object();
    edit_args["file_path"] = "/tmp/visionagent_test_write.txt";
    edit_args["old_string"] = "Hello from VisionAgent!";
    edit_args["new_string"] = "Hello from VisionAgent (edited)!";
    std::string edit_result = registry.execute("edit_file", edit_args);
    assert(edit_result.find("Successfully edited") != std::string::npos);
    std::cout << "[PASS] edit_file: " << edit_result << "\n";

    // Verify edit
    auto read_edited = nlohmann::json::object();
    read_edited["file_path"] = "/tmp/visionagent_test_write.txt";
    std::string verify = registry.execute("read_file", read_edited);
    assert(verify.find("(edited)") != std::string::npos);
    std::cout << "[PASS] edit verification: content correct\n";

    // Test bash
    auto bash_args = nlohmann::json::object();
    bash_args["command"] = "echo 'bash works!'";
    std::string bash_result = registry.execute("bash", bash_args);
    assert(bash_result.find("bash works!") != std::string::npos);
    std::cout << "[PASS] bash: " << bash_result;

    // Test screenshot (screencapture is built-in on macOS)
    {
        auto ss_schema = registry.get_tool("screenshot")->parameters_schema();
        assert(ss_schema["type"] == "object");
        assert(ss_schema["properties"].contains("region"));
        assert(ss_schema["properties"].contains("display"));
        assert(ss_schema["required"].size() == 0);
        std::cout << "[PASS] screenshot: schema has region + display (both optional)\n";

        // Full screen
        {
            auto ss_args = nlohmann::json::object();
            std::string ss_result = registry.execute("screenshot", ss_args);

            auto outer = nlohmann::json::parse(ss_result);
            assert(outer.value("success", false));
            auto ss_json = nlohmann::json::parse(outer["result"].get<std::string>());

            if (ss_json.value("success", false)) {
                assert(ss_json.contains("file"));
                assert(ss_json["size_bytes"].get<int>() > 0);
                assert(ss_json["data_url"].get<std::string>().find("data:image/png;base64,") == 0);
                std::cout << "[PASS] screenshot (full): " << ss_json["size_bytes"] << " bytes\n";
            } else {
                std::cout << "[WARN] screenshot (full): failed — " << ss_json.value("error", "?") << "\n";
            }
        }

        // Region capture: a small 200x100 rectangle at top-left
        {
            auto ss_args = nlohmann::json::object();
            ss_args["region"] = "0,0,200,100";
            std::string ss_result = registry.execute("screenshot", ss_args);

            auto outer = nlohmann::json::parse(ss_result);
            auto ss_json = nlohmann::json::parse(outer["result"].get<std::string>());

            if (ss_json.value("success", false)) {
                std::cout << "[PASS] screenshot (region 0,0,200,100): " << ss_json["size_bytes"] << " bytes\n";
            } else {
                std::cout << "[WARN] screenshot (region): failed — " << ss_json.value("error", "?") << "\n";
            }
        }
    }

    // Test camera (requires ffmpeg or imagesnap; may fail gracefully)
    {
        auto cam_schema = registry.get_tool("camera")->parameters_schema();
        assert(cam_schema["type"] == "object");
        assert(cam_schema["properties"].contains("width"));
        assert(cam_schema["properties"].contains("height"));
        assert(cam_schema["required"].size() == 0);
        std::cout << "[PASS] camera: schema has width + height (both optional)\n";

        // Default resolution
        {
            auto cam_args = nlohmann::json::object();
            std::string cam_result = registry.execute("camera", cam_args);

            auto outer = nlohmann::json::parse(cam_result);
            auto cam_json = nlohmann::json::parse(outer["result"].get<std::string>());

            if (cam_json.value("success", false)) {
                assert(cam_json["data_url"].get<std::string>().find("data:image/jpeg;base64,") == 0);
                assert(cam_json["size_bytes"].get<int>() > 0);
                std::cout << "[PASS] camera (default): " << cam_json["size_bytes"] << " bytes\n";
            } else {
                std::cout << "[INFO] camera (default): not available\n";
            }
        }

        // Specific resolution
        {
            auto cam_args = nlohmann::json::object();
            cam_args["width"] = 640;
            cam_args["height"] = 480;
            std::string cam_result = registry.execute("camera", cam_args);

            auto outer = nlohmann::json::parse(cam_result);
            auto cam_json = nlohmann::json::parse(outer["result"].get<std::string>());

            if (cam_json.value("success", false)) {
                assert(cam_json["size_bytes"].get<int>() > 0);
                std::cout << "[PASS] camera (640x480): " << cam_json["size_bytes"] << " bytes\n";
            } else {
                std::cout << "[INFO] camera (640x480): not available\n";
            }
        }
    }

    // Cleanup
    std::remove("/tmp/visionagent_test_write.txt");
    std::remove("/tmp/visionagent_test_read.txt");

    std::cout << "\nAll tests passed!\n";
    return 0;
}
