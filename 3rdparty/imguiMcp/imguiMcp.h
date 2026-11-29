#pragma once

// imguiMcp : an MCP server (Model Context Protocol) inside a dear imgui app, so an MCP client sees the app and drives it.
// - ui_tree : the widgets of the last frame (needs imgui built with IMGUI_ENABLE_TEST_ENGINE, the hooks are implemented here)
// - click, move, drag, wheel, key, text : inputs played frame by frame
// - capture : a PNG of the main window, read by the ImGuiMcpGpuProvider of the app (chosen at compile time)
// - logs : the last messages the app gives with addLog (ImGuiMcpCoutCapture gives std::cout and std::cerr)
// - the app adds its own tools with addTool
// It listens on 127.0.0.1 only and always asks a bearer token. No ui : the app calls the methods.
//
//   ImGui::Mcp::Server server;
//   server.init("myApp");                         // after ImGui::CreateContext
//   server.start(7811, "auto");                   // "auto" : a fresh token, see getToken()
//   loop :
//     backend new frames (ImGui_ImplXXX_NewFrame)
//     server.beginFrame();                        // the calls of the clients run here, their inputs go after the backend ones
//     ImGui::NewFrame(); ... ImGui::Render(); render the main window
//     server.endFrame(framebufferWidth, framebufferHeight);  // before the swap : the captures read the frame
//   server.unit();                                // before ImGui::DestroyContext

#include "contrib/ezMcp.hpp"
#include "imguiMcpGpuProvider.h"
#include "imguiMcpInput.h"
#include "imguiMcpRecorder.h"

#include <cstdint>
#include <list>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace ImGui {
namespace Mcp {

class Server {
private:
    static const size_t s_maxLogs = 2000U;  // the messages kept for the logs tool

private:
    // a capture asked by a client, answered once the frame is rendered
    struct PendingCapture {
        ez::mcp::CallToken token{};
        bool hasRect{};
        int32_t x{};  // the rect in the pixels of the main window, from its top left corner
        int32_t y{};
        int32_t width{};
        int32_t height{};
    };
    // an input tool : its steps played one per frame, answered the frame after the last one
    struct RunningScript {
        ez::mcp::CallToken token{};
        std::vector<InputStep> steps;
        size_t nextStep{};
        std::string doneText;
    };

private:
    ez::mcp::Server m_server;
    Recorder m_recorder;
    std::unique_ptr<ImGuiMcpGpuProvider> mp_gpuProvider = nullptr;  // IMGUI_MCP_GPU_PROVIDER_OVERRIDE, none without CUSTOM_IMGUI_MCP_GPU_PROVIDER_INCLUDE
    std::list<PendingCapture> m_pendingCaptures;
    std::list<RunningScript> m_scripts;  // played one after the other
    std::string m_name;
    std::string m_token;
    std::string m_lastError;
    std::deque<std::string> m_logs;  // the last messages of the app, oldest first
    uint64_t m_logCount{};           // every message added since the start, the number of the next one is m_logCount + 1
    mutable std::mutex m_logsMutex;  // addLog may come from any thread (a std::cout of a worker)
    bool m_isMouseSticky{};        // the last injected mouse is given again at each frame, until the real mouse moves
    ImVec2 m_stickyMousePos;
    bool m_hasLastRealMousePos{};  // the last position of the real mouse queued by the backend
    ImVec2 m_lastRealMousePos;

public:
    bool init(const std::string& aName);  // installs the widget recorder in the current imgui context, declares the tools ; the server stays stopped
    void unit();                          // stops the server, uninstalls the recorder
    bool start(uint16_t aPort, const std::string& aToken);  // aToken empty or "auto" : a fresh one ; aPort 0 : a free one
    void stop();                                            // the pending calls are cancelled, their clients are told, the real mouse is back
    bool isRunning() const;
    uint16_t getPort() const;
    const std::string& getToken() const;
    const std::string& getLastError() const;  // why the last start failed
    bool addTool(const ez::mcp::Tool& aTool);  // a tool of the app : its functor runs in beginFrame, on the app thread
    void addLog(const std::string& aText);     // a message of the app for the logs tool (one line), from any thread ; see ImGuiMcpCoutCapture
    std::string getLogs(size_t aCount, const std::string& aFilter) const;  // the aCount last messages holding aFilter, oldest first, one "#n text" per line
    void beginFrame();  // after the backend new frames, before ImGui::NewFrame
    void endFrame(int32_t aFramebufferWidth, int32_t aFramebufferHeight);  // after the render of the main window, before its swap

private:
    void m_declareTools();
    void m_startScript(ez::mcp::ToolResult& aoResult, const std::vector<InputStep>& aSteps, const std::string& aDoneText);
    void m_playScripts();
    void m_giveMousePos(const ImVec2& aPos);  // the mouse position and the viewport under it
    void m_followRealMouse();                 // a move of the real mouse ends the sticky injected one
    ImGuiID m_findViewportAt(const ImVec2& aPos) const;  // the viewport under a point, 0 when none
    bool m_resolveTarget(const ez::mcp::JsonValue& aArguments, const char* aKey, ImVec2& aoPos, std::string& aoDescription, std::string& aoError) const;
    void m_answerCapture(const PendingCapture& aCapture, int32_t aFramebufferWidth, int32_t aFramebufferHeight);
    std::string m_getUiTree(const ez::mcp::JsonValue& aArguments) const;
};

}  // namespace Mcp
}  // namespace ImGui
