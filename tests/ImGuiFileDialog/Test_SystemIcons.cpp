#include "Test_SystemIcons.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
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

#pragma region Linux

namespace {

// a fake freedesktop tree under aRoot : a home, a system data dir, the shared mime database, three themes
class FakeXdgTree {
public:
    std::string root;
    IGFD::SystemIconProviderLinux::Environment environment;

private:
    IGFD::FileManager m_fileManager;

public:
    explicit FakeXdgTree(const std::string& aRoot) : root(aRoot) {
        environment.home       = root + "/home";
        environment.dataHome   = environment.home + "/.local/share";
        environment.configHome = environment.home + "/.config";
        environment.dataDirs.push_back(root + "/usr/share");
    }

    // writes a file, its folders created first
    void write(const std::string& aPathFileName, const std::string& aContent) {
        auto* fileSystemPtr = m_fileManager.getFileSystemInstance();
        size_t slashPos     = aPathFileName.find('/');
        while (slashPos != std::string::npos) {
            fileSystemPtr->createDirectoryIfNotExist(aPathFileName.substr(0U, slashPos));
            slashPos = aPathFileName.find('/', slashPos + 1U);
        }
        FILE* filePtr = std::fopen(aPathFileName.c_str(), "wb");
        if (filePtr != nullptr) {
            std::fwrite(aContent.data(), 1U, aContent.size(), filePtr);
            std::fclose(filePtr);
        }
    }

    // a binary ppm (stb reads an icon by its content, not by its extension), every pixel grey
    static std::string ppm(int32_t aWidth, int32_t aHeight) {
        std::string content = "P6\n" + std::to_string(aWidth) + " " + std::to_string(aHeight) + "\n255\n";
        content.append(static_cast<size_t>(aWidth) * static_cast<size_t>(aHeight) * 3U, static_cast<char>(128));
        return content;
    }

    // an svg filled with one color
    static std::string svg(int32_t aWidth, int32_t aHeight, const std::string& aColor) {
        const std::string width  = std::to_string(aWidth);
        const std::string height = std::to_string(aHeight);
        return "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" + width + "\" height=\"" + height + "\"><rect x=\"0\" y=\"0\" width=\"" + width +
               "\" height=\"" + height + "\" fill=\"" + aColor + "\"/></svg>";
    }

