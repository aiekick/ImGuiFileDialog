// the logic tests of imguiMcp : the widget recorder, the targets, the input scripts
// one test by run : imguiMcp_Tests <test name>, 0 when it passes

#include "imguiMcp.h"
#include "imguiMcpCoutCapture.h"
#include "imguiMcpInput.h"
#include "imguiMcpRecorder.h"

#include <iostream>
#include <sstream>

#include <cassert>
#include <cstdio>

#include <string>
#include <vector>

#pragma region Helper

namespace {

ez::mcp::JsonValue parseJson(const std::string& aText) {
    ez::mcp::JsonValue value;
    ez::mcp::JsonError error;
    if (!ez::mcp::JsonValue::parse(aText, value, error)) {
        return ez::mcp::JsonValue::makeNull();
    }
    return value;
}

ImGui::Mcp::Recorder::Item makeItem(uint32_t aId, const std::string& aLabel, const std::string& aWindow, bool aVisible) {
    ImGui::Mcp::Recorder::Item item;
    item.id      = aId;
    item.label   = aLabel;
    item.window  = aWindow;
    item.minX    = 10.0f;
    item.minY    = 20.0f;
    item.maxX    = 30.0f;
    item.maxY    = 40.0f;
    item.visible = aVisible;
    return item;
}

// a recorder whose last frame holds the given items
void fillLastFrame(ImGui::Mcp::Recorder& aoRecorder, const std::vector<ImGui::Mcp::Recorder::Item>& aItems) {
    aoRecorder.beginFrame();
    for (const auto& item : aItems) {
        aoRecorder.addItem(item);
    }
    aoRecorder.beginFrame();
}

bool hasMousePosFirst(const ImGui::Mcp::InputStep& aStep, const ImVec2& aPos) {
    return !aStep.events.empty() && (aStep.events[0].type == ImGui::Mcp::InputEvent::Type::MousePos) && (aStep.events[0].x == aPos.x) && (aStep.events[0].y == aPos.y);
}

bool hasButton(const ImGui::Mcp::InputStep& aStep, bool aDown) {
    for (const auto& event : aStep.events) {
        if ((event.type == ImGui::Mcp::InputEvent::Type::MouseButton) && (event.down == aDown)) {
            return true;
        }
    }
    return false;
}

}  // namespace

#pragma endregion

#pragma region Recorder

// the items of a frame are read once the next frame begins, the frame before is forgotten
bool Test_ImGuiMcp_Recorder_LastFrame() {
    ImGui::Mcp::Recorder recorder;
    recorder.beginFrame();
    recorder.addItem(makeItem(1U, "first", "window", true));
    if (!recorder.getLastItems().empty()) return false;  // still the frame being drawn
    recorder.beginFrame();
    if (recorder.getLastItems().size() != 1U) return false;
    recorder.addItem(makeItem(2U, "second", "window", true));
    recorder.beginFrame();
    if ((recorder.getLastItems().size() != 1U) || (recorder.getLastItems()[0].id != 2U)) return false;
    return true;
}

// the label given by the info hook goes to its item ; the ## part is not the visible label
bool Test_ImGuiMcp_Recorder_ItemInfo() {
    ImGui::Mcp::Recorder recorder;
    recorder.beginFrame();
    recorder.addItem(makeItem(7U, "", "window", true));
    recorder.setItemInfo(7U, "Open##hiddenPart", 0U);
    recorder.beginFrame();
    if (recorder.getLastItems()[0].label != "Open##hiddenPart") return false;
    if (ImGui::Mcp::Recorder::GetVisibleLabel("Open##hiddenPart") != "Open") return false;
    if (ImGui::Mcp::Recorder::GetVisibleLabel("Plain") != "Plain") return false;
    return true;
}

