#include "Test_SystemIcons.h"

#include <algorithm>
#include <cassert>
#include <memory>
#include <string>
#include <vector>

#include "ImGuiFileDialog/ImGuiFileDialog.h"
#include "FakeGpuProvider.hpp"
#include "FakeSystemIconProvider.hpp"

#ifdef USE_SYSTEM_ICONS

#pragma region Helper

namespace {

// the cache of a dialog and its gpu queue, both built from the fakes of the tests
struct IconsFixture {
    IGFD::GpuTextureQueue gpuTextures;
    IGFD::SystemIconCache icons;

    IGFD::FakeGpuProvider* gpu() const {
        return static_cast<IGFD::FakeGpuProvider*>(gpuTextures.getGpuProviderInstance());
    }
    IGFD::FakeSystemIconProvider* provider() const {
        return static_cast<IGFD::FakeSystemIconProvider*>(icons.getSystemIconProviderInstance());
    }
};

std::shared_ptr<IGFD::FileInfos> makeFile(const std::string& aFileNameExt) {
    auto infosPtr         = IGFD::FileInfos::Create();
    infosPtr->filePath    = "folder";
    infosPtr->fileNameExt = aFileNameExt;
    infosPtr->fileType    = IGFD::FileType(IGFD::FileType::ContentType::File, false);
    infosPtr->finalizeFileTypeParsing(1U);
    return infosPtr;
}

std::shared_ptr<IGFD::FileInfos> makeDir(const std::string& aName) {
    auto infosPtr         = IGFD::FileInfos::Create();
    infosPtr->filePath    = "folder";
    infosPtr->fileNameExt = aName;
    infosPtr->fileType    = IGFD::FileType(IGFD::FileType::ContentType::Directory, false);
    return infosPtr;
}

}  // namespace

#pragma endregion

#pragma region SizeBucket

// a bucket holds the asked size, and a bucket is its own bucket
bool Test_IGFD_SystemIcons_SizeBucket_0() {
    int32_t biggestBucket = 0;
    for (int32_t size = 1; size <= 512; ++size) {
        const auto bucket = IGFD::SystemIconCache::SizeBucket(size);
        if (IGFD::SystemIconCache::SizeBucket(bucket) != bucket) return false;
        if (bucket < biggestBucket) return false;  // never smaller for a bigger ask
        biggestBucket = bucket;
    }
    // below the biggest bucket the asked size is held, above it the biggest bucket is given
    for (int32_t size = 1; size <= biggestBucket; ++size) {
        if (IGFD::SystemIconCache::SizeBucket(size) < size) return false;
    }
    if (IGFD::SystemIconCache::SizeBucket(biggestBucket * 2) != biggestBucket) return false;
    return true;
}

#pragma endregion

#pragma region Cache

// the entries of a type share one icon : the provider is asked once, one texture is made, ready after the gpu zone
bool Test_IGFD_SystemIcons_Cache_0() {
    IconsFixture fixture;
    const auto first  = makeFile("a.txt");
    const auto second = makeFile("b.TXT");
    if (fixture.icons.getIcon(*first, 32, fixture.gpuTextures) != nullptr) return false;  // not on the gpu yet
    fixture.icons.getIcon(*second, 32, fixture.gpuTextures);
    fixture.gpuTextures.manageGPUTextures();
    const auto* firstIconPtr  = fixture.icons.getIcon(*first, 32, fixture.gpuTextures);
    const auto* secondIconPtr = fixture.icons.getIcon(*second, 32, fixture.gpuTextures);
    if ((firstIconPtr == nullptr) || (firstIconPtr != secondIconPtr)) return false;
    if (fixture.provider()->iconCalls != 1) return false;
    if (fixture.gpu()->createdTextures.size() != 1U) return false;
    if ((firstIconPtr->width != IGFD::SystemIconCache::SizeBucket(32)) || (firstIconPtr->height != firstIconPtr->width)) return false;
    return true;
}

// another type, a folder, another size bucket : another icon
bool Test_IGFD_SystemIcons_Cache_1() {
    IconsFixture fixture;
    const auto text   = makeFile("a.txt");
    const auto image  = makeFile("a.png");
    const auto folder = makeDir("sub");
    const int32_t smallSize = 16;
    const int32_t bigSize   = IGFD::SystemIconCache::SizeBucket(smallSize) + 1;
    fixture.icons.getIcon(*text, smallSize, fixture.gpuTextures);
    fixture.icons.getIcon(*image, smallSize, fixture.gpuTextures);
    fixture.icons.getIcon(*folder, smallSize, fixture.gpuTextures);
    fixture.icons.getIcon(*text, bigSize, fixture.gpuTextures);
    fixture.gpuTextures.manageGPUTextures();
    if (fixture.provider()->iconCalls != 4) return false;
    auto created = fixture.gpu()->createdTextures;
    std::sort(created.begin(), created.end());
    if (std::unique(created.begin(), created.end()) != created.end()) return false;
    if (created.size() != 4U) return false;
    return true;
}

