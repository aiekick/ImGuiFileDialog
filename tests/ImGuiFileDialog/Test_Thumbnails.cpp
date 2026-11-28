#include "Test_Thumbnails.h"

#include <cassert>
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "ImGuiFileDialog/ImGuiFileDialog.h"

#ifdef WIN32
#include <direct.h>  // _getcwd
#define GetCurrentDir _getcwd
#else
#include <unistd.h>  // getcwd
#define GetCurrentDir getcwd
#endif

#ifdef USE_THUMBNAILS

#pragma region Helper

namespace IGFD {

// drives the thumbnail engine of a dialog frame by frame, without imgui frames
class TestThumbnails : public FileDialog {
public:
    std::vector<std::pair<int, int> > createdSizes;  // width, height of each created texture
    std::vector<void*> destroyedTextures;
    uintptr_t nextTextureId = 0U;

    TestThumbnails() {
        setCreateThumbnailCallback([this](IGFD_Thumbnail_Info* apInfo) {
            createdSizes.push_back(std::make_pair(apInfo->textureWidth, apInfo->textureHeight));
            apInfo->textureID = reinterpret_cast<void*>(++nextTextureId);
            delete[] apInfo->textureFileDatas;
            apInfo->textureFileDatas = nullptr;
            apInfo->isReadyToUpload  = 0;
            apInfo->isReadyToDisplay = 1;
        });
        setDestroyThumbnailCallback([this](IGFD_Thumbnail_Info* apInfo) {  //
            destroyedTextures.push_back(apInfo->textureID);
        });
    }
    ~TestThumbnails() override {
        m_quitThumbnailFrame(m_fileDialogInternal);
        manageGPUThumbnails();
    }

    // one dialog frame where the given entries are visible, then the gpu zone
    void frame(const std::vector<std::shared_ptr<FileInfos> >& aVisible) {
        m_newThumbnailFrame(m_fileDialogInternal);
        for (const auto& infos : aVisible) {
            m_touchThumbnail(infos);
        }
        m_endThumbnailFrame(m_fileDialogInternal);
        manageGPUThumbnails();
    }

    void quit() {
        m_quitThumbnailFrame(m_fileDialogInternal);
        manageGPUThumbnails();
    }

    bool isProgressDone() const {
        return m_countDone >= m_countRequested;
    }

    IFileSystem* fileSystem() {
        return m_fileDialogInternal.fileManager.getFileSystemInstance();
    }
};

}  // namespace IGFD

namespace {

std::string currentDir() {
    char buffer[1024 + 1] = "\0";
    if (GetCurrentDir(buffer, 1024) == nullptr) {
        return std::string(".");
    }
    return std::string(buffer);
}

// an uncompressed 32 bits tga (a format the decoder reads), every pixel opaque grey
std::vector<uint8_t> makeTga(uint16_t aWidth, uint16_t aHeight) {
    std::vector<uint8_t> bytes(18U, 0U);
    bytes[2]  = 2U;  // uncompressed true color
    bytes[12] = static_cast<uint8_t>(aWidth & 0xFFU);
    bytes[13] = static_cast<uint8_t>(aWidth >> 8U);
    bytes[14] = static_cast<uint8_t>(aHeight & 0xFFU);
    bytes[15] = static_cast<uint8_t>(aHeight >> 8U);
    bytes[16] = 32U;    // bits per pixel
    bytes[17] = 0x28U;  // 8 alpha bits, top left origin
    for (uint32_t pixel = 0U; pixel < static_cast<uint32_t>(aWidth) * aHeight; ++pixel) {
        bytes.push_back(128U);
        bytes.push_back(128U);
        bytes.push_back(128U);
        bytes.push_back(255U);
    }
    return bytes;
}

void writeFile(const std::string& aFileName, const std::vector<uint8_t>& aBytes) {
    FILE* filePtr = std::fopen(aFileName.c_str(), "wb");
    if (filePtr != nullptr) {
        std::fwrite(aBytes.data(), 1U, aBytes.size(), filePtr);
        std::fclose(filePtr);
    }
}

std::shared_ptr<IGFD::FileInfos> makeEntry(const std::string& aFileNameExt) {
    auto infosPtr         = IGFD::FileInfos::Create();
    infosPtr->filePath    = currentDir();
    infosPtr->fileNameExt = aFileNameExt;
    infosPtr->fileType    = IGFD::FileType(IGFD::FileType::ContentType::File, false);
    infosPtr->finalizeFileTypeParsing(1U);
    return infosPtr;
}

}  // namespace

#pragma endregion

#pragma region readFileBytes

// the file system gives the exact content of a file, and nothing for a missing one
bool Test_IGFD_Thumbnails_ReadFileBytes_0() {
    IGFD::TestThumbnails dialog;
    const std::vector<uint8_t> written = {0U, 1U, 2U, 254U, 255U, 10U, 13U, 0U};
    writeFile("thumbnails_bytes.bin", written);
    std::vector<uint8_t> bytes;
    if (!dialog.fileSystem()->readFileBytes(currentDir() + IGFD::Utils::GetPathSeparator() + "thumbnails_bytes.bin", bytes)) return false;
    if (bytes != written) return false;
    if (dialog.fileSystem()->readFileBytes(currentDir() + IGFD::Utils::GetPathSeparator() + "thumbnails_missing.bin", bytes)) return false;
    if (!bytes.empty()) return false;
    return true;
}

#pragma endregion

#pragma region decode

