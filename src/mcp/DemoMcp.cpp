#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS  // before any imgui.h : imgui_internal.h needs it
#endif
#include <src/mcp/DemoMcp.h>

#ifdef USE_DEMO_MCP

#include <imgui.h>
#include <imgui_internal.h>
#include <ImWidgets.h>
#include <src/gui/DemoDialog.h>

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

void DemoMcp::init(DemoDialog* apDemoDialog) {
    m_demoDialogPtr = apDemoDialog;
    // imgui built with IMGUI_ENABLE_TEST_ENGINE calls the hooks of DemoMcpRecorder.cpp for every widget
    auto* contextPtr                = ImGui::GetCurrentContext();
    contextPtr->TestEngine          = &m_recorder;
    contextPtr->TestEngineHookItems = true;
    m_declareTools();
    m_declareInputTools();
}

void DemoMcp::unit() {
    stop();
    auto* contextPtr = ImGui::GetCurrentContext();
    if (contextPtr != nullptr) {
        contextPtr->TestEngineHookItems = false;
        contextPtr->TestEngine          = nullptr;
    }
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
    config.instructions =
        "The ImGuiFileDialog demo app (dear imgui). capture gives a PNG of its main window, ui_tree the widgets of the last frame, "
        "dialog_state the state of its file dialogs ; click, move, drag, wheel, key and text drive it like a user. "
        "Coordinates are in the pixels of the main window, from its top left corner, as in a capture.";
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
    m_server.stop();  // the deferred captures and scripts are cancelled, their clients are told
    m_pendingCaptures.clear();
    m_scripts.clear();
}

bool DemoMcp::isRunning() const {
    return m_server.isRunning();
}

