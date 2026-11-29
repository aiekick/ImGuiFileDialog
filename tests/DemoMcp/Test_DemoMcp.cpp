#include "Test_DemoMcp.h"

#include <cassert>

#ifdef USE_DEMO_MCP

#include <src/mcp/DemoMcpInput.h>
#include <src/mcp/DemoMcpRecorder.h>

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

DemoMcpRecorder::Item makeItem(uint32_t aId, const std::string& aLabel, const std::string& aWindow, bool aVisible) {
    DemoMcpRecorder::Item item;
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
void fillLastFrame(DemoMcpRecorder& aoRecorder, const std::vector<DemoMcpRecorder::Item>& aItems) {
    aoRecorder.beginFrame();
    for (const auto& item : aItems) {
        aoRecorder.addItem(item);
    }
    aoRecorder.beginFrame();
}

bool hasMousePosFirst(const DemoMcpInputStep& aStep, const ImVec2& aPos) {
    return !aStep.events.empty() && (aStep.events[0].type == DemoMcpInputEvent::Type::MousePos) && (aStep.events[0].x == aPos.x) && (aStep.events[0].y == aPos.y);
}

bool hasButton(const DemoMcpInputStep& aStep, bool aDown) {
    for (const auto& event : aStep.events) {
        if ((event.type == DemoMcpInputEvent::Type::MouseButton) && (event.down == aDown)) {
            return true;
        }
    }
    return false;
}

}  // namespace

#pragma endregion

#pragma region Recorder

