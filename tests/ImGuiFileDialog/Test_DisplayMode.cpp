#include "Test_DisplayMode.h"

#include <cassert>
#include <string>

#include "ImGuiFileDialog/ImGuiFileDialog.h"

#pragma region Ladder

// the icon modes and the thumbnails table own a zoom ladder, the other modes one fixed size
bool Test_IGFD_DisplayMode_Ladder_0() {
    using Ladder = IGFD::DisplayModeLadder;
    for (int32_t mode = 0; mode < IGFD_DisplayMode_Count; ++mode) {
        const auto zoomCount = Ladder::ZoomCount(mode);
        if (Ladder::HasZoom(mode) != (zoomCount > 1U)) return false;
        // inside one mode, a higher zoom never gives a smaller icon
        for (uint32_t zoom = 1U; zoom < zoomCount; ++zoom) {
            if (Ladder::IconSize(mode, zoom) < Ladder::IconSize(mode, zoom - 1U)) return false;
        }
        if (Ladder::IconSize(mode, 0U) <= 0) return false;
    }
    for (const auto mode : {IGFD_DisplayMode_ExtraLargeIcons, IGFD_DisplayMode_LargeIcons, IGFD_DisplayMode_MediumIcons, IGFD_DisplayMode_SmallIcons, IGFD_DisplayMode_Thumbnails}) {
        if (!Ladder::HasZoom(mode)) return false;
    }
    for (const auto mode : {IGFD_DisplayMode_List, IGFD_DisplayMode_Tiles, IGFD_DisplayMode_Content, IGFD_DisplayMode_Details}) {
        if (Ladder::HasZoom(mode)) return false;
    }
    return true;
}

// the flattened ladder walks every (mode, zoom) once, and a step comes back to itself
bool Test_IGFD_DisplayMode_Ladder_1() {
    using Ladder = IGFD::DisplayModeLadder;
    int32_t expectedCount = 0;
    for (int32_t mode = 0; mode < IGFD_DisplayMode_Count; ++mode) {
        expectedCount += static_cast<int32_t>(Ladder::ZoomCount(mode));
    }
    if (Ladder::StepCount() != expectedCount) return false;
    IGFD_DisplayMode previousMode = IGFD_DisplayMode_ExtraLargeIcons;
    for (int32_t step = 0; step < Ladder::StepCount(); ++step) {
        IGFD_DisplayMode mode = IGFD_DisplayMode_Details;
        uint32_t zoom         = 0U;
        Ladder::FromStep(step, mode, zoom);
        if (Ladder::StepOf(mode, zoom) != step) return false;
        if (mode < previousMode) return false;  // the modes come in their enum order
        previousMode = mode;
    }
    // the four icon modes chain from the biggest icon to the smallest
    int32_t previousSize = 0;
    for (int32_t step = 0; step < Ladder::StepOf(IGFD_DisplayMode_List, 0U); ++step) {
        IGFD_DisplayMode mode = IGFD_DisplayMode_Details;
        uint32_t zoom         = 0U;
        Ladder::FromStep(step, mode, zoom);
        const auto size = Ladder::IconSize(mode, zoom);
        if ((step > 0) && (size >= previousSize)) return false;
        previousSize = size;
    }
    // the last step is the details view
    IGFD_DisplayMode lastMode = IGFD_DisplayMode_ExtraLargeIcons;
    uint32_t lastZoom         = 0U;
    Ladder::FromStep(Ladder::StepCount() - 1, lastMode, lastZoom);
    if (lastMode != IGFD_DisplayMode_Details) return false;
    return true;
}

// the table modes are details and thumbnails, the others draw cells
bool Test_IGFD_DisplayMode_Ladder_2() {
    using Ladder = IGFD::DisplayModeLadder;
    for (int32_t mode = 0; mode < IGFD_DisplayMode_Count; ++mode) {
        const bool isTable = (mode == IGFD_DisplayMode_Details) || (mode == IGFD_DisplayMode_Thumbnails);
        if (Ladder::IsTableMode(mode) != isTable) return false;
    }
    return true;
}

#pragma endregion

#pragma region FileDialogInternal

// a mode or a zoom out of range is brought back to a valid view
bool Test_IGFD_DisplayMode_Internal_0() {
    using Ladder = IGFD::DisplayModeLadder;
    IGFD::FileDialogInternal fd;
    fd.setDisplayMode(IGFD_DisplayMode_Count + 5, 0U);
    if ((fd.displayMode < 0) || (fd.displayMode >= IGFD_DisplayMode_Count)) return false;
    fd.setDisplayMode(-3, 0U);
    if ((fd.displayMode < 0) || (fd.displayMode >= IGFD_DisplayMode_Count)) return false;
    fd.setDisplayMode(IGFD_DisplayMode_LargeIcons, 99U);
    if (fd.displayMode != IGFD_DisplayMode_LargeIcons) return false;
    if (fd.displayZoom >= Ladder::ZoomCount(IGFD_DisplayMode_LargeIcons)) return false;
    return true;
}

// a wheel step walks the flattened ladder and stops at both ends
bool Test_IGFD_DisplayMode_Internal_1() {
    using Ladder = IGFD::DisplayModeLadder;
    IGFD::FileDialogInternal fd;
    fd.setDisplayMode(IGFD_DisplayMode_MediumIcons, 1U);
    const auto start = Ladder::StepOf(fd.displayMode, fd.displayZoom);
    fd.stepDisplayMode(1);
    if (Ladder::StepOf(fd.displayMode, fd.displayZoom) != start + 1) return false;
    fd.stepDisplayMode(-2);
    if (Ladder::StepOf(fd.displayMode, fd.displayZoom) != start - 1) return false;
    fd.stepDisplayMode(-1000);
    if (Ladder::StepOf(fd.displayMode, fd.displayZoom) != 0) return false;
    fd.stepDisplayMode(1000);
    if (Ladder::StepOf(fd.displayMode, fd.displayZoom) != Ladder::StepCount() - 1) return false;
    return true;
}

// the config gives the view at opening, details when not set
bool Test_IGFD_DisplayMode_Internal_2() {
    {
        IGFD::FileDialogConfig config;
        IGFD::FileDialogInternal fd;
        fd.configureDialog("key", "title", ".cpp", config);
        if (fd.displayMode != IGFD_DisplayMode_Details) return false;
    }
    {
        IGFD::FileDialogConfig config;
        config.displayMode = IGFD_DisplayMode_Tiles;
        IGFD::FileDialogInternal fd;
        fd.configureDialog("key", "title", ".cpp", config);
        if (fd.displayMode != IGFD_DisplayMode_Tiles) return false;
    }
    return true;
}

#pragma endregion

#pragma region Entry Point

#define IfTestExist(testName) \
    if (aTest == std::string(#testName)) return testName()

bool Test_DisplayMode(const std::string& aTest) {
    IfTestExist(Test_IGFD_DisplayMode_Ladder_0);
    else IfTestExist(Test_IGFD_DisplayMode_Ladder_1);
    else IfTestExist(Test_IGFD_DisplayMode_Ladder_2);
    else IfTestExist(Test_IGFD_DisplayMode_Internal_0);
    else IfTestExist(Test_IGFD_DisplayMode_Internal_1);
    else IfTestExist(Test_IGFD_DisplayMode_Internal_2);

    assert(0);

    return false;
}

#pragma endregion
