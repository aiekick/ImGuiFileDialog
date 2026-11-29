#pragma once

#include "contrib/ezMcp.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace ImGui {
namespace Mcp {

// the widgets of the last imgui frame, for the ui_tree tool and the targets of the input tools
// fed by the hooks imgui calls when it is built with IMGUI_ENABLE_TEST_ENGINE : this component
// implements these hooks itself (imguiMcpRecorder.cpp), without the imgui test engine
class Recorder {
public:
    // a widget, its rect in the absolute coordinates of imgui (the desktop when the viewports are on)
    struct Item {
        uint32_t id{};
        std::string label;   // the full label, with its ## part ; empty for a widget without label
        std::string window;  // the name of its window
        float minX{};
        float minY{};
        float maxX{};
        float maxY{};
        bool visible{};       // inside the clip rect of its window
        bool hovered{};       // hovered at the frame before
        bool active{};        // holds the mouse or the keyboard
        bool inMainWindow{};  // its window is in the main native window (else torn off into its own)
        uint32_t statusFlags{};
    };

    // how an input tool names its target : a point, an id, or a label (in a window, the nth of them)
    struct Target {
        bool hasPoint{};
        float x{};  // in the pixels of the main window, from its top left corner
        float y{};
        bool hasId{};
        uint32_t id{};
        std::string label;
        std::string window;
        int32_t index{-1};
    };

public:
    static std::string GetVisibleLabel(const std::string& aLabel);  // the label without its ## part
    static bool ParseTarget(const ez::mcp::JsonValue& aArguments, const char* aKey, Target& aoTarget, std::string& aoError);  // aArguments[aKey] : {x, y} | {id} | {label, window, index}

private:
    std::vector<Item> m_currentItems;  // the frame being drawn
    std::vector<Item> m_lastItems;     // the last frame drawn

public:
    void beginFrame();  // the frame drawn becomes the last one
    void addItem(const Item& aItem);
    void setItemInfo(uint32_t aId, const std::string& aLabel, uint32_t aStatusFlags);
    const std::vector<Item>& getLastItems() const;
    // the item a target names in the last frame, false with a reason when none or several
    // a label target takes the labels equal to it, else the ones holding it (a label often starts with an icon glyph)
    bool findItem(const Target& aTarget, Item& aoItem, std::string& aoError) const;
};

}  // namespace Mcp
}  // namespace ImGui
