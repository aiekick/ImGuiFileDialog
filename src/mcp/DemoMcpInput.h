#pragma once

#ifdef USE_DEMO_MCP

#include <imgui.h>
#include <ezlibs/ezMcp/ezMcp.hpp>

#include <cstdint>
#include <string>
#include <vector>

// an input given to imgui by an MCP client
struct DemoMcpInputEvent {
    enum class Type { MousePos = 0, MouseButton, MouseWheel, Key, Chars };
    Type type{Type::MousePos};
    float x{};  // MousePos : absolute imgui coordinates ; MouseWheel : the horizontal and vertical turns
    float y{};
    int32_t button{};        // MouseButton
    bool down{};             // MouseButton, Key
    ImGuiKey key{ImGuiKey_None};  // Key (a key or a ImGuiMod_ modifier)
    std::string chars;       // Chars, utf-8
};

// the events given in ONE frame : imgui reads the state of the mouse and the keys, so a click is a press
// in a frame and a release in the next one, and a script is played one step per frame
struct DemoMcpInputStep {
    std::vector<DemoMcpInputEvent> events;
};

// the scripts of the input tools, and the reading of their arguments
class DemoMcpInput {
public:
    static std::vector<DemoMcpInputStep> MakeMove(const ImVec2& aPos);
    static std::vector<DemoMcpInputStep> MakeClick(const ImVec2& aPos, int32_t aButton, bool aDouble);
    static std::vector<DemoMcpInputStep> MakeDrag(const ImVec2& aFrom, const ImVec2& aTo, int32_t aButton);
    static std::vector<DemoMcpInputStep> MakeWheel(bool aHasPos, const ImVec2& aPos, const ImVec2& aTurns);
    static std::vector<DemoMcpInputStep> MakeKey(ImGuiKey aKey, const std::vector<ImGuiKey>& aModifiers);
    static std::vector<DemoMcpInputStep> MakeText(const std::string& aText);
    static bool ParseButton(const ez::mcp::JsonValue& aArguments, int32_t& aoButton, std::string& aoError);  // "left" (default), "right", "middle"
    static bool ParseKey(const std::string& aName, ImGuiKey& aoKey);  // by the imgui name : Enter, Escape, Tab, A, F1, LeftArrow...
    static bool ParseModifiers(const ez::mcp::JsonValue& aArguments, std::vector<ImGuiKey>& aoModifiers, std::string& aoError);  // ["ctrl", "shift", "alt", "super"]
};

#endif  // USE_DEMO_MCP
