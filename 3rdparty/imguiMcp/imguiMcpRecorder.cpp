#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS  // before any imgui.h : imgui_internal.h needs it
#endif
#include "imguiMcpRecorder.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <cstdlib>
#include <sstream>

#ifndef IMGUI_ENABLE_TEST_ENGINE
#error "imguiMcp needs imgui built with IMGUI_ENABLE_TEST_ENGINE (see the CMakeLists.txt of imguiMcp)"
#endif

namespace ImGui {
namespace Mcp {

std::string Recorder::GetVisibleLabel(const std::string& aLabel) {
    const auto hashPos = aLabel.find("##");
    return (hashPos == std::string::npos) ? aLabel : aLabel.substr(0, hashPos);
}

bool Recorder::ParseTarget(const ez::mcp::JsonValue& aArguments, const char* aKey, Target& aoTarget, std::string& aoError) {
    aoTarget = Target();
    const auto* targetPtr = aArguments.isObject() ? aArguments.find(aKey) : nullptr;
    if ((targetPtr == nullptr) || !targetPtr->isObject()) {
        aoError = std::string(aKey) + " must be an object : {x, y}, {id} or {label, window, index}";
        return false;
    }
    const auto* xPtr     = targetPtr->find("x");
    const auto* yPtr     = targetPtr->find("y");
    const auto* idPtr    = targetPtr->find("id");
    const auto* labelPtr = targetPtr->find("label");
    if ((xPtr != nullptr) || (yPtr != nullptr)) {
        if ((xPtr == nullptr) || (yPtr == nullptr) || !xPtr->isNumber() || !yPtr->isNumber()) {
            aoError = std::string(aKey) + " : x and y must both be numbers";
            return false;
        }
        aoTarget.hasPoint = true;
        aoTarget.x        = static_cast<float>(xPtr->asNumber());
        aoTarget.y        = static_cast<float>(yPtr->asNumber());
        return true;
    }
    if (idPtr != nullptr) {
        // the id as ui_tree prints it ("0x1A2B3C4D"), or as a number
        if (idPtr->isInteger()) {
            aoTarget.id = static_cast<uint32_t>(idPtr->asInteger());
        } else if (idPtr->isString()) {
            char* endPtr = nullptr;
            const auto value = std::strtoul(idPtr->asString().c_str(), &endPtr, 16);
            if ((endPtr == nullptr) || (*endPtr != '\0') || idPtr->asString().empty()) {
                aoError = std::string(aKey) + " : id must be a hexadecimal string (0x...) or a number";
                return false;
            }
            aoTarget.id = static_cast<uint32_t>(value);
        } else {
            aoError = std::string(aKey) + " : id must be a hexadecimal string (0x...) or a number";
            return false;
        }
        aoTarget.hasId = true;
        return true;
    }
    if ((labelPtr != nullptr) && labelPtr->isString() && !labelPtr->asString().empty()) {
        aoTarget.label     = labelPtr->asString();
        const auto* window = targetPtr->find("window");
        if ((window != nullptr) && window->isString()) {
            aoTarget.window = window->asString();
        }
        const auto* index = targetPtr->find("index");
        if ((index != nullptr) && index->isInteger()) {
            aoTarget.index = static_cast<int32_t>(index->asInteger());
        }
        return true;
    }
    aoError = std::string(aKey) + " must give x and y, an id, or a label";
    return false;
}

void Recorder::beginFrame() {
    m_lastItems.swap(m_currentItems);
    m_currentItems.clear();
}

void Recorder::addItem(const Item& aItem) {
    m_currentItems.push_back(aItem);
}

void Recorder::setItemInfo(uint32_t aId, const std::string& aLabel, uint32_t aStatusFlags) {
    // the info comes right after its item : searched from the end
    for (auto it = m_currentItems.rbegin(); it != m_currentItems.rend(); ++it) {
        if (it->id == aId) {
            it->label       = aLabel;
            it->statusFlags = aStatusFlags;
            return;
        }
    }
}

const std::vector<Recorder::Item>& Recorder::getLastItems() const {
    return m_lastItems;
}

bool Recorder::findItem(const Target& aTarget, Item& aoItem, std::string& aoError) const {
    std::vector<const Item*> matches;
    std::vector<const Item*> partialMatches;  // a label holding the text (an icon glyph often starts a label)
    for (const auto& item : m_lastItems) {
        if (aTarget.hasId) {
            if (item.id == aTarget.id) {
                matches.push_back(&item);
            }
        } else if (!aTarget.label.empty()) {
            const bool sameWindow = aTarget.window.empty() || (item.window.find(aTarget.window) != std::string::npos);
            if (!sameWindow) {
                continue;
            }
            const std::string visibleLabel = GetVisibleLabel(item.label);
            if ((item.label == aTarget.label) || (visibleLabel == aTarget.label)) {
                matches.push_back(&item);
            } else if (visibleLabel.find(aTarget.label) != std::string::npos) {
                partialMatches.push_back(&item);
            }
        }
    }
    if (matches.empty()) {
        matches.swap(partialMatches);  // only when no label is exactly the text
    }
    // a hidden twin (clipped, or a window title registered twice) does not make the target ambiguous
    std::vector<const Item*> visibleMatches;
    for (const auto* itemPtr : matches) {
        if (itemPtr->visible) {
            visibleMatches.push_back(itemPtr);
        }
    }
    const auto& candidates = visibleMatches.empty() ? matches : visibleMatches;
    if (candidates.empty()) {
        aoError = aTarget.hasId ? "no widget with this id in the last frame" : ("no widget labelled \"" + aTarget.label + "\" in the last frame (see ui_tree)");
        return false;
    }
    if (aTarget.index >= 0) {
        if (static_cast<size_t>(aTarget.index) >= candidates.size()) {
            aoError = "index " + std::to_string(aTarget.index) + " but only " + std::to_string(candidates.size()) + " widgets match";
            return false;
        }
        aoItem = *candidates[static_cast<size_t>(aTarget.index)];
        return true;
    }
    if (candidates.size() > 1U) {
        std::stringstream message;
        message << candidates.size() << " widgets match, give a window or an index :";
        for (const auto* itemPtr : candidates) {
            message << " [" << itemPtr->window << "]";
        }
        aoError = message.str();
        return false;
    }
    aoItem = *candidates[0];
    return true;
}

}  // namespace Mcp
}  // namespace ImGui

