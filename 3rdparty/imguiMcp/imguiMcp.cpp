#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS  // before any imgui.h : imgui_internal.h needs it
#endif
#include "imguiMcp.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <vector>

#ifdef CUSTOM_IMGUI_MCP_GPU_PROVIDER_INCLUDE
// the file of the app defining its ImGuiMcpGpuProvider and IMGUI_MCP_GPU_PROVIDER_OVERRIDE
#include CUSTOM_IMGUI_MCP_GPU_PROVIDER_INCLUDE
#endif  // CUSTOM_IMGUI_MCP_GPU_PROVIDER_INCLUDE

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

namespace ImGui {
namespace Mcp {

bool Server::init(const std::string& aName) {
    auto* contextPtr = ImGui::GetCurrentContext();
    if (contextPtr == nullptr) {
        return false;  // after ImGui::CreateContext
    }
    m_name = aName;
#ifdef IMGUI_MCP_GPU_PROVIDER_OVERRIDE
    // std::make_unique is not available in c++11
    mp_gpuProvider = std::unique_ptr<IMGUI_MCP_GPU_PROVIDER_OVERRIDE>(new IMGUI_MCP_GPU_PROVIDER_OVERRIDE());
#endif  // IMGUI_MCP_GPU_PROVIDER_OVERRIDE
    // imgui built with IMGUI_ENABLE_TEST_ENGINE calls the hooks of imguiMcpRecorder.cpp for every widget
    contextPtr->TestEngine          = &m_recorder;
    contextPtr->TestEngineHookItems = true;
    m_declareTools();
    return true;
}

void Server::unit() {
    stop();
    auto* contextPtr = ImGui::GetCurrentContext();
    if ((contextPtr != nullptr) && (contextPtr->TestEngine == &m_recorder)) {
        contextPtr->TestEngineHookItems = false;
        contextPtr->TestEngine          = nullptr;
    }
}

bool Server::start(uint16_t aPort, const std::string& aToken) {
    if (m_server.isRunning()) {
        return true;
    }
    m_token = ((aToken.empty()) || (aToken == "auto")) ? ez::mcp::Server::makeToken() : aToken;
    ez::mcp::ServerConfig config;
    config.name         = m_name;
    config.version      = "1.0";
    config.port         = aPort;
    config.token        = m_token;
    config.instructions =
        "A dear imgui app. capture gives a PNG of its main window, ui_tree the widgets of the last frame, logs its last messages ; "
        "click, move, drag, wheel, key and text drive it like a user. "
        "Coordinates are in the pixels of the main window, from its top left corner, as in a capture.";
    if (!m_server.start(config)) {
        m_lastError = m_server.getStartError();
        return false;
    }
    m_lastError.clear();
    return true;
}

void Server::stop() {
    m_server.stop();  // the deferred captures and scripts are cancelled, their clients are told
    m_pendingCaptures.clear();
    m_scripts.clear();
    m_isMouseSticky = false;
}

bool Server::isRunning() const {
    return m_server.isRunning();
}

uint16_t Server::getPort() const {
    return m_server.getPort();
}

const std::string& Server::getToken() const {
    return m_token;
}

const std::string& Server::getLastError() const {
    return m_lastError;
}

bool Server::addTool(const ez::mcp::Tool& aTool) {
    return m_server.addTool(aTool);
}

void Server::addLog(const std::string& aText) {
    std::lock_guard<std::mutex> logsLock(m_logsMutex);
    ++m_logCount;
    m_logs.push_back(aText);
    while (m_logs.size() > s_maxLogs) {
        m_logs.pop_front();
    }
}

std::string Server::getLogs(size_t aCount, const std::string& aFilter) const {
    std::lock_guard<std::mutex> logsLock(m_logsMutex);
    // the matching messages from the newest, then written oldest first
    std::vector<size_t> matchIndexes;
    for (size_t logIdx = m_logs.size(); (logIdx > 0U) && (matchIndexes.size() < aCount); --logIdx) {
        if (aFilter.empty() || (m_logs[logIdx - 1U].find(aFilter) != std::string::npos)) {
            matchIndexes.push_back(logIdx - 1U);
        }
    }
    const uint64_t firstNumber = m_logCount - static_cast<uint64_t>(m_logs.size()) + 1U;  // the number of m_logs[0]
    std::string text;
    for (auto it = matchIndexes.rbegin(); it != matchIndexes.rend(); ++it) {
        text += "#" + std::to_string(firstNumber + static_cast<uint64_t>(*it)) + " " + m_logs[*it] + "\n";
    }
    return text;
}

void Server::beginFrame() {
    m_recorder.beginFrame();  // the frame just drawn is the one ui_tree and the targets read
    if (m_server.isRunning()) {
        m_server.poll();
        m_playScripts();
    }
}

void Server::endFrame(int32_t aFramebufferWidth, int32_t aFramebufferHeight) {
    for (const auto& capture : m_pendingCaptures) {
        m_answerCapture(capture, aFramebufferWidth, aFramebufferHeight);
    }
    m_pendingCaptures.clear();
}

void Server::m_declareTools() {
    ez::mcp::Tool logsTool;
    logsTool.name        = "logs";
    logsTool.description = "The last messages of the app (its std::cout and std::cerr when it captures them), oldest first, numbered from its start. "
                           "count : how many (50 by default), filter : a part of the text they must hold.";
    logsTool.inputSchema = makeSchema("{\"type\":\"object\",\"properties\":{\"count\":{\"type\":\"integer\",\"minimum\":1},\"filter\":{\"type\":\"string\"}}}");
    logsTool.functor     = [this](const ez::mcp::JsonValue& aArguments, ez::mcp::ToolResult& aoResult) {
        const auto* countPtr  = aArguments.isObject() ? aArguments.find("count") : nullptr;
        const auto* filterPtr = aArguments.isObject() ? aArguments.find("filter") : nullptr;
        const size_t count    = ((countPtr != nullptr) && countPtr->isInteger() && (countPtr->asInteger() > 0)) ? static_cast<size_t>(countPtr->asInteger()) : 50U;
        const std::string filter = ((filterPtr != nullptr) && filterPtr->isString()) ? filterPtr->asString() : std::string();
        const std::string logs   = getLogs(count, filter);
        aoResult.addText(logs.empty() ? std::string("no message") : logs);
    };
    m_server.addTool(logsTool);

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

    static const char* const s_targetHelp =
        " A target is {\"x\": .., \"y\": ..} in the pixels of the main window (as in a capture), {\"id\": \"0x...\"} from ui_tree, "
        "or {\"label\": \"..\", \"window\": \"..\", \"index\": n} (the visible label, the window name part and the index only to choose between several).";
    static const char* const s_targetSchema =
        "{\"type\":\"object\",\"properties\":{\"x\":{\"type\":\"number\"},\"y\":{\"type\":\"number\"},\"id\":{\"type\":[\"string\",\"integer\"]},"
        "\"label\":{\"type\":\"string\"},\"window\":{\"type\":\"string\"},\"index\":{\"type\":\"integer\"}}}";
    const std::string targetSchema = s_targetSchema;
    const std::string buttonSchema = "\"button\":{\"type\":\"string\",\"enum\":[\"left\",\"right\",\"middle\"]}";

    ez::mcp::Tool uiTreeTool;
    uiTreeTool.name        = "ui_tree";
    uiTreeTool.description =
        "The widgets of the last frame, one JSON object per line : id, label (the visible part), window, rect [x, y, w, h] in the pixels "
        "of the main window, visible (inside its window), hovered, active, main (false when its window is torn off into its own native window). "
        "label and window filter on a part of the text ; all adds the widgets without label and the hidden ones.";
    uiTreeTool.inputSchema = makeSchema("{\"type\":\"object\",\"properties\":{\"label\":{\"type\":\"string\"},\"window\":{\"type\":\"string\"},\"all\":{\"type\":\"boolean\"}}}");
    uiTreeTool.functor     = [this](const ez::mcp::JsonValue& aArguments, ez::mcp::ToolResult& aoResult) { aoResult.addText(m_getUiTree(aArguments)); };
    m_server.addTool(uiTreeTool);

    ez::mcp::Tool clickTool;
    clickTool.name        = "click";
    clickTool.description = std::string("Clicks a target : the mouse goes there, the button goes down then up, a frame each (twice with double).") + s_targetHelp;
    clickTool.inputSchema = makeSchema(("{\"type\":\"object\",\"properties\":{\"target\":" + targetSchema + "," + buttonSchema + ",\"double\":{\"type\":\"boolean\"}},\"required\":[\"target\"]}").c_str());
    clickTool.functor     = [this](const ez::mcp::JsonValue& aArguments, ez::mcp::ToolResult& aoResult) {
        ImVec2 pos;
        std::string description;
        std::string error;
        int32_t button = 0;
        if (!m_resolveTarget(aArguments, "target", pos, description, error) || !Input::ParseButton(aArguments, button, error)) {
            aoResult.addText(error);
            aoResult.setError(true);
            return;
        }
        const auto* doublePtr = aArguments.find("double");
        const bool isDouble   = (doublePtr != nullptr) && doublePtr->isBool() && doublePtr->asBool();
        m_startScript(aoResult, Input::MakeClick(pos, button, isDouble), std::string(isDouble ? "double clicked " : "clicked ") + description);
    };
    m_server.addTool(clickTool);

    ez::mcp::Tool moveTool;
    moveTool.name        = "move";
    moveTool.description = std::string("Moves the mouse onto a target (a hover).") + s_targetHelp;
    moveTool.inputSchema = makeSchema(("{\"type\":\"object\",\"properties\":{\"target\":" + targetSchema + "},\"required\":[\"target\"]}").c_str());
    moveTool.functor     = [this](const ez::mcp::JsonValue& aArguments, ez::mcp::ToolResult& aoResult) {
        ImVec2 pos;
        std::string description;
        std::string error;
        if (!m_resolveTarget(aArguments, "target", pos, description, error)) {
            aoResult.addText(error);
            aoResult.setError(true);
            return;
        }
        m_startScript(aoResult, Input::MakeMove(pos), "moved onto " + description);
    };
    m_server.addTool(moveTool);

    ez::mcp::Tool dragTool;
    dragTool.name        = "drag";
    dragTool.description = std::string("Drags from a target to another : press on from, moves in a few frames, release on to.") + s_targetHelp;
    dragTool.inputSchema = makeSchema(("{\"type\":\"object\",\"properties\":{\"from\":" + targetSchema + ",\"to\":" + targetSchema + "," + buttonSchema + "},\"required\":[\"from\",\"to\"]}").c_str());
    dragTool.functor     = [this](const ez::mcp::JsonValue& aArguments, ez::mcp::ToolResult& aoResult) {
        ImVec2 fromPos;
        ImVec2 toPos;
        std::string fromDescription;
        std::string toDescription;
        std::string error;
        int32_t button = 0;
        if (!m_resolveTarget(aArguments, "from", fromPos, fromDescription, error) || !m_resolveTarget(aArguments, "to", toPos, toDescription, error) ||
            !Input::ParseButton(aArguments, button, error)) {
            aoResult.addText(error);
            aoResult.setError(true);
            return;
        }
        m_startScript(aoResult, Input::MakeDrag(fromPos, toPos, button), "dragged from " + fromDescription + " to " + toDescription);
    };
    m_server.addTool(dragTool);

    ez::mcp::Tool wheelTool;
    wheelTool.name        = "wheel";
    wheelTool.description = std::string("Turns the wheel over a target (where the mouse is without one) : dy vertical (+1 = up), dx horizontal.") + s_targetHelp;
    wheelTool.inputSchema = makeSchema(("{\"type\":\"object\",\"properties\":{\"target\":" + targetSchema + ",\"dx\":{\"type\":\"number\"},\"dy\":{\"type\":\"number\"}}}").c_str());
    wheelTool.functor     = [this](const ez::mcp::JsonValue& aArguments, ez::mcp::ToolResult& aoResult) {
        ImVec2 pos;
        std::string description = "where the mouse is";
        std::string error;
        const auto* targetPtr = aArguments.isObject() ? aArguments.find("target") : nullptr;
        const bool hasTarget  = (targetPtr != nullptr) && !targetPtr->isNull();
        if (hasTarget && !m_resolveTarget(aArguments, "target", pos, description, error)) {
            aoResult.addText(error);
            aoResult.setError(true);
            return;
        }
        const auto* dxPtr = aArguments.isObject() ? aArguments.find("dx") : nullptr;
        const auto* dyPtr = aArguments.isObject() ? aArguments.find("dy") : nullptr;
        const ImVec2 turns(((dxPtr != nullptr) && dxPtr->isNumber()) ? static_cast<float>(dxPtr->asNumber()) : 0.0f,
                           ((dyPtr != nullptr) && dyPtr->isNumber()) ? static_cast<float>(dyPtr->asNumber()) : 0.0f);
        m_startScript(aoResult, Input::MakeWheel(hasTarget, pos, turns), "wheel over " + description);
    };
    m_server.addTool(wheelTool);

    ez::mcp::Tool keyTool;
    keyTool.name        = "key";
    keyTool.description = "Presses then releases a key, by its imgui name (Enter, Escape, Tab, Backspace, Delete, A, F1, LeftArrow, Home...), the modifiers held around it.";
    keyTool.inputSchema = makeSchema(
        "{\"type\":\"object\",\"properties\":{\"key\":{\"type\":\"string\"},\"modifiers\":{\"type\":\"array\",\"items\":{\"type\":\"string\",\"enum\":[\"ctrl\",\"shift\",\"alt\",\"super\"]}}},"
        "\"required\":[\"key\"]}");
    keyTool.functor = [this](const ez::mcp::JsonValue& aArguments, ez::mcp::ToolResult& aoResult) {
        const auto* keyPtr = aArguments.isObject() ? aArguments.find("key") : nullptr;
        ImGuiKey key       = ImGuiKey_None;
        std::vector<ImGuiKey> modifiers;
        std::string error;
        if ((keyPtr == nullptr) || !keyPtr->isString() || !Input::ParseKey(keyPtr->asString(), key)) {
            aoResult.addText("key must be an imgui key name : Enter, Escape, Tab, Backspace, A, F1, LeftArrow...");
            aoResult.setError(true);
            return;
        }
        if (!Input::ParseModifiers(aArguments, modifiers, error)) {
            aoResult.addText(error);
            aoResult.setError(true);
            return;
        }
        m_startScript(aoResult, Input::MakeKey(key, modifiers), "pressed " + keyPtr->asString());
    };
    m_server.addTool(keyTool);

    ez::mcp::Tool textTool;
    textTool.name        = "text";
    textTool.description = "Types a text (utf-8) into the widget that has the keyboard (click an input field first).";
    textTool.inputSchema = makeSchema("{\"type\":\"object\",\"properties\":{\"text\":{\"type\":\"string\"}},\"required\":[\"text\"]}");
    textTool.functor     = [this](const ez::mcp::JsonValue& aArguments, ez::mcp::ToolResult& aoResult) {
        const auto* textPtr = aArguments.isObject() ? aArguments.find("text") : nullptr;
        if ((textPtr == nullptr) || !textPtr->isString()) {
            aoResult.addText("text must be a string");
            aoResult.setError(true);
            return;
        }
        m_startScript(aoResult, Input::MakeText(textPtr->asString()), "typed " + std::to_string(textPtr->asString().size()) + " bytes");
    };
    m_server.addTool(textTool);
}

void Server::m_answerCapture(const PendingCapture& aCapture, int32_t aFramebufferWidth, int32_t aFramebufferHeight) {
    ez::mcp::ToolResult result;
    if (mp_gpuProvider == nullptr) {
        result.addText("no gpu provider in this app : the capture is not available (see CUSTOM_IMGUI_MCP_GPU_PROVIDER_INCLUDE)");
        result.setError(true);
        m_server.complete(aCapture.token, result);
        return;
    }
    // the asked part, kept inside the window
    FramebufferArea area;
    area.framebufferWidth  = aFramebufferWidth;
    area.framebufferHeight = aFramebufferHeight;
    int32_t maxX           = aFramebufferWidth;
    int32_t maxY           = aFramebufferHeight;
    if (aCapture.hasRect) {
        area.x = (std::min)((std::max)(aCapture.x, 0), aFramebufferWidth);
        area.y = (std::min)((std::max)(aCapture.y, 0), aFramebufferHeight);
        maxX   = (std::min)((std::max)(aCapture.x + aCapture.width, 0), aFramebufferWidth);
        maxY   = (std::min)((std::max)(aCapture.y + aCapture.height, 0), aFramebufferHeight);
    }
    area.width  = maxX - area.x;
    area.height = maxY - area.y;
    if ((area.width <= 0) || (area.height <= 0)) {
        result.addText("the rect is outside of the window (" + std::to_string(aFramebufferWidth) + " x " + std::to_string(aFramebufferHeight) + " px)");
        result.setError(true);
        m_server.complete(aCapture.token, result);
        return;
    }
    std::vector<uint8_t> rgba;
    if (!mp_gpuProvider->readFramebuffer(area, rgba) || (rgba.size() != static_cast<size_t>(area.width) * static_cast<size_t>(area.height) * 4U)) {
        result.addText("the gpu provider could not read the framebuffer");
        result.setError(true);
        m_server.complete(aCapture.token, result);
        return;
    }
    for (size_t alphaIdx = 3U; alphaIdx < rgba.size(); alphaIdx += 4U) {
        rgba[alphaIdx] = 255U;  // the alpha of the framebuffer means nothing for the picture
    }
    result.addText("main window " + std::to_string(aFramebufferWidth) + " x " + std::to_string(aFramebufferHeight) + " px, captured [" + std::to_string(area.x) + ", " +
                   std::to_string(area.y) + ", " + std::to_string(area.width) + ", " + std::to_string(area.height) + "]");
    result.addImagePng(ez::mcp::Png::encodeRgba(rgba, static_cast<uint32_t>(area.width), static_cast<uint32_t>(area.height)));
    m_server.complete(aCapture.token, result);
}

void Server::m_startScript(ez::mcp::ToolResult& aoResult, const std::vector<InputStep>& aSteps, const std::string& aDoneText) {
    RunningScript script;
    script.steps    = aSteps;
    script.doneText = aDoneText;
    script.token    = aoResult.defer();  // answered the frame after its last step
    m_scripts.push_back(script);
}

void Server::m_playScripts() {
    m_followRealMouse();
    bool isMouseGiven = false;
    if (!m_scripts.empty()) {
        auto& script = m_scripts.front();
        if (script.nextStep >= script.steps.size()) {
            // the last step was seen by the frame before : the client is answered
            ez::mcp::ToolResult result;
            result.addText(script.doneText);
            m_server.complete(script.token, result);
            m_scripts.pop_front();
        } else {
            // given after the platform backend : it wins over the real mouse and keyboard for this frame
            auto& io = ImGui::GetIO();
            for (const auto& event : script.steps[script.nextStep].events) {
                switch (event.type) {
                    case InputEvent::Type::MousePos: {
                        m_giveMousePos(ImVec2(event.x, event.y));
                        m_isMouseSticky   = true;  // it stays there after the script, until the real mouse moves
                        m_stickyMousePos  = ImVec2(event.x, event.y);
                        isMouseGiven      = true;
                        break;
                    }
                    case InputEvent::Type::MouseButton: io.AddMouseButtonEvent(event.button, event.down); break;
                    case InputEvent::Type::MouseWheel: io.AddMouseWheelEvent(event.x, event.y); break;
                    case InputEvent::Type::Key: io.AddKeyEvent(event.key, event.down); break;
                    case InputEvent::Type::Chars: io.AddInputCharactersUTF8(event.chars.c_str()); break;
                    default: break;
                }
            }
            ++script.nextStep;
        }
    }
    if (m_isMouseSticky && !isMouseGiven) {
        // the backend gives the real mouse at each frame (a focused window) : the injected one is given again after it
        m_giveMousePos(m_stickyMousePos);
    }
}

void Server::m_giveMousePos(const ImVec2& aPos) {
    auto& io = ImGui::GetIO();
    io.AddMousePosEvent(aPos.x, aPos.y);
    // a backend that tells the hovered viewport (glfw, win32...) gives the one of the REAL mouse :
    // the viewport under the injected point is given after it, or imgui would not hover anything there
    if ((io.BackendFlags & ImGuiBackendFlags_HasMouseHoveredViewport) != 0) {
        io.AddMouseViewportEvent(m_findViewportAt(aPos));
    }
}

void Server::m_followRealMouse() {
    // the mouse positions the backend queued for this frame : a change of the REAL mouse ends the sticky injected one
    const auto& context = *ImGui::GetCurrentContext();
    bool hasRealPos     = false;
    ImVec2 realPos;
    for (int32_t eventIdx = 0; eventIdx < context.InputEventsQueue.Size; ++eventIdx) {
        const auto& event = context.InputEventsQueue[eventIdx];
        if (event.Type == ImGuiInputEventType_MousePos) {
            const ImVec2 pos(event.MousePos.PosX, event.MousePos.PosY);
            if (!m_isMouseSticky || (pos.x != m_stickyMousePos.x) || (pos.y != m_stickyMousePos.y)) {  // not one of ours left in the queue
                realPos    = pos;
                hasRealPos = true;
            }
        }
    }
    if (!hasRealPos) {
        return;
    }
    const bool hasMoved = m_hasLastRealMousePos && ((realPos.x != m_lastRealMousePos.x) || (realPos.y != m_lastRealMousePos.y));
    if (hasMoved) {
        m_isMouseSticky = false;
    }
    m_lastRealMousePos    = realPos;
    m_hasLastRealMousePos = true;
}

ImGuiID Server::m_findViewportAt(const ImVec2& aPos) const {
    // the last viewport holding the point : the platform windows are listed after the main one, above it
    ImGuiID viewportId = 0;
    for (const auto* viewportPtr : ImGui::GetPlatformIO().Viewports) {
        const ImVec2 maxPos(viewportPtr->Pos.x + viewportPtr->Size.x, viewportPtr->Pos.y + viewportPtr->Size.y);
        const bool isInside = (aPos.x >= viewportPtr->Pos.x) && (aPos.y >= viewportPtr->Pos.y) && (aPos.x < maxPos.x) && (aPos.y < maxPos.y);
        if (isInside && ((viewportPtr->Flags & ImGuiViewportFlags_NoInputs) == 0)) {
            viewportId = viewportPtr->ID;
        }
    }
    return viewportId;
}

bool Server::m_resolveTarget(const ez::mcp::JsonValue& aArguments, const char* aKey, ImVec2& aoPos, std::string& aoDescription, std::string& aoError) const {
    Recorder::Target target;
    if (!Recorder::ParseTarget(aArguments, aKey, target, aoError)) {
        return false;
    }
    // the coordinates of imgui are the ones of the desktop (viewports) : the main window starts at its viewport pos
    const ImVec2 mainPos = ImGui::GetMainViewport()->Pos;
    if (target.hasPoint) {
        aoPos         = ImVec2(mainPos.x + target.x, mainPos.y + target.y);
        aoDescription = "(" + std::to_string(static_cast<int32_t>(target.x)) + ", " + std::to_string(static_cast<int32_t>(target.y)) + ")";
        return true;
    }
    Recorder::Item item;
    if (!m_recorder.findItem(target, item, aoError)) {
        return false;
    }
    aoPos         = ImVec2((item.minX + item.maxX) * 0.5f, (item.minY + item.maxY) * 0.5f);
    aoDescription = "\"" + Recorder::GetVisibleLabel(item.label) + "\" of [" + item.window + "]";
    return true;
}

std::string Server::m_getUiTree(const ez::mcp::JsonValue& aArguments) const {
    const auto* labelPtr  = aArguments.isObject() ? aArguments.find("label") : nullptr;
    const auto* windowPtr = aArguments.isObject() ? aArguments.find("window") : nullptr;
    const auto* allPtr    = aArguments.isObject() ? aArguments.find("all") : nullptr;
    const std::string labelFilter  = ((labelPtr != nullptr) && labelPtr->isString()) ? labelPtr->asString() : std::string();
    const std::string windowFilter = ((windowPtr != nullptr) && windowPtr->isString()) ? windowPtr->asString() : std::string();
    const bool all                 = (allPtr != nullptr) && allPtr->isBool() && allPtr->asBool();
    static const size_t s_maxItems = 400U;  // a full frame of an app stays readable
    const ImVec2 mainPos           = ImGui::GetMainViewport()->Pos;
    std::string text;
    size_t count = 0U;
    for (const auto& item : m_recorder.getLastItems()) {
        const std::string visibleLabel = Recorder::GetVisibleLabel(item.label);
        if (!all && (visibleLabel.empty() || !item.visible)) {
            continue;
        }
        if ((!labelFilter.empty() && (visibleLabel.find(labelFilter) == std::string::npos)) || (!windowFilter.empty() && (item.window.find(windowFilter) == std::string::npos))) {
            continue;
        }
        if (count == s_maxItems) {
            text += "... more widgets : filter by label or window\n";
            break;
        }
        char idText[16];
        snprintf(idText, sizeof(idText), "0x%08X", item.id);
        ez::mcp::JsonValue rect = ez::mcp::JsonValue::makeArray();
        rect.push(ez::mcp::JsonValue::makeInteger(static_cast<int64_t>(item.minX - mainPos.x)));
        rect.push(ez::mcp::JsonValue::makeInteger(static_cast<int64_t>(item.minY - mainPos.y)));
        rect.push(ez::mcp::JsonValue::makeInteger(static_cast<int64_t>(item.maxX - item.minX)));
        rect.push(ez::mcp::JsonValue::makeInteger(static_cast<int64_t>(item.maxY - item.minY)));
        ez::mcp::JsonValue line = ez::mcp::JsonValue::makeObject();
        line.set("id", ez::mcp::JsonValue::makeString(idText));
        line.set("label", ez::mcp::JsonValue::makeString(visibleLabel));
        line.set("window", ez::mcp::JsonValue::makeString(item.window));
        line.set("rect", rect);
        line.set("visible", ez::mcp::JsonValue::makeBool(item.visible));
        // hovered in this frame (the info hook gives the rect hovering), else at the frame before
        line.set("hovered", ez::mcp::JsonValue::makeBool(item.hovered || ((item.statusFlags & ImGuiItemStatusFlags_HoveredRect) != 0)));
        line.set("active", ez::mcp::JsonValue::makeBool(item.active));
        line.set("main", ez::mcp::JsonValue::makeBool(item.inMainWindow));
        text += line.dump() + "\n";
        ++count;
    }
    if (count == 0U) {
        text = "no widget matches";
    }
    return text;
}

}  // namespace Mcp
}  // namespace ImGui
