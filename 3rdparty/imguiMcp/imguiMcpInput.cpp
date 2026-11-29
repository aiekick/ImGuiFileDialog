#include "imguiMcpInput.h"

namespace ImGui {
namespace Mcp {

namespace {

InputEvent makeMousePos(const ImVec2& aPos) {
    InputEvent event;
    event.type = InputEvent::Type::MousePos;
    event.x    = aPos.x;
    event.y    = aPos.y;
    return event;
}

InputEvent makeMouseButton(int32_t aButton, bool aDown) {
    InputEvent event;
    event.type   = InputEvent::Type::MouseButton;
    event.button = aButton;
    event.down   = aDown;
    return event;
}

InputEvent makeKeyEvent(ImGuiKey aKey, bool aDown) {
    InputEvent event;
    event.type = InputEvent::Type::Key;
    event.key  = aKey;
    event.down = aDown;
    return event;
}

// one step : the mouse there (given again at each step, so the real mouse cannot move it away), and the extra events
InputStep makeMouseStep(const ImVec2& aPos, const std::vector<InputEvent>& aEvents) {
    InputStep step;
    step.events.push_back(makeMousePos(aPos));
    step.events.insert(step.events.end(), aEvents.begin(), aEvents.end());
    return step;
}

}  // namespace

std::vector<InputStep> Input::MakeMove(const ImVec2& aPos) {
    return {makeMouseStep(aPos, {})};
}

std::vector<InputStep> Input::MakeClick(const ImVec2& aPos, int32_t aButton, bool aDouble) {
    std::vector<InputStep> steps;
    steps.push_back(makeMouseStep(aPos, {}));  // the hover first : imgui sees the widget under the mouse before the press
    const int32_t clickCount = aDouble ? 2 : 1;
    for (int32_t clickIdx = 0; clickIdx < clickCount; ++clickIdx) {
        steps.push_back(makeMouseStep(aPos, {makeMouseButton(aButton, true)}));
        steps.push_back(makeMouseStep(aPos, {makeMouseButton(aButton, false)}));
    }
    return steps;
}

std::vector<InputStep> Input::MakeDrag(const ImVec2& aFrom, const ImVec2& aTo, int32_t aButton) {
    static const int32_t s_moveSteps = 6;  // several moves : imgui starts a drag past a threshold, and some widgets follow the path
    std::vector<InputStep> steps;
    steps.push_back(makeMouseStep(aFrom, {}));
    steps.push_back(makeMouseStep(aFrom, {makeMouseButton(aButton, true)}));
    for (int32_t moveIdx = 1; moveIdx <= s_moveSteps; ++moveIdx) {
        const float ratio = static_cast<float>(moveIdx) / static_cast<float>(s_moveSteps);
        steps.push_back(makeMouseStep(ImVec2(aFrom.x + (aTo.x - aFrom.x) * ratio, aFrom.y + (aTo.y - aFrom.y) * ratio), {}));
    }
    steps.push_back(makeMouseStep(aTo, {makeMouseButton(aButton, false)}));
    return steps;
}

std::vector<InputStep> Input::MakeWheel(bool aHasPos, const ImVec2& aPos, const ImVec2& aTurns) {
    InputEvent wheel;
    wheel.type = InputEvent::Type::MouseWheel;
    wheel.x    = aTurns.x;
    wheel.y    = aTurns.y;
    std::vector<InputStep> steps;
    if (aHasPos) {
        steps.push_back(makeMouseStep(aPos, {}));
        steps.push_back(makeMouseStep(aPos, {wheel}));
    } else {
        InputStep step;
        step.events.push_back(wheel);
        steps.push_back(step);
    }
    return steps;
}

std::vector<InputStep> Input::MakeKey(ImGuiKey aKey, const std::vector<ImGuiKey>& aModifiers) {
    InputStep press;
    for (const auto& modifier : aModifiers) {
        press.events.push_back(makeKeyEvent(modifier, true));
    }
    press.events.push_back(makeKeyEvent(aKey, true));
    InputStep release;
    release.events.push_back(makeKeyEvent(aKey, false));
    for (const auto& modifier : aModifiers) {
        release.events.push_back(makeKeyEvent(modifier, false));
    }
    return {press, release};
}

std::vector<InputStep> Input::MakeText(const std::string& aText) {
    InputEvent chars;
    chars.type  = InputEvent::Type::Chars;
    chars.chars = aText;
    InputStep step;
    step.events.push_back(chars);
    return {step};
}

bool Input::ParseButton(const ez::mcp::JsonValue& aArguments, int32_t& aoButton, std::string& aoError) {
    aoButton                = ImGuiMouseButton_Left;
    const auto* buttonPtr   = aArguments.isObject() ? aArguments.find("button") : nullptr;
    if ((buttonPtr == nullptr) || buttonPtr->isNull()) {
        return true;
    }
    const std::string name = buttonPtr->isString() ? buttonPtr->asString() : std::string();
    if (name == "left") {
        aoButton = ImGuiMouseButton_Left;
    } else if (name == "right") {
        aoButton = ImGuiMouseButton_Right;
    } else if (name == "middle") {
        aoButton = ImGuiMouseButton_Middle;
    } else {
        aoError = "button must be left, right or middle";
        return false;
    }
    return true;
}

bool Input::ParseKey(const std::string& aName, ImGuiKey& aoKey) {
    for (int32_t keyIdx = ImGuiKey_NamedKey_BEGIN; keyIdx < ImGuiKey_NamedKey_END; ++keyIdx) {
        const auto key = static_cast<ImGuiKey>(keyIdx);
        if (aName == ImGui::GetKeyName(key)) {
            aoKey = key;
            return true;
        }
    }
    return false;
}

bool Input::ParseModifiers(const ez::mcp::JsonValue& aArguments, std::vector<ImGuiKey>& aoModifiers, std::string& aoError) {
    aoModifiers.clear();
    const auto* modifiersPtr = aArguments.isObject() ? aArguments.find("modifiers") : nullptr;
    if ((modifiersPtr == nullptr) || modifiersPtr->isNull()) {
        return true;
    }
    if (!modifiersPtr->isArray()) {
        aoError = "modifiers must be an array of ctrl, shift, alt, super";
        return false;
    }
    for (size_t modifierIdx = 0U; modifierIdx < modifiersPtr->size(); ++modifierIdx) {
        const auto& item       = modifiersPtr->at(modifierIdx);
        const std::string name = item.isString() ? item.asString() : std::string();
        if (name == "ctrl") {
            aoModifiers.push_back(ImGuiMod_Ctrl);
        } else if (name == "shift") {
            aoModifiers.push_back(ImGuiMod_Shift);
        } else if (name == "alt") {
            aoModifiers.push_back(ImGuiMod_Alt);
        } else if (name == "super") {
            aoModifiers.push_back(ImGuiMod_Super);
        } else {
            aoError = "modifiers must be an array of ctrl, shift, alt, super";
            return false;
        }
    }
    return true;
}

}  // namespace Mcp
}  // namespace ImGui