// a target by id, by visible label, by label in a window, by index
bool Test_ImGuiMcp_Recorder_FindItem() {
    ImGui::Mcp::Recorder recorder;
    fillLastFrame(recorder, {makeItem(1U, "Ok##a", "Dialog A", true), makeItem(2U, "Ok##b", "Dialog B", true), makeItem(3U, "Cancel", "Dialog A", true)});
    ImGui::Mcp::Recorder::Item item;
    std::string error;
    ImGui::Mcp::Recorder::Target target;
    target.hasId = true;
    target.id    = 2U;
    if (!recorder.findItem(target, item, error) || (item.id != 2U)) return false;
    target       = ImGui::Mcp::Recorder::Target();
    target.label = "Cancel";
    if (!recorder.findItem(target, item, error) || (item.id != 3U)) return false;
    target.label = "Ok";  // two of them : ambiguous
    if (recorder.findItem(target, item, error)) return false;
    if (error.find("2 widgets match") == std::string::npos) return false;
    target.window = "Dialog B";
    if (!recorder.findItem(target, item, error) || (item.id != 2U)) return false;
    target.window = "";
    target.index  = 0;
    if (!recorder.findItem(target, item, error) || (item.id != 1U)) return false;
    target.index = 5;
    if (recorder.findItem(target, item, error)) return false;
    target       = ImGui::Mcp::Recorder::Target();
    target.label = "Missing";
    if (recorder.findItem(target, item, error)) return false;
    return true;
}

// a hidden twin does not make a visible target ambiguous
bool Test_ImGuiMcp_Recorder_VisibleFirst() {
    ImGui::Mcp::Recorder recorder;
    fillLastFrame(recorder, {makeItem(1U, "Ok", "Dialog", false), makeItem(2U, "Ok", "Dialog", true)});
    ImGui::Mcp::Recorder::Item item;
    std::string error;
    ImGui::Mcp::Recorder::Target target;
    target.label = "Ok";
    if (!recorder.findItem(target, item, error) || (item.id != 2U)) return false;
    return true;
}

// the target of a tool : a point, an id (hexadecimal or number), a label with its window and index ; anything else is refused
bool Test_ImGuiMcp_Recorder_ParseTarget() {
    ImGui::Mcp::Recorder::Target target;
    std::string error;
    if (!ImGui::Mcp::Recorder::ParseTarget(parseJson("{\"target\":{\"x\":12,\"y\":34.5}}"), "target", target, error)) return false;
    if (!target.hasPoint || (target.x != 12.0f) || (target.y != 34.5f)) return false;
    if (!ImGui::Mcp::Recorder::ParseTarget(parseJson("{\"target\":{\"id\":\"0x0000002A\"}}"), "target", target, error)) return false;
    if (!target.hasId || (target.id != 42U)) return false;
    if (!ImGui::Mcp::Recorder::ParseTarget(parseJson("{\"target\":{\"id\":42}}"), "target", target, error)) return false;
    if (!target.hasId || (target.id != 42U)) return false;
    if (!ImGui::Mcp::Recorder::ParseTarget(parseJson("{\"from\":{\"label\":\"Ok\",\"window\":\"Dialog\",\"index\":1}}"), "from", target, error)) return false;
    if ((target.label != "Ok") || (target.window != "Dialog") || (target.index != 1)) return false;
    if (ImGui::Mcp::Recorder::ParseTarget(parseJson("{\"target\":{\"x\":12}}"), "target", target, error)) return false;
    if (ImGui::Mcp::Recorder::ParseTarget(parseJson("{\"target\":{\"id\":\"zz\"}}"), "target", target, error)) return false;
    if (ImGui::Mcp::Recorder::ParseTarget(parseJson("{\"target\":{}}"), "target", target, error)) return false;
    if (ImGui::Mcp::Recorder::ParseTarget(parseJson("{}"), "target", target, error)) return false;
    return true;
}