////////////////////////////////////////////////////////////////////////////
//// the hooks of imgui (IMGUI_ENABLE_TEST_ENGINE) /////////////////////////
////////////////////////////////////////////////////////////////////////////
// imgui calls them while TestEngineHookItems is set ; TestEngine holds the recorder (see Server::init)

void ImGuiTestEngineHook_ItemAdd(ImGuiContext* apContext, ImGuiID aId, const ImRect& aRect, const ImGuiLastItemData* apItemData) {
    (void)apItemData;
    auto* recorderPtr = static_cast<ImGui::Mcp::Recorder*>(apContext->TestEngine);
    if ((recorderPtr == nullptr) || (aId == 0)) {
        return;
    }
    const ImGuiWindow* windowPtr = apContext->CurrentWindow;
    ImGui::Mcp::Recorder::Item item;
    item.id     = aId;
    item.minX   = aRect.Min.x;
    item.minY   = aRect.Min.y;
    item.maxX   = aRect.Max.x;
    item.maxY   = aRect.Max.y;
    item.active = (apContext->ActiveId == aId);
    // the hovered state of this frame is computed after the item is added : the one of the frame before
    item.hovered = (apContext->HoveredIdPreviousFrame == aId);
    if (windowPtr != nullptr) {
        item.window       = windowPtr->Name;
        item.visible      = windowPtr->ClipRect.Overlaps(aRect);
        item.inMainWindow = (windowPtr->Viewport == ImGui::GetMainViewport());
    }
    recorderPtr->addItem(item);
}

void ImGuiTestEngineHook_ItemInfo(ImGuiContext* apContext, ImGuiID aId, const char* aLabel, ImGuiItemStatusFlags aFlags) {
    auto* recorderPtr = static_cast<ImGui::Mcp::Recorder*>(apContext->TestEngine);
    if (recorderPtr != nullptr) {
        recorderPtr->setItemInfo(aId, (aLabel != nullptr) ? std::string(aLabel) : std::string(), static_cast<uint32_t>(aFlags));
    }
}

void ImGuiTestEngineHook_Log(ImGuiContext* apContext, const char* aFormat, ...) {
    (void)apContext;
    (void)aFormat;
}

const char* ImGuiTestEngine_FindItemDebugLabel(ImGuiContext* apContext, ImGuiID aId) {
    (void)apContext;
    (void)aId;
    return nullptr;
}

