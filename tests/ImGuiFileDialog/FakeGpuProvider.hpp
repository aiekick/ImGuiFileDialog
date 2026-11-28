#pragma once

// the gpu provider of the tests, given to ImGuiFileDialog by CUSTOM_GPU_PROVIDER_INCLUDE (see tests/CMakeLists.txt)
// it records what the dialog asks, its texture ids are a counter

#include <cstdint>
#include <utility>
#include <vector>

#include "ImGuiFileDialog/ImGuiFileDialog.h"

namespace IGFD {

class FakeGpuProvider : public IGpuProvider {
public:
    std::vector<std::pair<int32_t, int32_t> > createdSizes;  // width, height of each created texture
    std::vector<ImTextureID> createdTextures;
    std::vector<ImTextureID> destroyedTextures;
    bool acceptCreation     = true;  // false : the gpu refuses every texture
    uintptr_t nextTextureId = 0U;

    bool createTexture(const GpuTextureDatas& aDatas, ImTextureID& aoTextureId) override {
        if (!acceptCreation || (aDatas.pixels == nullptr)) {
            return false;
        }
        createdSizes.push_back(std::make_pair(aDatas.width, aDatas.height));
        aoTextureId = (ImTextureID)(++nextTextureId);
        createdTextures.push_back(aoTextureId);
        return true;
    }

    void destroyTexture(ImTextureID aTextureId) override {
        destroyedTextures.push_back(aTextureId);
    }
};

}  // namespace IGFD

#define GPU_PROVIDER_OVERRIDE IGFD::FakeGpuProvider