// the items of a frame are read once the next frame begins, the frame before is forgotten
bool Test_DemoMcp_Recorder_LastFrame() {
    DemoMcpRecorder recorder;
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
bool Test_DemoMcp_Recorder_ItemInfo() {
    DemoMcpRecorder recorder;
    recorder.beginFrame();
    recorder.addItem(makeItem(7U, "", "window", true));
    recorder.setItemInfo(7U, "Open##hiddenPart", 0U);
    recorder.beginFrame();
    if (recorder.getLastItems()[0].label != "Open##hiddenPart") return false;
    if (DemoMcpRecorder::GetVisibleLabel("Open##hiddenPart") != "Open") return false;
    if (DemoMcpRecorder::GetVisibleLabel("Plain") != "Plain") return false;
    return true;
}

// a target by id, by visible label, by label in a window, by index
bool Test_DemoMcp_Recorder_FindItem() {
    DemoMcpRecorder recorder;
    fillLastFrame(recorder, {makeItem(1U, "Ok##a", "Dialog A", true), makeItem(2U, "Ok##b", "Dialog B", true), makeItem(3U, "Cancel", "Dialog A", true)});
    DemoMcpRecorder::Item item;
    std::string error;
    DemoMcpRecorder::Target target;
    target.hasId = true;
    target.id    = 2U;
    if (!recorder.findItem(target, item, error) || (item.id != 2U)) return false;
    target       = DemoMcpRecorder::Target();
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
    target       = DemoMcpRecorder::Target();
    target.label = "Missing";
    if (recorder.findItem(target, item, error)) return false;
    return true;
}

// a hidden twin does not make a visible target ambiguous
bool Test_DemoMcp_Recorder_VisibleFirst() {
    DemoMcpRecorder recorder;
    fillLastFrame(recorder, {makeItem(1U, "Ok", "Dialog", false), makeItem(2U, "Ok", "Dialog", true)});
    DemoMcpRecorder::Item item;
    std::string error;
    DemoMcpRecorder::Target target;
    target.label = "Ok";
    if (!recorder.findItem(target, item, error) || (item.id != 2U)) return false;
    return true;
}

// the target of a tool : a point, an id (hexadecimal or number), a label with its window and index ; anything else is refused
bool Test_DemoMcp_Recorder_ParseTarget() {
    DemoMcpRecorder::Target target;
    std::string error;
    if (!DemoMcpRecorder::ParseTarget(parseJson("{\"target\":{\"x\":12,\"y\":34.5}}"), "target", target, error)) return false;
    if (!target.hasPoint || (target.x != 12.0f) || (target.y != 34.5f)) return false;
    if (!DemoMcpRecorder::ParseTarget(parseJson("{\"target\":{\"id\":\"0x0000002A\"}}"), "target", target, error)) return false;
    if (!target.hasId || (target.id != 42U)) return false;
    if (!DemoMcpRecorder::ParseTarget(parseJson("{\"target\":{\"id\":42}}"), "target", target, error)) return false;
    if (!target.hasId || (target.id != 42U)) return false;
    if (!DemoMcpRecorder::ParseTarget(parseJson("{\"from\":{\"label\":\"Ok\",\"window\":\"Dialog\",\"index\":1}}"), "from", target, error)) return false;
    if ((target.label != "Ok") || (target.window != "Dialog") || (target.index != 1)) return false;
    if (DemoMcpRecorder::ParseTarget(parseJson("{\"target\":{\"x\":12}}"), "target", target, error)) return false;
    if (DemoMcpRecorder::ParseTarget(parseJson("{\"target\":{\"id\":\"zz\"}}"), "target", target, error)) return false;
    if (DemoMcpRecorder::ParseTarget(parseJson("{\"target\":{}}"), "target", target, error)) return false;
    if (DemoMcpRecorder::ParseTarget(parseJson("{}"), "target", target, error)) return false;
    return true;
}

// a label equal to the text wins, else a label holding it (after an icon glyph) is found
bool Test_DemoMcp_Recorder_PartialLabel() {
    DemoMcpRecorder recorder;
    fillLastFrame(recorder, {makeItem(1U, "[icon] Open File Dialog", "Demo", true), makeItem(2U, "[icon] Open File Dialog with filters", "Demo", true)});
    DemoMcpRecorder::Item item;
    std::string error;
    DemoMcpRecorder::Target target;
    target.label = "Open File Dialog with filters";
    if (!recorder.findItem(target, item, error) || (item.id != 2U)) return false;
    target.label = "Open File Dialog";  // held by both : ambiguous
    if (recorder.findItem(target, item, error)) return false;
    target.index = 0;
    if (!recorder.findItem(target, item, error) || (item.id != 1U)) return false;
    fillLastFrame(recorder, {makeItem(1U, "Open", "Demo", true), makeItem(2U, "Open recent", "Demo", true)});
    target       = DemoMcpRecorder::Target();
    target.label = "Open";  // equal to the first one : the second one, holding it, does not count
    if (!recorder.findItem(target, item, error) || (item.id != 1U)) return false;
    return true;
}

#pragma endregion

#pragma region Input

// a click : the hover, then the press and the release in frames of their own, the mouse given at each step
bool Test_DemoMcp_Input_Click() {
    const ImVec2 pos(100.0f, 50.0f);
    const auto steps = DemoMcpInput::MakeClick(pos, ImGuiMouseButton_Left, false);
    if (steps.size() != 3U) return false;
    for (const auto& step : steps) {
        if (!hasMousePosFirst(step, pos)) return false;
    }
    if (hasButton(steps[0], true) || hasButton(steps[0], false)) return false;
    if (!hasButton(steps[1], true) || hasButton(steps[1], false)) return false;
    if (!hasButton(steps[2], false) || hasButton(steps[2], true)) return false;
    const auto doubleSteps = DemoMcpInput::MakeClick(pos, ImGuiMouseButton_Left, true);
    if (doubleSteps.size() != 5U) return false;
    if (!hasButton(doubleSteps[3], true) || !hasButton(doubleSteps[4], false)) return false;
    return true;
}

// a drag : pressed on from, moved in several frames, released on to
bool Test_DemoMcp_Input_Drag() {
    const ImVec2 from(10.0f, 10.0f);
    const ImVec2 to(70.0f, 40.0f);
    const auto steps = DemoMcpInput::MakeDrag(from, to, ImGuiMouseButton_Left);
    if (steps.size() < 4U) return false;
    if (!hasMousePosFirst(steps[0], from) || !hasMousePosFirst(steps[1], from) || !hasButton(steps[1], true)) return false;
    if (!hasMousePosFirst(steps.back(), to) || !hasButton(steps.back(), false)) return false;
    for (size_t stepIdx = 2U; (stepIdx + 1U) < steps.size(); ++stepIdx) {
        if (hasButton(steps[stepIdx], true) || hasButton(steps[stepIdx], false)) return false;  // only moves between
    }
    return true;
}

// a wheel over a target goes there first, without target it turns where the mouse is
bool Test_DemoMcp_Input_Wheel() {
    const auto atTarget = DemoMcpInput::MakeWheel(true, ImVec2(5.0f, 6.0f), ImVec2(0.0f, -2.0f));
    if ((atTarget.size() != 2U) || !hasMousePosFirst(atTarget[1], ImVec2(5.0f, 6.0f))) return false;
    if ((atTarget[1].events.back().type != DemoMcpInputEvent::Type::MouseWheel) || (atTarget[1].events.back().y != -2.0f)) return false;
    const auto inPlace = DemoMcpInput::MakeWheel(false, ImVec2(), ImVec2(1.0f, 0.0f));
    if ((inPlace.size() != 1U) || (inPlace[0].events.size() != 1U) || (inPlace[0].events[0].type != DemoMcpInputEvent::Type::MouseWheel)) return false;
    return true;
}

// a key by its imgui name, the modifiers pressed before it and released after it
bool Test_DemoMcp_Input_Key() {
    ImGuiKey key = ImGuiKey_None;
    if (!DemoMcpInput::ParseKey("Enter", key) || (key != ImGuiKey_Enter)) return false;
    if (!DemoMcpInput::ParseKey("A", key) || (key != ImGuiKey_A)) return false;
    if (DemoMcpInput::ParseKey("NotAKey", key)) return false;
    std::vector<ImGuiKey> modifiers;
    std::string error;
    if (!DemoMcpInput::ParseModifiers(parseJson("{\"modifiers\":[\"ctrl\",\"shift\"]}"), modifiers, error)) return false;
    if ((modifiers.size() != 2U) || (modifiers[0] != ImGuiMod_Ctrl) || (modifiers[1] != ImGuiMod_Shift)) return false;
    if (DemoMcpInput::ParseModifiers(parseJson("{\"modifiers\":[\"hyper\"]}"), modifiers, error)) return false;
    const auto steps = DemoMcpInput::MakeKey(ImGuiKey_A, {ImGuiMod_Ctrl});
    if (steps.size() != 2U) return false;
    const auto& press   = steps[0].events;
    const auto& release = steps[1].events;
    if ((press.size() != 2U) || (press[0].key != ImGuiMod_Ctrl) || !press[0].down || (press[1].key != ImGuiKey_A) || !press[1].down) return false;
    if ((release.size() != 2U) || (release[0].key != ImGuiKey_A) || release[0].down || (release[1].key != ImGuiMod_Ctrl) || release[1].down) return false;
    return true;
}

// the mouse button by its name, left without one
bool Test_DemoMcp_Input_Button() {
    int32_t button = -1;
    std::string error;
    if (!DemoMcpInput::ParseButton(parseJson("{}"), button, error) || (button != ImGuiMouseButton_Left)) return false;
    if (!DemoMcpInput::ParseButton(parseJson("{\"button\":\"right\"}"), button, error) || (button != ImGuiMouseButton_Right)) return false;
    if (DemoMcpInput::ParseButton(parseJson("{\"button\":\"fourth\"}"), button, error)) return false;
    return true;
}

#pragma endregion

#endif  // USE_DEMO_MCP

#pragma region Entry Point

#define IfTestExist(testName) \
    if (aTest == std::string(#testName)) return testName()

bool Test_DemoMcp(const std::string& aTest) {
#ifdef USE_DEMO_MCP
    IfTestExist(Test_DemoMcp_Recorder_LastFrame);
    else IfTestExist(Test_DemoMcp_Recorder_ItemInfo);
    else IfTestExist(Test_DemoMcp_Recorder_FindItem);
    else IfTestExist(Test_DemoMcp_Recorder_VisibleFirst);
    else IfTestExist(Test_DemoMcp_Recorder_ParseTarget);
    else IfTestExist(Test_DemoMcp_Recorder_PartialLabel);
    else IfTestExist(Test_DemoMcp_Input_Click);
    else IfTestExist(Test_DemoMcp_Input_Drag);
    else IfTestExist(Test_DemoMcp_Input_Wheel);
    else IfTestExist(Test_DemoMcp_Input_Key);
    else IfTestExist(Test_DemoMcp_Input_Button);
#endif  // USE_DEMO_MCP

    assert(0);

    return false;
}

#pragma endregion