void DemoMcp::beginFrame() {
    m_recorder.beginFrame();  // the frame just drawn is the one ui_tree and the targets read
    if (m_server.isRunning()) {
        m_server.poll();
        m_playScripts();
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

void DemoMcp::m_declareInputTools() {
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

    ez::mcp::Tool dialogStateTool;
    dialogStateTool.name        = "dialog_state";
    dialogStateTool.description = "The state of the file dialogs of the demo : opened, key, current path, file name, filter, selection, display mode and zoom.";
    dialogStateTool.functor     = [this](const ez::mcp::JsonValue& aArguments, ez::mcp::ToolResult& aoResult) {
        (void)aArguments;
        aoResult.addText(m_getDialogState());
    };
    m_server.addTool(dialogStateTool);

    ez::mcp::Tool clickTool;
    clickTool.name        = "click";
    clickTool.description = std::string("Clicks a target : the mouse goes there, the button goes down then up, a frame each (twice with double).") + s_targetHelp;
    clickTool.inputSchema = makeSchema(("{\"type\":\"object\",\"properties\":{\"target\":" + targetSchema + "," + buttonSchema + ",\"double\":{\"type\":\"boolean\"}},\"required\":[\"target\"]}").c_str());
    clickTool.functor     = [this](const ez::mcp::JsonValue& aArguments, ez::mcp::ToolResult& aoResult) {
        ImVec2 pos;
        std::string description;
        std::string error;
        int32_t button = 0;
        if (!m_resolveTarget(aArguments, "target", pos, description, error) || !DemoMcpInput::ParseButton(aArguments, button, error)) {
            aoResult.addText(error);
            aoResult.setError(true);
            return;
        }
        const auto* doublePtr = aArguments.find("double");
        const bool isDouble   = (doublePtr != nullptr) && doublePtr->isBool() && doublePtr->asBool();
        m_startScript(aoResult, DemoMcpInput::MakeClick(pos, button, isDouble), std::string(isDouble ? "double clicked " : "clicked ") + description);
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
        m_startScript(aoResult, DemoMcpInput::MakeMove(pos), "moved onto " + description);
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
            !DemoMcpInput::ParseButton(aArguments, button, error)) {
            aoResult.addText(error);
            aoResult.setError(true);
            return;
        }
        m_startScript(aoResult, DemoMcpInput::MakeDrag(fromPos, toPos, button), "dragged from " + fromDescription + " to " + toDescription);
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
        m_startScript(aoResult, DemoMcpInput::MakeWheel(hasTarget, pos, turns), "wheel over " + description);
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
        if ((keyPtr == nullptr) || !keyPtr->isString() || !DemoMcpInput::ParseKey(keyPtr->asString(), key)) {
            aoResult.addText("key must be an imgui key name : Enter, Escape, Tab, Backspace, A, F1, LeftArrow...");
            aoResult.setError(true);
            return;
        }
        if (!DemoMcpInput::ParseModifiers(aArguments, modifiers, error)) {
            aoResult.addText(error);
            aoResult.setError(true);
            return;
        }
        m_startScript(aoResult, DemoMcpInput::MakeKey(key, modifiers), "pressed " + keyPtr->asString());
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
        m_startScript(aoResult, DemoMcpInput::MakeText(textPtr->asString()), "typed " + std::to_string(textPtr->asString().size()) + " bytes");
    };
    m_server.addTool(textTool);
}

void DemoMcp::m_startScript(ez::mcp::ToolResult& aoResult, const std::vector<DemoMcpInputStep>& aSteps, const std::string& aDoneText) {
    RunningScript script;
    script.steps    = aSteps;
    script.doneText = aDoneText;
    script.token    = aoResult.defer();  // answered the frame after its last step
    m_scripts.push_back(script);
}

void DemoMcp::m_playScripts() {
    if (m_scripts.empty()) {
        return;
    }
    auto& script = m_scripts.front();
    if (script.nextStep >= script.steps.size()) {
        // the last step was seen by the frame before : the client is answered
        ez::mcp::ToolResult result;
        result.addText(script.doneText);
        m_server.complete(script.token, result);
        m_scripts.pop_front();
        return;
    }
    // given after the platform backend : it wins over the real mouse and keyboard for this frame
    auto& io = ImGui::GetIO();
    for (const auto& event : script.steps[script.nextStep].events) {
        switch (event.type) {
            case DemoMcpInputEvent::Type::MousePos: io.AddMousePosEvent(event.x, event.y); break;
            case DemoMcpInputEvent::Type::MouseButton: io.AddMouseButtonEvent(event.button, event.down); break;
            case DemoMcpInputEvent::Type::MouseWheel: io.AddMouseWheelEvent(event.x, event.y); break;
            case DemoMcpInputEvent::Type::Key: io.AddKeyEvent(event.key, event.down); break;
            case DemoMcpInputEvent::Type::Chars: io.AddInputCharactersUTF8(event.chars.c_str()); break;
            default: break;
        }
    }
    ++script.nextStep;
}

bool DemoMcp::m_resolveTarget(const ez::mcp::JsonValue& aArguments, const char* aKey, ImVec2& aoPos, std::string& aoDescription, std::string& aoError) const {
    DemoMcpRecorder::Target target;
    if (!DemoMcpRecorder::ParseTarget(aArguments, aKey, target, aoError)) {
        return false;
    }
    // the coordinates of imgui are the ones of the desktop (viewports) : the main window starts at its viewport pos
    const ImVec2 mainPos = ImGui::GetMainViewport()->Pos;
    if (target.hasPoint) {
        aoPos         = ImVec2(mainPos.x + target.x, mainPos.y + target.y);
        aoDescription = "(" + std::to_string(static_cast<int32_t>(target.x)) + ", " + std::to_string(static_cast<int32_t>(target.y)) + ")";
        return true;
    }
    DemoMcpRecorder::Item item;
    if (!m_recorder.findItem(target, item, aoError)) {
        return false;
    }
    aoPos         = ImVec2((item.minX + item.maxX) * 0.5f, (item.minY + item.maxY) * 0.5f);
    aoDescription = "\"" + DemoMcpRecorder::GetVisibleLabel(item.label) + "\" of [" + item.window + "]";
    return true;
}

std::string DemoMcp::m_getUiTree(const ez::mcp::JsonValue& aArguments) const {
    const auto* labelPtr  = aArguments.isObject() ? aArguments.find("label") : nullptr;
    const auto* windowPtr = aArguments.isObject() ? aArguments.find("window") : nullptr;
    const auto* allPtr    = aArguments.isObject() ? aArguments.find("all") : nullptr;
    const std::string labelFilter  = ((labelPtr != nullptr) && labelPtr->isString()) ? labelPtr->asString() : std::string();
    const std::string windowFilter = ((windowPtr != nullptr) && windowPtr->isString()) ? windowPtr->asString() : std::string();
    const bool all                 = (allPtr != nullptr) && allPtr->isBool() && allPtr->asBool();
    static const size_t s_maxItems = 400U;  // a full frame of the demo stays readable
    const ImVec2 mainPos           = ImGui::GetMainViewport()->Pos;
    std::string text;
    size_t count = 0U;
    for (const auto& item : m_recorder.getLastItems()) {
        const std::string visibleLabel = DemoMcpRecorder::GetVisibleLabel(item.label);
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
        line.set("hovered", ez::mcp::JsonValue::makeBool(item.hovered));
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

std::string DemoMcp::m_getDialogState() const {
    static const char* const s_modeNames[] = {"ExtraLargeIcons", "LargeIcons", "MediumIcons", "SmallIcons", "List", "Tiles", "Content", "Thumbnails", "Details"};
    if (m_demoDialogPtr == nullptr) {
        return "no dialog";
    }
    std::string text;
    for (const auto& namedDialog : m_demoDialogPtr->getDialogs()) {
        auto* dialogPtr = namedDialog.second;
        if (dialogPtr == nullptr) {
            continue;
        }
        ez::mcp::JsonValue line = ez::mcp::JsonValue::makeObject();
        line.set("dialog", ez::mcp::JsonValue::makeString(namedDialog.first));
        line.set("opened", ez::mcp::JsonValue::makeBool(dialogPtr->isOpened()));
        if (dialogPtr->isOpened()) {
            ez::mcp::JsonValue selection = ez::mcp::JsonValue::makeArray();
            for (const auto& selected : dialogPtr->getSelection()) {
                selection.push(ez::mcp::JsonValue::makeString(selected.second));
            }
            const auto mode = dialogPtr->getDisplayMode();
            line.set("key", ez::mcp::JsonValue::makeString(dialogPtr->getOpenedKey()));
            line.set("path", ez::mcp::JsonValue::makeString(dialogPtr->getCurrentPath()));
            line.set("fileName", ez::mcp::JsonValue::makeString(dialogPtr->getCurrentFileName()));
            line.set("filter", ez::mcp::JsonValue::makeString(dialogPtr->getCurrentFilter()));
            line.set("selection", selection);
            line.set("displayMode", ez::mcp::JsonValue::makeString(((mode >= 0) && (mode < IGFD_DisplayMode_Count)) ? s_modeNames[mode] : "?"));
            line.set("displayZoom", ez::mcp::JsonValue::makeInteger(static_cast<int64_t>(dialogPtr->getDisplayZoom())));
        }
        text += line.dump() + "\n";
    }
    return text;
}

std::string DemoMcp::m_getClientCommand() const {
    return "claude mcp add --transport http igfd http://127.0.0.1:" + std::to_string(m_server.getPort()) + "/mcp --header \"Authorization: Bearer " + m_token + "\"";
}

#endif  // USE_DEMO_MCP