// a label equal to the text wins, else a label holding it (after an icon glyph) is found
bool Test_ImGuiMcp_Recorder_PartialLabel() {
    ImGui::Mcp::Recorder recorder;
    fillLastFrame(recorder, {makeItem(1U, "[icon] Open File Dialog", "Demo", true), makeItem(2U, "[icon] Open File Dialog with filters", "Demo", true)});
    ImGui::Mcp::Recorder::Item item;
    std::string error;
    ImGui::Mcp::Recorder::Target target;
    target.label = "Open File Dialog with filters";
    if (!recorder.findItem(target, item, error) || (item.id != 2U)) return false;
    target.label = "Open File Dialog";  // held by both : ambiguous
    if (recorder.findItem(target, item, error)) return false;
    target.index = 0;
    if (!recorder.findItem(target, item, error) || (item.id != 1U)) return false;
    fillLastFrame(recorder, {makeItem(1U, "Open", "Demo", true), makeItem(2U, "Open recent", "Demo", true)});
    target       = ImGui::Mcp::Recorder::Target();
    target.label = "Open";  // equal to the first one : the second one, holding it, does not count
    if (!recorder.findItem(target, item, error) || (item.id != 1U)) return false;
    return true;
}

#pragma endregion

#pragma region Input

// a click : the hover, then the press and the release in frames of their own, the mouse given at each step
bool Test_ImGuiMcp_Input_Click() {
    const ImVec2 pos(100.0f, 50.0f);
    const auto steps = ImGui::Mcp::Input::MakeClick(pos, ImGuiMouseButton_Left, false);
    if (steps.size() != 3U) return false;
    for (const auto& step : steps) {
        if (!hasMousePosFirst(step, pos)) return false;
    }
    if (hasButton(steps[0], true) || hasButton(steps[0], false)) return false;
    if (!hasButton(steps[1], true) || hasButton(steps[1], false)) return false;
    if (!hasButton(steps[2], false) || hasButton(steps[2], true)) return false;
    const auto doubleSteps = ImGui::Mcp::Input::MakeClick(pos, ImGuiMouseButton_Left, true);
    if (doubleSteps.size() != 5U) return false;
    if (!hasButton(doubleSteps[3], true) || !hasButton(doubleSteps[4], false)) return false;
    return true;
}

// a drag : pressed on from, moved in several frames, released on to
bool Test_ImGuiMcp_Input_Drag() {
    const ImVec2 from(10.0f, 10.0f);
    const ImVec2 to(70.0f, 40.0f);
    const auto steps = ImGui::Mcp::Input::MakeDrag(from, to, ImGuiMouseButton_Left);
    if (steps.size() < 4U) return false;
    if (!hasMousePosFirst(steps[0], from) || !hasMousePosFirst(steps[1], from) || !hasButton(steps[1], true)) return false;
    if (!hasMousePosFirst(steps.back(), to) || !hasButton(steps.back(), false)) return false;
    for (size_t stepIdx = 2U; (stepIdx + 1U) < steps.size(); ++stepIdx) {
        if (hasButton(steps[stepIdx], true) || hasButton(steps[stepIdx], false)) return false;  // only moves between
    }
    return true;
}

// a wheel over a target goes there first, without target it turns where the mouse is
bool Test_ImGuiMcp_Input_Wheel() {
    const auto atTarget = ImGui::Mcp::Input::MakeWheel(true, ImVec2(5.0f, 6.0f), ImVec2(0.0f, -2.0f));
    if ((atTarget.size() != 2U) || !hasMousePosFirst(atTarget[1], ImVec2(5.0f, 6.0f))) return false;
    if ((atTarget[1].events.back().type != ImGui::Mcp::InputEvent::Type::MouseWheel) || (atTarget[1].events.back().y != -2.0f)) return false;
    const auto inPlace = ImGui::Mcp::Input::MakeWheel(false, ImVec2(), ImVec2(1.0f, 0.0f));
    if ((inPlace.size() != 1U) || (inPlace[0].events.size() != 1U) || (inPlace[0].events[0].type != ImGui::Mcp::InputEvent::Type::MouseWheel)) return false;
    return true;
}

