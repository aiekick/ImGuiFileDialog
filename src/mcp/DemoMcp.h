#pragma once

#ifdef USE_DEMO_MCP

#include <ezlibs/ezMcp/ezMcp.hpp>
#include <src/mcp/DemoMcpInput.h>
#include <src/mcp/DemoMcpRecorder.h>

#include <cstdint>
#include <list>
#include <string>
#include <vector>

class DemoDialog;

// the MCP server of the demo : an MCP client sees the demo and drives it
// off by default : started by --mcp <port> [--mcp-token <token|auto>], or from its panel
// it listens on 127.0.0.1 only and always asks a bearer token
class DemoMcp {
public:
    static const uint16_t sDefaultPort = 7811U;  // 7810 is the one of the ogi apps : both can run together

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
        std::vector<DemoMcpInputStep> steps;
        size_t nextStep{};
        std::string doneText;
    };

private:
    ez::mcp::Server m_server;
    DemoMcpRecorder m_recorder;
    std::list<PendingCapture> m_pendingCaptures;
    std::list<RunningScript> m_scripts;  // played one after the other
    DemoDialog* m_demoDialogPtr = nullptr;  // observing : the dialogs of the demo, for dialog_state
    std::string m_token;
    std::string m_lastError;
    int32_t m_panelPort{sDefaultPort};

public:
    void init(DemoDialog* apDemoDialog);  // declares the tools and installs the widget recorder in imgui, the server stays stopped
    void unit();  // stops the server, the pending calls are cancelled
    bool start(uint16_t aPort, const std::string& aToken);  // aToken empty or "auto" : a fresh one
    void stop();
    bool isRunning() const;
    void beginFrame();  // after the platform new frame, before ImGui::NewFrame : runs the calls of the clients and injects the inputs
    void endFrame(int32_t aFramebufferWidth, int32_t aFramebufferHeight);  // after the render of the main window, before the swap : answers the captures
    void drawPanel();  // the window to start / stop the server and copy the client command

private:
    void m_declareTools();
    void m_declareInputTools();
    void m_startScript(ez::mcp::ToolResult& aoResult, const std::vector<DemoMcpInputStep>& aSteps, const std::string& aDoneText);
    void m_playScripts();
    bool m_resolveTarget(const ez::mcp::JsonValue& aArguments, const char* aKey, ImVec2& aoPos, std::string& aoDescription, std::string& aoError) const;
    void m_answerCapture(const PendingCapture& aCapture, int32_t aFramebufferWidth, int32_t aFramebufferHeight);
    std::string m_getUiTree(const ez::mcp::JsonValue& aArguments) const;
    std::string m_getDialogState() const;
    std::string m_getClientCommand() const;
};

#endif  // USE_DEMO_MCP