// a type without system icon is asked once and keeps the font icon
bool Test_IGFD_SystemIcons_Cache_2() {
    IconsFixture fixture;
    const auto entry = makeFile("a.none");
    for (int32_t frameIdx = 0; frameIdx < 3; ++frameIdx) {
        if (fixture.icons.getIcon(*entry, 32, fixture.gpuTextures) != nullptr) return false;
        fixture.gpuTextures.manageGPUTextures();
    }
    if (fixture.provider()->iconCalls != 1) return false;
    if (!fixture.gpu()->createdTextures.empty()) return false;
    return true;
}

// clearing the cache destroys every created texture, and a texture not created yet never reaches the gpu
bool Test_IGFD_SystemIcons_Cache_3() {
    IconsFixture fixture;
    fixture.icons.getIcon(*makeFile("a.txt"), 32, fixture.gpuTextures);
    fixture.icons.getIcon(*makeDir("sub"), 32, fixture.gpuTextures);
    fixture.gpuTextures.manageGPUTextures();
    fixture.icons.getIcon(*makeFile("a.png"), 32, fixture.gpuTextures);  // queued, not created
    fixture.icons.clear(fixture.gpuTextures);
    fixture.gpuTextures.manageGPUTextures();
    auto created   = fixture.gpu()->createdTextures;
    auto destroyed = fixture.gpu()->destroyedTextures;
    if (created.size() != 2U) return false;
    std::sort(created.begin(), created.end());
    std::sort(destroyed.begin(), destroyed.end());
    if (created != destroyed) return false;
    // the icons come back after a clear
    fixture.icons.getIcon(*makeFile("a.txt"), 32, fixture.gpuTextures);
    fixture.gpuTextures.manageGPUTextures();
    if (fixture.icons.getIcon(*makeFile("a.txt"), 32, fixture.gpuTextures) == nullptr) return false;
    return true;
}

// a drive of the devices list and a place get the icon of their very path, not the folder type icon
bool Test_IGFD_SystemIcons_Cache_4() {
    IconsFixture fixture;
    auto drive         = makeDir("C:");
    drive->filePath    = "";  // the devices list
    const auto folder  = makeDir("sub");
    fixture.icons.getIcon(*folder, 32, fixture.gpuTextures);
    fixture.icons.getIcon(*drive, 32, fixture.gpuTextures);
    fixture.icons.getPathIcon("C:" + IGFD::Utils::GetPathSeparator(), 32, fixture.gpuTextures);  // the same drive, from the places
    fixture.icons.getPathIcon("C:" + IGFD::Utils::GetPathSeparator() + "Users", 32, fixture.gpuTextures);
    fixture.gpuTextures.manageGPUTextures();
    if (fixture.provider()->iconCalls != 3) return false;  // the folder type, the drive, the place
    if (fixture.provider()->specificCalls != 2) return false;
    const auto* folderIconPtr = fixture.icons.getIcon(*folder, 32, fixture.gpuTextures);
    const auto* driveIconPtr  = fixture.icons.getIcon(*drive, 32, fixture.gpuTextures);
    if ((folderIconPtr == nullptr) || (driveIconPtr == nullptr) || (folderIconPtr == driveIconPtr)) return false;
    // a folder without path, or the parent folder, stays a folder : the type icon, nothing asked
    auto noPath      = makeDir("sub");
    noPath->filePath = "";
    if (fixture.icons.getIcon(*noPath, 32, fixture.gpuTextures) != folderIconPtr) return false;
    if (fixture.icons.getIcon(*makeDir(".."), 32, fixture.gpuTextures) != folderIconPtr) return false;
    if (fixture.provider()->iconCalls != 3) return false;
    return true;
}

#pragma endregion

#pragma region TypeName

// the type name of the provider is asked once per type, without name the extension stays
bool Test_IGFD_SystemIcons_TypeName_0() {
    IconsFixture fixture;
    std::string typeName;
    if (!fixture.icons.getTypeName(*makeDir("first"), typeName)) return false;
    if (typeName != "Fake folder") return false;
    typeName.clear();
    if (!fixture.icons.getTypeName(*makeDir("second"), typeName)) return false;
    if (typeName != "Fake folder") return false;
    if (fixture.icons.getTypeName(*makeFile("a.txt"), typeName)) return false;
    if (fixture.icons.getTypeName(*makeFile("b.txt"), typeName)) return false;
    if (fixture.provider()->typeNameCalls != 2) return false;
    return true;
}