// a key by its imgui name, the modifiers pressed before it and released after it
bool Test_ImGuiMcp_Input_Key() {
    ImGuiKey key = ImGuiKey_None;
    if (!ImGui::Mcp::Input::ParseKey("Enter", key) || (key != ImGuiKey_Enter)) return false;
    if (!ImGui::Mcp::Input::ParseKey("A", key) || (key != ImGuiKey_A)) return false;
    if (ImGui::Mcp::Input::ParseKey("NotAKey", key)) return false;
    std::vector<ImGuiKey> modifiers;
    std::string error;
    if (!ImGui::Mcp::Input::ParseModifiers(parseJson("{\"modifiers\":[\"ctrl\",\"shift\"]}"), modifiers, error)) return false;
    if ((modifiers.size() != 2U) || (modifiers[0] != ImGuiMod_Ctrl) || (modifiers[1] != ImGuiMod_Shift)) return false;
    if (ImGui::Mcp::Input::ParseModifiers(parseJson("{\"modifiers\":[\"hyper\"]}"), modifiers, error)) return false;
    const auto steps = ImGui::Mcp::Input::MakeKey(ImGuiKey_A, {ImGuiMod_Ctrl});
    if (steps.size() != 2U) return false;
    const auto& press   = steps[0].events;
    const auto& release = steps[1].events;
    if ((press.size() != 2U) || (press[0].key != ImGuiMod_Ctrl) || !press[0].down || (press[1].key != ImGuiKey_A) || !press[1].down) return false;
    if ((release.size() != 2U) || (release[0].key != ImGuiKey_A) || release[0].down || (release[1].key != ImGuiMod_Ctrl) || release[1].down) return false;
    return true;
}

// the mouse button by its name, left without one
bool Test_ImGuiMcp_Input_Button() {
    int32_t button = -1;
    std::string error;
    if (!ImGui::Mcp::Input::ParseButton(parseJson("{}"), button, error) || (button != ImGuiMouseButton_Left)) return false;
    if (!ImGui::Mcp::Input::ParseButton(parseJson("{\"button\":\"right\"}"), button, error) || (button != ImGuiMouseButton_Right)) return false;
    if (ImGui::Mcp::Input::ParseButton(parseJson("{\"button\":\"fourth\"}"), button, error)) return false;
    return true;
}

#pragma endregion

#pragma region Logs

namespace {

std::vector<std::string> splitLines(const std::string& aText) {
    std::vector<std::string> lines;
    std::stringstream stream(aText);
    std::string line;
    while (std::getline(stream, line)) {
        lines.push_back(line);
    }
    return lines;
}

}  // namespace

// the last messages, oldest first, numbered from the start ; count takes the newest ones
bool Test_ImGuiMcp_Logs_Order() {
    ImGui::Mcp::Server server;
    if (!server.getLogs(10U, "").empty()) return false;
    server.addLog("first");
    server.addLog("second");
    server.addLog("third");
    if (server.getLogs(10U, "") != "#1 first\n#2 second\n#3 third\n") return false;
    if (server.getLogs(2U, "") != "#2 second\n#3 third\n") return false;
    return true;
}

// the filter keeps the messages holding its text, and count applies to them
bool Test_ImGuiMcp_Logs_Filter() {
    ImGui::Mcp::Server server;
    server.addLog("open a.png");
    server.addLog("close");
    server.addLog("open b.png");
    server.addLog("open c.png");
    if (server.getLogs(10U, "open") != "#1 open a.png\n#3 open b.png\n#4 open c.png\n") return false;
    if (server.getLogs(1U, "open") != "#4 open c.png\n") return false;
    if (!server.getLogs(10U, "missing").empty()) return false;
    return true;
}

