#include <src/mcp/DemoMcp.h>

#ifdef USE_DEMO_MCP

#include <imgui.h>
#include <ImWidgets.h>

#if defined(IMGUI_IMPL_OPENGL_LOADER_GL3W)
#include <GL/gl3w.h>
#elif defined(IMGUI_IMPL_OPENGL_LOADER_GLEW)
#include <GL/glew.h>
#elif defined(IMGUI_IMPL_OPENGL_LOADER_GLAD)
#include <glad/glad.h>
#elif defined(IMGUI_IMPL_OPENGL_ES3)
#include <GLES3/gl3.h>
#endif

#include <algorithm>
#include <cstring>
#include <iostream>
#include <vector>

namespace {

ez::mcp::JsonValue makeSchema(const char* aJsonText) {
    ez::mcp::JsonValue schema;
    ez::mcp::JsonError error;
    if (!ez::mcp::JsonValue::parse(aJsonText, schema, error)) {
        return ez::mcp::JsonValue::makeNull();
    }
    return schema;
}

// reads the optional rect [x, y, w, h] of a capture, false when it is given but malformed
bool readCaptureRect(const ez::mcp::JsonValue& aArguments, bool& aoHasRect, int32_t (&aoRect)[4]) {
    aoHasRect = false;
    const auto* rectPtr = aArguments.isObject() ? aArguments.find("rect") : nullptr;
    if ((rectPtr == nullptr) || rectPtr->isNull()) {
        return true;
    }
    if (!rectPtr->isArray() || (rectPtr->size() != 4U)) {
        return false;
    }
    for (size_t idx = 0U; idx < 4U; ++idx) {
        const auto& item = rectPtr->at(idx);
        if (!item.isInteger()) {
            return false;
        }
        aoRect[idx] = static_cast<int32_t>(item.asInteger());
    }
    aoHasRect = true;
    return (aoRect[2] > 0) && (aoRect[3] > 0);
}

}  // namespace

void DemoMcp::init() {
    m_declareTools();
}

void DemoMcp::unit() {
    stop();
}

bool DemoMcp::start(uint16_t aPort, const std::string& aToken) {
    if (m_server.isRunning()) {
        return true;
    }
    m_token = ((aToken.empty()) || (aToken == "auto")) ? ez::mcp::Server::makeToken() : aToken;
    ez::mcp::ServerConfig config;
    config.name         = "ImGuiFileDialogDemo";
    config.version      = "1.0";
    config.port         = aPort;
    config.token        = m_token;
    config.instructions = "The ImGuiFileDialog demo app. capture gives a PNG of its main window.";
    if (!m_server.start(config)) {
        m_lastError = m_server.getStartError();
        std::cout << "MCP : the server did not start : " << m_lastError << std::endl;
        return false;
    }
    m_lastError.clear();
    m_panelPort = static_cast<int32_t>(m_server.getPort());
    std::cout << "MCP : listening on 127.0.0.1:" << m_server.getPort() << std::endl;
    return true;
}

void DemoMcp::stop() {
    m_server.stop();  // the deferred captures are cancelled, their clients are told
    m_pendingCaptures.clear();
}

bool DemoMcp::isRunning() const {
    return m_server.isRunning();
}

void DemoMcp::beginFrame() {
    if (m_server.isRunning()) {
        m_server.poll();
    }
}

void DemoMcp::endFrame(int32_t aFramebufferWidth, int32_t aFramebufferHeight) {
    for (const auto& capture : m_pendingCaptures) {
        m_answerCapture(capture, aFramebufferWidth, aFramebufferHeight);
    }
    m_pendingCaptures.clear();
}

void DemoMcp::drawPanel() {
    if (!ImGui::Begin("MCP Server")) {
        ImGui::End();
        return;
    }
    if (m_server.isRunning()) {
        ImGui::Text("Listening on 127.0.0.1:%u", static_cast<uint32_t>(m_server.getPort()));
        if (ImGui::ContrastedButton("Stop")) {
            stop();
        }
        ImGui::SameLine();
        if (ImGui::ContrastedButton("Copy the client command", "the command declaring this server in Claude Code, with its token")) {
            ImGui::SetClipboardText(m_getClientCommand().c_str());
        }
    } else {
        ImGui::TextUnformatted("Stopped");
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8.0f);
        ImGui::InputInt("Port", &m_panelPort);
        m_panelPort = (std::min)((std::max)(m_panelPort, 0), 65535);
        ImGui::SameLine();
        if (ImGui::ContrastedButton("Start", "starts the server with the token of the last start, or a fresh one")) {
            start(static_cast<uint16_t>(m_panelPort), m_token);
        }
        if (!m_lastError.empty()) {
            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", m_lastError.c_str());
        }
    }
    ImGui::End();
}

