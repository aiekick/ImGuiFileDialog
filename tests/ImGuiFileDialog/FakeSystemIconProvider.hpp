#pragma once

// the system icon provider of the tests, given to ImGuiFileDialog by CUSTOM_SYSTEM_ICON_PROVIDER_INCLUDE (see tests/CMakeLists.txt)
// it counts what the dialog asks : an icon of the asked size for every type, except the ".none" files

#include <cstdint>
#include <string>

#include "ImGuiFileDialog/ImGuiFileDialog.h"

namespace IGFD {

class FakeSystemIconProvider : public ISystemIconProvider {
public:
    int32_t iconCalls     = 0;
    int32_t specificCalls = 0;  // the calls for the icon of a very path
    int32_t typeNameCalls = 0;

    bool iconForFile(const SystemIconRequest& aRequest, SystemIconImage& aoImage) override {
        ++iconCalls;
        if (aRequest.isSpecific) {
            ++specificCalls;
        }
        const std::string noIconExt = ".none";
        const auto& path            = aRequest.pathFileName;
        if ((path.size() >= noIconExt.size()) && (path.compare(path.size() - noIconExt.size(), noIconExt.size(), noIconExt) == 0)) {
            return false;  // a type without icon
        }
        aoImage.width  = aRequest.size;
        aoImage.height = aRequest.size;
        aoImage.pixels.assign(static_cast<size_t>(aRequest.size) * static_cast<size_t>(aRequest.size) * 4U, 255U);
        return true;
    }

    bool typeNameForFile(const SystemIconRequest& aRequest, std::string& aoTypeName) override {
        ++typeNameCalls;
        if (aRequest.isDirectory) {
            aoTypeName = "Fake folder";
            return true;
        }
        return false;  // the files keep their extension
    }
};

}  // namespace IGFD

#define SYSTEM_ICON_PROVIDER_OVERRIDE IGFD::FakeSystemIconProvider