#pragma endregion

#pragma region Windows

#ifdef _WIN32
// the shell gives an icon for a file type and for a folder, sized as asked, not fully transparent
bool Test_IGFD_SystemIcons_Win_0() {
    IGFD::SystemIconProviderWin provider;
    const int32_t sizes[] = {16, 32};
    for (const auto& size : sizes) {
        IGFD::SystemIconRequest request;
        request.size = size;
        const bool isDirectories[] = {false, true};
        for (const auto& isDirectory : isDirectories) {
            request.isDirectory  = isDirectory;
            request.pathFileName = isDirectory ? "C:\\a folder" : "C:\\a file.txt";  // the file does not need to exist
            IGFD::SystemIconImage image;
            if (!provider.iconForFile(request, image)) return false;
            if ((image.width <= 0) || (image.height <= 0)) return false;
            if (image.pixels.size() != static_cast<size_t>(image.width) * static_cast<size_t>(image.height) * 4U) return false;
            bool isVisible = false;
            for (size_t byteIdx = 3U; byteIdx < image.pixels.size(); byteIdx += 4U) {
                isVisible = isVisible || (image.pixels[byteIdx] != 0U);
            }
            if (!isVisible) return false;
        }
    }
    // a real drive, read on the disk
    IGFD::SystemIconRequest driveRequest;
    driveRequest.isDirectory  = true;
    driveRequest.isSpecific   = true;
    driveRequest.size         = 32;
    driveRequest.pathFileName = "C:\\";
    IGFD::SystemIconImage driveImage;
    if (!provider.iconForFile(driveRequest, driveImage)) return false;
    if ((driveImage.width <= 0) || (driveImage.height <= 0)) return false;
    IGFD::SystemIconRequest folderRequest;
    folderRequest.isDirectory  = true;
    folderRequest.pathFileName = "C:\\a folder";
    std::string typeName;
    if (!provider.typeNameForFile(folderRequest, typeName)) return false;
    if (typeName.empty()) return false;
    return true;
}

// a small artwork in the corner of a big transparent image is cropped to its small size, a full artwork is kept
bool Test_IGFD_SystemIcons_Win_1() {
    const int32_t imageSide   = 256;
    const int32_t artworkSide = 40;
    IGFD::SystemIconImage image;
    image.width  = imageSide;
    image.height = imageSide;
    image.pixels.assign(static_cast<size_t>(imageSide) * static_cast<size_t>(imageSide) * 4U, 0U);
    for (int32_t y = 0; y < artworkSide; ++y) {
        for (int32_t x = 0; x < artworkSide; ++x) {
            image.pixels[(static_cast<size_t>(y) * imageSide + static_cast<size_t>(x)) * 4U + 3U] = 255U;
        }
    }
    IGFD::SystemIconProviderWin::CropSmallArtwork(image);
    if ((image.width >= imageSide) || (image.width < artworkSide) || (image.height != image.width)) return false;
    if (image.pixels.size() != static_cast<size_t>(image.width) * static_cast<size_t>(image.height) * 4U) return false;
    if (image.pixels[3U] != 255U) return false;  // the artwork is kept
    // a full artwork stays as is
    IGFD::SystemIconImage full;
    full.width  = imageSide;
    full.height = imageSide;
    full.pixels.assign(static_cast<size_t>(imageSide) * static_cast<size_t>(imageSide) * 4U, 255U);
    IGFD::SystemIconProviderWin::CropSmallArtwork(full);
    if ((full.width != imageSide) || (full.height != imageSide)) return false;
    return true;
}
#endif  // _WIN32

#pragma endregion

#endif  // USE_SYSTEM_ICONS

#pragma region Entry Point

#define IfTestExist(testName) \
    if (aTest == std::string(#testName)) return testName()

bool Test_SystemIcons(const std::string& aTest) {
#ifdef USE_SYSTEM_ICONS
    IfTestExist(Test_IGFD_SystemIcons_SizeBucket_0);
    else IfTestExist(Test_IGFD_SystemIcons_Cache_0);
    else IfTestExist(Test_IGFD_SystemIcons_Cache_1);
    else IfTestExist(Test_IGFD_SystemIcons_Cache_2);
    else IfTestExist(Test_IGFD_SystemIcons_Cache_3);
    else IfTestExist(Test_IGFD_SystemIcons_Cache_4);
    else IfTestExist(Test_IGFD_SystemIcons_TypeName_0);
#ifdef _WIN32
    else IfTestExist(Test_IGFD_SystemIcons_Win_0);
    else IfTestExist(Test_IGFD_SystemIcons_Win_1);
#endif  // _WIN32
#endif  // USE_SYSTEM_ICONS

    assert(0);

    return false;
}

#pragma endregion