    void build() {
        const std::string share = root + "/usr/share";
        // the shared mime database
        write(share + "/mime/globs2",
              "# weight:type:glob\n"
              "50:image/png:*.png\n"
              "50:text/plain:*.txt\n"
              "30:text/x-weak:*.txt\n"
              "50:application/x-compressed-tar:*.tar.gz\n"
              "50:application/gzip:*.gz\n"
              "50:application/x-foo:*.foo\n"
              "50:text/x-readme:README*\n");
        write(share + "/mime/icons", "image/png:my-png-icon\n");
        write(share + "/mime/generic-icons", "application/x-foo:package-x-generic\n");
        write(share + "/mime/text/plain.xml",
              "<?xml version=\"1.0\"?>\n<mime-type type=\"text/plain\"><comment>Text &amp; doc</comment><comment xml:lang=\"fr\">Texte</comment></mime-type>\n");
        write(share + "/mime/application/x-compressed-tar.xml", "<mime-type type=\"application/x-compressed-tar\"><comment>Tar archive</comment></mime-type>\n");
        write(share + "/mime/application/gzip.xml", "<mime-type type=\"application/gzip\"><comment>Gzip archive</comment></mime-type>\n");
        write(share + "/mime/inode/directory.xml", "<mime-type type=\"inode/directory\"><comment>Folder</comment></mime-type>\n");
        // the theme of the session, from the gtk settings
        write(environment.configHome + "/gtk-3.0/settings.ini", "[Settings]\ngtk-theme-name=Other\ngtk-icon-theme-name=MyTheme\n");
        write(share + "/icons/MyTheme/index.theme",
              "[Icon Theme]\nName=MyTheme\nInherits=ParentTheme,hicolor\nDirectories=16x16/places,scalable/places\n"
              "[16x16/places]\nSize=16\nType=Fixed\n"
              "[scalable/places]\nSize=48\nMinSize=8\nMaxSize=512\nType=Scalable\n");
        write(share + "/icons/MyTheme/16x16/places/folder.png", ppm(16, 16));
        write(share + "/icons/MyTheme/scalable/places/folder.svg", svg(16, 16, "#ff0000"));
        write(share + "/icons/MyTheme/scalable/places/folder-download.svg", svg(16, 16, "#ffff00"));
        // inherited by MyTheme, and inheriting it back : a cycle
        write(share + "/icons/ParentTheme/index.theme",
              "[Icon Theme]\nName=ParentTheme\nInherits=MyTheme\nDirectories=32x32/mimetypes\n"
              "[32x32/mimetypes]\nSize=32\nType=Threshold\nThreshold=2\n");
        write(share + "/icons/ParentTheme/32x32/mimetypes/text-x-generic.svg", svg(32, 16, "#00ff00"));
        write(share + "/icons/ParentTheme/32x32/mimetypes/package-x-generic.svg", svg(32, 32, "#0000ff"));
        // hicolor, in the data home of the user
        write(environment.dataHome + "/icons/hicolor/index.theme", "[Icon Theme]\nName=Hicolor\nDirectories=64x64/mimetypes\n[64x64/mimetypes]\nSize=64\nType=Fixed\n");
        write(environment.dataHome + "/icons/hicolor/64x64/mimetypes/image-png.png", ppm(64, 64));
        // the special folders of the user, a folder set to $HOME is disabled
        write(environment.configHome + "/user-dirs.dirs", "# user dirs\nXDG_DOWNLOAD_DIR=\"$HOME/Downloads\"\nXDG_PUBLICSHARE_DIR=\"$HOME\"\n");
    }
};

bool isNearValue(uint8_t aValue, uint8_t aExpected) {
    return (aValue > aExpected) ? ((aValue - aExpected) < 8) : ((aExpected - aValue) < 8);
}

// the opaque color at the center of an icon
bool isCenterColor(const IGFD::SystemIconImage& aImage, uint8_t aRed, uint8_t aGreen, uint8_t aBlue) {
    if (aImage.pixels.size() != static_cast<size_t>(aImage.width) * static_cast<size_t>(aImage.height) * 4U) return false;
    const size_t pixelIdx = (static_cast<size_t>(aImage.height / 2) * static_cast<size_t>(aImage.width) + static_cast<size_t>(aImage.width / 2)) * 4U;
    return isNearValue(aImage.pixels[pixelIdx], aRed) && isNearValue(aImage.pixels[pixelIdx + 1U], aGreen) &&  //
           isNearValue(aImage.pixels[pixelIdx + 2U], aBlue) && (aImage.pixels[pixelIdx + 3U] == 255U);
}

bool askIcon(IGFD::SystemIconProviderLinux& aProvider, const IGFD::SystemIconRequest& aRequest, IGFD::SystemIconImage& aoImage) {
    aoImage = IGFD::SystemIconImage();
    return aProvider.iconForFile(aRequest, aoImage);
}

IGFD::SystemIconRequest makeRequest(const std::string& aPathFileName, bool aIsDirectory, int32_t aSize) {
    IGFD::SystemIconRequest request;
    request.pathFileName = aPathFileName;
    request.isDirectory  = aIsDirectory;
    request.size         = aSize;
    return request;
}

bool askTypeName(IGFD::SystemIconProviderLinux& aProvider, const std::string& aPathFileName, bool aIsDirectory, std::string& aoTypeName) {
    aoTypeName.clear();
    return aProvider.typeNameForFile(makeRequest(aPathFileName, aIsDirectory, 0), aoTypeName);
}

}  // namespace

// the type name comes from the comment of the mime type : the strongest glob, the longest extension, the folder type
bool Test_IGFD_SystemIcons_Linux_0() {
    FakeXdgTree tree("igfd_xdg_linux_0");
    tree.build();
    IGFD::SystemIconProviderLinux provider;
    provider.setEnvironment(tree.environment);
    std::string typeName;
    if (!askTypeName(provider, "/data/a.TXT", false, typeName) || (typeName != "Text & doc")) return false;
    if (!askTypeName(provider, "/data/a.tar.gz", false, typeName) || (typeName != "Tar archive")) return false;
    if (!askTypeName(provider, "/data/a.gz", false, typeName) || (typeName != "Gzip archive")) return false;
    if (!askTypeName(provider, "/data/sub", true, typeName) || (typeName != "Folder")) return false;
    if (askTypeName(provider, "/data/a.png", false, typeName)) return false;    // a type without comment
    if (askTypeName(provider, "/data/README", false, typeName)) return false;   // only the *.ext globs
    if (askTypeName(provider, "/data/a.unknown", false, typeName)) return false;
    return true;
}