void DemoMcp::m_declareTools() {
    ez::mcp::Tool captureTool;
    captureTool.name        = "capture";
    captureTool.description =
        "Captures the main window of the demo as a PNG, once the next frame is rendered. "
        "rect [x, y, w, h] keeps a part of it, in the pixels of the window from its top left corner. "
        "The dialogs dragged out of the main window into their own native window are not in it.";
    captureTool.inputSchema = makeSchema("{\"type\":\"object\",\"properties\":{\"rect\":{\"type\":\"array\",\"items\":{\"type\":\"integer\"},\"minItems\":4,\"maxItems\":4}}}");
    captureTool.functor     = [this](const ez::mcp::JsonValue& aArguments, ez::mcp::ToolResult& aoResult) {
        bool hasRect      = false;
        int32_t rect[4]   = {0, 0, 0, 0};
        if (!readCaptureRect(aArguments, hasRect, rect)) {
            aoResult.addText("rect must be [x, y, w, h] : four integers, w and h above 0");
            aoResult.setError(true);
            return;
        }
        PendingCapture capture;
        capture.hasRect = hasRect;
        capture.x       = rect[0];
        capture.y       = rect[1];
        capture.width   = rect[2];
        capture.height  = rect[3];
        capture.token   = aoResult.defer();  // answered after the render of this frame
        m_pendingCaptures.push_back(capture);
    };
    m_server.addTool(captureTool);
}

void DemoMcp::m_answerCapture(const PendingCapture& aCapture, int32_t aFramebufferWidth, int32_t aFramebufferHeight) {
    ez::mcp::ToolResult result;
    // the asked part, kept inside the window
    int32_t minX = 0;
    int32_t minY = 0;
    int32_t maxX = aFramebufferWidth;
    int32_t maxY = aFramebufferHeight;
    if (aCapture.hasRect) {
        minX = (std::min)((std::max)(aCapture.x, 0), aFramebufferWidth);
        minY = (std::min)((std::max)(aCapture.y, 0), aFramebufferHeight);
        maxX = (std::min)((std::max)(aCapture.x + aCapture.width, 0), aFramebufferWidth);
        maxY = (std::min)((std::max)(aCapture.y + aCapture.height, 0), aFramebufferHeight);
    }
    const int32_t width  = maxX - minX;
    const int32_t height = maxY - minY;
    if ((width <= 0) || (height <= 0)) {
        result.addText("the rect is outside of the window (" + std::to_string(aFramebufferWidth) + " x " + std::to_string(aFramebufferHeight) + " px)");
        result.setError(true);
        m_server.complete(aCapture.token, result);
        return;
    }
    // the back buffer of this frame, read before the swap ; opengl rows go from the bottom
    std::vector<uint8_t> pixels(static_cast<size_t>(width) * static_cast<size_t>(height) * 4U);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(minX, aFramebufferHeight - maxY, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    const size_t rowSize = static_cast<size_t>(width) * 4U;
    std::vector<uint8_t> rgba(pixels.size());
    for (int32_t row = 0; row < height; ++row) {
        std::memcpy(&rgba[static_cast<size_t>(row) * rowSize], &pixels[static_cast<size_t>(height - 1 - row) * rowSize], rowSize);
    }
    for (size_t alphaIdx = 3U; alphaIdx < rgba.size(); alphaIdx += 4U) {
        rgba[alphaIdx] = 255U;  // the alpha of the framebuffer means nothing for the picture
    }
    result.addText("main window " + std::to_string(aFramebufferWidth) + " x " + std::to_string(aFramebufferHeight) + " px, captured [" + std::to_string(minX) + ", " +
                   std::to_string(minY) + ", " + std::to_string(width) + ", " + std::to_string(height) + "]");
    result.addImagePng(ez::mcp::Png::encodeRgba(rgba, static_cast<uint32_t>(width), static_cast<uint32_t>(height)));
    m_server.complete(aCapture.token, result);
}

std::string DemoMcp::m_getClientCommand() const {
    return "claude mcp add --transport http igfd http://127.0.0.1:" + std::to_string(m_server.getPort()) + "/mcp --header \"Authorization: Bearer " + m_token + "\"";
}

#endif  // USE_DEMO_MCP