// a visible image is decoded once, reduced to the decode size, its ratio kept
bool Test_IGFD_Thumbnails_Decode_0() {
    const uint16_t sourceWidth  = 2U * thumbnailsDecodeSize;
    const uint16_t sourceHeight = thumbnailsDecodeSize;
    writeFile("thumbnails_big.tga", makeTga(sourceWidth, sourceHeight));
    IGFD::TestThumbnails dialog;
    dialog.setThumbnailsThreaded(false);
    const auto entry = makeEntry("thumbnails_big.tga");
    dialog.frame({entry});
    dialog.frame({entry});  // still visible : no second decode
    if (dialog.createdSizes.size() != 1U) return false;
    const auto width  = dialog.createdSizes[0].first;
    const auto height = dialog.createdSizes[0].second;
    if (width != thumbnailsDecodeSize) return false;              // the longest side fits the decode size
    if ((width * sourceHeight) != (height * sourceWidth)) return false;  // the ratio is kept
    if (!entry->thumbnailInfo.isReadyToDisplay) return false;
    return true;
}

// an image smaller than the decode size keeps its size
bool Test_IGFD_Thumbnails_Decode_1() {
    const uint16_t sourceWidth  = 6U;
    const uint16_t sourceHeight = 3U;
    writeFile("thumbnails_small.tga", makeTga(sourceWidth, sourceHeight));
    IGFD::TestThumbnails dialog;
    dialog.setThumbnailsThreaded(false);
    dialog.frame({makeEntry("thumbnails_small.tga")});
    if (dialog.createdSizes.size() != 1U) return false;
    if ((dialog.createdSizes[0].first != sourceWidth) || (dialog.createdSizes[0].second != sourceHeight)) return false;
    return true;
}

// a file that is not an image is never decoded, an unreadable image gives no texture
bool Test_IGFD_Thumbnails_Decode_2() {
    writeFile("thumbnails_notes.txt", {65U, 66U, 67U});
    writeFile("thumbnails_broken.png", {1U, 2U, 3U, 4U});
    IGFD::TestThumbnails dialog;
    dialog.setThumbnailsThreaded(false);
    const auto notes  = makeEntry("thumbnails_notes.txt");
    const auto broken = makeEntry("thumbnails_broken.png");
    dialog.frame({notes, broken});
    dialog.frame({notes, broken});
    if (!dialog.createdSizes.empty()) return false;
    if (notes->thumbnailInfo.isLoadingOrLoaded) return false;
    if (!dialog.isProgressDone()) return false;
    return true;
}

// the decode thread converges like the synchronous mode
bool Test_IGFD_Thumbnails_Decode_3() {
    writeFile("thumbnails_threaded.tga", makeTga(8U, 4U));
    IGFD::TestThumbnails dialog;
    const auto entry = makeEntry("thumbnails_threaded.tga");
    for (int32_t attempt = 0; (attempt < 400) && dialog.createdSizes.empty(); ++attempt) {
        dialog.frame({entry});
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    if (dialog.createdSizes.size() != 1U) return false;
    if (!dialog.isProgressDone()) return false;
    return true;
}

#pragma endregion

#pragma region eviction

// an entry not visible anymore loses its texture, and gets it back when visible again
bool Test_IGFD_Thumbnails_Evict_0() {
    writeFile("thumbnails_evict.tga", makeTga(8U, 8U));
    IGFD::TestThumbnails dialog;
    dialog.setThumbnailsThreaded(false);
    const auto entry = makeEntry("thumbnails_evict.tga");
    dialog.frame({entry});
    if (dialog.createdSizes.size() != 1U) return false;
    void* const firstTexture = entry->thumbnailInfo.textureID;
    for (int32_t frameIdx = 0; frameIdx < 10; ++frameIdx) {
        dialog.frame({});
    }
    if (dialog.destroyedTextures.size() != 1U) return false;
    if (dialog.destroyedTextures[0] != firstTexture) return false;
    if (entry->thumbnailInfo.isReadyToDisplay) return false;
    dialog.frame({entry});
    if (dialog.createdSizes.size() != 2U) return false;
    return true;
}

// closing the dialog destroys every texture
bool Test_IGFD_Thumbnails_Evict_1() {
    writeFile("thumbnails_quit_a.tga", makeTga(4U, 4U));
    writeFile("thumbnails_quit_b.tga", makeTga(4U, 4U));
    IGFD::TestThumbnails dialog;
    dialog.setThumbnailsThreaded(false);
    dialog.frame({makeEntry("thumbnails_quit_a.tga"), makeEntry("thumbnails_quit_b.tga")});
    if (dialog.createdSizes.size() != 2U) return false;
    dialog.quit();
    if (dialog.destroyedTextures.size() != 2U) return false;
    return true;
}

#pragma endregion

#endif  // USE_THUMBNAILS

#pragma region Entry Point

#define IfTestExist(testName) \
    if (aTest == std::string(#testName)) return testName()

bool Test_Thumbnails(const std::string& aTest) {
#ifdef USE_THUMBNAILS
    IfTestExist(Test_IGFD_Thumbnails_ReadFileBytes_0);
    else IfTestExist(Test_IGFD_Thumbnails_Decode_0);
    else IfTestExist(Test_IGFD_Thumbnails_Decode_1);
    else IfTestExist(Test_IGFD_Thumbnails_Decode_2);
    else IfTestExist(Test_IGFD_Thumbnails_Decode_3);
    else IfTestExist(Test_IGFD_Thumbnails_Evict_0);
    else IfTestExist(Test_IGFD_Thumbnails_Evict_1);
#endif  // USE_THUMBNAILS

    assert(0);

    return false;
}

#pragma endregion