// the icon is searched along the theme of the session, its parents, then hicolor, in the directory serving the size best
bool Test_IGFD_SystemIcons_Linux_1() {
    FakeXdgTree tree("igfd_xdg_linux_1");
    tree.build();
    IGFD::SystemIconProviderLinux provider;
    provider.setEnvironment(tree.environment);
    IGFD::SystemIconImage image;
    // the fixed 16 png for 16, the scalable svg for 32
    if (!askIcon(provider, makeRequest("/data/sub", true, 16), image) || (image.width != 16) || (image.height != 16)) return false;
    if (!isCenterColor(image, 128U, 128U, 128U)) return false;
    if (!askIcon(provider, makeRequest("/data/sub", true, 32), image) || (image.width != 32) || (image.height != 32)) return false;
    if (!isCenterColor(image, 255U, 0U, 0U)) return false;
    // the generic icon of the mime type, in the parent theme
    if (!askIcon(provider, makeRequest("/data/a.foo", false, 32), image) || !isCenterColor(image, 0U, 0U, 255U)) return false;
    // the generic document, its ratio kept
    if (!askIcon(provider, makeRequest("/data/a.txt", false, 32), image) || (image.width != 32) || (image.height != 16)) return false;
    if (!isCenterColor(image, 0U, 255U, 0U)) return false;
    if (!askIcon(provider, makeRequest("/data/a.unknown", false, 32), image) || !isCenterColor(image, 0U, 255U, 0U)) return false;
    // the dashed mime name in hicolor (the own icon of the type is missing), brought down to the asked size
    if (!askIcon(provider, makeRequest("/data/a.png", false, 32), image) || (image.width != 32) || (image.height != 32)) return false;
    if (!isCenterColor(image, 128U, 128U, 128U)) return false;
    return true;
}

// a special folder of the user gets its own icon, only when asked for its very path
bool Test_IGFD_SystemIcons_Linux_2() {
    FakeXdgTree tree("igfd_xdg_linux_2");
    tree.build();
    IGFD::SystemIconProviderLinux provider;
    provider.setEnvironment(tree.environment);
    IGFD::SystemIconImage image;
    const std::string home = tree.environment.home;
    auto request           = makeRequest(home + "/Downloads/", true, 32);
    request.isSpecific     = true;
    if (!askIcon(provider, request, image) || !isCenterColor(image, 255U, 255U, 0U)) return false;
    request.isSpecific = false;  // the folder type
    if (!askIcon(provider, request, image) || !isCenterColor(image, 255U, 0U, 0U)) return false;
    request.isSpecific   = true;
    request.pathFileName = home;  // no user-home icon in the themes
    if (!askIcon(provider, request, image) || !isCenterColor(image, 255U, 0U, 0U)) return false;
    request.pathFileName = home + "/Public";  // disabled
    if (!askIcon(provider, request, image) || !isCenterColor(image, 255U, 0U, 0U)) return false;
    return true;
}

// nothing installed : no icon, no type name, the font icons stay
bool Test_IGFD_SystemIcons_Linux_3() {
    FakeXdgTree tree("igfd_xdg_linux_missing");
    IGFD::SystemIconProviderLinux provider;
    provider.setEnvironment(tree.environment);
    IGFD::SystemIconImage image;
    std::string typeName;
    if (askIcon(provider, makeRequest("/data/sub", true, 32), image)) return false;
    if (askIcon(provider, makeRequest("/data/a.txt", false, 32), image)) return false;
    if (askTypeName(provider, "/data/a.txt", false, typeName)) return false;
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
    else IfTestExist(Test_IGFD_SystemIcons_Linux_0);
    else IfTestExist(Test_IGFD_SystemIcons_Linux_1);
    else IfTestExist(Test_IGFD_SystemIcons_Linux_2);
    else IfTestExist(Test_IGFD_SystemIcons_Linux_3);
#ifdef _WIN32
    else IfTestExist(Test_IGFD_SystemIcons_Win_0);
    else IfTestExist(Test_IGFD_SystemIcons_Win_1);
#endif  // _WIN32
#endif  // USE_SYSTEM_ICONS

    assert(0);

    return false;
}

#pragma endregion