// the oldest messages go when there are too many, the newest stay with their numbers
bool Test_ImGuiMcp_Logs_Bounded() {
    ImGui::Mcp::Server server;
    const int32_t messageCount = 100000;
    for (int32_t messageIdx = 1; messageIdx <= messageCount; ++messageIdx) {
        server.addLog("message " + std::to_string(messageIdx));
    }
    const auto lines = splitLines(server.getLogs(static_cast<size_t>(messageCount), ""));
    if (lines.empty() || (lines.size() >= static_cast<size_t>(messageCount))) return false;  // bounded
    if (lines.back() != "#100000 message 100000") return false;                             // the newest one stays
    const std::string firstNumber = "#" + std::to_string(messageCount - static_cast<int32_t>(lines.size()) + 1) + " ";
    if (lines.front().find(firstNumber) != 0U) return false;  // the kept ones are the newest, numbers continuous
    return true;
}

// the capture gives each line of std::cout and std::cerr to the logs, and the streams get their buffers back after
bool Test_ImGuiMcp_Logs_CoutCapture() {
    ImGui::Mcp::Server server;
    std::streambuf* const coutBefore = std::cout.rdbuf();
    std::streambuf* const cerrBefore = std::cerr.rdbuf();
    {
        ImGui::Mcp::ImGuiMcpCoutCapture capture;
        if (!capture.start(server)) return false;
        if (capture.start(server)) return false;  // once
        std::cout << "a line of cout" << std::endl;
        std::cout << "two parts" << " of a line\n";
        std::cerr << "a line of cerr" << std::endl;
        std::cout << "not ended";  // given when the capture stops
        capture.stop();
        if (capture.isStarted()) return false;
    }
    if ((std::cout.rdbuf() != coutBefore) || (std::cerr.rdbuf() != cerrBefore)) return false;
    std::cout << "after the capture" << std::endl;  // not captured anymore
    const auto lines = splitLines(server.getLogs(10U, ""));
    if (lines.size() != 4U) return false;
    if ((lines[0] != "#1 a line of cout") || (lines[1] != "#2 two parts of a line") || (lines[2] != "#3 [cerr] a line of cerr") || (lines[3] != "#4 not ended")) return false;
    return true;
}

#pragma endregion

#pragma region Entry Point

#define IfTestExist(testName) \
    if (aTest == std::string(#testName)) return testName()

bool Test_ImGuiMcp(const std::string& aTest) {
    IfTestExist(Test_ImGuiMcp_Recorder_LastFrame);
    else IfTestExist(Test_ImGuiMcp_Recorder_ItemInfo);
    else IfTestExist(Test_ImGuiMcp_Recorder_FindItem);
    else IfTestExist(Test_ImGuiMcp_Recorder_VisibleFirst);
    else IfTestExist(Test_ImGuiMcp_Recorder_ParseTarget);
    else IfTestExist(Test_ImGuiMcp_Recorder_PartialLabel);
    else IfTestExist(Test_ImGuiMcp_Input_Click);
    else IfTestExist(Test_ImGuiMcp_Input_Drag);
    else IfTestExist(Test_ImGuiMcp_Input_Wheel);
    else IfTestExist(Test_ImGuiMcp_Input_Key);
    else IfTestExist(Test_ImGuiMcp_Input_Button);
    else IfTestExist(Test_ImGuiMcp_Logs_Order);
    else IfTestExist(Test_ImGuiMcp_Logs_Filter);
    else IfTestExist(Test_ImGuiMcp_Logs_Bounded);
    else IfTestExist(Test_ImGuiMcp_Logs_CoutCapture);

    assert(0);

    return false;
}

int main(int argc, char** argv) {
    if (argc > 1) {
        printf("Exec test : %s\n", argv[1]);
        return Test_ImGuiMcp(argv[1]) ? 0 : 1;
    }
    return Test_ImGuiMcp("Test_ImGuiMcp_Recorder_FindItem") ? 0 : 1;
}

#pragma endregion
