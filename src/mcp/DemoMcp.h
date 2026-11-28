#pragma once

#ifdef USE_DEMO_MCP

#include <ezlibs/ezMcp/ezMcp.hpp>

#include <cstdint>
#include <list>
#include <string>

// the MCP server of the demo : an MCP client sees the demo (and, later, drives it)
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

private:
    ez::mcp::Server m_server;
    std::list<PendingCapture> m_pendingCaptures;
    std::string m_token;
    std::string m_lastError;
    int32_t m_panelPort{sDefaultPort};

public:
    void init();  // declares the tools, the server stays stopped
    void unit();  // stops the server, the pending calls are cancelled
    bool start(uint16_t aPort, const std::string& aToken);  // aToken empty or "auto" : a fresh one
    void stop();
    bool isRunning() const;
    void beginFrame();  // runs the calls of the clients, before the imgui frame
    void endFrame(int32_t aFramebufferWidth, int32_t aFramebufferHeight);  // after the render of the main window, before the swap : answers the captures
    void drawPanel();  // the window to start / stop the server and copy the client command

private:
    void m_declareTools();
    void m_answerCapture(const PendingCapture& aCapture, int32_t aFramebufferWidth, int32_t aFramebufferHeight);
    std::string m_getClientCommand() const;
};

#endif  // USE_DEMO_MCP
