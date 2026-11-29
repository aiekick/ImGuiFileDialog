
// This is an independent project of an individual developer. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++ and C#: http://www.viva64.com

/*
MIT License

Copyright (c) 2019-2024 Stephane Cuillerdier (aka aiekick)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#include "ImGuiFileDialog.h"

#ifdef __cplusplus

#include <cstring>  // stricmp / strcasecmp
#include <cstdarg>  // variadic
#include <sstream>
#include <iomanip>
#include <ctime>
#include <memory>
#include <sys/stat.h>
#include <cstdio>
#include <cerrno>
#include <fstream>
#include <iterator>

// this option need c++17
#ifdef USE_STD_FILESYSTEM
#include <filesystem>
#include <exception>
#endif  // USE_STD_FILESYSTEM

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif  // __EMSCRIPTEN__

// for print messages
#ifndef IGFD_COUT
#define IGFD_COUT std::cout 
#endif // IGFD_COUT

#ifdef _MSC_VER

#define IGFD_DEBUG_BREAK \
    if (IsDebuggerPresent()) __debugbreak()
#else
#define IGFD_DEBUG_BREAK
#endif

#if defined(__WIN32__) || \
    defined(WIN32) || \
    defined(_WIN32) || \
    defined(__WIN64__) || \
    defined(WIN64) || \
    defined(_WIN64) || \
    defined(_MSC_VER)
#define _IGFD_WIN_
#define stat _stat64
#define stricmp _stricmp
#include <cctype>
// this option need c++17
#ifdef USE_STD_FILESYSTEM
#include <windows.h>
#else                       // USE_STD_FILESYSTEM
#include "dirent/dirent.h"  // directly open the dirent file attached to this lib
#endif                      // USE_STD_FILESYSTEM
#define PATH_SEP '\\'
#ifndef PATH_MAX
#define PATH_MAX 260
#endif  // PATH_MAX
#elif defined(__linux__) || \
    defined(__FreeBSD__) || \
    defined(__DragonFly__) || \
    defined(__NetBSD__) || \
    defined(__OpenBSD__) || \
    defined(__APPLE__) ||\
    defined(__EMSCRIPTEN__)
#define _IGFD_UNIX_
#define stricmp strcasecmp
#include <sys/types.h>
// this option need c++17
#ifndef USE_STD_FILESYSTEM
#include <dirent.h>
#endif  // USE_STD_FILESYSTEM
#define PATH_SEP '/'
#endif  // _IGFD_UNIX_


#ifdef IMGUI_INTERNAL_INCLUDE
#include IMGUI_INTERNAL_INCLUDE
#else  // IMGUI_INTERNAL_INCLUDE
#include <imgui_internal.h>
#endif  // IMGUI_INTERNAL_INCLUDE

// legacy compatibility 1.89
#ifndef IM_TRUNC
#define IM_TRUNC IM_FLOOR
#endif

#include <cstdlib>
#include <algorithm>
#include <iostream>

///////////////////////////////
// STB IMAGE LIBS
///////////////////////////////

#if defined(USE_THUMBNAILS) || defined(USE_SYSTEM_ICONS)
#ifndef DONT_DEFINE_AGAIN__STB_IMAGE_IMPLEMENTATION
#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#endif  // STB_IMAGE_IMPLEMENTATION
#endif  // DONT_DEFINE_AGAIN__STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"
#ifndef DONT_DEFINE_AGAIN__STB_IMAGE_RESIZE_IMPLEMENTATION
#ifndef STB_IMAGE_RESIZE_IMPLEMENTATION
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#endif  // STB_IMAGE_RESIZE_IMPLEMENTATION
#endif  // DONT_DEFINE_AGAIN__STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb/stb_image_resize2.h"
#endif  // defined(USE_THUMBNAILS) || defined(USE_SYSTEM_ICONS)

///////////////////////////////
// NANOSVG LIBS
///////////////////////////////

#ifdef USE_SYSTEM_ICONS
// the svg icons of the linux themes
#ifndef DONT_DEFINE_AGAIN__NANOSVG_IMPLEMENTATION
#ifndef NANOSVG_IMPLEMENTATION
#define NANOSVG_IMPLEMENTATION
#endif  // NANOSVG_IMPLEMENTATION
#ifndef NANOSVGRAST_IMPLEMENTATION
#define NANOSVGRAST_IMPLEMENTATION
#endif  // NANOSVGRAST_IMPLEMENTATION
#endif  // DONT_DEFINE_AGAIN__NANOSVG_IMPLEMENTATION
#include "nanosvg/nanosvg.h"
#include "nanosvg/nanosvgrast.h"
#endif  // USE_SYSTEM_ICONS

///////////////////////////////
// FLOAT MACROS
///////////////////////////////

// float comparisons
#ifndef IS_FLOAT_DIFFERENT
#define IS_FLOAT_DIFFERENT(lhs, rhs) (fabs((lhs) - (rhs)) > FLT_EPSILON)
#endif  // IS_FLOAT_DIFFERENT
#ifndef IS_FLOAT_EQUAL
#define IS_FLOAT_EQUAL(lhs, rhs) (fabs((lhs) - (rhs)) < FLT_EPSILON)
#endif  // IS_FLOAT_EQUAL

///////////////////////////////
// COMBOBOX
///////////////////////////////

#ifndef FILTER_COMBO_AUTO_SIZE
#define FILTER_COMBO_AUTO_SIZE 1
#endif  // FILTER_COMBO_AUTO_SIZE
#ifndef FILTER_COMBO_MIN_WIDTH
#define FILTER_COMBO_MIN_WIDTH 150.0f
#endif  // FILTER_COMBO_MIN_WIDTH
#ifndef IMGUI_BEGIN_COMBO
#define IMGUI_BEGIN_COMBO ImGui::BeginCombo
#endif  // IMGUI_BEGIN_COMBO

///////////////////////////////
// BUTTON
///////////////////////////////

// for lets you define your button widget
// if you have like me a special bi-color button
#ifndef IMGUI_PATH_BUTTON
#define IMGUI_PATH_BUTTON ImGui::Button
#endif  // IMGUI_PATH_BUTTON
#ifndef IMGUI_BUTTON
#define IMGUI_BUTTON ImGui::Button
#endif  // IMGUI_BUTTON

///////////////////////////////
// locales
///////////////////////////////

#ifndef createDirButtonString
#define createDirButtonString "+"
#endif  // createDirButtonString
#ifndef okButtonString
#define okButtonString "OK"
#endif  // okButtonString
#ifndef okButtonWidth
#define okButtonWidth 0.0f
#endif  // okButtonWidth
#ifndef cancelButtonString
#define cancelButtonString "Cancel"
#endif  // cancelButtonString
#ifndef cancelButtonWidth
#define cancelButtonWidth 0.0f
#endif  // cancelButtonWidth
#ifndef okCancelButtonAlignement
#define okCancelButtonAlignement 0.0f
#endif  // okCancelButtonAlignement
#ifndef invertOkAndCancelButtons
// 0 => disabled, 1 => enabled
#define invertOkAndCancelButtons 0
#endif  // invertOkAndCancelButtons
#ifndef resetButtonString
#define resetButtonString "R"
#endif  // resetButtonString
#ifndef devicesButtonString
#define devicesButtonString "Devices"
#endif  // devicesButtonString
#ifndef editPathButtonString
#define editPathButtonString "E"
#endif  // editPathButtonString
#ifndef searchString
#define searchString "Search :"
#endif  // searchString
#ifndef dirEntryString
#define dirEntryString "[Dir]"
#endif  // dirEntryString
#ifndef linkEntryString
#define linkEntryString "[Link]"
#endif  // linkEntryString
#ifndef fileEntryString
#define fileEntryString "[File]"
#endif  // fileEntryString
#ifndef fileNameString
#define fileNameString "File Name:"
#endif  // fileNameString
#ifndef dirNameString
#define dirNameString "Directory Path:"
#endif  // dirNameString
#ifndef buttonResetSearchString
#define buttonResetSearchString "Reset search"
#endif  // buttonResetSearchString
#ifndef buttonDriveString
#define buttonDriveString "Devices"
#endif  // buttonDriveString
#ifndef buttonEditPathString
#define buttonEditPathString "Edit path\nYou can also right click on path buttons"
#endif  // buttonEditPathString
#ifndef buttonResetPathString
#define buttonResetPathString "Reset to current directory"
#endif  // buttonResetPathString
#ifndef buttonCreateDirString
#define buttonCreateDirString "Create Directory"
#endif  // buttonCreateDirString
#ifndef tableHeaderAscendingIcon
#define tableHeaderAscendingIcon "A|"
#endif  // tableHeaderAscendingIcon
#ifndef tableHeaderDescendingIcon
#define tableHeaderDescendingIcon "D|"
#endif  // tableHeaderDescendingIcon
#ifndef tableHeaderFileNameString
#define tableHeaderFileNameString "File name"
#endif  // tableHeaderFileNameString
#ifndef tableHeaderFileTypeString
#define tableHeaderFileTypeString "Type"
#endif  // tableHeaderFileTypeString
#ifndef tableHeaderFileSizeString
#define tableHeaderFileSizeString "Size"
#endif  // tableHeaderFileSizeString
#ifndef tableHeaderFileDateString
#define tableHeaderFileDateString "Date"
#endif  // tableHeaderFileDateString
#ifndef fileSizeBytes
#define fileSizeBytes "o"
#endif  // fileSizeBytes
#ifndef fileSizeKiloBytes
#define fileSizeKiloBytes "Ko"
#endif  // fileSizeKiloBytes
#ifndef fileSizeMegaBytes
#define fileSizeMegaBytes "Mo"
#endif  // fileSizeMegaBytes
#ifndef fileSizeGigaBytes
#define fileSizeGigaBytes "Go"
#endif  // fileSizeGigaBytes
#ifndef OverWriteDialogTitleString
#define OverWriteDialogTitleString "The selected file already exists!"
#endif  // OverWriteDialogTitleString
#ifndef OverWriteDialogMessageString
#define OverWriteDialogMessageString "Are you sure you want to overwrite it?"
#endif  // OverWriteDialogMessageString
#ifndef OverWriteDialogConfirmButtonString
#define OverWriteDialogConfirmButtonString "Confirm"
#endif  // OverWriteDialogConfirmButtonString
#ifndef OverWriteDialogCancelButtonString
#define OverWriteDialogCancelButtonString "Cancel"
#endif  // OverWriteDialogCancelButtonString
#ifndef DateTimeFormat
// see strftime functionin <ctime> for customize
#define DateTimeFormat "%Y/%m/%d %H:%M"
#endif  // DateTimeFormat

///////////////////////////////
//// SHORTCUTS => ctrl + KEY
///////////////////////////////

#ifndef SelectAllFilesKey
#define SelectAllFilesKey ImGuiKey_A
#endif  // SelectAllFilesKey

///////////////////////////////
// THUMBNAILS
///////////////////////////////

#ifndef displayModeExtraLargeIconsString
#define displayModeExtraLargeIconsString "Extra large icons"
#endif  // displayModeExtraLargeIconsString
#ifndef displayModeLargeIconsString
#define displayModeLargeIconsString "Large icons"
#endif  // displayModeLargeIconsString
#ifndef displayModeMediumIconsString
#define displayModeMediumIconsString "Medium icons"
#endif  // displayModeMediumIconsString
#ifndef displayModeSmallIconsString
#define displayModeSmallIconsString "Small icons"
#endif  // displayModeSmallIconsString
#ifndef displayModeListString
#define displayModeListString "List"
#endif  // displayModeListString
#ifndef displayModeTilesString
#define displayModeTilesString "Tiles"
#endif  // displayModeTilesString
#ifndef displayModeContentString
#define displayModeContentString "Content"
#endif  // displayModeContentString
#ifndef displayModeThumbnailsString
#define displayModeThumbnailsString "Thumbnails"
#endif  // displayModeThumbnailsString
#ifndef displayModeDetailsString
#define displayModeDetailsString "Details"
#endif  // displayModeDetailsString
#ifndef displayModeZoomHelpString
#define displayModeZoomHelpString "Icon size (ctrl + mouse wheel walks every view)"
#endif  // displayModeZoomHelpString
#ifndef displayModeFolderTypeString
#define displayModeFolderTypeString "Folder"
#endif  // displayModeFolderTypeString
#ifdef USE_THUMBNAILS
#ifndef tableHeaderFileThumbnailsString
#define tableHeaderFileThumbnailsString "Thumbnails"
#endif  // tableHeaderFileThumbnailsString
#endif  // USE_THUMBNAILS

///////////////////////////////
// PLACES
///////////////////////////////

#ifdef USE_PLACES_FEATURE
#ifndef defaultPlacePaneWith
#define defaultPlacePaneWith 150.0f
#endif  // defaultPlacePaneWith
#ifndef placesButtonString
#define placesButtonString "Places"
#endif  // placesButtonString
#ifndef placesButtonHelpString
#define placesButtonHelpString "Places"
#endif  // placesButtonHelpString
#ifndef placesBookmarksGroupName
#define placesBookmarksGroupName "Bookmarks"
#endif  // placesBookmarksGroupName
#ifndef PLACES_BOOKMARK_DEFAULT_OPEPEND
#define PLACES_BOOKMARK_DEFAULT_OPEPEND true
#endif  // PLACES_BOOKMARK_DEFAULT_OPEPEND
#ifndef PLACES_DEVICES_DEFAULT_OPEPEND
#define PLACES_DEVICES_DEFAULT_OPEPEND true
#endif  // PLACES_DEVICES_DEFAULT_OPEPEND
#ifndef placesBookmarksDisplayOrder
#define placesBookmarksDisplayOrder 0
#endif  // placesBookmarksDisplayOrder
#ifndef placesDevicesGroupName
#define placesDevicesGroupName "Devices"
#endif  // placesDevicesGroupName
#ifndef placesDevicesDisplayOrder
#define placesDevicesDisplayOrder 10
#endif  // placesDevicesDisplayOrder
#ifndef addPlaceButtonString
#define addPlaceButtonString "+"
#endif  // addPlaceButtonString
#ifndef removePlaceButtonString
#define removePlaceButtonString "-"
#endif  // removePlaceButtonString
#ifndef validatePlaceButtonString
#define validatePlaceButtonString "ok"
#endif  // validatePlaceButtonString
#ifndef editPlaceButtonString
#define editPlaceButtonString "E"
#endif  // editPlaceButtonString
#ifndef PLACES_PANE_DEFAULT_SHOWN
#define PLACES_PANE_DEFAULT_SHOWN false
#endif  // PLACES_PANE_DEFAULT_SHOWN
#ifndef IMGUI_TOGGLE_BUTTON
inline bool inToggleButton(const char* aLabel, bool* apToggled) {
    bool pressed = false;

    if (apToggled && *apToggled) {
        ImVec4 bua = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
        // ImVec4 buh = ImGui::GetStyleColorVec4(ImGuiCol_ButtonHovered);
        // ImVec4 bu = ImGui::GetStyleColorVec4(ImGuiCol_Button);
        ImVec4 te = ImGui::GetStyleColorVec4(ImGuiCol_Text);
        ImGui::PushStyleColor(ImGuiCol_Button, te);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, te);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, te);
        ImGui::PushStyleColor(ImGuiCol_Text, bua);
    }

    pressed = IMGUI_BUTTON(aLabel);

    if (apToggled && *apToggled) {
        ImGui::PopStyleColor(4);  //-V112
    }

    if (apToggled && pressed) *apToggled = !*apToggled;

    return pressed;
}
#define IMGUI_TOGGLE_BUTTON inToggleButton
#endif  // IMGUI_TOGGLE_BUTTON
#endif  // USE_PLACES_FEATURE

class IGFDException : public std::exception {
private:
    char const* m_msg{};

public:
    IGFDException() : std::exception() {
    }
    explicit IGFDException(char const* const aMsg)
        : std::exception(),  // std::exception(msg) is not availaiable on linux it seems... but on windos yes
          m_msg(aMsg) {
    }
    char const* what() const noexcept override {
        return m_msg;
    }
};

#ifndef CUSTOM_FILESYSTEM_INCLUDE
#ifdef USE_STD_FILESYSTEM

static std::filesystem::path stringToPath(const std::string& aStr) {
#ifdef _IGFD_WIN_
    return std::filesystem::path(IGFD::Utils::UTF8Decode(aStr));
#else
    return std::filesystem::path(aStr);
#endif
}

static std::string pathToString(const std::filesystem::path& aPath) {
#ifdef _IGFD_WIN_
    return IGFD::Utils::UTF8Encode(aPath.wstring());
#else
    return aPath.string();
#endif
}

class FileSystemStd : public IGFD::IFileSystem {
public:
    bool isDirectoryCanBeOpened(const std::string& aName) override {
        bool bExists = false;
        if (!aName.empty()) {
            namespace fs  = std::filesystem;
            auto pathName = stringToPath(aName);
            try {
                // interesting, in the case of a protected dir or for any reason the dir cant be opened
                // this func will work but will say nothing more . not like the dirent version
                bExists = fs::is_directory(pathName);
                // test if can be opened, this function can thrown an exception if there is an issue with this dir
                // here, the dir_iter is need else not exception is thrown..
                const auto dir_iter = fs::directory_iterator(pathName);
                (void)dir_iter;  // for avoid unused warnings
            } catch (const std::exception& /*ex*/) {
                // fail so this dir cant be opened
                bExists = false;
            }
        }
        return bExists;  // this is not a directory!
    }
    bool isDirectoryExist(const std::string& aName) override {
        bool bExists = false;
        if (!aName.empty()) {
            namespace fs = std::filesystem;
            try {
                bExists = fs::is_directory(stringToPath(aName));
            } catch (const std::exception& /*ex*/) {
                bExists = false;
            }
        }
        return bExists;
    }
    bool isDirectory(const std::string& aFilePathName) override {
        return isDirectoryExist(aFilePathName);
    }
    bool isFileExist(const std::string& aName) override {
        bool bExists = false;
        if (!aName.empty()) {
            namespace fs = std::filesystem;
            try {
                bExists = fs::is_regular_file(stringToPath(aName));
            } catch (const std::exception& /*ex*/) {
                bExists = false;
            }
        }
        return bExists;
    }
    bool createDirectoryIfNotExist(const std::string& aName) override {
        if (aName.empty()) {
            return false;
        }
        if (isDirectoryExist(aName)) {
            return true;
        }
        bool bExists = false;
#if defined(__EMSCRIPTEN__)
        std::string str = std::string("FS.mkdir('") + aName + "');";
        emscripten_run_script(str.c_str());
        bExists = true;
#else
        namespace fs = std::filesystem;
        try {
            bExists = fs::create_directory(stringToPath(aName));
        } catch (const std::exception& /*ex*/) {
            bExists = false;
        }
#endif  // _IGFD_WIN_
        if (!bExists) {
            IGFD_COUT << "Error creating directory " << aName << std::endl;
        }
        return bExists;
    }

    std::vector<IGFD::PathDisplayedName> getDevicesList() override {
        std::vector<IGFD::PathDisplayedName> res;
#ifdef _IGFD_WIN_
        const DWORD mydevices = 2048;
        char lpBuffer[2048];
#define mini(lhs, rhs) (((lhs) < (rhs)) ? (lhs) : (rhs))
        const DWORD countChars = mini(GetLogicalDriveStringsA(mydevices, lpBuffer), 2047);
#undef mini
        if (countChars > 0U && countChars < 2049U) {
            std::string var = std::string(lpBuffer, (size_t)countChars);
            IGFD::Utils::ReplaceString(var, "\\", "");
            auto arr = IGFD::Utils::SplitStringToVector(var, '\0', false);
            wchar_t szVolumeName[2048];
            IGFD::PathDisplayedName path_name;
            for (auto& entry : arr) {
                path_name.first = entry;
                path_name.second.clear();
                std::wstring wpath = IGFD::Utils::UTF8Decode(entry + "\\");  // the volume info needs the root path "X:\"
                if (GetVolumeInformationW(wpath.c_str(), szVolumeName, 2048, nullptr, nullptr, nullptr, nullptr, 0)) {
                    path_name.second = IGFD::Utils::UTF8Encode(szVolumeName);
                    res.push_back(path_name);
                }
            }
        }
#endif  // _IGFD_WIN_
        return res;
    }

    IGFD::Utils::PathStruct parsePathFileName(const std::string& aPathFileName) override {
        // https://github.com/aiekick/ImGuiFileDialog/issues/54
        namespace fs = std::filesystem;
        IGFD::Utils::PathStruct res;
        if (aPathFileName.empty()) {
            return res;
        }
        auto fsPath = stringToPath(aPathFileName);
        try {
            if (fs::is_directory(fsPath)) {
                res.name = "";
                res.path = pathToString(fsPath);
                res.isOk = true;
            } else {
                // an existing file, or one not created yet (a file to save) : the path string is enough
                res.name = pathToString(fsPath.filename());
                res.path = pathToString(fsPath.parent_path());
                res.isOk = true;
            }
        } catch (const std::exception& ex) {
            IGFD_COUT << "IGFD : " << ex.what() << std::endl;
        }
        return res;
    }

    std::vector<IGFD::FileInfos> scanDirectory(const std::string& aPath) override {
        std::vector<IGFD::FileInfos> res;
        try {
            namespace fs          = std::filesystem;
            auto fspath           = stringToPath(aPath);
            const auto dir_iter   = fs::directory_iterator(fspath);
            IGFD::FileType fstype = IGFD::FileType(IGFD::FileType::ContentType::Directory, fs::is_symlink(fs::status(fspath)));
            {
                IGFD::FileInfos file_two_dot;
                file_two_dot.filePath    = aPath;
                file_two_dot.fileNameExt = "..";
                file_two_dot.fileType    = fstype;
                res.push_back(file_two_dot);
            }
            for (const auto& file : dir_iter) {
                try {
                    IGFD::FileType fileType;
                    if (file.is_symlink()) {
                        fileType.setSymLink(file.is_symlink());
                        fileType.setContent(IGFD::FileType::ContentType::LinkToUnknown);
                    }
                    if (file.is_directory()) {
                        fileType.setContent(IGFD::FileType::ContentType::Directory);
                    }  // directory or symlink to directory
                    else if (file.is_regular_file()) {
                        fileType.setContent(IGFD::FileType::ContentType::File);
                    }
                    if (fileType.isValid()) {
                        auto fileNameExt = pathToString(file.path().filename());
                        {
                            IGFD::FileInfos _file;
                            _file.filePath    = aPath;
                            _file.fileNameExt = fileNameExt;
                            _file.fileType    = fileType;
                            res.push_back(_file);
                        }
                    }
                } catch (const std::exception& ex) {
                    IGFD_COUT << "IGFD : " << ex.what() << std::endl;
                }
            }
        } catch (const std::exception& ex) {
            IGFD_COUT << "IGFD : " << ex.what() << std::endl;
        }
        return res;
    }
    void getFileDateAndSize(const std::string& aFilePathName, const IGFD::FileType& aFileType, std::string& aoDate, size_t& aoSize) override {
        namespace fs = std::filesystem;
        try {
            const auto fpath = stringToPath(aFilePathName);  // an utf8 string, as everywhere else in this file system
            // date
            size_t len{};
            const auto lastWriteTime = fs::last_write_time(fpath);
            const auto sctp          = std::chrono::time_point_cast<std::chrono::system_clock::duration>(  //
                lastWriteTime - fs::file_time_type::clock::now() + std::chrono::system_clock::now());
            const auto cftime        = std::chrono::system_clock::to_time_t(sctp);
            static char timebuf[100];
            std::strftime(timebuf, sizeof(timebuf), DateTimeFormat, std::localtime(&cftime));
            aoDate = timebuf;
            // size
            if (!aFileType.isDir()) {
                aoSize = fs::file_size(fpath);
            }
        } catch (const fs::filesystem_error& ex) {
            aoSize = 0;
            aoDate.clear();
            IGFD_COUT << "IGFD : " << ex.what() << std::endl;
        }
    }

    bool readFileBytes(const std::string& aPathFileName, std::vector<uint8_t>& aoBytes) override {
        aoBytes.clear();
        try {
            std::ifstream stream(stringToPath(aPathFileName), std::ios::binary);
            if (!stream.is_open()) {
                return false;
            }
            aoBytes.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
            return true;
        } catch (const std::exception& ex) {
            aoBytes.clear();
            IGFD_COUT << "IGFD : " << ex.what() << std::endl;
        }
        return false;
    }
};
#define FILE_SYSTEM_OVERRIDE FileSystemStd
#else
class FileSystemDirent : public IGFD::IFileSystem {
public:
    bool isDirectoryCanBeOpened(const std::string& aName) override {
        if (!aName.empty()) {
            DIR* pDir = nullptr;
            // interesting, in the case of a protected dir or for any reason the dir cant be opened
            // this func will fail
            pDir = opendir(aName.c_str());
            if (pDir != nullptr) {
                (void)closedir(pDir);
                return true;
            }
        }
        return false;
    }
    bool isDirectoryExist(const std::string& aName) override {
        bool bExists = false;
        if (!aName.empty()) {
            DIR* pDir = nullptr;
            pDir      = opendir(aName.c_str());
            if (pDir) {
                bExists = true;
                closedir(pDir);
            } else if (ENOENT == errno) {
                /* Directory does not exist. */
                // bExists = false;
            } else {
                /* opendir() failed for some other reason.
                   like if a dir is protected, or not accessable with user right
                */
                bExists = true;
            }
        }
        return bExists;
    }
    bool isFileExist(const std::string& aName) override {
        std::ifstream docFile(aName, std::ios::in);
        if (docFile.is_open()) {
            docFile.close();
            return true;
        }
        return false;
    }
    bool createDirectoryIfNotExist(const std::string& aName) override {
        bool res = false;
        if (!aName.empty()) {
            if (!isDirectoryExist(aName)) {
#ifdef _IGFD_WIN_
                std::wstring wname = IGFD::Utils::UTF8Decode(aName);
                if (CreateDirectoryW(wname.c_str(), nullptr)) {
                    res = true;
                }
#elif defined(__EMSCRIPTEN__)  // _IGFD_WIN_
                std::string str = std::string("FS.mkdir('") + aName + "');";
                emscripten_run_script(str.c_str());
                res = true;
#elif defined(_IGFD_UNIX_)
                char buffer[PATH_MAX] = {};
                snprintf(buffer, PATH_MAX, "mkdir -p \"%s\"", aName.c_str());
                const int dir_err = std::system(buffer);
                if (dir_err != -1) {
                    res = true;
                }
#endif  // _IGFD_WIN_
                if (!res) {
                    IGFD_COUT << "Error creating directory " << aName << std::endl;
                }
            }
        }

        return res;
    }

    std::vector<IGFD::PathDisplayedName> getDevicesList() override {
        std::vector<IGFD::PathDisplayedName> res;
#ifdef _IGFD_WIN_
        const DWORD mydevices = 2048;
        char lpBuffer[2048];
#define mini(lhs, rhs) (((lhs) < (rhs)) ? (lhs) : (rhs))
        const DWORD countChars = mini(GetLogicalDriveStringsA(mydevices, lpBuffer), 2047);
#undef mini
        if (countChars > 0U && countChars < 2049U) {
            std::string var = std::string(lpBuffer, (size_t)countChars);
            IGFD::Utils::ReplaceString(var, "\\", "");
            auto arr = IGFD::Utils::SplitStringToVector(var, '\0', false);
            wchar_t szVolumeName[2048];
            IGFD::PathDisplayedName path_name;
            for (auto& entry : arr) {
                path_name.first = entry;
                path_name.second.clear();
                std::wstring wpath = IGFD::Utils::UTF8Decode(entry + "\\");  // the volume info needs the root path "X:\"
                if (GetVolumeInformationW(wpath.c_str(), szVolumeName, 2048, nullptr, nullptr, nullptr, nullptr, 0)) {
                    path_name.second = IGFD::Utils::UTF8Encode(szVolumeName);
                    res.push_back(path_name);
                }
            }
        }
#endif  // _IGFD_WIN_
        return res;
    }

    IGFD::Utils::PathStruct parsePathFileName(const std::string& aPathFileName) override {
        IGFD::Utils::PathStruct res;
        if (!aPathFileName.empty()) {
            std::string pfn = aPathFileName;
            std::string separator(1u, PATH_SEP);
            IGFD::Utils::ReplaceString(pfn, "\\", separator);
            IGFD::Utils::ReplaceString(pfn, "/", separator);
            size_t lastSlash = pfn.find_last_of(separator);
            if (lastSlash != std::string::npos) {
                res.name = pfn.substr(lastSlash + 1);
                res.path = pfn.substr(0, lastSlash);
                res.isOk = true;
            }
            size_t lastPoint = pfn.find_last_of('.');
            if (lastPoint != std::string::npos) {
                if (!res.isOk) {
                    res.name = pfn;
                    res.isOk = true;
                }
                res.ext = pfn.substr(lastPoint + 1);
                IGFD::Utils::ReplaceString(res.name, "." + res.ext, "");
            }
            if (!res.isOk) {
                res.name = std::move(pfn);
                res.isOk = true;
            }
        }
        return res;
    }

    std::vector<IGFD::FileInfos> scanDirectory(const std::string& aPath) override {
        std::vector<IGFD::FileInfos> res;
        struct dirent** files = nullptr;
        size_t countEntries              = scandir(aPath.c_str(), &files, nullptr,                         //
                                        [](const struct dirent** lhs, const struct dirent** rhs) {  //
                               return strcoll((*lhs)->d_name, (*rhs)->d_name);
                           });
        if (countEntries && files) {
            for (size_t idx = 0; idx < countEntries; ++idx) {
                struct dirent* ent = files[idx];
                IGFD::FileType fileType;
                switch (ent->d_type) {
                    case DT_DIR: fileType.setContent(IGFD::FileType::ContentType::Directory); break;
                    case DT_REG: fileType.setContent(IGFD::FileType::ContentType::File); break;
#if defined(_IGFD_UNIX_) || (DT_LNK != DT_UNKNOWN)
                    case DT_LNK:
#endif
                    case DT_UNKNOWN: {
                        struct stat sb = {};
#ifdef _IGFD_WIN_
                        const auto wfpn = IGFD::Utils::UTF8Decode(aPath + ent->d_name);
                        if (!_wstati64(wfpn.c_str(), &sb)) {
#else
                        const auto fpn = aPath + IGFD::Utils::GetPathSeparator() + ent->d_name;
                        if (!stat(fpn.c_str(), &sb)) {
#endif
                            if (sb.st_mode & S_IFLNK) {
                                fileType.setSymLink(true);
                                // by default if we can't figure out the target type.
                                fileType.setContent(IGFD::FileType::ContentType::LinkToUnknown);
                            }
                            if (sb.st_mode & S_IFREG) {
                                fileType.setContent(IGFD::FileType::ContentType::File);
                                break;
                            } else if (sb.st_mode & S_IFDIR) {
                                fileType.setContent(IGFD::FileType::ContentType::Directory);
                                break;
                            }
                        }
                        break;
                    }
                    default: break;  // leave it invalid (devices, etc.)
                }
                if (fileType.isValid()) {
                    IGFD::FileInfos _file;
                    _file.filePath    = aPath;
                    _file.fileNameExt = ent->d_name;
                    _file.fileType    = fileType;
                    res.push_back(_file);
                }
            }
            for (size_t idx = 0; idx < countEntries; ++idx) {
                free(files[idx]);
            }
            free(files);
        }
        return res;
    }
    bool isDirectory(const std::string& aFilePathName) override {
        DIR* pDir = opendir(aFilePathName.c_str());
        if (pDir) {
            (void)closedir(pDir);
            return true;
        }
        return false;
    }
    void getFileDateAndSize(const std::string& aFilePathName, const IGFD::FileType& aFileType, std::string& aoDate, size_t& aoSize) override {
        struct stat statInfos{};
        int32_t result{};
#ifdef _IGFD_WIN_
        std::wstring wfpn = IGFD::Utils::UTF8Decode(aFilePathName);
        result            = _wstati64(wfpn.c_str(), &statInfos);
#else
        result = stat(aFilePathName.c_str(), &statInfos);
#endif
        static char timebuf[100];
        if (!result) {
            // date
            size_t len = 0;
#ifdef _MSC_VER
            struct tm _tm;
            errno_t err = localtime_s(&_tm, &statInfos.st_mtime);
            if (!err) len = strftime(timebuf, 99, DateTimeFormat, &_tm);
#else   // _MSC_VER
            struct tm* _tm = localtime(&statInfos.st_mtime);
            if (_tm) len = strftime(timebuf, 99, DateTimeFormat, _tm);
#endif  // _MSC_VER
            if (len) {
                aoDate = std::string(timebuf, len);
            }
            // size
            if (!aFileType.isDir()) {
                aoSize = (size_t)statInfos.st_size;
            }
        }
    }

    bool readFileBytes(const std::string& aPathFileName, std::vector<uint8_t>& aoBytes) override {
        aoBytes.clear();
#ifdef _IGFD_WIN_
        FILE* filePtr = _wfopen(IGFD::Utils::UTF8Decode(aPathFileName).c_str(), L"rb");  // the utf8 path, as a wide one
#else
        FILE* filePtr = fopen(aPathFileName.c_str(), "rb");
#endif
        if (filePtr == nullptr) {
            return false;
        }
        uint8_t buffer[4096];
        size_t count = 0U;
        while ((count = fread(buffer, 1U, sizeof(buffer), filePtr)) > 0U) {
            aoBytes.insert(aoBytes.end(), buffer, buffer + count);
        }
        const bool readOk = (ferror(filePtr) == 0);
        fclose(filePtr);
        if (!readOk) {
            aoBytes.clear();
        }
        return readOk;
    }
};
#define FILE_SYSTEM_OVERRIDE FileSystemDirent
#endif  // USE_STD_FILESYSTEM
#else
#include CUSTOM_FILESYSTEM_INCLUDE
#endif  // USE_CUSTOM_FILESYSTEM

#ifdef IGFD_USE_GPU_TEXTURES
#ifdef CUSTOM_GPU_PROVIDER_INCLUDE
// the file of the app defining its IGpuProvider and GPU_PROVIDER_OVERRIDE (ex : #define GPU_PROVIDER_OVERRIDE OpenGLGpuProvider)
#include CUSTOM_GPU_PROVIDER_INCLUDE
#endif  // CUSTOM_GPU_PROVIDER_INCLUDE
#endif  // IGFD_USE_GPU_TEXTURES

#ifdef USE_SYSTEM_ICONS
#ifdef CUSTOM_SYSTEM_ICON_PROVIDER_INCLUDE
// the file of the app defining its ISystemIconProvider and SYSTEM_ICON_PROVIDER_OVERRIDE
#include CUSTOM_SYSTEM_ICON_PROVIDER_INCLUDE
#elif defined(_WIN32)
#define SYSTEM_ICON_PROVIDER_OVERRIDE IGFD::SystemIconProviderWin
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)
#define SYSTEM_ICON_PROVIDER_OVERRIDE IGFD::SystemIconProviderLinux
#endif  // CUSTOM_SYSTEM_ICON_PROVIDER_INCLUDE
#endif  // USE_SYSTEM_ICONS

#ifdef IGFD_USE_GPU_TEXTURES
// the size of an image scaled into a square of aSide px, its ratio kept
static ImVec2 fitInSquare(int aImageWidth, int aImageHeight, float aSide) {
    const float scale = aSide / static_cast<float>(ImMax(aImageWidth, aImageHeight));
    return ImVec2(static_cast<float>(aImageWidth) * scale, static_cast<float>(aImageHeight) * scale);
}
#endif  // IGFD_USE_GPU_TEXTURES

// https://github.com/ocornut/imgui/issues/1720
bool IGFD::Utils::ImSplitter(bool aSplitVertically, float aThickness, float* apSize1, float* apSize2, float aMinSize1, float aMinSize2, float aSplitterLongAxisSize) {
    auto* window = ImGui::GetCurrentWindow();
    ImGuiID id   = window->GetID("##Splitter");
    ImRect bb;
    bb.Min = window->DC.CursorPos + (aSplitVertically ? ImVec2(*apSize1, 0.0f) : ImVec2(0.0f, *apSize1));
    bb.Max = bb.Min + ImGui::CalcItemSize(aSplitVertically ? ImVec2(aThickness, aSplitterLongAxisSize) : ImVec2(aSplitterLongAxisSize, aThickness), 0.0f, 0.0f);
    return ImGui::SplitterBehavior(bb, id, aSplitVertically ? ImGuiAxis_X : ImGuiAxis_Y, apSize1, apSize2, aMinSize1, aMinSize2, 1.0f, 0.0, ImGui::GetColorU32(ImGuiCol_FrameBg));
}

// Convert a wide Unicode string to an UTF8 string
std::string IGFD::Utils::UTF8Encode(const std::wstring& aWstr) {
    std::string res;
#ifdef _IGFD_WIN_
    if (!aWstr.empty()) {
        int size_needed = WideCharToMultiByte(CP_UTF8, 0, &aWstr[0], (int)aWstr.size(), nullptr, 0, nullptr, nullptr);
        if (size_needed) {
            res = std::string(size_needed, 0);
            WideCharToMultiByte(CP_UTF8, 0, &aWstr[0], (int)aWstr.size(), &res[0], size_needed, nullptr, nullptr);
        }
    }
#else
    // Suppress warnings from the compiler.
    (void)aWstr;
#endif  // _IGFD_WIN_
    return res;
}

// Convert an UTF8 string to a wide Unicode String
std::wstring IGFD::Utils::UTF8Decode(const std::string& aStr) {
    std::wstring res;
#ifdef _IGFD_WIN_
    if (!aStr.empty()) {
        int size_needed = MultiByteToWideChar(CP_UTF8, 0, &aStr[0], (int)aStr.size(), nullptr, 0);
        if (size_needed) {
            res = std::wstring(size_needed, 0);
            MultiByteToWideChar(CP_UTF8, 0, &aStr[0], (int)aStr.size(), &res[0], size_needed);
        }
    }
#else
    // Suppress warnings from the compiler.
    (void)aStr;
#endif  // _IGFD_WIN_
    return res;
}

bool IGFD::Utils::ReplaceString(std::string& aoStr, const ::std::string& aOldStr, const ::std::string& aNewStr, const size_t& aMaxRecursion) {
    if (!aoStr.empty() && aOldStr != aNewStr) {
        bool res             = false;
        size_t pos           = 0;
        bool found           = false;
        size_t max_recursion = aMaxRecursion;
        do {
            pos = aoStr.find(aOldStr, pos);
            if (pos != std::string::npos) {
                found = res = true;
                aoStr.replace(pos, aOldStr.length(), aNewStr);
                pos += aNewStr.length();
            } else if (found && max_recursion > 0) {  // recursion loop
                found = false;
                pos   = 0;
                --max_recursion;
            }
        } while (pos != std::string::npos);
        return res;
    }
    return false;
}

std::vector<std::string> IGFD::Utils::SplitStringToVector(const std::string& aText, const std::string& aDelimiterPattern, const bool aPushEmpty) {
    std::vector<std::string> arr;
    if (!aText.empty()) {
        size_t start = 0;
        size_t end   = aText.find(aDelimiterPattern, start);
        while (end != std::string::npos) {
            auto token = aText.substr(start, end - start);
            if (!token.empty() || (token.empty() && aPushEmpty)) {  //-V728
                arr.push_back(token);
            }
            start = end + aDelimiterPattern.size();
            end   = aText.find(aDelimiterPattern, start);
        }
        auto token = aText.substr(start);
        if (!token.empty() || (token.empty() && aPushEmpty)) {  //-V728
            arr.push_back(token);
        }
    }
    return arr;
}

std::vector<std::string> IGFD::Utils::SplitStringToVector(const std::string& aText, const char& aDelimiter, const bool aPushEmpty) {
    std::vector<std::string> arr;
    if (!aText.empty()) {
        size_t start = 0;
        size_t end   = aText.find(aDelimiter, start);
        while (end != std::string::npos) {
            auto token = aText.substr(start, end - start);
            if (!token.empty() || (token.empty() && aPushEmpty)) {  //-V728
                arr.push_back(token);
            }
            start = end + 1;
            end   = aText.find(aDelimiter, start);
        }
        auto token = aText.substr(start);
        if (!token.empty() || (token.empty() && aPushEmpty)) {  //-V728
            arr.push_back(token);
        }
    }
    return arr;
}

void IGFD::Utils::AppendToBuffer(char* aBuffer, size_t aBufferLen, const std::string& aStr) {
    std::string st = aStr;
    size_t len     = aBufferLen - 1u;
    size_t slen    = strlen(aBuffer);

    if (!st.empty() && st != "\n") {
        IGFD::Utils::ReplaceString(st, "\n", "");
        IGFD::Utils::ReplaceString(st, "\r", "");
    }
    aBuffer[slen]   = '\0';
    std::string str = std::string(aBuffer);
    // if (!str.empty()) str += "\n";
    str += aStr;
    if (len > str.size()) {
        len = str.size();
    }
#ifdef _MSC_VER
    strncpy_s(aBuffer, aBufferLen, str.c_str(), len);
#else   // _MSC_VER
    strncpy(aBuffer, str.c_str(), len);
#endif  // _MSC_VER
    aBuffer[len] = '\0';
}

void IGFD::Utils::ResetBuffer(char* aBuffer) {
    aBuffer[0] = '\0';
}

void IGFD::Utils::SetBuffer(char* aBuffer, size_t aBufferLen, const std::string& aStr) {
    ResetBuffer(aBuffer);
    AppendToBuffer(aBuffer, aBufferLen, aStr);
}

std::string IGFD::Utils::LowerCaseString(const std::string& aString) {
    auto str = aString;

    // convert to lower case
    for (char& character : str) {
        character = (char)std::tolower(character);
    }

    return str;
}

size_t IGFD::Utils::GetCharCountInString(const std::string& aString, const char& aChar) {
    size_t res = 0U;
    for (const auto& character : aString) {
        if (character == aChar) {
            ++res;
        }
    }
    return res;
}

size_t IGFD::Utils::GetLastCharPosWithMinCharCount(const std::string& aString, const char& aChar, const size_t& aMinCharCount) {
    if (aMinCharCount) {
        size_t last_dot_pos = aString.size() + 1U;
        size_t count_dots   = aMinCharCount;
        while (count_dots > 0U && last_dot_pos > 0U && last_dot_pos != std::string::npos) {
            auto new_dot = aString.rfind(aChar, last_dot_pos - 1U);
            if (new_dot != std::string::npos) {
                last_dot_pos = new_dot;
                --count_dots;
            } else {
                break;
            }
        }
        return last_dot_pos;
    }
    return std::string::npos;
}

std::string IGFD::Utils::GetPathSeparator() {
    return std::string(1U, PATH_SEP);
}

std::string IGFD::Utils::RoundNumber(double aValue, int aDecimals) {
    std::stringstream tmp;
    tmp << std::setprecision(aDecimals) << std::fixed << aValue;
    return tmp.str();
}

std::pair<std::string, std::string> IGFD::Utils::FormatFileSize(size_t aByteSize) {
    if (aByteSize != 0) {
        static auto lo = 1024.0;
        static auto ko = 1024.0 * 1024.0;
        static auto mo = 1024.0 * 1024.0 * 1024.0;
        const auto byteSize   = static_cast<double>(aByteSize);
        if (byteSize < lo) {
            return {RoundNumber(byteSize, 0), fileSizeBytes};  // octet
        } else if (byteSize < ko) {
            return {RoundNumber(byteSize / lo, 2), fileSizeKiloBytes};  // ko
        } else if (byteSize < mo) {
            return {RoundNumber(byteSize / ko, 2), fileSizeMegaBytes};  // Mo
        } else {
            return {RoundNumber(byteSize / mo, 2), fileSizeGigaBytes};  // Go
        }
    }
    return {"0", fileSizeBytes};
}

bool IGFD::Utils::m_extractNumFromStringAtPos(const std::string& aStr, size_t& aoPos, std::string& aoDigits) {
    // a number is a complete run of digits : no sign, no decimal point, no exponent
    if ((aoPos >= aStr.size()) || !std::isdigit(static_cast<unsigned char>(aStr[aoPos]))) {
        return false;  // the position does not move when there is no number
    }
    size_t end = aoPos;
    while ((end < aStr.size()) && std::isdigit(static_cast<unsigned char>(aStr[end]))) {
        ++end;
    }
    size_t first = aoPos;
    while ((first + 1U < end) && (aStr[first] == '0')) {
        ++first;  // the leading zeros do not count in the value, a lone zero stays
    }
    aoDigits = aStr.substr(first, end - first);
    aoPos    = end;
    return true;
}

bool IGFD::Utils::NaturalCompare(const std::string& aA, const std::string& aB, bool aInsensitiveCase, bool aDescending) {
    // the complete numbers are compared by value, every other char as a char ; so "1.9" < "1.10"
    // the result is -1 when aA goes before aB in ascending order, 1 after, 0 equal
    int32_t result = 0;
    size_t posA    = 0U;
    size_t posB    = 0U;
    std::string digitsA;
    std::string digitsB;
    while ((result == 0) && (posA < aA.size()) && (posB < aB.size())) {
        const auto isNumA = std::isdigit(static_cast<unsigned char>(aA[posA])) != 0;
        const auto isNumB = std::isdigit(static_cast<unsigned char>(aB[posB])) != 0;
        if (isNumA && isNumB) {
            m_extractNumFromStringAtPos(aA, posA, digitsA);
            m_extractNumFromStringAtPos(aB, posB, digitsB);
            // without leading zeros, the longer run is the greater number, else the digits decide
            if (digitsA.size() != digitsB.size()) {
                result = (digitsA.size() < digitsB.size()) ? -1 : 1;
            } else if (digitsA != digitsB) {
                result = (digitsA < digitsB) ? -1 : 1;
            }
        } else {
            const auto charA = aInsensitiveCase ? std::tolower(static_cast<unsigned char>(aA[posA])) : static_cast<unsigned char>(aA[posA]);
            const auto charB = aInsensitiveCase ? std::tolower(static_cast<unsigned char>(aB[posB])) : static_cast<unsigned char>(aB[posB]);
            if (charA != charB) {
                result = (charA < charB) ? -1 : 1;
            }
            ++posA;
            ++posB;
        }
    }
    if (result == 0) {
        // a name that is the start of the other one comes first
        const auto restA = aA.size() - posA;
        const auto restB = aB.size() - posB;
        if (restA != restB) {
            result = (restA < restB) ? -1 : 1;
        }
    }
    if ((result == 0) && (aA != aB)) {
        // same values written otherwise ("1.05" and "1.5") : the raw names decide, the order stays total
        result = (aA < aB) ? -1 : 1;
    }
    return aDescending ? (result > 0) : (result < 0);
}

IGFD::FileStyle::FileStyle() : color(0, 0, 0, 0) {
}

IGFD::FileStyle::FileStyle(const FileStyle& aStyle) {
    color = aStyle.color;
    icon  = aStyle.icon;
    font  = aStyle.font;
    flags = aStyle.flags;
}

IGFD::FileStyle::FileStyle(const ImVec4& aColor, const std::string& aIcon, ImFont* apFont) : color(aColor), icon(aIcon), font(apFont) {
}

void IGFD::SearchManager::clear() {
    searchTag.clear();
    IGFD::Utils::ResetBuffer(searchBuffer);
}

void IGFD::SearchManager::drawSearchBar(FileDialogInternal& aoFileDialogInternal) {
    // search field
    if (IMGUI_BUTTON(resetButtonString "##BtnImGuiFileDialogSearchField")) {
        clear();
        aoFileDialogInternal.fileManager.applyFilteringOnFileList(aoFileDialogInternal);
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(buttonResetSearchString);
    ImGui::SameLine();
    ImGui::Text(searchString);
    ImGui::SameLine();
    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x);
    bool edited = ImGui::InputText("##InputImGuiFileDialogSearchField", searchBuffer, MAX_FILE_DIALOG_NAME_BUFFER);
    if (ImGui::GetItemID() == ImGui::GetActiveID()) searchInputIsActive = true;
    ImGui::PopItemWidth();
    if (edited) {
        searchTag = searchBuffer;
        aoFileDialogInternal.fileManager.applyFilteringOnFileList(aoFileDialogInternal);
    }
}

void IGFD::FilterInfos::setCollectionTitle(const std::string& aTitle) {
    title = aTitle;
}

void IGFD::FilterInfos::addFilter(const std::string& aFilter, const bool aIsRegex) {
    setCollectionTitle(aFilter);
    addCollectionFilter(aFilter, aIsRegex);
}

void IGFD::FilterInfos::addCollectionFilter(const std::string& aFilter, const bool aIsRegex) {
    if (!aIsRegex) {
        auto _count_dots = Utils::GetCharCountInString(aFilter, '.');
        if (_count_dots > IGFD::FilterInfos::countDots) {
            IGFD::FilterInfos::countDots = _count_dots;
        }
        if (aFilter.find('*') != std::string::npos) {
            const auto& regex_string = TransformAsteriskBasedFilterToRegex(aFilter);
            addCollectionFilter(regex_string, true);
            return;
        }
        filters.tryAdd(aFilter);
        filtersOptimized.tryAdd(Utils::LowerCaseString(aFilter));
    } else {
        try {
            auto rx = std::regex(aFilter);
            filters.tryAdd(aFilter);
            filtersRegex.emplace_back(rx);
        } catch (std::exception& except) {
            const std::string msg = "IGFD : The regex \"" + aFilter + "\" parsing was failed with msg : " + except.what();
            throw IGFDException(msg.c_str());
        }
    }
}

void IGFD::FilterInfos::clear() {
    title.clear();
    filters.clear();
    filtersOptimized.clear();
    filtersRegex.clear();
}

bool IGFD::FilterInfos::empty() const {
    return filters.empty() || filters.begin()->empty();
}

const std::string& IGFD::FilterInfos::getFirstFilter() const {
    if (!filters.empty()) {
        return *filters.begin();
    }
    return m_emptyString;
}

bool IGFD::FilterInfos::exist(const FileInfos& aFileInfos, bool aIsCaseInsensitive) const {
    for (const auto& filter : filters) {
        if (aFileInfos.searchForExt(filter, aIsCaseInsensitive, countDots)) {
            return true;
        }
    }
    return false;
}

bool IGFD::FilterInfos::regexExist(const std::string& aFilter) const {
    for (const auto& regex : filtersRegex) {
        if (std::regex_search(aFilter, regex)) {
            return true;
        }
    }
    return false;
}

std::string IGFD::FilterInfos::TransformAsteriskBasedFilterToRegex(const std::string& aFilter) {
    std::string res;
    if (!aFilter.empty() && aFilter.find('*') != std::string::npos) {
        res = "((";
        for (const auto& character : aFilter) {
            if (character == '.') {
                res += "[.]";  // [.] => a dot
            } else if (character == '*') {
                res += ".*";  // .* => any char zero or many
            } else {
                res += character;  // other chars
            }
        }
        res += "$))";  // $ => end fo the string
    }
    return res;
}

const IGFD::FilterInfos& IGFD::FilterManager::getSelectedFilter() const {
    return m_selectedFilter;
}

void IGFD::FilterManager::parseFilters(const char* aFilters) {
    m_parsedFilters.clear();

    if (aFilters) {
        dialogFilters = aFilters;  // file mode
    } else {
        dialogFilters.clear();  // directory mode
    }

    if (!dialogFilters.empty()) {
        /* Rules
        0) a filter must have 2 chars mini and the first must be a .
        1) a regex must be in (( and ))
        2) a , will separate filters except if between a ( and )
        3) name{filter1, filter2} is a spetial form for collection filters
        3.1) the name can be composed of what you want except { and }
        3.2) the filter can be a regex
        4) the filters cannot integrate these chars '(' ')' '{' '}' ' ' except for a regex with respect to rule 1)
        5) the filters cannot integrate a ','
        */

        bool current_filter_found = false;
        bool started              = false;
        bool regex_started        = false;
        bool parenthesis_started  = false;

        std::string word;
        std::string filter_name;

        char last_char = 0;
        for (char character : dialogFilters) {
            if (character == '{') {
                if (regex_started) {
                    word += character;
                } else {
                    started = true;
                    m_parsedFilters.emplace_back();
                    m_parsedFilters.back().setCollectionTitle(filter_name);
                    filter_name.clear();
                    word.clear();
                }
            } else if (character == '}') {
                if (regex_started) {
                    word += character;
                } else {
                    if (started) {
                        if (word.size() > 1U && word[0] == '.') {
                            if (m_parsedFilters.empty()) {
                                m_parsedFilters.emplace_back();
                            }
                            m_parsedFilters.back().addCollectionFilter(word, false);
                        }
                        word.clear();
                        filter_name.clear();
                        started = false;
                    }
                }
            } else if (character == '(') {
                word += character;
                if (last_char == '(') {
                    regex_started = true;
                }
                parenthesis_started = true;
                if (!started) {
                    filter_name += character;
                }
            } else if (character == ')') {
                word += character;
                if (last_char == ')') {
                    if (regex_started) {
                        if (started) {
                            m_parsedFilters.back().addCollectionFilter(word, true);
                        } else {
                            m_parsedFilters.emplace_back();
                            m_parsedFilters.back().addFilter(word, true);
                        }
                        word.clear();
                        filter_name.clear();
                        regex_started = false;
                    } else {
                        if (!started) {
                            if (!m_parsedFilters.empty()) {
                                m_parsedFilters.erase(m_parsedFilters.begin() + m_parsedFilters.size() - 1U);
                            } else {
                                m_parsedFilters.clear();
                            }
                        }
                        word.clear();
                        filter_name.clear();
                    }
                }
                parenthesis_started = false;
                if (!started) {
                    filter_name += character;
                }
            } else if (character == '.') {
                word += character;
                if (!started) {
                    filter_name += character;
                }
            } else if (character == ',') {
                if (regex_started) {
                    word += character;
                } else {
                    if (started) {
                        if (word.size() > 1U && word[0] == '.') {
                            m_parsedFilters.back().addCollectionFilter(word, false);
                            word.clear();
                            filter_name.clear();
                        }
                    } else {
                        if (word.size() > 1U && word[0] == '.') {
                            m_parsedFilters.emplace_back();
                            m_parsedFilters.back().addFilter(word, false);
                            word.clear();
                            filter_name.clear();
                        }
                        if (parenthesis_started) {
                            filter_name += character;
                        }
                    }
                }
            } else {
                if (character != ' ') {
                    word += character;
                }
                if (!started) {
                    filter_name += character;
                }
            }
            last_char = character;
        }

        if (started) {
            if (!m_parsedFilters.empty()) {
                m_parsedFilters.erase(m_parsedFilters.begin() + m_parsedFilters.size() - 1U);
            } else {
                m_parsedFilters.clear();
            }
        } else if (word.size() > 1U && word[0] == '.') {
            m_parsedFilters.emplace_back();
            m_parsedFilters.back().addFilter(word, false);
            word.clear();
        }

        for (const auto& it : m_parsedFilters) {
            if (it.title == m_selectedFilter.title) {
                m_selectedFilter     = it;
                current_filter_found = true;
                break;
            }
        }

        if (!current_filter_found) {
            if (!m_parsedFilters.empty()) {
                m_selectedFilter = *m_parsedFilters.begin();
            }
        }
    }
}

void IGFD::FilterManager::setSelectedFilterWithExt(const std::string& aFilter) {
    if (!m_parsedFilters.empty()) {
        if (!aFilter.empty()) {
            for (const auto& infos : m_parsedFilters) {
                for (const auto& filter : infos.filters) {
                    if (aFilter == filter) {
                        m_selectedFilter = infos;
                    }
                }
            }
        }

        if (m_selectedFilter.empty()) {
            m_selectedFilter = *m_parsedFilters.begin();
        }
    }
}

void IGFD::FilterManager::setSelectedFilterCoveringFile(const std::string& aFileNameExt, bool aIsCaseInsensitive) {
    if (!m_parsedFilters.empty()) {
        if (!aFileNameExt.empty()) {
            // the same test as the file list filtering : plain extensions, collections, multi levels, regex
            for (const auto& infos : m_parsedFilters) {
                auto fileInfosPtr                   = FileInfos::Create();
                fileInfosPtr->fileNameExt          = aFileNameExt;
                fileInfosPtr->fileNameExtOptimized = Utils::LowerCaseString(aFileNameExt);
                fileInfosPtr->fileType             = FileType(FileType::ContentType::File, false);
                fileInfosPtr->finalizeFileTypeParsing(infos.countDots);
                if (infos.exist(*fileInfosPtr, aIsCaseInsensitive) || infos.regexExist(aFileNameExt)) {
                    m_selectedFilter = infos;
                    return;
                }
            }
        }

        if (m_selectedFilter.empty()) {
            m_selectedFilter = *m_parsedFilters.begin();
        }
    }
}

bool IGFD::FilterManager::setSelectedFilterAt(int32_t aFilterIdx) {
    if ((aFilterIdx >= 0) && (static_cast<size_t>(aFilterIdx) < m_parsedFilters.size())) {
        m_selectedFilter = m_parsedFilters.at(static_cast<size_t>(aFilterIdx));
        return true;
    }
    return false;
}

void IGFD::FilterManager::setFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const FileStyle& aInfos) {
    std::string _criteria                  = (aCriteria != nullptr) ? std::string(aCriteria) : "";
    m_filesStyle[aFlags][_criteria]        = std::make_shared<FileStyle>(aInfos);
    m_filesStyle[aFlags][_criteria]->flags = aFlags;
}

// will be called internally
// will not been exposed to IGFD API
bool IGFD::FilterManager::fillFileStyle(std::shared_ptr<FileInfos> apFileInfos) const {
    // todo : better system to found regarding what style to priorize regarding other
    // maybe with a lambda fucntion for let the user use his style
    // according to his use case
    if (apFileInfos.use_count() && !m_filesStyle.empty()) {
        for (const auto& _flag : m_filesStyle) {
            for (const auto& _file : _flag.second) {
                if ((_flag.first & IGFD_FileStyleByTypeDir && _flag.first & IGFD_FileStyleByTypeLink && apFileInfos->fileType.isDir() && apFileInfos->fileType.isSymLink()) ||
                    (_flag.first & IGFD_FileStyleByTypeFile && _flag.first & IGFD_FileStyleByTypeLink && apFileInfos->fileType.isFile() && apFileInfos->fileType.isSymLink()) ||
                    (_flag.first & IGFD_FileStyleByTypeLink && apFileInfos->fileType.isSymLink()) || (_flag.first & IGFD_FileStyleByTypeDir && apFileInfos->fileType.isDir()) ||
                    (_flag.first & IGFD_FileStyleByTypeFile && apFileInfos->fileType.isFile())) {
                    if (_file.first.empty()) {  // for all links
                        apFileInfos->fileStyle = _file.second;
                    } else if (_file.first.find("((") != std::string::npos && std::regex_search(apFileInfos->fileNameExt,
                                                                                                std::regex(_file.first))) {  // for links who are equal to style criteria
                        apFileInfos->fileStyle = _file.second;
                    } else if (_file.first == apFileInfos->fileNameExt) {  // for links who are equal to style criteria
                        apFileInfos->fileStyle = _file.second;
                    }
                }

                if (_flag.first & IGFD_FileStyleByExtention) {
                    if (_file.first.find("((") != std::string::npos && std::regex_search(apFileInfos->fileExtLevels[0], std::regex(_file.first))) {
                        apFileInfos->fileStyle = _file.second;
                    } else if (apFileInfos->searchForExt(_file.first, false)) {
                        apFileInfos->fileStyle = _file.second;
                    }
                }

                if (_flag.first & IGFD_FileStyleByFullName) {
                    if (_file.first.find("((") != std::string::npos && std::regex_search(apFileInfos->fileNameExt, std::regex(_file.first))) {
                        apFileInfos->fileStyle = _file.second;
                    } else if (_file.first == apFileInfos->fileNameExt) {
                        apFileInfos->fileStyle = _file.second;
                    }
                }

                if (_flag.first & IGFD_FileStyleByContainedInFullName) {
                    if (_file.first.find("((") != std::string::npos && std::regex_search(apFileInfos->fileNameExt, std::regex(_file.first))) {
                        apFileInfos->fileStyle = _file.second;
                    } else if (apFileInfos->fileNameExt.find(_file.first) != std::string::npos) {
                        apFileInfos->fileStyle = _file.second;
                    }
                }

                for (auto& functor : m_filesStyleFunctors) {
                    if (functor) {
                        FileStyle result;
                        if (functor(*(apFileInfos.get()), result)) {
                            apFileInfos->fileStyle = std::make_shared<FileStyle>(std::move(result));
                        }
                    }
                }

                if (apFileInfos->fileStyle.use_count()) {
                    return true;
                }
            }
        }
    }

    return false;
}

void IGFD::FilterManager::setFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const ImVec4& aColor, const std::string& aIcon, ImFont* apFont) {
    std::string _criteria;
    if (aCriteria) _criteria = std::string(aCriteria);
    m_filesStyle[aFlags][_criteria]        = std::make_shared<FileStyle>(aColor, aIcon, apFont);
    m_filesStyle[aFlags][_criteria]->flags = aFlags;
}

void IGFD::FilterManager::setFileStyle(FileStyle::FileStyleFunctor aFunctor) {
    if (aFunctor) {
        m_filesStyleFunctors.push_back(aFunctor);
    }
}

// todo : refactor this fucking function
bool IGFD::FilterManager::getFileStyle(const IGFD_FileStyleFlags& aFlags, const std::string& aCriteria, ImVec4* aoColor, std::string* aoIcon, ImFont** aoFont) {
    if (aoColor) {
        if (!m_filesStyle.empty()) {
            if (m_filesStyle.find(aFlags) != m_filesStyle.end()) {  // found
                if (aFlags & IGFD_FileStyleByContainedInFullName) {
                    // search for aCriteria who are containing the criteria
                    for (const auto& _file : m_filesStyle.at(aFlags)) {
                        if (aCriteria.find(_file.first) != std::string::npos) {
                            if (_file.second.use_count()) {
                                *aoColor = _file.second->color;
                                if (aoIcon) *aoIcon = _file.second->icon;
                                if (aoFont) *aoFont = _file.second->font;
                                return true;
                            }
                        }
                    }
                } else {
                    if (m_filesStyle.at(aFlags).find(aCriteria) != m_filesStyle.at(aFlags).end()) {  // found
                        *aoColor = m_filesStyle[aFlags][aCriteria]->color;
                        if (aoIcon) *aoIcon = m_filesStyle[aFlags][aCriteria]->icon;
                        if (aoFont) *aoFont = m_filesStyle[aFlags][aCriteria]->font;
                        return true;
                    }
                }
            } else {
                // search for flag composition
                for (const auto& _flag : m_filesStyle) {
                    if (_flag.first & aFlags) {
                        if (_flag.first & IGFD_FileStyleByContainedInFullName) {
                            // search for aCriteria who are containing the criteria
                            for (const auto& _file : m_filesStyle.at(_flag.first)) {
                                if (aCriteria.find(_file.first) != std::string::npos) {
                                    if (_file.second.use_count()) {
                                        *aoColor = _file.second->color;
                                        if (aoIcon) *aoIcon = _file.second->icon;
                                        if (aoFont) *aoFont = _file.second->font;
                                        return true;
                                    }
                                }
                            }
                        } else {
                            if (m_filesStyle.at(_flag.first).find(aCriteria) != m_filesStyle.at(_flag.first).end()) {  // found
                                *aoColor = m_filesStyle[_flag.first][aCriteria]->color;
                                if (aoIcon) *aoIcon = m_filesStyle[_flag.first][aCriteria]->icon;
                                if (aoFont) *aoFont = m_filesStyle[_flag.first][aCriteria]->font;
                                return true;
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}

void IGFD::FilterManager::clearFilesStyle() {
    m_filesStyle.clear();
}

bool IGFD::FilterManager::isCoveredByFilters(const FileInfos& aFileInfos, bool aIsCaseInsensitive) const {
    if (!dialogFilters.empty() && !m_selectedFilter.empty()) {
        return (m_selectedFilter.exist(aFileInfos, aIsCaseInsensitive) || m_selectedFilter.regexExist(aFileInfos.fileNameExt));
    }

    return false;
}

float IGFD::FilterManager::getFilterComboBoxWidth() const {
#if FILTER_COMBO_AUTO_SIZE
    const auto& combo_width = ImGui::CalcTextSize(m_selectedFilter.title.c_str()).x + ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x;
    return ImMax(combo_width, FILTER_COMBO_MIN_WIDTH);
#else
    return FILTER_COMBO_MIN_WIDTH;
#endif
}

bool IGFD::FilterManager::drawFilterComboBox(FileDialogInternal& aoFileDialogInternal) {
    if (!dialogFilters.empty()) {
        ImGui::SameLine();
        bool needToApllyNewFilter = false;
        ImGui::PushItemWidth(getFilterComboBoxWidth());
        if (IMGUI_BEGIN_COMBO("##Filters", m_selectedFilter.title.c_str(), ImGuiComboFlags_None)) {
            intptr_t idx = 0;
            for (const auto& filter : m_parsedFilters) {
                const bool item_selected = (filter.title == m_selectedFilter.title);
                ImGui::PushID((void*)(intptr_t)idx++);
                if (ImGui::Selectable(filter.title.c_str(), item_selected)) {
                    m_selectedFilter     = filter;
                    needToApllyNewFilter = true;
                }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        ImGui::PopItemWidth();
        if (needToApllyNewFilter) {
            aoFileDialogInternal.fileManager.openCurrentPath(aoFileDialogInternal);
        }
        return needToApllyNewFilter;
    }
    return false;
}

std::string IGFD::FilterManager::replaceExtentionWithCurrentFilterIfNeeded(const std::string& aFileName, IGFD_ResultMode aFlag) const {
    auto result = aFileName;
    if (!result.empty()) {
        const auto& current_filter = m_selectedFilter.getFirstFilter();
        if (!current_filter.empty()) {
            Utils::ReplaceString(result, "..", ".");

            // is a regex => no change
            if (current_filter.find("((") != std::string::npos) {
                return result;
            }

            // contain .* => no change
            if (current_filter.find(".*") != std::string::npos) {
                return result;
            }

            switch (aFlag) {
                case IGFD_ResultMode_KeepInputFile: {
                    return aFileName;
                }
                case IGFD_ResultMode_OverwriteFileExt: {
                    const auto& count_dots = Utils::GetCharCountInString(aFileName, '.');
                    const auto& min_dots   = ImMin<size_t>(count_dots, m_selectedFilter.countDots);
                    const auto& lp         = Utils::GetLastCharPosWithMinCharCount(aFileName, '.', min_dots);
                    if (lp != std::string::npos) {  // there is a user extention
                        const auto& file_name_without_user_ext = aFileName.substr(0, lp);
                        result                                 = file_name_without_user_ext + current_filter;
                    } else {  // add extention
                        result = aFileName + current_filter;
                    }
                    break;
                }
                case IGFD_ResultMode_AddIfNoFileExt: {
                    const auto& count_dots = Utils::GetCharCountInString(aFileName, '.');
                    const auto& min_dots   = ImMin<size_t>(count_dots, m_selectedFilter.countDots);
                    const auto& lp         = Utils::GetLastCharPosWithMinCharCount(aFileName, '.', min_dots);
                    if (lp == std::string::npos ||        // there is no user extention
                        lp == (aFileName.size() - 1U)) {  // or this pos is also the last char => considered like no user extention
                        const auto& file_name_without_user_ext = aFileName.substr(0, lp);
                        result                                 = file_name_without_user_ext + current_filter;
                    }
                    break;
                }
                default: break;
            }

            Utils::ReplaceString(result, "..", ".");
        }
    }
    return result;
}

void IGFD::FilterManager::setDefaultFilterIfNotDefined() {
    if (m_selectedFilter.empty() &&                   // no filter selected
        !m_parsedFilters.empty()) {                   // filter exist
        m_selectedFilter = *m_parsedFilters.begin();  // we take the first filter
    }
}

IGFD::FileType::FileType() = default;
IGFD::FileType::FileType(const ContentType& aContentType, const bool aIsSymlink) : m_content(aContentType), m_symlink(aIsSymlink) {
}
void IGFD::FileType::setContent(const ContentType& aContentType) {
    m_content = aContentType;
}
void IGFD::FileType::setSymLink(const bool aIsSymlink) {
    m_symlink = aIsSymlink;
}
bool IGFD::FileType::isValid() const {
    return m_content != ContentType::Invalid;
}
bool IGFD::FileType::isDir() const {
    return m_content == ContentType::Directory;
}
bool IGFD::FileType::isFile() const {
    return m_content == ContentType::File;
}
bool IGFD::FileType::isLinkToUnknown() const {
    return m_content == ContentType::LinkToUnknown;
}
bool IGFD::FileType::isSymLink() const {
    return m_symlink;
}
// Comparisons only care about the content type, ignoring whether it's a symlink or not.
bool IGFD::FileType::operator==(const FileType& rhs) const {
    return m_content == rhs.m_content;
}
bool IGFD::FileType::operator!=(const FileType& rhs) const {
    return m_content != rhs.m_content;
}
bool IGFD::FileType::operator<(const FileType& rhs) const {
    return m_content < rhs.m_content;
}
bool IGFD::FileType::operator>(const FileType& aRhs) const {
    return m_content > aRhs.m_content;
}

std::shared_ptr<IGFD::FileInfos> IGFD::FileInfos::Create() {
    return std::make_shared<IGFD::FileInfos>();
}

bool IGFD::FileInfos::searchForTag(const std::string& aTag) const {
    if (!aTag.empty()) {
        if (fileNameExtOptimized == "..") return true;
        return fileNameExtOptimized.find(aTag) != std::string::npos ||  // first try without case and accents
               fileNameExt.find(aTag) != std::string::npos;              // second if searched with case and accents
    }

    // if tag is empty => its a special case but all is found
    return true;
}

bool IGFD::FileInfos::searchForExt(const std::string& aExt, const bool aIsCaseInsensitive, const size_t& aMaxLevel) const {
    if (!aExt.empty()) {
        const auto& ext_to_check = aIsCaseInsensitive ? Utils::LowerCaseString(aExt) : aExt;
        const auto& ext_levels   = aIsCaseInsensitive ? fileExtLevelsOptimized : fileExtLevels;
        if (aMaxLevel >= 1 && countExtDot >= aMaxLevel) {
            for (const auto& ext : ext_levels) {
                if (!ext.empty() && ext == ext_to_check) {
                    return true;
                }
            }
        } else {
            return (fileExtLevels[0] == aExt);
        }
    }
    return false;
}

bool IGFD::FileInfos::searchForExts(const std::string& aComaSepExts, const bool aIsCaseInsensitive, const size_t& aMaxLevel) const {
    if (!aComaSepExts.empty()) {
        const auto& arr = Utils::SplitStringToVector(aComaSepExts, ',', false);
        for (const auto& ext : arr) {
            if (searchForExt(ext, aIsCaseInsensitive, aMaxLevel)) {
                return true;
            }
        }
    }
    return false;
}

bool IGFD::FileInfos::finalizeFileTypeParsing(const size_t& aMaxDotToExtract) {
    if (fileType.isFile() || fileType.isLinkToUnknown()) {  // link can have the same extention of a file
        countExtDot = Utils::GetCharCountInString(fileNameExt, '.');
        size_t lpt  = 0U;
        if (countExtDot > 1U) {  // multi layer ext
            size_t max_dot_to_extract = aMaxDotToExtract;
            if (max_dot_to_extract > countExtDot) {
                max_dot_to_extract = countExtDot;
            }
            lpt = Utils::GetLastCharPosWithMinCharCount(fileNameExt, '.', max_dot_to_extract);
        } else {
            lpt = fileNameExt.find_first_of('.');
        }
        if (lpt != std::string::npos) {
            size_t lvl                   = 0U;
            fileNameLevels[lvl]          = fileNameExt.substr(0, lpt);
            fileNameLevels[lvl]          = Utils::LowerCaseString(fileNameLevels[lvl]);
            fileExtLevels[lvl]           = fileNameExt.substr(lpt);
            fileExtLevelsOptimized[lvl] = Utils::LowerCaseString(fileExtLevels[lvl]);
            if (countExtDot > 1U) {  // multi layer ext
                auto count = countExtDot;
                while (count > 0 && lpt != std::string::npos && lvl < fileExtLevels.size()) {
                    ++lpt;
                    ++lvl;
                    if (fileNameExt.size() > lpt) {
                        lpt = fileNameExt.find_first_of('.', lpt);
                        if (lpt != std::string::npos) {
                            fileNameLevels[lvl]          = fileNameExt.substr(0, lpt);
                            fileNameLevels[lvl]          = Utils::LowerCaseString(fileNameLevels[lvl]);
                            fileExtLevels[lvl]           = fileNameExt.substr(lpt);
                            fileExtLevelsOptimized[lvl] = Utils::LowerCaseString(fileExtLevels[lvl]);
                        }
                    }
                }
            }
        }
        return true;
    }
    return false;
}

IGFD::FileManager::FileManager() {
    fsRoot = IGFD::Utils::GetPathSeparator();
#define STR(text) #text
#define STR_AFTER_EXPAND(text) STR(text)
    m_fileSystemName = STR_AFTER_EXPAND(FILE_SYSTEM_OVERRIDE);
#undef STR_AFTER_EXPAND
#undef STR
    // std::make_unique is not available un cpp11
    mp_fileSystem = std::unique_ptr<FILE_SYSTEM_OVERRIDE>(new FILE_SYSTEM_OVERRIDE());
    // mp_fileSystem = std::make_unique<FILE_SYSTEM_OVERRIDE>();
}

void IGFD::FileManager::openCurrentPath(const FileDialogInternal& aFileDialogInternal) {
    showDevices = false;
    clearComposer();
    clearFileLists();
    if (dialogDirectoryMode) {  // directory mode
        setDefaultFileName(".");
    } else {
        setDefaultFileName(dialogDefaultFileName);
    }
    scanDir(aFileDialogInternal, getCurrentPath());
}

void IGFD::FileManager::sortFields(const FileDialogInternal& aFileDialogInternal) {
    m_sortFields(aFileDialogInternal, m_fileList, m_filteredFileList);
}

bool IGFD::FileManager::m_sortStrings(const FileDialogInternal& aFileDialogInternal, const bool aInsensitiveCase, const bool aDescendingOrder, const std::string& aA, const std::string& aB) {
    if (aFileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_NaturalSorting) {
        return IGFD::Utils::NaturalCompare(aA, aB, aInsensitiveCase, aDescendingOrder);
    } else if (aInsensitiveCase) {
        const auto ret = stricmp(aA.c_str(), aB.c_str());
        return aDescendingOrder ? (ret > 0) : (ret < 0);
    } else {
        const auto ret = strcmp(aA.c_str(), aB.c_str());
        return aDescendingOrder ? (ret > 0) : (ret < 0);
    }
}

void IGFD::FileManager::m_sortFields(const FileDialogInternal& aFileDialogInternal, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosList, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosFilteredList) {
    if (sortingField != SortingFieldEnum::FIELD_NONE) {
        headerFileName = tableHeaderFileNameString;
        headerFileType = tableHeaderFileTypeString;
        headerFileSize = tableHeaderFileSizeString;
        headerFileDate = tableHeaderFileDateString;
#ifdef USE_THUMBNAILS
        headerFileThumbnails = tableHeaderFileThumbnailsString;
#endif  // #ifdef USE_THUMBNAILS
    }
    if (sortingField == SortingFieldEnum::FIELD_FILENAME) {
        if (sortingDirection[0]) {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileName = tableHeaderAscendingIcon + headerFileName;
#endif                                                               // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(),  //
                      [&aFileDialogInternal](const std::shared_ptr<FileInfos>& lhs, const std::shared_ptr<FileInfos>& rhs) -> bool {
                          if (!lhs.use_count() || !rhs.use_count()) return false;
                          if (lhs->fileType != rhs->fileType) return (lhs->fileType < rhs->fileType);                      // directories first
                          return m_sortStrings(aFileDialogInternal, true, false, lhs->fileNameExt, rhs->fileNameExt);  // sort in insensitive case
                      });
        } else {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileName = tableHeaderDescendingIcon + headerFileName;
#endif                                                               // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(),  //
                      [&aFileDialogInternal](const std::shared_ptr<FileInfos>& lhs, const std::shared_ptr<FileInfos>& rhs) -> bool {
                          if (!lhs.use_count() || !rhs.use_count()) return false;
                          if (lhs->fileType != rhs->fileType) return (lhs->fileType > rhs->fileType);                     // directories last
                          return m_sortStrings(aFileDialogInternal, true, true, lhs->fileNameExt, rhs->fileNameExt);  // sort in insensitive case
                      });
        }
    } else if (sortingField == SortingFieldEnum::FIELD_TYPE) {
        if (sortingDirection[1]) {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileType = tableHeaderAscendingIcon + headerFileType;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [&aFileDialogInternal](const std::shared_ptr<FileInfos>& lhs, const std::shared_ptr<FileInfos>& rhs) -> bool {
                if (!lhs.use_count() || !rhs.use_count()) return false;
                if (lhs->fileType != rhs->fileType) return (lhs->fileType < rhs->fileType);                                // directory in first
                return m_sortStrings(aFileDialogInternal, true, false, lhs->fileExtLevels[0], rhs->fileExtLevels[0]);  // sort in sensitive case
            });
        } else {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileType = tableHeaderDescendingIcon + headerFileType;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [&aFileDialogInternal](const std::shared_ptr<FileInfos>& lhs, const std::shared_ptr<FileInfos>& rhs) -> bool {
                if (!lhs.use_count() || !rhs.use_count()) return false;
                if (lhs->fileType != rhs->fileType) return (lhs->fileType > rhs->fileType);                               // directory in last
                return m_sortStrings(aFileDialogInternal, true, true, lhs->fileExtLevels[0], rhs->fileExtLevels[0]);  // sort in sensitive case
            });
        }
    } else if (sortingField == SortingFieldEnum::FIELD_SIZE) {
        if (sortingDirection[2]) {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileSize = tableHeaderAscendingIcon + headerFileSize;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& lhs, const std::shared_ptr<FileInfos>& rhs) -> bool {
                if (!lhs.use_count() || !rhs.use_count()) return false;
                if (lhs->fileType != rhs->fileType) return (lhs->fileType < rhs->fileType);  // directory in first
                return (lhs->fileSize < rhs->fileSize);                                  // else
            });
        } else {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileSize = tableHeaderDescendingIcon + headerFileSize;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& lhs, const std::shared_ptr<FileInfos>& rhs) -> bool {
                if (!lhs.use_count() || !rhs.use_count()) return false;
                if (lhs->fileType != rhs->fileType) return (lhs->fileType > rhs->fileType);  // directory in last
                return (lhs->fileSize > rhs->fileSize);                                  // else
            });
        }
    } else if (sortingField == SortingFieldEnum::FIELD_DATE) {
        if (sortingDirection[3]) {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileDate = tableHeaderAscendingIcon + headerFileDate;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& lhs, const std::shared_ptr<FileInfos>& rhs) -> bool {
                if (!lhs.use_count() || !rhs.use_count()) return false;
                if (lhs->fileType != rhs->fileType) return (lhs->fileType < rhs->fileType);  // directory in first
                return (lhs->fileModifDate < rhs->fileModifDate);                        // else
            });
        } else {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileDate = tableHeaderDescendingIcon + headerFileDate;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& lhs, const std::shared_ptr<FileInfos>& rhs) -> bool {
                if (!lhs.use_count() || !rhs.use_count()) return false;
                if (lhs->fileType != rhs->fileType) return (lhs->fileType > rhs->fileType);  // directory in last
                return (lhs->fileModifDate > rhs->fileModifDate);                        // else
            });
        }
    }
#ifdef USE_THUMBNAILS
    else if (sortingField == SortingFieldEnum::FIELD_THUMBNAILS) {
        // we will compare thumbnails by :
        // 1) width
        // 2) height

        if (sortingDirection[4]) {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileThumbnails = tableHeaderAscendingIcon + headerFileThumbnails;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& lhs, const std::shared_ptr<FileInfos>& rhs) -> bool {
                if (!lhs.use_count() || !rhs.use_count()) return false;
                if (lhs->fileType != rhs->fileType) return (lhs->fileType.isDir());  // directory in first
                if (lhs->thumbnailInfo.textureWidth == rhs->thumbnailInfo.textureWidth) return (lhs->thumbnailInfo.textureHeight < rhs->thumbnailInfo.textureHeight);
                return (lhs->thumbnailInfo.textureWidth < rhs->thumbnailInfo.textureWidth);
            });
        }

        else {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileThumbnails = tableHeaderDescendingIcon + headerFileThumbnails;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& lhs, const std::shared_ptr<FileInfos>& rhs) -> bool {
                if (!lhs.use_count() || !rhs.use_count()) return false;
                if (lhs->fileType != rhs->fileType) return (!lhs->fileType.isDir());  // directory in last
                if (lhs->thumbnailInfo.textureWidth == rhs->thumbnailInfo.textureWidth) return (lhs->thumbnailInfo.textureHeight > rhs->thumbnailInfo.textureHeight);
                return (lhs->thumbnailInfo.textureWidth > rhs->thumbnailInfo.textureWidth);
            });
        }
    }
#endif  // USE_THUMBNAILS

    // the parent dir ".." stays on top, whatever the sorted field and direction
    std::stable_partition(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& apInfos) -> bool {  //
        return apInfos.use_count() && (apInfos->fileNameExt == "..");
    });

    m_applyFilteringOnFileList(aFileDialogInternal, aoFileInfosList, aoFileInfosFilteredList);
}

bool IGFD::FileManager::m_completeFileInfosWithUserFileAttirbutes(const FileDialogInternal& aFileDialogInternal, const std::shared_ptr<FileInfos>& apInfos) {
    if (aFileDialogInternal.getDialogConfig().userFileAttributes != nullptr) {
        if (!aFileDialogInternal.getDialogConfig().userFileAttributes(apInfos.get(), aFileDialogInternal.getDialogConfig().userDatas)) {
            return false;  // the file will be ignored, so not added to the file list, so not displayed
        } else {
            if (!apInfos->fileType.isDir()) {
                apInfos->formatedFileSize = IGFD::Utils::FormatFileSize(apInfos->fileSize);
            }
        }
    }
    return true;  // file will be added to file list, so displayed
}

void IGFD::FileManager::clearFileLists() {
    m_filteredFileList.clear();
    m_fileList.clear();
    m_selectedFileNames.clear();
}

void IGFD::FileManager::clearPathLists() {
    m_filteredPathList.clear();
    m_pathList.clear();
    m_selectedFileNames.clear();
}

void IGFD::FileManager::m_addFile(const FileDialogInternal& aFileDialogInternal, const std::string& aPath, const std::string& aFileName, const FileType& aFileType) {
    auto pInfos = FileInfos::Create();

    pInfos->filePath              = aPath;
    pInfos->fileNameExt           = aFileName;
    pInfos->fileNameExtOptimized = Utils::LowerCaseString(pInfos->fileNameExt);
    pInfos->fileType              = aFileType;

    if (pInfos->fileNameExt.empty() || (pInfos->fileNameExt == "." && !aFileDialogInternal.filterManager.dialogFilters.empty())) {  // filename empty or filename is the current dir '.' //-V807
        return;
    }

    if (pInfos->fileNameExt != ".." && (aFileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DontShowHiddenFiles) && pInfos->fileNameExt[0] == '.') {  // dont show hidden files
        if (!aFileDialogInternal.filterManager.dialogFilters.empty() || (aFileDialogInternal.filterManager.dialogFilters.empty() && pInfos->fileNameExt != ".")) {            // except "." if in directory mode //-V728
            return;
        }
    }

    if (pInfos->finalizeFileTypeParsing(aFileDialogInternal.filterManager.getSelectedFilter().countDots)) {
        if (!aFileDialogInternal.filterManager.isCoveredByFilters(*pInfos.get(),  //
                                                                  (aFileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_CaseInsensitiveExtentionFiltering) != 0)) {
            return;
        }
    }

    aFileDialogInternal.filterManager.fillFileStyle(pInfos);

    m_completeFileInfos(pInfos);

    if (m_completeFileInfosWithUserFileAttirbutes(aFileDialogInternal, pInfos)) {
        m_fileList.push_back(pInfos);
    }
}

void IGFD::FileManager::m_addPath(const FileDialogInternal& aFileDialogInternal, const std::string& aPath, const std::string& aFileName, const FileType& aFileType) {
    if (!aFileType.isDir()) return;

    auto pInfos = FileInfos::Create();

    pInfos->filePath              = aPath;
    pInfos->fileNameExt           = aFileName;
    pInfos->fileNameExtOptimized = Utils::LowerCaseString(pInfos->fileNameExt);
    pInfos->fileType              = aFileType;

    if (pInfos->fileNameExt.empty() || (pInfos->fileNameExt == "." && !aFileDialogInternal.filterManager.dialogFilters.empty())) {  // filename empty or filename is the current dir '.' //-V807
        return;
    }

    if (pInfos->fileNameExt != ".." && (aFileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DontShowHiddenFiles) && pInfos->fileNameExt[0] == '.') {  // dont show hidden files
        if (!aFileDialogInternal.filterManager.dialogFilters.empty() || (aFileDialogInternal.filterManager.dialogFilters.empty() && pInfos->fileNameExt != ".")) {            // except "." if in directory mode //-V728
            return;
        }
    }

    aFileDialogInternal.filterManager.fillFileStyle(pInfos);

    m_completeFileInfos(pInfos);

    if (m_completeFileInfosWithUserFileAttirbutes(aFileDialogInternal, pInfos)) {
        m_pathList.push_back(pInfos);
    }
}

void IGFD::FileManager::scanDir(const FileDialogInternal& aFileDialogInternal, const std::string& aPath) {
    std::string path = aPath;

    if (m_currentPathDecomposition.empty()) {
        setCurrentDir(path);
    }

    if (!m_currentPathDecomposition.empty()) {
#ifdef _IGFD_WIN_
        if (path == fsRoot) {
            path += IGFD::Utils::GetPathSeparator();
        }
#endif  // _IGFD_WIN_

        clearFileLists();

        const auto& files = mp_fileSystem->scanDirectory(path);
        for (const auto& file : files) {
            m_addFile(aFileDialogInternal, path, file.fileNameExt, file.fileType);
        }

        m_sortFields(aFileDialogInternal, m_fileList, m_filteredFileList);
    }
}

void IGFD::FileManager::m_scanDirForPathSelection(const FileDialogInternal& aFileDialogInternal, const std::string& aPath) {
    std::string path = aPath;

    if (!path.empty()) {
#ifdef _IGFD_WIN_
        if (path == fsRoot) path += IGFD::Utils::GetPathSeparator();
#endif  // _IGFD_WIN_

        clearPathLists();

        const auto& files = mp_fileSystem->scanDirectory(path);
        for (const auto& file : files) {
            if (file.fileType.isDir()) {
                m_addPath(aFileDialogInternal, path, file.fileNameExt, file.fileType);
            }
        }

        m_sortFields(aFileDialogInternal, m_pathList, m_filteredPathList);
    }
}

void IGFD::FileManager::m_openPathPopup(const FileDialogInternal& aFileDialogInternal, std::vector<std::string>::iterator aPathIter) {
    const auto path = composeNewPath(aPathIter);
    m_scanDirForPathSelection(aFileDialogInternal, path);
    m_popupComposedPath = aPathIter;
    ImGui::OpenPopup("IGFD_Path_Popup");
}

bool IGFD::FileManager::getDevices() {
    const auto devices = mp_fileSystem->getDevicesList();
    if (!devices.empty()) {
        m_currentPath.clear();
        m_currentPathDecomposition.clear();
        clearFileLists();
        for (const auto& drive : devices) {
            auto pInfo                   = FileInfos::Create();
            pInfo->fileNameExt           = drive.first;
            pInfo->fileNameExtOptimized = Utils::LowerCaseString(drive.first);
            pInfo->deviceInfos           = drive.second;
            pInfo->fileType.setContent(FileType::ContentType::Directory);
            if (!pInfo->fileNameExt.empty()) {
                m_fileList.push_back(pInfo);
                showDevices = true;
            }
        }
        return true;
    }
    return false;
}

bool IGFD::FileManager::isComposerEmpty() const {
    return m_currentPathDecomposition.empty();
}

size_t IGFD::FileManager::getComposerSize() const {
    return m_currentPathDecomposition.size();
}

bool IGFD::FileManager::isFileListEmpty() const {
    return m_fileList.empty();
}

bool IGFD::FileManager::isPathListEmpty() const {
    return m_pathList.empty();
}

size_t IGFD::FileManager::getFullFileListSize() const {
    return m_fileList.size();
}

std::shared_ptr<IGFD::FileInfos> IGFD::FileManager::getFullFileAt(size_t aIdx) {
    if (aIdx < m_fileList.size()) return m_fileList[aIdx];
    return nullptr;
}

bool IGFD::FileManager::isFilteredListEmpty() const {
    return m_filteredFileList.empty();
}

bool IGFD::FileManager::isPathFilteredListEmpty() const {
    return m_filteredPathList.empty();
}

size_t IGFD::FileManager::getFilteredListSize() const {
    return m_filteredFileList.size();
}

size_t IGFD::FileManager::getPathFilteredListSize() const {
    return m_filteredPathList.size();
}

std::shared_ptr<IGFD::FileInfos> IGFD::FileManager::getFilteredFileAt(size_t aIdx) {
    if (aIdx < m_filteredFileList.size()) return m_filteredFileList[aIdx];
    return nullptr;
}

std::shared_ptr<IGFD::FileInfos> IGFD::FileManager::getFilteredPathAt(size_t aIdx) {
    if (aIdx < m_filteredPathList.size()) return m_filteredPathList[aIdx];
    return nullptr;
}

std::vector<std::string>::iterator IGFD::FileManager::getCurrentPopupComposedPath() const {
    return m_popupComposedPath;
}

bool IGFD::FileManager::isFileNameSelected(const std::string& aFileName) {
    return m_selectedFileNames.find(aFileName) != m_selectedFileNames.end();
}

std::string IGFD::FileManager::getBack() {
    return m_currentPathDecomposition.back();
}

void IGFD::FileManager::clearComposer() {
    m_currentPathDecomposition.clear();
}

void IGFD::FileManager::clearAll() {
    clearComposer();
    clearFileLists();
    clearPathLists();
}
void IGFD::FileManager::applyFilteringOnFileList(const FileDialogInternal& aFileDialogInternal) {
    m_applyFilteringOnFileList(aFileDialogInternal, m_fileList, m_filteredFileList);
}

void IGFD::FileManager::m_applyFilteringOnFileList(const FileDialogInternal& aFileDialogInternal, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosList, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosFilteredList) {
    aoFileInfosFilteredList.clear();
    for (const auto& file : aoFileInfosList) {
        if (!file.use_count()) continue;
        bool show = true;
        if (!file->searchForTag(aFileDialogInternal.searchManager.searchTag))  // if search tag
            show = false;
        if (dialogDirectoryMode && !file->fileType.isDir()) show = false;
        if (show) aoFileInfosFilteredList.push_back(file);
    }
}

void IGFD::FileManager::m_completeFileInfos(const std::shared_ptr<FileInfos>& apInfos) {
    if (!apInfos.use_count()) return;

    if ((apInfos->fileNameExt == ".") ||   // current dir (special case, not really a dir or a file)
        (apInfos->fileNameExt == "..")) {  // last dir (special case, not really a dir or a file)
        return;
    }

    // _stat struct :
    // dev_t     st_dev;     /* ID of device containing file */
    // ino_t     st_ino;     /* inode number */
    // mode_t    st_mode;    /* protection */
    // nlink_t   st_nlink;   /* number of hard links */
    // uid_t     st_uid;     /* user ID of owner */
    // gid_t     st_gid;     /* group ID of owner */
    // dev_t     st_rdev;    /* device ID (if special file) */
    // off_t     st_size;    /* total size, in bytes */
    // blksize_t st_blksize; /* blocksize for file system I/O */
    // blkcnt_t  st_blocks;  /* number of 512B blocks allocated */
    // time_t    st_atime;   /* time of last access - not sure out of ntfs */
    // time_t    st_mtime;   /* time of last modification - not sure out of ntfs */
    // time_t    st_ctime;   /* time of last status change - not sure out of ntfs */

    std::string fpn;

    if (apInfos->fileType.isValid()) {
        fpn = apInfos->filePath + IGFD::Utils::GetPathSeparator() + apInfos->fileNameExt;
    }

    mp_fileSystem->getFileDateAndSize(fpn, apInfos->fileType, apInfos->fileModifDate, apInfos->fileSize);

    if (!apInfos->fileType.isDir()) {
        apInfos->formatedFileSize = IGFD::Utils::FormatFileSize(apInfos->fileSize);
    }
}

void IGFD::FileManager::m_removeFileNameInSelection(const std::string& aFileName) {
    m_selectedFileNames.erase(aFileName);

    if (m_selectedFileNames.size() == 1) {
        snprintf(fileNameBuffer, MAX_FILE_DIALOG_NAME_BUFFER, "%s", aFileName.c_str());
    } else {
        snprintf(fileNameBuffer, MAX_FILE_DIALOG_NAME_BUFFER, "%zu files Selected", m_selectedFileNames.size());
    }
}

void IGFD::FileManager::m_addFileNameInSelection(const std::string& aFileName, bool aSetLastSelectionFileName) {
    if (aFileName == "." || aFileName == "..") {
        return;
    }
    m_selectedFileNames.emplace(aFileName);

    if (m_selectedFileNames.size() == 1) {
        snprintf(fileNameBuffer, MAX_FILE_DIALOG_NAME_BUFFER, "%s", aFileName.c_str());
    } else {
        snprintf(fileNameBuffer, MAX_FILE_DIALOG_NAME_BUFFER, "%zu files Selected", m_selectedFileNames.size());
    }

    if (aSetLastSelectionFileName) {
        m_lastSelectedFileName = aFileName;
    }
}

void IGFD::FileManager::setCurrentDir(const std::string& aPath) {
    std::string path = aPath;
#ifdef _IGFD_WIN_
    if (fsRoot == path) path += IGFD::Utils::GetPathSeparator();
#endif  // _IGFD_WIN_

    bool dir_opened = mp_fileSystem->isDirectory(path);
    if (!dir_opened) {
        path       = ".";
        dir_opened = mp_fileSystem->isDirectory(path);
    }
    if (dir_opened) {
#ifdef _IGFD_WIN_
        DWORD numchar      = 0;
        std::wstring wpath = IGFD::Utils::UTF8Decode(path);
        numchar            = GetFullPathNameW(wpath.c_str(), 0, nullptr, nullptr);
        std::wstring fpath(numchar, 0);
        GetFullPathNameW(wpath.c_str(), numchar, (wchar_t*)fpath.data(), nullptr);
        std::string real_path = IGFD::Utils::UTF8Encode(fpath);
        while (real_path.back() == '\0') {  // for fix issue we can have with std::string concatenation.. if there is a \0 at end
            real_path = real_path.substr(0, real_path.size() - 1U);
        }
        if (!real_path.empty())
#elif defined(_IGFD_UNIX_)  // _IGFD_UNIX_ is _IGFD_WIN_ or APPLE
        char real_path[PATH_MAX];
        char* numchar = realpath(path.c_str(), real_path);
        if (numchar != nullptr)
#endif                      // _IGFD_WIN_
        {
            m_currentPath = std::move(real_path);
            if (m_currentPath.size() > 1 && m_currentPath[m_currentPath.size() - 1] == PATH_SEP) {
                m_currentPath = m_currentPath.substr(0, m_currentPath.size() - 1);
            }
            IGFD::Utils::SetBuffer(inputPathBuffer, MAX_PATH_BUFFER_SIZE, m_currentPath);
            m_currentPathDecomposition = IGFD::Utils::SplitStringToVector(m_currentPath, PATH_SEP, false);
#ifdef _IGFD_UNIX_  // _IGFD_UNIX_ is _IGFD_WIN_ or APPLE
            m_currentPathDecomposition.insert(m_currentPathDecomposition.begin(), IGFD::Utils::GetPathSeparator());
#endif  // _IGFD_UNIX_
            if (!m_currentPathDecomposition.empty()) {
#ifdef _IGFD_WIN_
                fsRoot = m_currentPathDecomposition[0];
#endif  // _IGFD_WIN_
            }
        }
    }
}

bool IGFD::FileManager::createDir(const std::string& aPath) {
    if (!aPath.empty()) {
        std::string path = m_currentPath + IGFD::Utils::GetPathSeparator() + aPath;
        return mp_fileSystem->createDirectoryIfNotExist(path);
    }
    return false;
}

std::string IGFD::FileManager::composeNewPath(std::vector<std::string>::iterator aIter) {
    std::string res;

    while (true) {
        if (!res.empty()) {
#ifdef _IGFD_WIN_
            res = *aIter + IGFD::Utils::GetPathSeparator() + res;
#elif defined(_IGFD_UNIX_)  // _IGFD_UNIX_ is _IGFD_WIN_ or APPLE
            if (*aIter == fsRoot)
                res = *aIter + res;
            else
                res = *aIter + PATH_SEP + res;
#endif                      // _IGFD_WIN_
        } else
            res = *aIter;

        if (aIter == m_currentPathDecomposition.begin()) {
#ifdef _IGFD_UNIX_  // _IGFD_UNIX_ is _IGFD_WIN_ or APPLE
            if (res[0] != PATH_SEP) res = PATH_SEP + res;
#else
            if (res.back() != PATH_SEP) res.push_back(PATH_SEP);
#endif  // defined(_IGFD_UNIX_)
            break;
        }

        --aIter;
    }

    return res;
}

bool IGFD::FileManager::setPathOnParentDirectoryIfAny() {
    if (m_currentPathDecomposition.size() > 1) {
        m_currentPath = composeNewPath(m_currentPathDecomposition.end() - 2);
        return true;
    }
    return false;
}

std::string IGFD::FileManager::getCurrentPath() {
    if (m_currentPath.empty()) {
        m_currentPath = ".";
    }
    return m_currentPath;
}

void IGFD::FileManager::setCurrentPath(const std::string& aCurrentPath) {
    if (aCurrentPath.empty())
        m_currentPath = ".";
    else
        m_currentPath = aCurrentPath;
}

void IGFD::FileManager::setDefaultFileName(const std::string& aFileName) {
    dialogDefaultFileName = aFileName;
    IGFD::Utils::SetBuffer(fileNameBuffer, MAX_FILE_DIALOG_NAME_BUFFER, aFileName);
}

bool IGFD::FileManager::selectDirectory(const std::shared_ptr<FileInfos>& apInfos) {
    if (!apInfos.use_count()) return false;

    bool pathClick = false;

    if (apInfos->fileNameExt == "..") {
        pathClick = setPathOnParentDirectoryIfAny();
    } else {
        std::string newPath;

        if (showDevices) {
            newPath = apInfos->fileNameExt + IGFD::Utils::GetPathSeparator();
        } else {
#ifdef __linux__
            if (fsRoot == m_currentPath)
                newPath = m_currentPath + apInfos->fileNameExt;
            else
#endif  // __linux__
                newPath = m_currentPath + IGFD::Utils::GetPathSeparator() + apInfos->fileNameExt;
        }

        if (mp_fileSystem->isDirectoryCanBeOpened(newPath)) {
            if (showDevices) {
                m_currentPath = apInfos->fileNameExt;
                fsRoot        = m_currentPath;
            } else {
                m_currentPath = newPath;  //-V820
            }
            pathClick = true;
        }
    }

    return pathClick;
}

void IGFD::FileManager::selectAllFileNames() {
    m_selectedFileNames.clear();
    for (const auto& pInfos : m_filteredFileList) {
        if (pInfos != nullptr) {
            m_addFileNameInSelection(pInfos->fileNameExt, true);
        }
    }
}

void IGFD::FileManager::selectFileName(const std::shared_ptr<FileInfos>& apInfos) {
    if (!apInfos.use_count()) {
        return;
    }
    m_addFileNameInSelection(apInfos->fileNameExt, true);
}

void IGFD::FileManager::selectOrDeselectFileName(const FileDialogInternal& aFileDialogInternal, const std::shared_ptr<FileInfos>& apInfos) {
    if (!apInfos.use_count()) {
        return;
    }

    const auto countSelectionMax = static_cast<size_t>(aFileDialogInternal.getDialogConfig().countSelectionMax);  // 0 for infinite

    if (ImGui::IsKeyDown(ImGuiMod_Ctrl)) {
        if (countSelectionMax == 0) {                                                       // infinite selection
            if (m_selectedFileNames.find(apInfos->fileNameExt) == m_selectedFileNames.end()) {  // not found +> add
                m_addFileNameInSelection(apInfos->fileNameExt, true);
            } else {  // found +> remove
                m_removeFileNameInSelection(apInfos->fileNameExt);
            }
        } else {  // selection limited by size
            if (m_selectedFileNames.size() < countSelectionMax) {
                if (m_selectedFileNames.find(apInfos->fileNameExt) == m_selectedFileNames.end()) {  // not found +> add
                    m_addFileNameInSelection(apInfos->fileNameExt, true);
                } else {  // found +> remove
                    m_removeFileNameInSelection(apInfos->fileNameExt);
                }
            }
        }
    } else if (ImGui::IsKeyDown(ImGuiMod_Shift)) {
        if (countSelectionMax != 1) {
            m_selectedFileNames.clear();
            // we will iterate filelist and get the last selection after the start selection
            bool startMultiSelection     = false;
            std::string fileNameToSelect = apInfos->fileNameExt;
            std::string savedLastSelectedFileName;  // for invert selection mode
            for (const auto& file : m_fileList) {
                if (!file.use_count()) {
                    continue;
                }
                bool canTake = true;
                if (!file->searchForTag(aFileDialogInternal.searchManager.searchTag)) canTake = false;
                if (canTake) {  // if not filtered, we will take files who are filtered by the dialog
                    if (file->fileNameExt == m_lastSelectedFileName) {
                        startMultiSelection = true;
                        m_addFileNameInSelection(m_lastSelectedFileName, false);
                    } else if (startMultiSelection) {
                        if (countSelectionMax == 0) {  // infinite selection
                            m_addFileNameInSelection(file->fileNameExt, false);
                        } else {  // selection limited by size
                            if (m_selectedFileNames.size() < countSelectionMax) {
                                m_addFileNameInSelection(file->fileNameExt, false);
                            } else {
                                startMultiSelection = false;
                                if (!savedLastSelectedFileName.empty()) m_lastSelectedFileName = savedLastSelectedFileName;
                                break;
                            }
                        }
                    }

                    if (file->fileNameExt == fileNameToSelect) {
                        if (!startMultiSelection) {  // we are before the last Selected FileName, so we must inverse
                            savedLastSelectedFileName = m_lastSelectedFileName;
                            m_lastSelectedFileName    = fileNameToSelect;
                            fileNameToSelect          = savedLastSelectedFileName;
                            startMultiSelection       = true;
                            m_addFileNameInSelection(m_lastSelectedFileName, false);
                        } else {
                            startMultiSelection = false;
                            if (!savedLastSelectedFileName.empty()) m_lastSelectedFileName = savedLastSelectedFileName;
                            break;
                        }
                    }
                }
            }
        }
    } else {
        m_selectedFileNames.clear();
        IGFD::Utils::ResetBuffer(fileNameBuffer);
        m_addFileNameInSelection(apInfos->fileNameExt, true);
    }
}

void IGFD::FileManager::drawDirectoryCreation(const FileDialogInternal& aFileDialogInternal) {
    if (aFileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableCreateDirectoryButton) return;

    if (IMGUI_BUTTON(createDirButtonString)) {
        if (!m_createDirectoryMode) {
            m_createDirectoryMode = true;
            IGFD::Utils::ResetBuffer(directoryNameBuffer);
        }
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(buttonCreateDirString);

    if (m_createDirectoryMode) {
        ImGui::SameLine();

        ImGui::PushItemWidth(100.0f);
        ImGui::InputText("##DirectoryFileName", directoryNameBuffer, MAX_FILE_DIALOG_NAME_BUFFER);
        ImGui::PopItemWidth();

        ImGui::SameLine();

        if (IMGUI_BUTTON(okButtonString)) {
            std::string newDir = std::string(directoryNameBuffer);
            if (createDir(newDir)) {
                setCurrentPath(m_currentPath + IGFD::Utils::GetPathSeparator() + newDir);
                openCurrentPath(aFileDialogInternal);
            }

            m_createDirectoryMode = false;
        }

        ImGui::SameLine();

        if (IMGUI_BUTTON(cancelButtonString)) {
            m_createDirectoryMode = false;
        }
    }

    ImGui::SameLine();
}

void IGFD::FileManager::drawPathComposer(const FileDialogInternal& aFileDialogInternal) {
    if (IMGUI_BUTTON(resetButtonString)) {
        setCurrentPath(".");
        openCurrentPath(aFileDialogInternal);
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(buttonResetPathString);
    }
    if (aFileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_ShowDevicesButton) {
        ImGui::SameLine();
        if (IMGUI_BUTTON(devicesButtonString)) {
            devicesClicked = true;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip(buttonDriveString);
        }
    }

    ImGui::SameLine();

    if (IMGUI_BUTTON(editPathButtonString)) {
        inputPathActivated = !inputPathActivated;
        if (inputPathActivated) {
            if (!m_currentPathDecomposition.empty()) {
                auto endIt    = m_currentPathDecomposition.end();
                m_currentPath = composeNewPath(--endIt);
                IGFD::Utils::SetBuffer(inputPathBuffer, MAX_PATH_BUFFER_SIZE, m_currentPath);
            }
        }
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(buttonEditPathString);
    }

    ImGui::SameLine();

    ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);

    // show current path
    if (!m_currentPathDecomposition.empty()) {
        ImGui::SameLine();

        if (inputPathActivated) {
            ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x);
            ImGui::InputText("##pathedition", inputPathBuffer, MAX_PATH_BUFFER_SIZE);
            ImGui::PopItemWidth();
        } else {
            int _id = 0;
            for (auto itPathDecomp = m_currentPathDecomposition.begin(); itPathDecomp != m_currentPathDecomposition.end(); ++itPathDecomp) {
                if (itPathDecomp != m_currentPathDecomposition.begin()) {
#if defined(CUSTOM_PATH_SPACING)
                    ImGui::SameLine(0, CUSTOM_PATH_SPACING);
#else
                    ImGui::SameLine();
#endif  // USE_CUSTOM_PATH_SPACING
                    if (!(aFileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableQuickPathSelection)) {
#if defined(_IGFD_WIN_)
                        const char* sep = "\\";
#elif defined(_IGFD_UNIX_)
                        const char* sep = "/";
                        if (itPathDecomp != m_currentPathDecomposition.begin() + 1)
#endif
                        {
                            ImGui::PushID(_id++);
                            bool click = IMGUI_PATH_BUTTON(sep);
                            ImGui::PopID();

#if defined(CUSTOM_PATH_SPACING)
                            ImGui::SameLine(0, CUSTOM_PATH_SPACING);
#else
                            ImGui::SameLine();
#endif  // USE_CUSTOM_PATH_SPACING

                            if (click) {
                                m_openPathPopup(aFileDialogInternal, itPathDecomp - 1);
                            } else if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
                                m_setCurrentPath(itPathDecomp - 1);
                                break;
                            }
                        }
                    }
                }

                ImGui::PushID(_id++);
                bool click = IMGUI_PATH_BUTTON((*itPathDecomp).c_str());
                ImGui::PopID();
                if (click) {
                    m_currentPath = composeNewPath(itPathDecomp);
                    pathClicked   = true;
                    break;
                } else if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {  // activate input for path
                    m_setCurrentPath(itPathDecomp);
                    break;
                }
            }
        }
    }
}

void IGFD::FileManager::m_setCurrentPath(std::vector<std::string>::iterator aPathIter) {
    m_currentPath = composeNewPath(aPathIter);
    IGFD::Utils::SetBuffer(inputPathBuffer, MAX_PATH_BUFFER_SIZE, m_currentPath);
    inputPathActivated = true;
}

std::string IGFD::FileManager::getResultingPath() {
    if (dialogDirectoryMode && m_selectedFileNames.size() == 1) {  // if directory mode with selection 1
        std::string selectedDirectory = fileNameBuffer;
        std::string path              = m_currentPath;
        if (!selectedDirectory.empty() && selectedDirectory != ".") {
            path += IGFD::Utils::GetPathSeparator() + selectedDirectory;
        }
        return path;
    }
    return m_currentPath;  // if file mode
}

std::string IGFD::FileManager::getResultingFileName(FileDialogInternal& aoFileDialogInternal, IGFD_ResultMode aFlag) {
    if (!dialogDirectoryMode) {  // if not directory mode
        const auto& filename = std::string(fileNameBuffer);
        return aoFileDialogInternal.filterManager.replaceExtentionWithCurrentFilterIfNeeded(filename, aFlag);
    }
    return "";  // directory mode
}

std::string IGFD::FileManager::getResultingFilePathName(FileDialogInternal& aoFileDialogInternal, IGFD_ResultMode aFlag) {
    if (!dialogDirectoryMode) {  // if not directory mode
        auto result                = getResultingPath();
        const auto& file_path_name = getResultingFileName(aoFileDialogInternal, aFlag);
        if (!file_path_name.empty()) {
            if (mp_fileSystem != nullptr && file_path_name.find(IGFD::Utils::GetPathSeparator()) != std::string::npos &&  // check if a path
                mp_fileSystem->isFileExist(file_path_name)) {                                                             // do that only if filename is a path, not only a file name
                result = file_path_name;                                                                                    // #144, exist file, so absolute, so return it (maybe set by user in inputText)
            } else {                                                                                                        // #144, else concate path with current filename
#ifdef _IGFD_UNIX_
                if (fsRoot != result)
#endif  // _IGFD_UNIX_
                {
                    result += IGFD::Utils::GetPathSeparator();
                }
                result += file_path_name;
            }
        }

        return result;  // file mode
    }
    return "";  // directory mode
}

std::map<std::string, std::string> IGFD::FileManager::getResultingSelection(FileDialogInternal& aoFileDialogInternal, IGFD_ResultMode aFlag) {
    std::map<std::string, std::string> res;
    const auto& result_path = getResultingPath();
    if (!m_selectedFileNames.empty()) {
        for (const auto& selectedFileName : m_selectedFileNames) {
            auto result = result_path;
#ifdef _IGFD_UNIX_
            if (fsRoot != result)
#endif  // _IGFD_UNIX_
            {
                result += IGFD::Utils::GetPathSeparator();
            }
            result += aoFileDialogInternal.filterManager.replaceExtentionWithCurrentFilterIfNeeded(selectedFileName, aFlag);
            res[selectedFileName] = result;
        }
    } else {                                                     // opened directory with no selection
        if (aoFileDialogInternal.fileManager.dialogDirectoryMode) {  // directory mode
            res["."] = result_path;
        }
    }
    return res;
}

void IGFD::FileDialogInternal::newFrame() {
    canWeContinue              = true;   // reset flag for possibily validate the dialog
    isOk                       = false;  // reset dialog result
    fileManager.devicesClicked = false;
    fileManager.pathClicked    = false;

    needToExitDialog = false;

#ifdef USE_DIALOG_EXIT_WITH_KEY
    if (ImGui::IsKeyPressed(IGFD_EXIT_KEY)) {
        // we do that here with the data's defined at the last frame
        // because escape key can quit input activation and at the end of the frame all flag will be false
        // so we will detect nothing
        if (!(fileManager.inputPathActivated || searchManager.searchInputIsActive || fileInputIsActive || fileListViewIsActive)) {
            needToExitDialog = true;  // need to quit dialog
        }
    } else
#endif
    {
        searchManager.searchInputIsActive = false;
        fileInputIsActive                 = false;
        fileListViewIsActive              = false;
    }
}

void IGFD::FileDialogInternal::endFrame() {
    // directory change
    if (fileManager.pathClicked) {
        fileManager.openCurrentPath(*this);
    }

    if (fileManager.devicesClicked) {
        if (fileManager.getDevices()) {
            fileManager.applyFilteringOnFileList(*this);
        }
    }

    if (fileManager.inputPathActivated) {
        auto gio = ImGui::GetIO();
        if (ImGui::IsKeyReleased(ImGuiKey_Enter)) {
            fileManager.setCurrentPath(std::string(fileManager.inputPathBuffer));
            fileManager.openCurrentPath(*this);
            fileManager.inputPathActivated = false;
        }
        if (ImGui::IsKeyReleased(ImGuiKey_Escape)) {
            fileManager.inputPathActivated = false;
        }
    }

    if (ImGui::IsKeyDown(ImGuiMod_Ctrl)) {
        if (ImGui::IsKeyDown(SelectAllFilesKey)) {
            fileManager.selectAllFileNames();
        }
    }
}

void IGFD::FileDialogInternal::resetForNewDialog() {
}

void IGFD::FileDialogInternal::configureDialog(const std::string& aKey, const std::string& aTitle, const char* aFilters, const FileDialogConfig& aConfig) {
    m_dialogConfig = aConfig;
    resetForNewDialog();
    dialogKey   = aKey;
    dialogTitle = aTitle;

    // treatment
    if (m_dialogConfig.sidePane == nullptr) {
        m_dialogConfig.sidePaneWidth = 0.0f;
    }

    std::string fileNameToCover;  // the file of filePathName, its covering filter is preselected
    if (m_dialogConfig.filePathName.empty()) {
        if (m_dialogConfig.path.empty()) {
            fileManager.dialogPath = fileManager.getCurrentPath();
        } else {
            fileManager.dialogPath = m_dialogConfig.path;
        }
        fileManager.setCurrentPath(m_dialogConfig.path);
        fileManager.setDefaultFileName(m_dialogConfig.fileName);
        filterManager.dialogDefaultExt.clear();
    } else {
        auto ps = fileManager.getFileSystemInstance()->parsePathFileName(m_dialogConfig.filePathName);
        if (ps.isOk) {
            fileManager.dialogPath = ps.path;
            fileManager.setDefaultFileName(ps.name);
            filterManager.dialogDefaultExt = "." + ps.ext;
            fileNameToCover                = ps.ext.empty() ? ps.name : ps.name + "." + ps.ext;
        } else {
            fileManager.dialogPath = fileManager.getCurrentPath();
            fileManager.setDefaultFileName("");
            filterManager.dialogDefaultExt.clear();
        }
    }

    filterManager.parseFilters(aFilters);
    if (!fileNameToCover.empty()) {
        filterManager.setSelectedFilterCoveringFile(fileNameToCover, (m_dialogConfig.flags & ImGuiFileDialogFlags_CaseInsensitiveExtentionFiltering) != 0);
    } else {
        filterManager.setSelectedFilterWithExt(filterManager.dialogDefaultExt);
    }
    // the explicit combo index wins over filePathName and over the filter remembered from the last opening
    if ((aFilters != nullptr) && (m_dialogConfig.defaultFilterIdx != -1)) {
        if (!filterManager.setSelectedFilterAt(m_dialogConfig.defaultFilterIdx)) {
            IGFD_COUT << "IGFD : defaultFilterIdx " << m_dialogConfig.defaultFilterIdx << " is out of the filter combo range, ignored" << std::endl;
        }
    }
    fileManager.setCurrentPath(fileManager.dialogPath);
    fileManager.dialogDirectoryMode     = (aFilters == nullptr);
    fileManager.clearAll();
    setDisplayMode(m_dialogConfig.displayMode, DisplayModeLadder::DefaultZoom());
    showDialog = true;
}

bool IGFD::DisplayModeLadder::IsTableMode(IGFD_DisplayMode aMode) {
    return (aMode == IGFD_DisplayMode_Details) || (aMode == IGFD_DisplayMode_Thumbnails);
}

bool IGFD::DisplayModeLadder::HasZoom(IGFD_DisplayMode aMode) {
    return ((aMode >= IGFD_DisplayMode_ExtraLargeIcons) && (aMode <= IGFD_DisplayMode_SmallIcons)) || (aMode == IGFD_DisplayMode_Thumbnails);
}

uint32_t IGFD::DisplayModeLadder::ZoomCount(IGFD_DisplayMode aMode) {
    return HasZoom(aMode) ? 3U : 1U;
}

uint32_t IGFD::DisplayModeLadder::DefaultZoom() {
    return 1U;
}

int32_t IGFD::DisplayModeLadder::IconSize(IGFD_DisplayMode aMode, uint32_t aZoom) {
    // each zoom ladder goes from small to big, the four icon ladders chain without overlap
    static const int32_t s_extraLargeIcons[3] = {160, 208, 256};
    static const int32_t s_largeIcons[3]      = {80, 96, 112};
    static const int32_t s_mediumIcons[3]     = {32, 48, 64};
    static const int32_t s_smallIcons[3]      = {16, 20, 24};
    static const int32_t s_thumbnails[3]      = {32, 48, 64};
    const auto zoom = (aZoom < ZoomCount(aMode)) ? aZoom : DefaultZoom();
    switch (aMode) {
        case IGFD_DisplayMode_ExtraLargeIcons: return s_extraLargeIcons[zoom];
        case IGFD_DisplayMode_LargeIcons: return s_largeIcons[zoom];
        case IGFD_DisplayMode_MediumIcons: return s_mediumIcons[zoom];
        case IGFD_DisplayMode_SmallIcons: return s_smallIcons[zoom];
        case IGFD_DisplayMode_Thumbnails: return s_thumbnails[zoom];
        case IGFD_DisplayMode_Tiles:
        case IGFD_DisplayMode_Content: return 48;
        default: return 16;  // list and details
    }
}

int32_t IGFD::DisplayModeLadder::StepCount() {
    int32_t count = 0;
    for (int32_t mode = 0; mode < IGFD_DisplayMode_Count; ++mode) {
        count += static_cast<int32_t>(ZoomCount(mode));
    }
    return count;
}

int32_t IGFD::DisplayModeLadder::StepOf(IGFD_DisplayMode aMode, uint32_t aZoom) {
    const auto mode = ((aMode >= 0) && (aMode < IGFD_DisplayMode_Count)) ? aMode : static_cast<IGFD_DisplayMode>(IGFD_DisplayMode_Details);
    int32_t step    = 0;
    for (int32_t modeIdx = 0; modeIdx < mode; ++modeIdx) {
        step += static_cast<int32_t>(ZoomCount(modeIdx));
    }
    if (HasZoom(mode)) {
        const auto zoom = (aZoom < ZoomCount(mode)) ? aZoom : DefaultZoom();
        step += static_cast<int32_t>(ZoomCount(mode) - 1U - zoom);  // the biggest zoom comes first
    }
    return step;
}

void IGFD::DisplayModeLadder::FromStep(int32_t aStep, IGFD_DisplayMode& aoMode, uint32_t& aoZoom) {
    auto remaining = ImClamp(aStep, 0, StepCount() - 1);
    for (int32_t modeIdx = 0; modeIdx < IGFD_DisplayMode_Count; ++modeIdx) {
        const auto steps = static_cast<int32_t>(ZoomCount(modeIdx));
        if (remaining < steps) {
            aoMode = modeIdx;
            if (HasZoom(modeIdx)) {
                aoZoom = ZoomCount(modeIdx) - 1U - static_cast<uint32_t>(remaining);
            }
            return;  // a mode without zoom keeps the zoom it had, it rules nothing there
        }
        remaining -= steps;
    }
    aoMode = IGFD_DisplayMode_Details;
}

void IGFD::FileDialogInternal::setDisplayMode(IGFD_DisplayMode aMode, uint32_t aZoom) {
    displayMode = ((aMode >= 0) && (aMode < IGFD_DisplayMode_Count)) ? aMode : static_cast<IGFD_DisplayMode>(IGFD_DisplayMode_Details);
    if (DisplayModeLadder::HasZoom(displayMode)) {
        displayZoom = (aZoom < DisplayModeLadder::ZoomCount(displayMode)) ? aZoom : DisplayModeLadder::DefaultZoom();
    } else {
        displayZoom = aZoom;  // kept for the next mode with a zoom
    }
}

void IGFD::FileDialogInternal::stepDisplayMode(int32_t aStepDelta) {
    auto mode = displayMode;
    auto zoom = displayZoom;
    DisplayModeLadder::FromStep(DisplayModeLadder::StepOf(displayMode, displayZoom) + aStepDelta, mode, zoom);
    setDisplayMode(mode, zoom);
}

const IGFD::FileDialogConfig& IGFD::FileDialogInternal::getDialogConfig() const {
    return m_dialogConfig;
}

IGFD::FileDialogConfig& IGFD::FileDialogInternal::getDialogConfigRef() {
    return m_dialogConfig;
}

IGFD::ThumbnailFeature::ThumbnailFeature() = default;

IGFD::ThumbnailFeature::~ThumbnailFeature() = default;

void IGFD::ThumbnailFeature::m_newThumbnailFrame(FileDialogInternal& aoFileDialogInternal) {
#ifdef USE_THUMBNAILS
    ++m_frameIndex;
    m_fileSystemPtr  = aoFileDialogInternal.fileManager.getFileSystemInstance();
    m_gpuTexturesPtr = &aoFileDialogInternal.gpuTextures;
    if (m_threaded) {
        m_startThumbnailFileDatasExtraction();
    }
    m_applyThumbnailResults();
#else
    (void)aoFileDialogInternal;
#endif
}

void IGFD::ThumbnailFeature::m_endThumbnailFrame(FileDialogInternal& aoFileDialogInternal) {
#ifdef USE_THUMBNAILS
    m_gpuTexturesPtr = &aoFileDialogInternal.gpuTextures;
    m_evictUnseenThumbnails(false);
#else
    (void)aoFileDialogInternal;
#endif
}

void IGFD::ThumbnailFeature::m_quitThumbnailFrame(FileDialogInternal& aoFileDialogInternal) {
#ifdef USE_THUMBNAILS
    m_gpuTexturesPtr = &aoFileDialogInternal.gpuTextures;
    m_stopThumbnailFileDatasExtraction();
    m_evictUnseenThumbnails(true);
    {
        std::lock_guard<std::mutex> resultsLock(m_resultsMutex);
        m_results.clear();
    }
    m_countRequested = 0U;
    m_countDone      = 0U;
#else
    (void)aoFileDialogInternal;
#endif
}

#ifdef USE_THUMBNAILS
void IGFD::ThumbnailFeature::m_startThumbnailFileDatasExtraction() {
    const bool isRunning = mp_thumbnailGenerationThread.use_count() && mp_thumbnailGenerationThread->joinable();
    if (!isRunning && (m_fileSystemPtr != nullptr)) {
        m_stopRequested = false;
        // the file system is given once : the thread never reads a member the ui thread writes
        mp_thumbnailGenerationThread = std::shared_ptr<std::thread>(new std::thread(&IGFD::ThumbnailFeature::m_threadThumbnailFileDatasExtractionFunc, this, m_fileSystemPtr), [this](std::thread* apObjPtr) {
            {
                std::lock_guard<std::mutex> requestsLock(m_requestsMutex);
                m_stopRequested = true;
            }
            m_requestsCv.notify_all();
            if (apObjPtr != nullptr) {
                apObjPtr->join();
                delete apObjPtr;
            }
        });
    }
}

bool IGFD::ThumbnailFeature::m_stopThumbnailFileDatasExtraction() {
    const bool isRunning = mp_thumbnailGenerationThread.use_count() && mp_thumbnailGenerationThread->joinable();
    if (isRunning) {
        mp_thumbnailGenerationThread.reset();  // the deleter asks the stop and joins
    }
    return isRunning;
}

void IGFD::ThumbnailFeature::m_threadThumbnailFileDatasExtractionFunc(IFileSystem* apFileSystem) {
    while (true) {
        ThumbnailRequest request;
        {
            std::unique_lock<std::mutex> requestsLock(m_requestsMutex);
            m_requestsCv.wait(requestsLock, [this]() { return m_stopRequested.load() || !m_requests.empty(); });
            if (m_stopRequested) {
                break;
            }
            request = m_requests.front();
            m_requests.pop_front();
        }
        ThumbnailResult result;
        result.target = request.target;
        result.token  = request.token;
        m_decodeThumbnail(apFileSystem, request.filePathName, result);  // a failed decode hands back an empty image
        std::lock_guard<std::mutex> resultsLock(m_resultsMutex);
        m_results.push_back(result);
    }
}

bool IGFD::ThumbnailFeature::m_decodeThumbnail(IFileSystem* apFileSystem, const std::string& aPathFileName, ThumbnailResult& aoResult) {
    aoResult.pixels.clear();
    aoResult.width  = 0;
    aoResult.height = 0;
    std::vector<uint8_t> bytes;
    if ((apFileSystem == nullptr) || !apFileSystem->readFileBytes(aPathFileName, bytes) || bytes.empty()) {
        return false;
    }
    int width            = 0;
    int height           = 0;
    int channels         = 0;
    uint8_t* sourcePixels = stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &channels, STBI_rgb_alpha);
    if (sourcePixels == nullptr) {
        return false;
    }
    bool decoded = false;
    if ((width > 0) && (height > 0)) {
        // the longest side fits the decode size, the ratio is kept ; a smaller image keeps its size
        const int32_t longestSide = ImMax(width, height);
        int32_t targetWidth       = width;
        int32_t targetHeight      = height;
        if (longestSide > thumbnailsDecodeSize) {
            targetWidth  = ImMax(1, static_cast<int32_t>((static_cast<int64_t>(width) * thumbnailsDecodeSize) / longestSide));
            targetHeight = ImMax(1, static_cast<int32_t>((static_cast<int64_t>(height) * thumbnailsDecodeSize) / longestSide));
        }
        aoResult.pixels.resize(static_cast<size_t>(targetWidth) * static_cast<size_t>(targetHeight) * 4U);
        if ((targetWidth == width) && (targetHeight == height)) {
            std::memcpy(aoResult.pixels.data(), sourcePixels, aoResult.pixels.size());
            decoded = true;
        } else {
            decoded = (stbir_resize_uint8_linear(sourcePixels, width, height, 0, aoResult.pixels.data(), targetWidth, targetHeight, 0, stbir_pixel_layout::STBIR_RGBA) != nullptr);
        }
        if (decoded) {
            aoResult.width  = targetWidth;
            aoResult.height = targetHeight;
        } else {
            aoResult.pixels.clear();
        }
    }
    stbi_image_free(sourcePixels);
    return decoded;
}

void IGFD::ThumbnailFeature::m_applyThumbnailResult(ThumbnailResult& aoResult) {
    ++m_countDone;
    if (!aoResult.target.use_count()) {
        return;
    }
    auto& thumbnail = aoResult.target->thumbnailInfo;
    // a result for an entry released meanwhile, or asked again since, is stale
    if (!thumbnail.isLoadingOrLoaded || (thumbnail.requestToken != aoResult.token) || aoResult.pixels.empty() || (m_gpuTexturesPtr == nullptr)) {
        return;
    }
    GpuTextureQueue::TextureToCreate texture;
    texture.owner  = aoResult.target.get();
    texture.width  = aoResult.width;
    texture.height = aoResult.height;
    texture.pixels.swap(aoResult.pixels);
    const auto targetPtr = aoResult.target;
    const auto token     = aoResult.token;
    const auto width     = aoResult.width;
    const auto height    = aoResult.height;
    texture.onCreated    = [targetPtr, token, width, height](ImTextureID aTextureId) -> bool {
        auto& createdThumbnail = targetPtr->thumbnailInfo;
        if (!createdThumbnail.isLoadingOrLoaded || (createdThumbnail.requestToken != token)) {
            return false;  // released or asked again meanwhile
        }
        createdThumbnail.textureID        = aTextureId;
        createdThumbnail.textureWidth     = width;
        createdThumbnail.textureHeight    = height;
        createdThumbnail.isReadyToDisplay = 1;
        return true;
    };
    m_gpuTexturesPtr->addTextureToCreate(std::move(texture));
}

void IGFD::ThumbnailFeature::m_applyThumbnailResults() {
    std::list<ThumbnailResult> results;
    {
        std::lock_guard<std::mutex> resultsLock(m_resultsMutex);
        results.swap(m_results);
    }
    for (auto& result : results) {
        m_applyThumbnailResult(result);
    }
    if (m_countDone >= m_countRequested) {
        m_countRequested = 0U;  // nothing pending : the progress starts again from zero
        m_countDone      = 0U;
    }
}

void IGFD::ThumbnailFeature::m_releaseThumbnail(const std::shared_ptr<FileInfos>& apFileInfos) {
    auto& thumbnail = apFileInfos->thumbnailInfo;
    {
        // a pending decode is dropped, its result would be stale anyway
        std::lock_guard<std::mutex> requestsLock(m_requestsMutex);
        const auto countBefore = m_requests.size();
        m_requests.remove_if([&apFileInfos](const ThumbnailRequest& aRequest) { return aRequest.target == apFileInfos; });
        m_countDone += static_cast<uint32_t>(countBefore - m_requests.size());
    }
    if (m_gpuTexturesPtr != nullptr) {
        m_gpuTexturesPtr->dropOwner(apFileInfos.get());  // an image decoded but not uploaded yet never reaches the gpu
        if (thumbnail.isReadyToDisplay) {
            m_gpuTexturesPtr->addTextureToDestroy(thumbnail.textureID);
        }
    }
    thumbnail = IGFD_Thumbnail_Info();
}

void IGFD::ThumbnailFeature::m_evictUnseenThumbnails(bool aEvictAll) {
    static const uint32_t s_keepFrames = 2U;  // an entry stays alive a couple of frames after it left the view (no blinking)
    for (auto it = m_liveThumbnails.begin(); it != m_liveThumbnails.end();) {
        const auto& infosPtr = *it;
        const bool unseen    = (m_frameIndex - infosPtr->thumbnailInfo.lastSeenFrame) > s_keepFrames;
        if (aEvictAll || unseen) {
            m_releaseThumbnail(infosPtr);
            it = m_liveThumbnails.erase(it);
        } else {
            ++it;
        }
    }
}

void IGFD::ThumbnailFeature::m_variadicProgressBar(float aFraction, const ImVec2& aSizeArg, const char* aFmt, ...) {
    va_list args;
    va_start(args, aFmt);
    char tempBuffer[512];
    const int written = vsnprintf(tempBuffer, 511, aFmt, args);
    va_end(args);
    if (written > 0) {
        ImGui::ProgressBar(aFraction, aSizeArg, tempBuffer);
    }
}

void IGFD::ThumbnailFeature::m_drawThumbnailGenerationProgress() {
    if ((m_countRequested > 0U) && (m_countDone < m_countRequested)) {
        const auto progress = static_cast<float>(static_cast<double>(m_countDone) / static_cast<double>(m_countRequested));
        m_variadicProgressBar(progress, ImVec2(50, 0), "%u/%u", m_countDone, m_countRequested);
        ImGui::SameLine();
    }
}

bool IGFD::ThumbnailFeature::m_isThumbnailFile(const FileInfos& aFileInfos) {
    //|| file->fileExtLevels == ".hdr" => format float so in few times
    return aFileInfos.fileType.isFile() && aFileInfos.searchForExts(".png,.bmp,.tga,.jpg,.jpeg,.gif,.psd,.pic,.ppm,.pgm", true);
}

void IGFD::ThumbnailFeature::m_touchThumbnail(const std::shared_ptr<FileInfos>& apFileInfos) {
    if (!apFileInfos.use_count() || !m_isThumbnailFile(*apFileInfos)) {
        return;
    }
    auto& thumbnail         = apFileInfos->thumbnailInfo;
    thumbnail.lastSeenFrame = m_frameIndex;
    if (thumbnail.isLoadingOrLoaded) {
        return;  // asked once, kept alive by this touch
    }
    thumbnail.isLoadingOrLoaded = 1;
    thumbnail.requestToken      = ++m_nextToken;
    if (thumbnail.requestToken == 0U) {
        thumbnail.requestToken = ++m_nextToken;  // 0 means no request
    }
    m_liveThumbnails.push_back(apFileInfos);
    ++m_countRequested;
    ThumbnailRequest request;
    request.target       = apFileInfos;
    request.filePathName = apFileInfos->filePath + IGFD::Utils::GetPathSeparator() + apFileInfos->fileNameExt;
    request.token        = thumbnail.requestToken;
    if (m_threaded) {
        {
            std::lock_guard<std::mutex> requestsLock(m_requestsMutex);
            m_requests.push_back(request);
        }
        m_requestsCv.notify_one();
    } else {
        ThumbnailResult result;
        result.target = request.target;
        result.token  = request.token;
        m_decodeThumbnail(m_fileSystemPtr, request.filePathName, result);
        m_applyThumbnailResult(result);
    }
}

void IGFD::ThumbnailFeature::setThumbnailsThreaded(bool aThreaded) {
    if (!aThreaded) {
        m_stopThumbnailFileDatasExtraction();
    }
    m_threaded = aThreaded;
}
#endif  // USE_THUMBNAILS

#ifdef IGFD_USE_GPU_TEXTURES
IGFD::GpuTextureQueue::GpuTextureQueue() {
#ifdef GPU_PROVIDER_OVERRIDE
    // std::make_unique is not available un cpp11
    mp_gpuProvider = std::unique_ptr<GPU_PROVIDER_OVERRIDE>(new GPU_PROVIDER_OVERRIDE());
#endif  // GPU_PROVIDER_OVERRIDE
}

IGFD::IGpuProvider* IGFD::GpuTextureQueue::getGpuProviderInstance() const {
    return mp_gpuProvider.get();
}

void IGFD::GpuTextureQueue::addTextureToCreate(TextureToCreate&& aoTexture) {
    std::lock_guard<std::mutex> texturesLock(m_texturesMutex);
    m_texturesToCreate.push_back(std::move(aoTexture));
}

void IGFD::GpuTextureQueue::dropOwner(const void* aOwner) {
    std::lock_guard<std::mutex> texturesLock(m_texturesMutex);
    m_texturesToCreate.remove_if([aOwner](const TextureToCreate& aTexture) { return aTexture.owner == aOwner; });
}

void IGFD::GpuTextureQueue::addTextureToDestroy(ImTextureID aTextureId) {
    std::lock_guard<std::mutex> texturesLock(m_texturesMutex);
    m_texturesToDestroy.push_back(aTextureId);
}

void IGFD::GpuTextureQueue::manageGPUTextures() {
    std::list<TextureToCreate> texturesToCreate;
    std::list<ImTextureID> texturesToDestroy;
    {
        // the gpu calls run out of the lock : the cpu zone never waits for the gpu
        std::lock_guard<std::mutex> texturesLock(m_texturesMutex);
        texturesToCreate.swap(m_texturesToCreate);
        texturesToDestroy.swap(m_texturesToDestroy);
    }
    auto* gpuProviderPtr = mp_gpuProvider.get();
    if (gpuProviderPtr == nullptr) {
        // no texture can be made : the pixels are dropped, the entries stay without image
        if ((!texturesToCreate.empty() || !texturesToDestroy.empty()) && !m_missingProviderTold) {
            m_missingProviderTold = true;
            IGFD_COUT << "IGFD : no gpu provider to create the textures, see CUSTOM_GPU_PROVIDER_INCLUDE" << std::endl;
        }
        return;
    }
    for (auto& texture : texturesToCreate) {
        GpuTextureDatas datas;
        datas.pixels          = texture.pixels.data();
        datas.width           = texture.width;
        datas.height          = texture.height;
        ImTextureID textureId = {};
        if (gpuProviderPtr->createTexture(datas, textureId)) {
            if (!texture.onCreated || !texture.onCreated(textureId)) {
                gpuProviderPtr->destroyTexture(textureId);  // not wanted anymore
            }
        }
    }
    for (const auto& textureId : texturesToDestroy) {
        gpuProviderPtr->destroyTexture(textureId);
    }
}

#endif  // IGFD_USE_GPU_TEXTURES

#ifdef USE_SYSTEM_ICONS
namespace {

// the request of a provider for the type of an entry : a neutral name holding only what makes the type
// (a real name like ".." or "C:" would give another icon than the one of its type)
IGFD::SystemIconRequest makeSystemIconRequest(const IGFD::FileInfos& aInfos, int32_t aSize) {
    IGFD::SystemIconRequest request;
    request.isDirectory  = aInfos.fileType.isDir();
    request.pathFileName = request.isDirectory ? std::string("folder") : (std::string("file") + aInfos.fileExtLevels[0]);
    request.size         = aSize;
    return request;
}

// a drive of the devices list ("C:")
bool isDriveEntry(const IGFD::FileInfos& aInfos) {
    return aInfos.fileType.isDir() && (aInfos.fileNameExt.size() == 2U) && (aInfos.fileNameExt[1] == ':');
}

}  // namespace

int32_t IGFD::SystemIconCache::SizeBucket(int32_t aSize) {
    // the sizes the shells hold an artwork for
    static const int32_t s_buckets[] = {16, 32, 48, 256};
    for (const auto& bucket : s_buckets) {
        if (aSize <= bucket) {
            return bucket;
        }
    }
    return 256;
}

std::string IGFD::SystemIconCache::TypeKey(const FileInfos& aInfos) {
    if (aInfos.fileType.isDir()) {
        return "<dir>";
    }
    if (aInfos.fileType.isLinkToUnknown()) {
        return "<link>";
    }
    if (aInfos.fileExtLevelsOptimized[0].empty()) {
        return "<file>";
    }
    return aInfos.fileExtLevelsOptimized[0];
}

IGFD::SystemIconCache::SystemIconCache() {
#ifdef SYSTEM_ICON_PROVIDER_OVERRIDE
    // std::make_unique is not available un cpp11
    mp_systemIconProvider = std::unique_ptr<SYSTEM_ICON_PROVIDER_OVERRIDE>(new SYSTEM_ICON_PROVIDER_OVERRIDE());
#endif  // SYSTEM_ICON_PROVIDER_OVERRIDE
}

IGFD::ISystemIconProvider* IGFD::SystemIconCache::getSystemIconProviderInstance() const {
    return mp_systemIconProvider.get();
}

const IGFD::SystemIconCache::SystemIcon* IGFD::SystemIconCache::getIcon(const FileInfos& aInfos, int32_t aSize, GpuTextureQueue& aoGpuTextures) {
    if (isDriveEntry(aInfos)) {
        return getPathIcon(aInfos.fileNameExt + IGFD::Utils::GetPathSeparator(), aSize, aoGpuTextures);  // a drive of the devices list
    }
    const int32_t bucket = SizeBucket(aSize);
    return m_getIcon(TypeKey(aInfos) + "|" + std::to_string(bucket), makeSystemIconRequest(aInfos, bucket), aoGpuTextures);
}

const IGFD::SystemIconCache::SystemIcon* IGFD::SystemIconCache::getPathIcon(const std::string& aPath, int32_t aSize, GpuTextureQueue& aoGpuTextures) {
    SystemIconRequest request;
    request.pathFileName = aPath;
    request.isDirectory  = true;
    request.isSpecific   = true;
    request.size         = SizeBucket(aSize);
    return m_getIcon("<path>" + aPath + "|" + std::to_string(request.size), request, aoGpuTextures);
}

const IGFD::SystemIconCache::SystemIcon* IGFD::SystemIconCache::m_getIcon(const std::string& aKey, const SystemIconRequest& aRequest, GpuTextureQueue& aoGpuTextures) {
    auto& iconPtr = m_icons[aKey];
    if (iconPtr == nullptr) {
        // asked once per key : a type without icon is not asked again
        iconPtr = std::make_shared<SystemIcon>();
        SystemIconImage image;
        if ((mp_systemIconProvider != nullptr) && mp_systemIconProvider->iconForFile(aRequest, image) &&  //
            (image.width > 0) && (image.height > 0) && (image.pixels.size() == static_cast<size_t>(image.width) * static_cast<size_t>(image.height) * 4U)) {
            GpuTextureQueue::TextureToCreate texture;
            texture.owner  = iconPtr.get();
            texture.width  = image.width;
            texture.height = image.height;
            texture.pixels.swap(image.pixels);
            const std::weak_ptr<SystemIcon> iconWeak = iconPtr;
            const auto width                         = image.width;
            const auto height                        = image.height;
            texture.onCreated                        = [iconWeak, width, height](ImTextureID aTextureId) -> bool {
                const auto createdIconPtr = iconWeak.lock();
                if (createdIconPtr == nullptr) {
                    return false;  // the cache was cleared meanwhile
                }
                createdIconPtr->textureId = aTextureId;
                createdIconPtr->width     = width;
                createdIconPtr->height    = height;
                createdIconPtr->isReady   = true;
                return true;
            };
            aoGpuTextures.addTextureToCreate(std::move(texture));
        }
    }
    return iconPtr->isReady ? iconPtr.get() : nullptr;
}

bool IGFD::SystemIconCache::getTypeName(const FileInfos& aInfos, std::string& aoTypeName) {
    const auto key = TypeKey(aInfos);
    auto it        = m_typeNames.find(key);
    if (it == m_typeNames.end()) {
        TypeName typeName;
        typeName.isFound = (mp_systemIconProvider != nullptr) && mp_systemIconProvider->typeNameForFile(makeSystemIconRequest(aInfos, 0), typeName.name) && !typeName.name.empty();
        it               = m_typeNames.insert(std::make_pair(key, typeName)).first;
    }
    if (!it->second.isFound) {
        return false;
    }
    aoTypeName = it->second.name;
    return true;
}

void IGFD::SystemIconCache::clear(GpuTextureQueue& aoGpuTextures) {
    for (const auto& icon : m_icons) {
        aoGpuTextures.dropOwner(icon.second.get());  // an icon not uploaded yet never reaches the gpu
        if (icon.second->isReady) {
            aoGpuTextures.addTextureToDestroy(icon.second->textureId);
        }
    }
    m_icons.clear();
    m_typeNames.clear();
}

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>        // IMAGELISTDRAWPARAMS / IMAGEINFO / ILD_* : commoncontrols.h needs them first
#include <commoncontrols.h>  // IImageList + SHGetImageList : the big shell icons
#ifdef _MSC_VER
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#endif  // _MSC_VER

namespace {

// a shell icon to rgba8 : GetDIBits writes bgra, swapped in place. an icon without alpha (all zero) is opaque
bool winIconToRgba(HICON aIcon, IGFD::SystemIconImage& aoImage) {
    ICONINFO iconInfo;
    std::memset(&iconInfo, 0, sizeof(iconInfo));
    if (GetIconInfo(aIcon, &iconInfo) == 0) {
        return false;
    }
    BITMAP colorBitmap;
    std::memset(&colorBitmap, 0, sizeof(colorBitmap));
    bool isConverted = false;
    if ((iconInfo.hbmColor != nullptr) && (GetObject(iconInfo.hbmColor, sizeof(colorBitmap), &colorBitmap) != 0) &&  //
        (colorBitmap.bmWidth > 0) && (colorBitmap.bmHeight > 0)) {
        const int32_t width  = colorBitmap.bmWidth;
        const int32_t height = colorBitmap.bmHeight;
        BITMAPINFO bitmapInfo;
        std::memset(&bitmapInfo, 0, sizeof(bitmapInfo));
        bitmapInfo.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
        bitmapInfo.bmiHeader.biWidth       = width;
        bitmapInfo.bmiHeader.biHeight      = -height;  // top-down
        bitmapInfo.bmiHeader.biPlanes      = 1;
        bitmapInfo.bmiHeader.biBitCount    = 32;
        bitmapInfo.bmiHeader.biCompression = BI_RGB;
        aoImage.width                      = width;
        aoImage.height                     = height;
        aoImage.pixels.assign(static_cast<size_t>(width) * static_cast<size_t>(height) * 4U, 0U);
        HDC deviceContext = GetDC(nullptr);
        if (deviceContext != nullptr) {
            if (GetDIBits(deviceContext, iconInfo.hbmColor, 0, static_cast<UINT>(height), aoImage.pixels.data(), &bitmapInfo, DIB_RGB_COLORS) != 0) {
                bool hasAlpha = false;
                for (size_t byteIdx = 3U; byteIdx < aoImage.pixels.size(); byteIdx += 4U) {
                    if (aoImage.pixels[byteIdx] != 0U) {
                        hasAlpha = true;
                        break;
                    }
                }
                for (size_t byteIdx = 0U; (byteIdx + 3U) < aoImage.pixels.size(); byteIdx += 4U) {
                    const uint8_t blue             = aoImage.pixels[byteIdx];
                    aoImage.pixels[byteIdx]        = aoImage.pixels[byteIdx + 2U];
                    aoImage.pixels[byteIdx + 2U]   = blue;
                    if (!hasAlpha) {
                        aoImage.pixels[byteIdx + 3U] = 255U;
                    }
                }
                isConverted = true;
            }
            ReleaseDC(nullptr, deviceContext);
        }
    }
    if (iconInfo.hbmColor != nullptr) {
        DeleteObject(iconInfo.hbmColor);
    }
    if (iconInfo.hbmMask != nullptr) {
        DeleteObject(iconInfo.hbmMask);
    }
    return isConverted;
}

// the shell image list holding icons at least as big as the ask (SHGFI_LARGEICON stops at 32 px, blurry once scaled up)
int winShellImageListForSize(int32_t aSize) {
    if (aSize > 48) {
        return SHIL_JUMBO;  // 256
    }
    if (aSize > 32) {
        return SHIL_EXTRALARGE;  // 48
    }
    if (aSize > 16) {
        return SHIL_LARGE;  // 32
    }
    return SHIL_SMALL;  // 16
}

// the icon aIconIndex of a sized shell image list, false when the list is not available (the caller falls back on SHGFI_ICON)
bool winIconFromShellImageList(int aShellImageList, int aIconIndex, IGFD::SystemIconImage& aoImage) {
    IImageList* imageListPtr = nullptr;
    if (FAILED(SHGetImageList(aShellImageList, IID_IImageList, reinterpret_cast<void**>(&imageListPtr))) || (imageListPtr == nullptr)) {
        return false;
    }
    HICON icon             = nullptr;
    const auto listResult  = imageListPtr->GetIcon(aIconIndex, ILD_TRANSPARENT, &icon);
    imageListPtr->Release();
    if (FAILED(listResult) || (icon == nullptr)) {
        return false;
    }
    const bool isConverted = winIconToRgba(icon, aoImage);
    DestroyIcon(icon);
    return isConverted;
}

}  // namespace

void IGFD::SystemIconProviderWin::CropSmallArtwork(SystemIconImage& aoImage) {
    if ((aoImage.width <= 0) || (aoImage.height <= 0) || (aoImage.pixels.size() != static_cast<size_t>(aoImage.width) * static_cast<size_t>(aoImage.height) * 4U)) {
        return;
    }
    // the extent of the visible pixels from the top left corner
    int32_t contentWidth  = 0;
    int32_t contentHeight = 0;
    for (int32_t y = 0; y < aoImage.height; ++y) {
        for (int32_t x = 0; x < aoImage.width; ++x) {
            if (aoImage.pixels[(static_cast<size_t>(y) * static_cast<size_t>(aoImage.width) + static_cast<size_t>(x)) * 4U + 3U] != 0U) {
                contentWidth  = ImMax(contentWidth, x + 1);
                contentHeight = ImMax(contentHeight, y + 1);
            }
        }
    }
    // the small icon sizes of the shell : a content held by one of them, far smaller than the image, is a small artwork
    static const int32_t s_smallSizes[] = {16, 32, 48};
    for (const auto& side : s_smallSizes) {
        if ((contentWidth > 0) && (contentWidth <= side) && (contentHeight <= side) && ((side * 2) <= aoImage.width) && ((side * 2) <= aoImage.height)) {
            std::vector<uint8_t> cropped(static_cast<size_t>(side) * static_cast<size_t>(side) * 4U, 0U);
            for (int32_t y = 0; y < side; ++y) {
                const auto srcOffset = static_cast<size_t>(y) * static_cast<size_t>(aoImage.width) * 4U;
                std::memcpy(&cropped[static_cast<size_t>(y) * static_cast<size_t>(side) * 4U], &aoImage.pixels[srcOffset], static_cast<size_t>(side) * 4U);
            }
            aoImage.pixels.swap(cropped);
            aoImage.width  = side;
            aoImage.height = side;
            return;
        }
    }
}

bool IGFD::SystemIconProviderWin::iconForFile(const SystemIconRequest& aRequest, SystemIconImage& aoImage) {
    // SHGFI_USEFILEATTRIBUTES : the icon comes from the extension (files) or the directory attribute (folders)
    // without it, the icon of this very path is read on the disk (a drive, a special folder)
    const std::wstring widePath = IGFD::Utils::UTF8Decode(aRequest.pathFileName.empty() ? std::string("file") : aRequest.pathFileName);
    const DWORD attributes      = aRequest.isSpecific ? 0U : (aRequest.isDirectory ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL);
    const UINT attributesFlag   = aRequest.isSpecific ? 0U : SHGFI_USEFILEATTRIBUTES;
    SHFILEINFOW indexInfo;
    std::memset(&indexInfo, 0, sizeof(indexInfo));
    if (SHGetFileInfoW(widePath.c_str(), attributes, &indexInfo, sizeof(indexInfo), SHGFI_SYSICONINDEX | attributesFlag) != 0) {
        if (winIconFromShellImageList(winShellImageListForSize(aRequest.size), indexInfo.iIcon, aoImage)) {
            CropSmallArtwork(aoImage);
            return true;
        }
    }
    // fallback : the plain small / large icon
    const UINT sizeFlag = (aRequest.size > 16) ? SHGFI_LARGEICON : SHGFI_SMALLICON;
    SHFILEINFOW iconInfo;
    std::memset(&iconInfo, 0, sizeof(iconInfo));
    if ((SHGetFileInfoW(widePath.c_str(), attributes, &iconInfo, sizeof(iconInfo), SHGFI_ICON | attributesFlag | sizeFlag) == 0) || (iconInfo.hIcon == nullptr)) {
        return false;
    }
    const bool isConverted = winIconToRgba(iconInfo.hIcon, aoImage);
    DestroyIcon(iconInfo.hIcon);
    return isConverted;
}

bool IGFD::SystemIconProviderWin::typeNameForFile(const SystemIconRequest& aRequest, std::string& aoTypeName) {
    // the registered type description ("PNG File", "File folder"), without touching the disk
    const std::wstring widePath = IGFD::Utils::UTF8Decode(aRequest.pathFileName.empty() ? std::string("file") : aRequest.pathFileName);
    const DWORD attributes      = aRequest.isDirectory ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    SHFILEINFOW typeInfo;
    std::memset(&typeInfo, 0, sizeof(typeInfo));
    if (SHGetFileInfoW(widePath.c_str(), attributes, &typeInfo, sizeof(typeInfo), SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES) == 0) {
        return false;
    }
    aoTypeName = IGFD::Utils::UTF8Encode(std::wstring(typeInfo.szTypeName));
    return !aoTypeName.empty();
}
#endif  // _WIN32

////////////////////////////////////////////////////////////////////////////
//// the linux provider : freedesktop icon themes + shared mime database ///
////////////////////////////////////////////////////////////////////////////
// it only reads files with '/' separators : compiled everywhere, the default provider on linux

namespace {

// the value of an environment variable, empty when it is not set
std::string linuxReadEnv(const char* aName) {
#ifdef _MSC_VER
    char* valuePtr = nullptr;
    size_t length  = 0U;
    std::string value;
    if ((_dupenv_s(&valuePtr, &length, aName) == 0) && (valuePtr != nullptr)) {
        value = valuePtr;
    }
    free(valuePtr);
    return value;
#else
    const char* valuePtr = std::getenv(aName);
    return (valuePtr != nullptr) ? std::string(valuePtr) : std::string();
#endif
}

bool linuxReadTextFile(const std::string& aPathFileName, std::string& aoText) {
    std::ifstream file(aPathFileName.c_str(), std::ios::in | std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    aoText.assign((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return true;
}

bool linuxFileExists(const std::string& aPathFileName) {
    std::ifstream file(aPathFileName.c_str(), std::ios::in | std::ios::binary);
    return file.is_open();
}

std::string linuxTrim(const std::string& aText) {
    const auto first = aText.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return std::string();
    }
    const auto last = aText.find_last_not_of(" \t\r\n");
    return aText.substr(first, last - first + 1U);
}

std::vector<std::string> linuxSplit(const std::string& aText, char aSeparator) {
    std::vector<std::string> parts;
    std::string part;
    std::stringstream stream(aText);
    while (std::getline(stream, part, aSeparator)) {
        part = linuxTrim(part);
        if (!part.empty()) {
            parts.push_back(part);
        }
    }
    return parts;
}

std::string linuxLower(const std::string& aText) {
    std::string lowered = aText;
    for (auto& character : lowered) {
        if ((character >= 'A') && (character <= 'Z')) {
            character = static_cast<char>(character - 'A' + 'a');
        }
    }
    return lowered;
}

// an ini file (index.theme, settings.ini, kdeglobals) : section -> key -> value
typedef std::map<std::string, std::map<std::string, std::string> > LinuxIniFile;

bool linuxReadIniFile(const std::string& aPathFileName, LinuxIniFile& aoIni) {
    std::string text;
    if (!linuxReadTextFile(aPathFileName, text)) {
        return false;
    }
    std::string section;
    std::string line;
    std::stringstream stream(text);
    while (std::getline(stream, line)) {
        line = linuxTrim(line);
        if (line.empty() || (line[0] == '#') || (line[0] == ';')) {
            continue;
        }
        if ((line[0] == '[') && (line.back() == ']')) {
            section = line.substr(1U, line.size() - 2U);
            continue;
        }
        const auto equalPos = line.find('=');
        if (equalPos != std::string::npos) {
            aoIni[section][linuxTrim(line.substr(0U, equalPos))] = linuxTrim(line.substr(equalPos + 1U));
        }
    }
    return true;
}

std::string linuxIniValue(const LinuxIniFile& aIni, const std::string& aSection, const std::string& aKey) {
    const auto sectionIt = aIni.find(aSection);
    if (sectionIt == aIni.end()) {
        return std::string();
    }
    const auto keyIt = sectionIt->second.find(aKey);
    return (keyIt != sectionIt->second.end()) ? keyIt->second : std::string();
}

int32_t linuxToInt(const std::string& aText, int32_t aDefault) {
    if (aText.empty()) {
        return aDefault;
    }
    return static_cast<int32_t>(std::atoi(aText.c_str()));
}

// decodes a png (stb) or an svg (nanosvg) icon file into rgba8, its longest side brought down to aSize
bool linuxLoadIcon(const std::string& aPathFileName, int32_t aSize, IGFD::SystemIconImage& aoImage) {
    const std::string extension = linuxLower(aPathFileName.substr(aPathFileName.find_last_of('.') + 1U));
    if (extension == "svg") {
        NSVGimage* svgPtr = nsvgParseFromFile(aPathFileName.c_str(), "px", 96.0f);
        if (svgPtr == nullptr) {
            return false;
        }
        bool isLoaded = false;
        if ((svgPtr->width > 0.0f) && (svgPtr->height > 0.0f)) {
            const float scale = static_cast<float>(aSize) / ImMax(svgPtr->width, svgPtr->height);
            aoImage.width     = ImMax(1, static_cast<int32_t>(svgPtr->width * scale + 0.5f));
            aoImage.height    = ImMax(1, static_cast<int32_t>(svgPtr->height * scale + 0.5f));
            aoImage.pixels.assign(static_cast<size_t>(aoImage.width) * static_cast<size_t>(aoImage.height) * 4U, 0U);
            NSVGrasterizer* rasterizerPtr = nsvgCreateRasterizer();
            if (rasterizerPtr != nullptr) {
                nsvgRasterize(rasterizerPtr, svgPtr, 0.0f, 0.0f, scale, aoImage.pixels.data(), aoImage.width, aoImage.height, aoImage.width * 4);
                nsvgDeleteRasterizer(rasterizerPtr);
                isLoaded = true;
            }
        }
        nsvgDelete(svgPtr);
        return isLoaded;
    }
    int width          = 0;
    int height         = 0;
    int channels       = 0;
    stbi_uc* pixelsPtr = stbi_load(aPathFileName.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (pixelsPtr == nullptr) {
        return false;
    }
    bool isLoaded = false;
    if ((width > 0) && (height > 0)) {
        if (ImMax(width, height) > aSize) {
            // a bigger icon than asked : brought down, its ratio kept
            const float scale = static_cast<float>(aSize) / static_cast<float>(ImMax(width, height));
            aoImage.width     = ImMax(1, static_cast<int32_t>(static_cast<float>(width) * scale + 0.5f));
            aoImage.height    = ImMax(1, static_cast<int32_t>(static_cast<float>(height) * scale + 0.5f));
            aoImage.pixels.assign(static_cast<size_t>(aoImage.width) * static_cast<size_t>(aoImage.height) * 4U, 0U);
            isLoaded = (stbir_resize_uint8_linear(pixelsPtr, width, height, 0, aoImage.pixels.data(), aoImage.width, aoImage.height, 0, STBIR_RGBA) != nullptr);
        } else {
            aoImage.width  = width;
            aoImage.height = height;
            aoImage.pixels.assign(pixelsPtr, pixelsPtr + static_cast<size_t>(width) * static_cast<size_t>(height) * 4U);
            isLoaded = true;
        }
    }
    stbi_image_free(pixelsPtr);
    return isLoaded;
}

// the xml text of a mime comment, its entities decoded
std::string linuxDecodeXml(const std::string& aText) {
    static const char* const s_entities[][2] = {{"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}, {"&amp;", "&"}};
    std::string text = aText;
    for (const auto& entity : s_entities) {
        size_t pos = 0U;
        while ((pos = text.find(entity[0], pos)) != std::string::npos) {
            text.replace(pos, std::strlen(entity[0]), entity[1]);
            pos += std::strlen(entity[1]);
        }
    }
    return text;
}

}  // namespace

IGFD::SystemIconProviderLinux::Environment IGFD::SystemIconProviderLinux::GetProcessEnvironment() {
    Environment environment;
    environment.home     = linuxReadEnv("HOME");
    environment.dataHome = linuxReadEnv("XDG_DATA_HOME");
    if (environment.dataHome.empty() && !environment.home.empty()) {
        environment.dataHome = environment.home + "/.local/share";
    }
    environment.dataDirs = linuxSplit(linuxReadEnv("XDG_DATA_DIRS"), ':');
    if (environment.dataDirs.empty()) {
        environment.dataDirs.push_back("/usr/local/share");
        environment.dataDirs.push_back("/usr/share");
    }
    environment.configHome = linuxReadEnv("XDG_CONFIG_HOME");
    if (environment.configHome.empty() && !environment.home.empty()) {
        environment.configHome = environment.home + "/.config";
    }
    return environment;
}

IGFD::SystemIconProviderLinux::SystemIconProviderLinux() : m_environment(GetProcessEnvironment()) {
}

void IGFD::SystemIconProviderLinux::setEnvironment(const Environment& aEnvironment) {
    m_environment = aEnvironment;
    m_isLoaded    = false;
    m_globs.clear();
    m_mimeIcons.clear();
    m_genericIcons.clear();
    m_themes.clear();
    m_specialFolders.clear();
}

std::vector<std::string> IGFD::SystemIconProviderLinux::m_getDataDirs() const {
    std::vector<std::string> dataDirs;
    if (!m_environment.dataHome.empty()) {
        dataDirs.push_back(m_environment.dataHome);
    }
    dataDirs.insert(dataDirs.end(), m_environment.dataDirs.begin(), m_environment.dataDirs.end());
    return dataDirs;
}

void IGFD::SystemIconProviderLinux::m_load() {
    if (m_isLoaded) {
        return;
    }
    m_isLoaded = true;
    m_loadMimeDatabase();
    m_loadThemes();
    m_loadSpecialFolders();
}

void IGFD::SystemIconProviderLinux::m_loadMimeDatabase() {
    // the first data dir wins : the data home before the system ones
    std::map<std::string, int32_t> globWeights;
    for (const auto& dataDir : m_getDataDirs()) {
        std::string text;
        if (linuxReadTextFile(dataDir + "/mime/globs2", text)) {
            // weight:mime/type:glob[:flags] ; only the plain "*.ext" globs are kept
            for (const auto& line : linuxSplit(text, '\n')) {
                if (line[0] == '#') {
                    continue;
                }
                const auto fields = linuxSplit(line, ':');
                if ((fields.size() < 3U) || (fields[2].size() < 3U) || (fields[2].compare(0U, 2U, "*.") != 0) ||
                    (fields[2].find_first_of("*?[", 2U) != std::string::npos)) {
                    continue;
                }
                const std::string extension = linuxLower(fields[2].substr(2U));
                const int32_t weight        = linuxToInt(fields[0], 50);
                const auto known            = globWeights.find(extension);
                if ((known == globWeights.end()) || (weight > known->second)) {
                    globWeights[extension] = weight;
                    m_globs[extension]     = fields[1];
                }
            }
        }
        // mime/type:icon-name
        const char* const iconFiles[] = {"/mime/icons", "/mime/generic-icons"};
        for (size_t fileIdx = 0U; fileIdx < 2U; ++fileIdx) {
            if (!linuxReadTextFile(dataDir + iconFiles[fileIdx], text)) {
                continue;
            }
            auto& icons = (fileIdx == 0U) ? m_mimeIcons : m_genericIcons;
            for (const auto& line : linuxSplit(text, '\n')) {
                const auto colonPos = line.find(':');
                if ((colonPos != std::string::npos) && (icons.find(line.substr(0U, colonPos)) == icons.end())) {
                    icons[line.substr(0U, colonPos)] = linuxTrim(line.substr(colonPos + 1U));
                }
            }
        }
    }
}

void IGFD::SystemIconProviderLinux::m_loadThemes() {
    // the theme of the session (gtk, then kde), then the usual ones, then hicolor that every theme inherits
    std::vector<std::string> names;
    LinuxIniFile ini;
    const char* const gtkFiles[] = {"/gtk-4.0/settings.ini", "/gtk-3.0/settings.ini"};
    for (const auto* gtkFile : gtkFiles) {
        ini.clear();
        if (linuxReadIniFile(m_environment.configHome + gtkFile, ini)) {
            const auto name = linuxIniValue(ini, "Settings", "gtk-icon-theme-name");
            if (!name.empty()) {
                names.push_back(name);
            }
        }
    }
    ini.clear();
    if (linuxReadIniFile(m_environment.configHome + "/kdeglobals", ini)) {
        const auto name = linuxIniValue(ini, "Icons", "Theme");
        if (!name.empty()) {
            names.push_back(name);
        }
    }
    const char* const usualNames[] = {"Adwaita", "breeze", "Papirus", "gnome"};
    for (const auto* usualName : usualNames) {
        names.push_back(usualName);
    }
    for (const auto& name : names) {
        m_loadTheme(name);
    }
    m_loadTheme("hicolor");
}

void IGFD::SystemIconProviderLinux::m_loadTheme(const std::string& aName) {
    if (aName.empty() || (aName.find('/') != std::string::npos)) {
        return;
    }
    for (const auto& theme : m_themes) {
        if (theme.name == aName) {
            return;  // once : a theme inherited by several ones, or a cycle
        }
    }
    // the folders of the theme, in the freedesktop order : the user ones first
    std::vector<std::string> bases;
    if (!m_environment.dataHome.empty()) {
        bases.push_back(m_environment.dataHome + "/icons");
    }
    if (!m_environment.home.empty()) {
        bases.push_back(m_environment.home + "/.icons");
    }
    for (const auto& dataDir : m_environment.dataDirs) {
        bases.push_back(dataDir + "/icons");
    }
    Theme theme;
    theme.name = aName;
    LinuxIniFile index;
    bool hasIndex = false;
    for (const auto& base : bases) {
        const std::string folder = base + "/" + aName;
        if (!hasIndex && linuxReadIniFile(folder + "/index.theme", index)) {
            hasIndex = true;
        }
        if (linuxFileExists(folder + "/index.theme")) {
            theme.folders.push_back(folder);
        }
    }
    if (!hasIndex) {
        return;  // not installed
    }
    for (const auto& directoryPath : linuxSplit(linuxIniValue(index, "Icon Theme", "Directories"), ',')) {
        ThemeDirectory directory;
        directory.path = directoryPath;
        if (linuxToInt(linuxIniValue(index, directoryPath, "Scale"), 1) != 1) {
            continue;  // the hidpi copies : the 1x ones are enough here
        }
        directory.size        = linuxToInt(linuxIniValue(index, directoryPath, "Size"), 0);
        directory.minSize     = linuxToInt(linuxIniValue(index, directoryPath, "MinSize"), directory.size);
        directory.maxSize     = linuxToInt(linuxIniValue(index, directoryPath, "MaxSize"), directory.size);
        directory.threshold   = linuxToInt(linuxIniValue(index, directoryPath, "Threshold"), 2);
        const auto type       = linuxIniValue(index, directoryPath, "Type");
        directory.isScalable  = (type == "Scalable");
        directory.isThreshold = (type.empty() || (type == "Threshold"));
        if (directory.size > 0) {
            theme.directories.push_back(directory);
        }
    }
    theme.inherits = linuxSplit(linuxIniValue(index, "Icon Theme", "Inherits"), ',');
    const auto inherits = theme.inherits;
    m_themes.push_back(theme);
    for (const auto& inherited : inherits) {
        if (inherited != "hicolor") {  // hicolor comes last, after every theme
            m_loadTheme(inherited);
        }
    }
}

void IGFD::SystemIconProviderLinux::m_loadSpecialFolders() {
    // XDG_DOWNLOAD_DIR="$HOME/Downloads" ... : each special folder gets its own icon
    static const char* const s_keys[][2] = {
        {"XDG_DESKTOP_DIR", "user-desktop"},
        {"XDG_DOWNLOAD_DIR", "folder-download"},
        {"XDG_DOCUMENTS_DIR", "folder-documents"},
        {"XDG_MUSIC_DIR", "folder-music"},
        {"XDG_PICTURES_DIR", "folder-pictures"},
        {"XDG_VIDEOS_DIR", "folder-videos"},
        {"XDG_TEMPLATES_DIR", "folder-templates"},
        {"XDG_PUBLICSHARE_DIR", "folder-publicshare"},
    };
    if (!m_environment.home.empty()) {
        m_specialFolders[m_environment.home] = "user-home";
    }
    std::string text;
    if (!linuxReadTextFile(m_environment.configHome + "/user-dirs.dirs", text)) {
        return;
    }
    for (const auto& line : linuxSplit(text, '\n')) {
        const auto equalPos = line.find('=');
        if ((line[0] == '#') || (equalPos == std::string::npos)) {
            continue;
        }
        const std::string key = linuxTrim(line.substr(0U, equalPos));
        std::string path      = linuxTrim(line.substr(equalPos + 1U));
        if ((path.size() >= 2U) && (path.front() == '"') && (path.back() == '"')) {
            path = path.substr(1U, path.size() - 2U);
        }
        if (path.compare(0U, 5U, "$HOME") == 0) {
            path = m_environment.home + path.substr(5U);
        }
        for (const auto& entry : s_keys) {
            if ((key == entry[0]) && !path.empty() && (path != m_environment.home)) {  // a folder set to $HOME is disabled
                m_specialFolders[path] = entry[1];
            }
        }
    }
}

std::string IGFD::SystemIconProviderLinux::m_getMimeType(const std::string& aPathFileName, bool aIsDirectory) const {
    if (aIsDirectory) {
        return "inode/directory";
    }
    // the longest known extension : "a.tar.gz" tries "tar.gz", then "gz"
    const auto slashPos       = aPathFileName.find_last_of("/\\");
    const std::string name    = linuxLower((slashPos == std::string::npos) ? aPathFileName : aPathFileName.substr(slashPos + 1U));
    size_t dotPos             = name.find('.', 1U);
    while (dotPos != std::string::npos) {
        const auto known = m_globs.find(name.substr(dotPos + 1U));
        if (known != m_globs.end()) {
            return known->second;
        }
        dotPos = name.find('.', dotPos + 1U);
    }
    return std::string();
}

std::vector<std::string> IGFD::SystemIconProviderLinux::m_getIconNames(const SystemIconRequest& aRequest) const {
    std::vector<std::string> names;
    if (aRequest.isDirectory) {
        if (aRequest.isSpecific) {
            std::string path = aRequest.pathFileName;
            while ((path.size() > 1U) && ((path.back() == '/') || (path.back() == '\\'))) {
                path.pop_back();
            }
            const auto special = m_specialFolders.find(path);
            if (special != m_specialFolders.end()) {
                names.push_back(special->second);
            }
        }
        names.push_back("folder");
        return names;
    }
    const std::string mimeType = m_getMimeType(aRequest.pathFileName, false);
    if (!mimeType.empty()) {
        const auto ownIcon = m_mimeIcons.find(mimeType);
        if (ownIcon != m_mimeIcons.end()) {
            names.push_back(ownIcon->second);
        }
        std::string dashed = mimeType;
        std::replace(dashed.begin(), dashed.end(), '/', '-');
        names.push_back(dashed);  // image/png -> image-png
        const auto genericIcon = m_genericIcons.find(mimeType);
        if (genericIcon != m_genericIcons.end()) {
            names.push_back(genericIcon->second);
        }
        names.push_back(mimeType.substr(0U, mimeType.find('/')) + "-x-generic");  // image-x-generic
    }
    names.push_back("text-x-generic");  // the generic document
    return names;
}

// the freedesktop distance between a directory and an asked size : 0 when the directory serves it
int32_t IGFD::SystemIconProviderLinux::m_getSizeDistance(const ThemeDirectory& aDirectory, int32_t aSize) {
    if (aDirectory.isScalable) {
        if (aSize < aDirectory.minSize) {
            return aDirectory.minSize - aSize;
        }
        if (aSize > aDirectory.maxSize) {
            return aSize - aDirectory.maxSize;
        }
        return 0;
    }
    if (aDirectory.isThreshold) {
        if (aSize < (aDirectory.size - aDirectory.threshold)) {
            return aDirectory.minSize - aSize;
        }
        if (aSize > (aDirectory.size + aDirectory.threshold)) {
            return aSize - aDirectory.maxSize;
        }
        return 0;
    }
    return (aDirectory.size > aSize) ? (aDirectory.size - aSize) : (aSize - aDirectory.size);
}

bool IGFD::SystemIconProviderLinux::m_findIconFile(const std::string& aIconName, int32_t aSize, std::string& aoPathFileName) const {
    static const char* const s_extensions[] = {".png", ".svg"};
    for (const auto& theme : m_themes) {
        // the directory of the theme that serves the size best (freedesktop lookup), among the ones holding the icon
        int32_t bestDistance = -1;
        for (const auto& directory : theme.directories) {
            const int32_t distance = m_getSizeDistance(directory, aSize);
            if ((bestDistance >= 0) && (distance >= bestDistance)) {
                continue;
            }
            for (const auto& folder : theme.folders) {
                bool isFound = false;
                for (const auto* extension : s_extensions) {
                    const std::string candidate = folder + "/" + directory.path + "/" + aIconName + extension;
                    if (linuxFileExists(candidate)) {
                        aoPathFileName = candidate;
                        bestDistance   = distance;
                        isFound        = true;
                        break;
                    }
                }
                if (isFound) {
                    break;
                }
            }
            if (bestDistance == 0) {
                return true;
            }
        }
        if (bestDistance >= 0) {
            return true;
        }
    }
    // the flat legacy folders : <data dir>/pixmaps/<name>.png
    for (const auto& dataDir : m_environment.dataDirs) {
        for (const auto* extension : s_extensions) {
            const std::string candidate = dataDir + "/pixmaps/" + aIconName + extension;
            if (linuxFileExists(candidate)) {
                aoPathFileName = candidate;
                return true;
            }
        }
    }
    return false;
}

bool IGFD::SystemIconProviderLinux::iconForFile(const SystemIconRequest& aRequest, SystemIconImage& aoImage) {
    if (aRequest.size <= 0) {
        return false;
    }
    m_load();
    for (const auto& iconName : m_getIconNames(aRequest)) {
        std::string pathFileName;
        if (m_findIconFile(iconName, aRequest.size, pathFileName) && linuxLoadIcon(pathFileName, aRequest.size, aoImage)) {
            return true;
        }
    }
    return false;  // nothing on this system : the font icon stays
}

bool IGFD::SystemIconProviderLinux::typeNameForFile(const SystemIconRequest& aRequest, std::string& aoTypeName) {
    m_load();
    const std::string mimeType = m_getMimeType(aRequest.pathFileName, aRequest.isDirectory);
    if (mimeType.empty()) {
        return false;
    }
    // <data dir>/mime/image/png.xml : its first <comment> is the english type name
    for (const auto& dataDir : m_getDataDirs()) {
        std::string text;
        if (!linuxReadTextFile(dataDir + "/mime/" + mimeType + ".xml", text)) {
            continue;
        }
        const auto beginPos = text.find("<comment>");
        const auto endPos   = text.find("</comment>", beginPos);
        if ((beginPos != std::string::npos) && (endPos != std::string::npos)) {
            aoTypeName = linuxDecodeXml(text.substr(beginPos + 9U, endPos - beginPos - 9U));
            return !aoTypeName.empty();
        }
    }
    return false;
}
#endif  // USE_SYSTEM_ICONS

IGFD::PlacesFeature::PlacesFeature() {
#ifdef USE_PLACES_FEATURE
    m_placesPaneWidth = defaultPlacePaneWith;
    m_placesPaneShown = PLACES_PANE_DEFAULT_SHOWN;
#endif  // USE_PLACES_FEATURE
}

#ifdef USE_PLACES_FEATURE
void IGFD::PlacesFeature::m_initPlaces(FileDialogInternal& aoFileDialogInternal) {
#ifdef USE_PLACES_BOOKMARKS
    (void)aoFileDialogInternal;  // for disable compiler warning about unused var
    addPlacesGroup(placesBookmarksGroupName, placesBookmarksDisplayOrder, true, PLACES_BOOKMARK_DEFAULT_OPEPEND);
#endif  // USE_PLACES_BOOKMARK
#ifdef USE_PLACES_DEVICES
    addPlacesGroup(placesDevicesGroupName, placesDevicesDisplayOrder, false, PLACES_DEVICES_DEFAULT_OPEPEND);
    auto devices_ptr = getPlacesGroupPtr(placesDevicesGroupName);
    if (devices_ptr != nullptr) {
        devices_ptr->places.clear();  // the devices list is read again at each opening
        devices_ptr->selectedPlaceForEdition = -1;
    }
    if (devices_ptr != nullptr && aoFileDialogInternal.fileManager.getFileSystemInstance() != nullptr) {
        const auto& devices = aoFileDialogInternal.fileManager.getFileSystemInstance()->getDevicesList();
        for (const auto& device : devices) {
            devices_ptr->addPlace(device.first + " " + device.second, device.first + IGFD::Utils::GetPathSeparator(), false);
        }
        devices_ptr = nullptr;
    }
#endif  // USE_PLACES_DEVICES
}

void IGFD::PlacesFeature::m_drawPlacesButton() {
    IMGUI_TOGGLE_BUTTON(placesButtonString, &m_placesPaneShown);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(placesButtonHelpString);
}

bool IGFD::PlacesFeature::m_drawPlacesPane(FileDialogInternal& aoFileDialogInternal, const ImVec2& aSize) {
    bool res = false;
    ImGui::BeginChild("##placespane", aSize);
    for (const auto& group : m_orderedGroups) {
        auto group_ptr = group.lock();
        if (group_ptr != nullptr) {
            if (ImGui::CollapsingHeader(group_ptr->name.c_str(), group_ptr->collapsingHeaderFlag)) {
                ImGui::BeginChild(group_ptr->name.c_str(), ImVec2(0, 0), ImGuiChildFlags_AutoResizeY);
                if (group_ptr->canBeEdited) {
                    ImGui::PushID(group_ptr.get());
                    if (IMGUI_BUTTON(addPlaceButtonString "##ImGuiFileDialogAddPlace")) {
                        if (!aoFileDialogInternal.fileManager.isComposerEmpty()) {
                            group_ptr->addPlace(aoFileDialogInternal.fileManager.getBack(), aoFileDialogInternal.fileManager.getCurrentPath(), true);
                        }
                    }
                    if (group_ptr->selectedPlaceForEdition >= 0 && group_ptr->selectedPlaceForEdition < (int)group_ptr->places.size()) {
                        ImGui::SameLine();
                        if (IMGUI_BUTTON(removePlaceButtonString "##ImGuiFileDialogRemovePlace")) {
                            group_ptr->places.erase(group_ptr->places.begin() + group_ptr->selectedPlaceForEdition);
                            if (group_ptr->selectedPlaceForEdition == (int)group_ptr->places.size()) {
                                --group_ptr->selectedPlaceForEdition;
                            }
                        }
                        if (group_ptr->selectedPlaceForEdition >= 0 && group_ptr->selectedPlaceForEdition < (int)group_ptr->places.size()) {
                            ImGui::SameLine();
                            bool isValidated = IMGUI_BUTTON(validatePlaceButtonString "##ImGuiFileDialogOkPlace");
                            ImGui::SameLine();
                            ImGui::PushItemWidth(aSize.x - ImGui::GetCursorPosX());
                            isValidated |= ImGui::InputText("##ImGuiFileDialogPlaceEdit", group_ptr->editBuffer, MAX_FILE_DIALOG_NAME_BUFFER, ImGuiInputTextFlags_EnterReturnsTrue);
                            ImGui::PopItemWidth();
                            // the name changes on validation only, a refused name keeps the edition open
                            if (isValidated && group_ptr->renamePlace(static_cast<size_t>(group_ptr->selectedPlaceForEdition), std::string(group_ptr->editBuffer))) {
                                group_ptr->selectedPlaceForEdition = -1;
                            }
                        }
                    }
                    ImGui::PopID();
                    ImGui::Separator();
                }
                if (!group_ptr->places.empty()) {
                    const auto& current_path = aoFileDialogInternal.fileManager.getCurrentPath();
                    group_ptr->clipper.Begin((int)group_ptr->places.size(), ImGui::GetTextLineHeightWithSpacing());
                    while (group_ptr->clipper.Step()) {
                        for (int idx = group_ptr->clipper.DisplayStart; idx < group_ptr->clipper.DisplayEnd; idx++) {
                            if (idx < 0) {
                                continue;
                            }
                            const PlaceStruct& place = group_ptr->places[(size_t)idx];
                            if (place.thickness > 0.0f) {
                                ImGui::SeparatorEx(ImGuiSeparatorFlags_Horizontal, place.thickness);
                            } else {
                                ImGui::PushID(idx);
                                std::string place_name = place.name;
#ifdef USE_SYSTEM_ICONS
                                // the system icon of the place folder takes the place of the font icon
                                const float iconSide = ImGui::GetTextLineHeight();
                                const IGFD::SystemIconCache::SystemIcon* iconPtr = nullptr;
                                if (!place.path.empty() && ((aoFileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableSystemIcons) == 0)) {
                                    iconPtr = aoFileDialogInternal.systemIcons.getPathIcon(place.path, static_cast<int32_t>(iconSide), aoFileDialogInternal.gpuTextures);
                                }
                                ImVec2 iconMin;
                                if (iconPtr != nullptr) {
                                    // the selectable keeps the whole width, its label is moved after the icon by blank spaces
                                    const float spaceWidth = ImMax(ImGui::CalcTextSize(" ").x, 1.0f);
                                    const auto spaceCount  = static_cast<size_t>(ImCeil((iconSide + ImGui::GetStyle().ItemInnerSpacing.x) / spaceWidth));
                                    place_name             = std::string(spaceCount, ' ') + place_name;
                                } else
#endif  // USE_SYSTEM_ICONS
                                if (!place.style.icon.empty()) {
                                    place_name = place.style.icon + " " + place_name;
                                }
                                if (group_ptr->canBeEdited) {
                                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
                                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
                                    if (ImGui::SmallButton(editPlaceButtonString "##ImGuiFileDialogPlaceEditButton")) {
                                        group_ptr->selectedPlaceForEdition = idx;
                                        IGFD::Utils::ResetBuffer(group_ptr->editBuffer);
                                        IGFD::Utils::AppendToBuffer(group_ptr->editBuffer, MAX_FILE_DIALOG_NAME_BUFFER, place.name);
                                    }
                                    ImGui::PopStyleVar();
                                    ImGui::PopStyleColor();
                                    ImGui::SameLine();
                                }
#ifdef USE_SYSTEM_ICONS
                                iconMin = ImGui::GetCursorScreenPos();  // after the edit button of the editable groups (bookmarks)
#endif  // USE_SYSTEM_ICONS
                                if (ImGui::Selectable(place_name.c_str(), current_path == place.path || group_ptr->selectedPlaceForEdition == idx, ImGuiSelectableFlags_AllowDoubleClick)) {  // select if path is current
                                    if (ImGui::IsMouseDoubleClicked(0)) {
                                        group_ptr->selectedPlaceForEdition = -1;  // stop edition
                                        // apply path
                                        aoFileDialogInternal.fileManager.setCurrentPath(place.path);
                                        aoFileDialogInternal.fileManager.openCurrentPath(aoFileDialogInternal);
                                        res = true;
                                    }
                                }
#ifdef USE_SYSTEM_ICONS
                                if (iconPtr != nullptr) {
                                    const ImVec2 imageSize = fitInSquare(iconPtr->width, iconPtr->height, iconSide);
                                    const ImVec2 imageMin  = iconMin + (ImVec2(iconSide, iconSide) - imageSize) * 0.5f;
                                    ImGui::GetWindowDrawList()->AddImage(iconPtr->textureId, imageMin, imageMin + imageSize);
                                }
#endif  // USE_SYSTEM_ICONS
                                ImGui::PopID();
                                if (ImGui::IsItemHovered()) {
                                    ImGui::SetTooltip("%s", place.path.c_str());
                                }
                            }
                        }
                    }
                    group_ptr->clipper.End();
                }
                ImGui::EndChild();
            }
        }
    }
    ImGui::EndChild();
    return res;
}

std::string IGFD::PlacesFeature::serializePlaces(const bool /*aForceSerialisationForAll*/) {
    std::string res;
    for (const auto& group : m_orderedGroups) {
        const auto group_ptr = group.lock();
        if ((group_ptr == nullptr) || !group_ptr->canBeSaved) {
            continue;
        }
        // ## is used because reserved by imgui, so an input text cannot have ##
        std::string places;
        for (const auto& place : group_ptr->places) {
            if (place.canBeSaved && (place.thickness <= 0.0f)) {
                if (!places.empty()) {
                    places += "##";
                }
                places += place.name + "##" + place.path;
            }
        }
        if (!places.empty()) {  // an empty group would break the reading of the next one
            res += "###" + group_ptr->name + "###" + places;
        }
    }
    return res;
}

void IGFD::PlacesFeature::deserializePlaces(const std::string& aPlaces) {
    if (aPlaces.empty()) {
        return;
    }
    const auto& groups = IGFD::Utils::SplitStringToVector(aPlaces, "###", false);
    for (size_t idx = 0; (idx + 1U) < groups.size(); idx += 2U) {
        // a saved group can be read before the app registers it (before the first opening) : it is created editable,
        // the registration of the app updates it later and keeps its places
        if (getPlacesGroupPtr(groups[idx]) == nullptr) {
            addPlacesGroup(groups[idx], 0U, true, true);
        }
        auto group_ptr = getPlacesGroupPtr(groups[idx]);
        if (group_ptr != nullptr) {
            const auto& places = IGFD::Utils::SplitStringToVector(groups[idx + 1U], "##", false);
            for (size_t placeIdx = 0; (placeIdx + 1U) < places.size(); placeIdx += 2U) {
                group_ptr->addPlace(places[placeIdx], places[placeIdx + 1U], true);  // was saved so we set canBeSaved to true
            }
        }
    }
}

bool IGFD::PlacesFeature::addPlacesGroup(const std::string& aGroupName, const size_t& aDisplayOrder, const bool aCanBeEdited, const bool aOpenedByDefault) {
    if (aGroupName.empty()) {
        return false;
    }
    // an existing group is updated : its settings change, its places stay
    auto group_ptr = (m_groups.find(aGroupName) != m_groups.end()) ? m_groups.at(aGroupName) : std::make_shared<GroupStruct>();
    group_ptr->displayOrder         = aDisplayOrder;
    group_ptr->name                 = aGroupName;
    group_ptr->defaultOpened        = aOpenedByDefault;
    group_ptr->collapsingHeaderFlag = group_ptr->defaultOpened ? ImGuiTreeNodeFlags_DefaultOpen : ImGuiTreeNodeFlags_None;
    group_ptr->canBeEdited          = aCanBeEdited;
    group_ptr->canBeSaved           = aCanBeEdited;  // can be user edited mean can be saved
    for (const auto& place : group_ptr->places) {
        group_ptr->canBeSaved |= place.canBeSaved;  // as addPlace does
    }
    m_groups[aGroupName] = group_ptr;
    // its rank : after the groups of a lower or equal display order (the registration order is kept for equal orders)
    for (auto it = m_orderedGroups.begin(); it != m_orderedGroups.end(); ++it) {
        if (it->lock() == group_ptr) {
            m_orderedGroups.erase(it);
            break;
        }
    }
    auto insert_it = m_orderedGroups.begin();
    while (insert_it != m_orderedGroups.end()) {
        const auto other_ptr = insert_it->lock();
        if ((other_ptr != nullptr) && (other_ptr->displayOrder > aDisplayOrder)) {
            break;
        }
        ++insert_it;
    }
    m_orderedGroups.insert(insert_it, group_ptr);
    return true;
}

bool IGFD::PlacesFeature::removePlacesGroup(const std::string& aGroupName) {
    const auto it = m_groups.find(aGroupName);
    if (it == m_groups.end()) {
        return false;
    }
    const auto group_ptr = it->second;
    for (auto ordered_it = m_orderedGroups.begin(); ordered_it != m_orderedGroups.end(); ++ordered_it) {
        if (ordered_it->lock() == group_ptr) {
            m_orderedGroups.erase(ordered_it);
            break;
        }
    }
    m_groups.erase(it);
    return true;
}

IGFD::PlacesFeature::GroupStruct* IGFD::PlacesFeature::getPlacesGroupPtr(const std::string& aGroupName) {
    if (m_groups.find(aGroupName) != m_groups.end()) {
        return m_groups.at(aGroupName).get();
    }
    return nullptr;
}

bool IGFD::PlacesFeature::GroupStruct::addPlace(const std::string& aPlaceName, const std::string& aPlacePath, const bool aCanBeSaved, const FileStyle& aStyle) {
    if (aPlaceName.empty() || aPlacePath.empty()) {
        return false;
    }
    canBeSaved |= aCanBeSaved;  // if one place must be saved so we mark the group to be saved
    // a place is identified by its name and its path : the same one again is updated
    for (auto& existing : places) {
        if ((existing.thickness <= 0.0f) && (existing.name == aPlaceName) && (existing.path == aPlacePath)) {
            existing.canBeSaved = existing.canBeSaved || aCanBeSaved;
            existing.style      = aStyle;
            return true;
        }
    }
    PlaceStruct place;
    place.name       = aPlaceName;
    place.path       = aPlacePath;
    place.canBeSaved = aCanBeSaved;
    place.style      = aStyle;
    places.push_back(place);
    return true;
}

void IGFD::PlacesFeature::GroupStruct::addPlaceSeparator(const float& aThickness) {
    PlaceStruct place;
    place.thickness = aThickness;
    places.push_back(place);
}

bool IGFD::PlacesFeature::GroupStruct::renamePlace(const size_t aPlaceIdx, const std::string& aNewName) {
    if ((aPlaceIdx >= places.size()) || aNewName.empty() || (places[aPlaceIdx].thickness > 0.0f)) {
        return false;
    }
    const auto& path = places[aPlaceIdx].path;
    for (size_t placeIdx = 0U; placeIdx < places.size(); ++placeIdx) {
        if ((placeIdx != aPlaceIdx) && (places[placeIdx].name == aNewName) && (places[placeIdx].path == path)) {
            return false;  // the name and the path are the identity of a place : never two alike
        }
    }
    places[aPlaceIdx].name = aNewName;
    return true;
}

bool IGFD::PlacesFeature::GroupStruct::removePlace(const std::string& aPlaceName) {
    if (aPlaceName.empty()) {
        return false;
    }
    for (auto places_it = places.begin(); places_it != places.end(); ++places_it) {
        if ((*places_it).name == aPlaceName) {
            places.erase(places_it);
            return true;
        }
    }
    return false;
}
#endif  // USE_PLACES_FEATURE

IGFD::KeyExplorerFeature::KeyExplorerFeature() = default;

#ifdef USE_EXPLORATION_BY_KEYS
bool IGFD::KeyExplorerFeature::m_locateItemLoop(FileDialogInternal& aoFileDialogInternal, ImWchar aC) {
    bool found = false;

    auto& fdi = aoFileDialogInternal.fileManager;
    if (!fdi.isFilteredListEmpty()) {
        auto countFiles = fdi.getFilteredListSize();
        for (size_t idx = m_locateFileByInputCharLastFileIdx; idx < countFiles; idx++) {
            auto nfo = fdi.getFilteredFileAt(idx);
            if (nfo.use_count()) {
                if (nfo->fileNameExtOptimized[0] == aC ||  // lower case search //-V522
                    nfo->fileNameExt[0] == aC)              // maybe upper case search
                {
                    // float p = ((float)i) * ImGui::GetTextLineHeightWithSpacing();
                    float scrollY = (float)((double)idx / (double)countFiles) * ImGui::GetScrollMaxY();
                    ImGui::SetScrollY(scrollY);
                    m_locateFileByInputCharLastFound   = true;
                    m_locateFileByInputCharLastFileIdx = idx;
                    m_startFlashItem(m_locateFileByInputCharLastFileIdx);

                    auto pInfos = fdi.getFilteredFileAt(m_locateFileByInputCharLastFileIdx);
                    if (pInfos.use_count()) {
                        if (pInfos->fileType.isDir())  //-V522
                        {
                            if (fdi.dialogDirectoryMode)  // directory chooser
                            {
                                fdi.selectFileName(pInfos);
                            }
                        } else {
                            fdi.selectFileName(pInfos);
                        }

                        found = true;
                        break;
                    }
                }
            }
        }
    }

    return found;
}

void IGFD::KeyExplorerFeature::m_locateByInputKey(FileDialogInternal& aoFileDialogInternal) {
    ImGuiContext& context = *GImGui;
    auto& fdi       = aoFileDialogInternal.fileManager;
    if (!context.ActiveId && !fdi.isFilteredListEmpty()) {
        auto& queueChar = ImGui::GetIO().InputQueueCharacters;
        auto countFiles = fdi.getFilteredListSize();

        // point by char
        if (!queueChar.empty()) {
            ImWchar character = queueChar.back();
            if (m_locateFileByInputCharInputQueueCharactersSize != queueChar.size()) {
                if (character == m_locateFileByInputCharLastChar)  // next file starting with same char until
                {
                    if (m_locateFileByInputCharLastFileIdx < countFiles - 1U)
                        m_locateFileByInputCharLastFileIdx++;
                    else
                        m_locateFileByInputCharLastFileIdx = 0;
                }

                if (!m_locateItemLoop(aoFileDialogInternal, character)) {
                    // not found, loop again from 0 this time
                    m_locateFileByInputCharLastFileIdx = 0;
                    m_locateItemLoop(aoFileDialogInternal, character);
                }

                m_locateFileByInputCharLastChar = character;
            }
        }

        m_locateFileByInputCharInputQueueCharactersSize = queueChar.size();
    }
}

void IGFD::KeyExplorerFeature::m_exploreWithkeys(FileDialogInternal& aoFileDialogInternal, ImGuiID aListViewID) {
    auto& fdi = aoFileDialogInternal.fileManager;
    if (!fdi.isFilteredListEmpty()) {
        bool canWeExplore = false;
        bool hasNav       = (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_NavEnableKeyboard);

        ImGuiContext& context = *GImGui;
        if (!hasNav && !context.ActiveId)  // no nav and no activated inputs
            canWeExplore = true;

        if (context.NavId && context.NavId == aListViewID) {
            if (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter) || ImGui::IsKeyPressed(ImGuiKey_Space)) {
                ImGui::ActivateItemByID(aListViewID);
                ImGui::SetActiveID(aListViewID, context.CurrentWindow);
            }
        }

        if (aListViewID == context.LastActiveId - 1)  // if listview id is the last acticated nav id (ImGui::ActivateItemByID(aListViewID);)
            canWeExplore = true;

        if (canWeExplore && ImGui::IsWindowFocused()) {
            if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                ImGui::ClearActiveID();
                context.LastActiveId = 0;
            }

            auto countFiles = fdi.getFilteredListSize();

            // explore
            bool exploreByKey     = false;
            bool enterInDirectory = false;
            bool exitDirectory    = false;

            if ((hasNav && ImGui::IsKeyPressed(ImGuiKey_UpArrow)) || (!hasNav && ImGui::IsKeyPressed(ImGuiKey_UpArrow))) {
                exploreByKey = true;
                if (m_locateFileByInputCharLastFileIdx > 0)
                    m_locateFileByInputCharLastFileIdx--;
                else
                    m_locateFileByInputCharLastFileIdx = countFiles - 1U;
            } else if ((hasNav && ImGui::IsKeyPressed(ImGuiKey_DownArrow)) || (!hasNav && ImGui::IsKeyPressed(ImGuiKey_DownArrow))) {
                exploreByKey = true;
                if (m_locateFileByInputCharLastFileIdx < countFiles - 1U)
                    m_locateFileByInputCharLastFileIdx++;
                else
                    m_locateFileByInputCharLastFileIdx = 0U;
            } else if (ImGui::IsKeyReleased(ImGuiKey_Enter)) {
                exploreByKey     = true;
                enterInDirectory = true;
            } else if (ImGui::IsKeyReleased(ImGuiKey_Backspace)) {
                exploreByKey  = true;
                exitDirectory = true;
            }

            if (exploreByKey) {
                // float totalHeight = m_filteredFileList.size() * ImGui::GetTextLineHeightWithSpacing();
                float scrollY = (float)((double)m_locateFileByInputCharLastFileIdx / (double)(countFiles - 1U)) * ImGui::GetScrollMaxY();  // seems not udpated in tables version outside tables
                // float p = ((float)locateFileByInputChar_lastFileIdx) * ImGui::GetTextLineHeightWithSpacing();
                ImGui::SetScrollY(scrollY);
                m_startFlashItem(m_locateFileByInputCharLastFileIdx);

                auto pInfos = fdi.getFilteredFileAt(m_locateFileByInputCharLastFileIdx);
                if (pInfos.use_count()) {
                    if (pInfos->fileType.isDir())  //-V522
                    {
                        if (!fdi.dialogDirectoryMode || enterInDirectory) {
                            if (enterInDirectory) {
                                if (fdi.selectDirectory(pInfos)) {
                                    // changement de repertoire
                                    aoFileDialogInternal.fileManager.openCurrentPath(aoFileDialogInternal);
                                    if (m_locateFileByInputCharLastFileIdx > countFiles - 1U) {
                                        m_locateFileByInputCharLastFileIdx = 0;
                                    }
                                }
                            }
                        } else  // directory chooser
                        {
                            fdi.selectFileName(pInfos);
                        }
                    } else {
                        fdi.selectFileName(pInfos);

                        if (enterInDirectory) {
                            aoFileDialogInternal.isOk = true;
                        }
                    }

                    if (exitDirectory) {
                        auto nfo_ptr         = FileInfos::Create();
                        nfo_ptr->fileNameExt = "..";

                        if (fdi.selectDirectory(nfo_ptr)) {
                            // changement de repertoire
                            aoFileDialogInternal.fileManager.openCurrentPath(aoFileDialogInternal);
                            if (m_locateFileByInputCharLastFileIdx > countFiles - 1U) {
                                m_locateFileByInputCharLastFileIdx = 0;
                            }
                        }
#ifdef _IGFD_WIN_
                        else {
                            if (fdi.getComposerSize() == 1U) {
                                if (fdi.getDevices()) {
                                    fdi.applyFilteringOnFileList(aoFileDialogInternal);
                                }
                            }
                        }
#endif  // _IGFD_WIN_
                    }
                }
            }
        }
    }
}

bool IGFD::KeyExplorerFeature::m_flashableSelectable(const char* aLabel, bool aSelected, ImGuiSelectableFlags aFlags, bool aFlashing, const ImVec2& aSizeArg) {
    using namespace ImGui;

    ImGuiWindow* window = GetCurrentWindow();
    if (window->SkipItems) return false;

    ImGuiContext& g         = *GImGui;
    const ImGuiStyle& style = g.Style;

    // Submit label or explicit size to ItemSize(), whereas ItemAdd() will submit a larger/spanning rectangle.
    ImGuiID id        = window->GetID(aLabel);
    ImVec2 label_size = CalcTextSize(aLabel, NULL, true);
    ImVec2 size(aSizeArg.x != 0.0f ? aSizeArg.x : label_size.x, aSizeArg.y != 0.0f ? aSizeArg.y : label_size.y);
    ImVec2 pos = window->DC.CursorPos;
    pos.y += window->DC.CurrLineTextBaseOffset;
    ItemSize(size, 0.0f);

    // Fill horizontal space
    // We don't support (size < 0.0f) in Selectable() because the ItemSpacing extension would make explicitly right-aligned sizes not visibly match other widgets.
    const bool span_all_columns = (aFlags & ImGuiSelectableFlags_SpanAllColumns) != 0;
    const float min_x           = span_all_columns ? window->ParentWorkRect.Min.x : pos.x;
    const float max_x           = span_all_columns ? window->ParentWorkRect.Max.x : window->WorkRect.Max.x;
    if (aSizeArg.x == 0.0f || (aFlags & ImGuiSelectableFlags_SpanAvailWidth)) size.x = ImMax(label_size.x, max_x - min_x);

    // Text stays at the submission position, but bounding box may be extended on both sides
    const ImVec2 text_min = pos;
    const ImVec2 text_max(min_x + size.x, pos.y + size.y);

    // Selectables are meant to be tightly packed together with no click-gap, so we extend their box to cover spacing between selectable.
    // FIXME: Not part of layout so not included in clipper calculation, but ItemSize currenty doesn't allow offsetting CursorPos.
    ImRect bb(min_x, pos.y, text_max.x, text_max.y);
    if ((aFlags & ImGuiSelectableFlags_NoPadWithHalfSpacing) == 0) {
        const float spacing_x = span_all_columns ? 0.0f : style.ItemSpacing.x;
        const float spacing_y = style.ItemSpacing.y;
        const float spacing_L = IM_TRUNC(spacing_x * 0.50f);
        const float spacing_U = IM_TRUNC(spacing_y * 0.50f);
        bb.Min.x -= spacing_L;
        bb.Min.y -= spacing_U;
        bb.Max.x += (spacing_x - spacing_L);
        bb.Max.y += (spacing_y - spacing_U);
    }
    // if (g.IO.KeyCtrl) { GetForegroundDrawList()->AddRect(bb.Min, bb.Max, IM_COL32(0, 255, 0, 255)); }

    // Modify ClipRect for the ItemAdd(), faster than doing a PushColumnsBackground/PushTableBackgroundChannel for every Selectable..
    const float backup_clip_rect_min_x = window->ClipRect.Min.x;
    const float backup_clip_rect_max_x = window->ClipRect.Max.x;
    if (span_all_columns) {
        window->ClipRect.Min.x = window->ParentWorkRect.Min.x;
        window->ClipRect.Max.x = window->ParentWorkRect.Max.x;
    }

    const bool disabled_item = (aFlags & ImGuiSelectableFlags_Disabled) != 0;
    const bool is_visible    = ItemAdd(bb, id, NULL, disabled_item ? (ImGuiItemFlags)ImGuiItemFlags_Disabled : ImGuiItemFlags_None);

    if (span_all_columns) {
        window->ClipRect.Min.x = backup_clip_rect_min_x;
        window->ClipRect.Max.x = backup_clip_rect_max_x;
    }

    const bool is_multi_select = (g.LastItemData.ItemFlags & ImGuiItemFlags_IsMultiSelect) != 0;
    if (!is_visible)
        if (!is_multi_select || !g.BoxSelectState.UnclipMode || !g.BoxSelectState.UnclipRect.Overlaps(bb))  // Extra layer of "no logic clip" for box-select support (would be more overhead to add to ItemAdd)
            return false;

    const bool disabled_global = (g.CurrentItemFlags & ImGuiItemFlags_Disabled) != 0;
    if (disabled_item && !disabled_global)  // Only testing this as an optimization
        BeginDisabled();

    // FIXME: We can standardize the behavior of those two, we could also keep the fast path of override ClipRect + full push on render only,
    // which would be advantageous since most selectable are not selected.
    if (span_all_columns) {
        if (g.CurrentTable)
            TablePushBackgroundChannel();
        else if (window->DC.CurrentColumns)
            PushColumnsBackground();
        g.LastItemData.StatusFlags |= ImGuiItemStatusFlags_HasClipRect;
        g.LastItemData.ClipRect = window->ClipRect;
    }

    // We use NoHoldingActiveID on menus so user can click and _hold_ on a menu then drag to browse child entries
    ImGuiButtonFlags button_flags = 0;
    if (aFlags & ImGuiSelectableFlags_NoHoldingActiveID) {
        button_flags |= ImGuiButtonFlags_NoHoldingActiveId;
    }
    if (aFlags & ImGuiSelectableFlags_NoSetKeyOwner) {
        button_flags |= ImGuiButtonFlags_NoSetKeyOwner;
    }
    if (aFlags & ImGuiSelectableFlags_SelectOnClick) {
        button_flags |= ImGuiButtonFlags_PressedOnClick;
    }
    if (aFlags & ImGuiSelectableFlags_SelectOnRelease) {
        button_flags |= ImGuiButtonFlags_PressedOnRelease;
    }
    if (aFlags & ImGuiSelectableFlags_AllowDoubleClick) {
        button_flags |= ImGuiButtonFlags_PressedOnClickRelease | ImGuiButtonFlags_PressedOnDoubleClick;
    }
    if ((aFlags & ImGuiSelectableFlags_AllowOverlap) || (g.LastItemData.ItemFlags & ImGuiItemFlags_AllowOverlap)) {
        button_flags |= ImGuiButtonFlags_AllowOverlap;
    }

    // Multi-selection support (header)
    const bool was_selected = aSelected;
    if (is_multi_select) {
        // Handle multi-select + alter button flags for it
        MultiSelectItemHeader(id, &aSelected, &button_flags);
    }

    bool hovered, held;
    bool pressed = ButtonBehavior(bb, id, &hovered, &held, button_flags);

    // Multi-selection support (footer)
    if (is_multi_select) {
        MultiSelectItemFooter(id, &aSelected, &pressed);
    } else {
        // Auto-select when moved into
        // - This will be more fully fleshed in the range-select branch
        // - This is not exposed as it won't nicely work with some user side handling of shift/control
        // - We cannot do 'if (g.NavJustMovedToId != id) { selected = false; pressed = was_selected; }' for two reasons
        //   - (1) it would require focus scope to be set, need exposing PushFocusScope() or equivalent (e.g. BeginSelection() calling PushFocusScope())
        //   - (2) usage will fail with clipped items
        //   The multi-select API aim to fix those issues, e.g. may be replaced with a BeginSelection() API.
        if ((aFlags & ImGuiSelectableFlags_SelectOnNav) && g.NavJustMovedToId != 0 && g.NavJustMovedToFocusScopeId == g.CurrentFocusScopeId)
            if (g.NavJustMovedToId == id) aSelected = pressed = true;
    }

    //////////////////////////////////////////////////////////////////
    // this function copy ImGui::Selectable just for this line....
    hovered |= aFlashing;
    //////////////////////////////////////////////////////////////////

    // Update NavId when clicking or when Hovering (this doesn't happen on most widgets), so navigation can be resumed with gamepad/keyboard
    if (pressed || (hovered && (aFlags & ImGuiSelectableFlags_SetNavIdOnHover))) {
        if (!g.NavHighlightItemUnderNav && g.NavWindow == window && g.NavLayer == window->DC.NavLayerCurrent) {
            SetNavID(id, window->DC.NavLayerCurrent, g.CurrentFocusScopeId, WindowRectAbsToRel(window, bb));  // (bb == NavRect)
            g.NavCursorVisible = false;
        }
    }
    if (pressed) MarkItemEdited(id);

    if (aSelected != was_selected) g.LastItemData.StatusFlags |= ImGuiItemStatusFlags_ToggledSelection;

    // Render
    if (is_visible) {
        if (hovered || aSelected) {
            // FIXME-MULTISELECT: Styling: Color for 'selected' elements? ImGuiCol_HeaderSelected
            ImU32 col;
            if (aSelected && !hovered)
                col = GetColorU32(ImLerp(GetStyleColorVec4(ImGuiCol_Header), GetStyleColorVec4(ImGuiCol_HeaderHovered), 0.5f));
            else
                col = GetColorU32((held && hovered) ? ImGuiCol_HeaderActive : hovered ? ImGuiCol_HeaderHovered : ImGuiCol_Header);
            RenderFrame(bb.Min, bb.Max, col, false, 0.0f);
        }
        if (g.NavId == id) {
            ImGuiNavRenderCursorFlags aFlags = ImGuiNavRenderCursorFlags_Compact | ImGuiNavRenderCursorFlags_NoRounding;
            if (is_multi_select) aFlags |= ImGuiNavRenderCursorFlags_AlwaysDraw;  // Always show the nav rectangle
            RenderNavCursor(bb, id, aFlags);
        }
    }

    if (span_all_columns) {
        if (g.CurrentTable)
            TablePopBackgroundChannel();
        else if (window->DC.CurrentColumns)
            PopColumnsBackground();
    }

    if (is_visible) RenderTextClipped(text_min, text_max, aLabel, NULL, &label_size, style.SelectableTextAlign, &bb);

    // Automatically close popups
    if (pressed && (window->Flags & ImGuiWindowFlags_Popup) && !(aFlags & ImGuiSelectableFlags_NoAutoClosePopups) && (g.LastItemData.ItemFlags & ImGuiItemFlags_AutoClosePopups)) CloseCurrentPopup();

    if (disabled_item && !disabled_global) EndDisabled();

    // Selectable() always returns a pressed state!
    // Users of BeginMultiSelect()/EndMultiSelect() scope: you may call ImGui::IsItemToggledSelection() to retrieve
    // selection toggle, only useful if you need that state updated (e.g. for rendering purpose) before reaching EndMultiSelect().
    IMGUI_TEST_ENGINE_ITEM_INFO(id, aLabel, g.LastItemData.StatusFlags);
    return pressed;  //-V1020
}

void IGFD::KeyExplorerFeature::m_startFlashItem(size_t aIdx) {
    m_flashAlpha  = 1.0f;
    m_flashedItem = aIdx;
}

bool IGFD::KeyExplorerFeature::m_beginFlashItem(size_t aIdx) {
    bool res = false;

    if (m_flashedItem == aIdx && std::abs(m_flashAlpha - 0.0f) > 0.00001f) {
        m_flashAlpha -= m_flashAlphaAttenInSecs * ImGui::GetIO().DeltaTime;
        if (m_flashAlpha < 0.0f) m_flashAlpha = 0.0f;

        ImVec4 hov = ImGui::GetStyleColorVec4(ImGuiCol_HeaderHovered);
        hov.w      = m_flashAlpha;
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, hov);
        res = true;
    }

    return res;
}

void IGFD::KeyExplorerFeature::m_endFlashItem() {
    ImGui::PopStyleColor();
}

void IGFD::KeyExplorerFeature::setFlashingAttenuationInSeconds(float aAttenValue) {
    m_flashAlphaAttenInSecs = 1.0f / ImMax(aAttenValue, 0.01f);
}
#endif  // USE_EXPLORATION_BY_KEYS

IGFD::FileDialog::FileDialog() : PlacesFeature(), KeyExplorerFeature(), ThumbnailFeature() {
}
IGFD::FileDialog::~FileDialog() {
#ifdef USE_THUMBNAILS
    // the decode thread reads through the file system of the file manager : it stops before it goes away
    m_stopThumbnailFileDatasExtraction();
#endif  // USE_THUMBNAILS
}

//////////////////////////////////////////////////////////////////////////////////////////////////
///// FILE DIALOG STANDARD DIALOG ////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////

// path and fileNameExt can be specified
void IGFD::FileDialog::openDialog(const std::string& aKey, const std::string& aTitle, const char* aFilters, const FileDialogConfig& aConfig) {
    if (m_fileDialogInternal.showDialog)  // if already opened, quit
        return;
    m_fileDialogInternal.configureDialog(aKey, aTitle, aFilters, aConfig);
#ifdef USE_PLACES_FEATURE
    m_initPlaces(m_fileDialogInternal);
#endif
}

//////////////////////////////////////////////////////////////////////////////////////////////////
///// FILE DIALOG DISPLAY FUNCTION ///////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////

bool IGFD::FileDialog::display(const std::string& aKey, ImGuiWindowFlags aFlags, ImVec2 aMinSize, ImVec2 aMaxSize) {
    bool res = false;

    if (m_fileDialogInternal.showDialog && m_fileDialogInternal.dialogKey == aKey) {
        if (m_fileDialogInternal.useCustomLocale) setlocale(m_fileDialogInternal.localeCategory, m_fileDialogInternal.localeBegin.c_str());

        auto& fdFile   = m_fileDialogInternal.fileManager;
        auto& fdFilter = m_fileDialogInternal.filterManager;

        // to be sure than only one dialog is displayed per frame
        ImGuiContext& context = *GImGui;
        if (context.FrameCount == m_fileDialogInternal.lastImGuiFrameCount) {  // one instance was displayed this frame before
            return res;                                                  // for this key +> quit
        }
        m_fileDialogInternal.lastImGuiFrameCount = context.FrameCount;  // mark this instance as used this frame

        m_currentDisplayedFlags = aFlags;
        std::string name        = m_fileDialogInternal.dialogTitle + "##" + m_fileDialogInternal.dialogKey;
        if (m_fileDialogInternal.name != name) {
            fdFile.clearComposer();
            fdFile.clearFileLists();
        }

        m_newFrame();

#ifdef IMGUI_HAS_VIEWPORT
        if (!ImGui::GetIO().ConfigViewportsNoDecoration) {
            // https://github.com/ocornut/imgui/issues/4534
            ImGuiWindowClass window_class;
            window_class.ViewportFlagsOverrideClear = ImGuiViewportFlags_NoDecoration;
            ImGui::SetNextWindowClass(&window_class);
        }
#endif  // IMGUI_HAS_VIEWPORT

        bool beg         = false;
        ImVec2 frameSize = ImVec2(0, 0);
        if (m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_NoDialog) {  // disable our own dialog system (standard or modal)
            frameSize = aMinSize;
            beg       = true;
        } else {
            ImGui::SetNextWindowSizeConstraints(aMinSize, aMaxSize);
            if (m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_Modal &&  // disable modal because the confirm dialog for overwrite is
                !m_fileDialogInternal.okResultToConfirm) {                                    // a new modal
                ImGui::OpenPopup(name.c_str());
                beg = ImGui::BeginPopupModal(name.c_str(), (bool*)nullptr, m_currentDisplayedFlags | ImGuiWindowFlags_NoScrollbar);
            } else {
                beg = ImGui::Begin(name.c_str(), (bool*)nullptr, m_currentDisplayedFlags | ImGuiWindowFlags_NoScrollbar);
            }
        }
        if (beg) {
#ifdef IMGUI_HAS_VIEWPORT
            // if decoration is enabled we disable the resizing feature of imgui for avoid crash with SDL2 and GLFW3
            if (ImGui::GetIO().ConfigViewportsNoDecoration) {
                m_currentDisplayedFlags = aFlags;
            } else {
                auto win = ImGui::GetCurrentWindowRead();
                if (win && win->Viewport->Idx != 0)
                    m_currentDisplayedFlags |= ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar;
                else
                    m_currentDisplayedFlags = aFlags;
            }
#endif  // IMGUI_HAS_VIEWPORT

            if (ImGui::BeginChild("childContent", frameSize, false, m_currentDisplayedFlags | ImGuiWindowFlags_NoScrollbar)) {
                m_fileDialogInternal.name = name;  //-V820
                if (fdFile.dialogPath.empty()) {
                    fdFile.dialogPath = ".";  // defaut path is '.'
                }
                fdFilter.setDefaultFilterIfNotDefined();

                // init list of files
                if (fdFile.isFileListEmpty() && !fdFile.showDevices) {
                    if (fdFile.dialogPath != ".")                                                      // Removes extension seperator in filename if we don't check
                        IGFD::Utils::ReplaceString(fdFile.dialogDefaultFileName, fdFile.dialogPath, "");  // local path

                    if (!fdFile.dialogDefaultFileName.empty()) {
                        fdFile.setDefaultFileName(fdFile.dialogDefaultFileName);
                        fdFilter.setSelectedFilterWithExt(fdFilter.dialogDefaultExt);
                    } else if (fdFile.dialogDirectoryMode)  // directory mode
                        fdFile.setDefaultFileName(".");
                    fdFile.scanDir(m_fileDialogInternal, fdFile.dialogPath);
                }

                // draw dialog parts
                m_drawHeader();        // place, directory, path
                m_drawContent();       // place, files view, side pane
                res = m_drawFooter();  // file field, filter combobox, ok/cancel buttons

                m_endFrame();
            }
            ImGui::EndChild();

            // for display in dialog center, the confirm to overwrite dlg
            auto* win = ImGui::GetCurrentWindowRead();
            if(win){
                m_fileDialogInternal.dialogCenterPos = win->ContentRegionRect.GetCenter();
            }

            // when the confirm to overwrite dialog will appear we need to
            // disable the modal mode of the main file dialog
            // see okResultToConfirm under
            if (m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_Modal && !m_fileDialogInternal.okResultToConfirm) {
                ImGui::EndPopup();
            }
        }

        if (m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_NoDialog) {  // disable our own dialog system (standard or modal)
        } else {
            // same things here regarding okResultToConfirm
            if (!(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_Modal) || m_fileDialogInternal.okResultToConfirm) {
                ImGui::End();
            }
        }
        // confirm the result and show the confirm to overwrite dialog if needed
        res = m_confirmOrOpenOverWriteFileDialogIfNeeded(res, aFlags);

        if (m_fileDialogInternal.useCustomLocale) setlocale(m_fileDialogInternal.localeCategory, m_fileDialogInternal.localeEnd.c_str());
    }

    return res;
}

void IGFD::FileDialog::m_newFrame() {
    m_fileDialogInternal.newFrame();
    m_newThumbnailFrame(m_fileDialogInternal);
}

void IGFD::FileDialog::m_endFrame() {
    m_endThumbnailFrame(m_fileDialogInternal);
    m_fileDialogInternal.endFrame();
}
void IGFD::FileDialog::m_quitFrame() {
    m_quitThumbnailFrame(m_fileDialogInternal);
#ifdef USE_SYSTEM_ICONS
    m_fileDialogInternal.systemIcons.clear(m_fileDialogInternal.gpuTextures);
#endif  // USE_SYSTEM_ICONS
}

void IGFD::FileDialog::m_drawHeader() {
#ifdef USE_PLACES_FEATURE
    if (!(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisablePlaceMode)) {
        m_drawPlacesButton();
        ImGui::SameLine();
    }

#endif  // USE_PLACES_FEATURE

    m_fileDialogInternal.fileManager.drawDirectoryCreation(m_fileDialogInternal);

    if (
#ifdef USE_PLACES_FEATURE
        !(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisablePlaceMode) ||
#endif  // USE_PLACES_FEATURE
        !(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableCreateDirectoryButton)) {
        ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
        ImGui::SameLine();
    }
    m_fileDialogInternal.fileManager.drawPathComposer(m_fileDialogInternal);

    if (!(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableThumbnailMode)) {
        m_drawDisplayModeToolBar();
        ImGui::SameLine();
        ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
        ImGui::SameLine();
    }

    m_fileDialogInternal.searchManager.drawSearchBar(m_fileDialogInternal);
}

void IGFD::FileDialog::m_drawContent() {
    ImVec2 size = ImGui::GetContentRegionAvail() - ImVec2(0.0f, m_fileDialogInternal.footerHeight);

#ifdef USE_PLACES_FEATURE
    if (!(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisablePlaceMode)) {
        if (m_placesPaneShown) {
            float otherWidth = size.x - m_placesPaneWidth;
            ImGui::PushID("splitterplaces");
            IGFD::Utils::ImSplitter(true, 4.0f, &m_placesPaneWidth, &otherWidth, 10.0f, 10.0f + m_fileDialogInternal.getDialogConfig().sidePaneWidth, size.y);
            ImGui::PopID();
            size.x -= otherWidth;
            m_drawPlacesPane(m_fileDialogInternal, size);
            ImGui::SameLine();
        }
    }
#endif  // USE_PLACES_FEATURE

    size.x = ImGui::GetContentRegionAvail().x - m_fileDialogInternal.getDialogConfig().sidePaneWidth;

    if (m_fileDialogInternal.getDialogConfig().sidePane) {
        ImGui::PushID("splittersidepane");
        IGFD::Utils::ImSplitter(true, 4.0f, &size.x, &m_fileDialogInternal.getDialogConfigRef().sidePaneWidth, 10.0f, 10.0f, size.y);
        ImGui::PopID();
    }

    const bool displayModesEnabled = !(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableThumbnailMode);
    const ImVec2 viewMin           = ImGui::GetCursorScreenPos();
    if (!displayModesEnabled || (m_fileDialogInternal.displayMode == IGFD_DisplayMode_Details)) {
        m_drawFileListView(size);
    } else if (m_fileDialogInternal.displayMode == IGFD_DisplayMode_Thumbnails) {
#ifdef USE_THUMBNAILS
        m_drawThumbnailsListView(size);
#else   // USE_THUMBNAILS
        m_drawFileListView(size);  // the taller rows without images
#endif  // USE_THUMBNAILS
    } else {
        m_drawCellsView(size);
    }

    // ctrl + mouse wheel over the files walks the display modes ladder ; the wheel is owned
    // while ctrl is held so the list does not scroll at the same time
    if (displayModesEnabled && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::IsMouseHoveringRect(viewMin, viewMin + size)) {
        const auto& io = ImGui::GetIO();
        if (io.KeyCtrl) {
            ImGui::SetKeyOwner(ImGuiKey_MouseWheelY, ImGui::GetID("##DisplayModeWheel"));
            if (io.MouseWheel != 0.0f) {
                m_fileDialogInternal.stepDisplayMode((io.MouseWheel > 0.0f) ? -1 : 1);  // wheel up = bigger icons = towards the first step
            }
        }
    }

    if (m_fileDialogInternal.getDialogConfig().sidePane) {
        m_drawSidePane(size.y);
    }

    if (!(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableQuickPathSelection)) {
        m_displayPathPopup(size);
    }
}

void IGFD::FileDialog::m_displayPathPopup(ImVec2 aSize) {
    ImVec2 size = ImVec2(aSize.x * 0.5f, aSize.y * 0.5f);
    if (ImGui::BeginPopup("IGFD_Path_Popup")) {
        auto& fdi = m_fileDialogInternal.fileManager;

        ImGui::PushID(this);

        static ImGuiTableFlags flags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_NoHostExtendY;
        auto listViewID              = ImGui::GetID("##FileDialog_pathTable");
        if (ImGui::BeginTableEx("##FileDialog_pathTable", listViewID, 1, flags, size, 0.0f))  //-V112
        {
            ImGui::TableSetupScrollFreeze(0, 1);  // Make header always visible
            ImGui::TableSetupColumn(tableHeaderFileNameString, ImGuiTableColumnFlags_WidthStretch | (defaultSortOrderFilename ? ImGuiTableColumnFlags_PreferSortAscending : ImGuiTableColumnFlags_PreferSortDescending), -1, 0);

            ImGui::TableHeadersRow();

            if (!fdi.isPathFilteredListEmpty()) {
                std::string _str;
                ImFont* _font   = nullptr;
                bool _showColor = false;

                m_pathListClipper.Begin((int)fdi.getPathFilteredListSize(), ImGui::GetTextLineHeightWithSpacing());
                while (m_pathListClipper.Step()) {
                    for (int idx = m_pathListClipper.DisplayStart; idx < m_pathListClipper.DisplayEnd; idx++) {
                        if (idx < 0) continue;

                        auto pInfos = fdi.getFilteredPathAt((size_t)idx);
                        if (!pInfos.use_count()) continue;

                        m_beginFileColorIconStyle(pInfos, _showColor, _str, &_font);

                        bool selected = fdi.isFileNameSelected(pInfos->fileNameExt);  // found

                        ImGui::TableNextRow();

                        if (ImGui::TableNextColumn())  // file name
                        {
                            if (ImGui::Selectable(pInfos->fileNameExt.c_str(), &selected, static_cast<int>(ImGuiSelectableFlags_SpanAllColumns) | static_cast<int>(ImGuiSelectableFlags_SpanAvailWidth))) {
                                fdi.setCurrentPath(fdi.composeNewPath(fdi.getCurrentPopupComposedPath()));
                                fdi.pathClicked = fdi.selectDirectory(pInfos);
                                ImGui::CloseCurrentPopup();
                            }
                        }

                        m_endFileColorIconStyle(_showColor, _font);
                    }
                }
                m_pathListClipper.End();
            }

            ImGui::EndTable();
        }

        ImGui::PopID();

        ImGui::EndPopup();
    }
}

bool IGFD::FileDialog::m_drawOkButton() {
    auto& fdFile = m_fileDialogInternal.fileManager;
    if ((m_fileDialogInternal.canWeContinue && strlen(fdFile.fileNameBuffer)) || //
        (m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_OptionalFileName)) { // optional
        if (IMGUI_BUTTON(okButtonString "##validationdialog", ImVec2(okButtonWidth, 0.0f)) || m_fileDialogInternal.isOk) {
            m_fileDialogInternal.isOk = true;
            return true;
        }

#if !invertOkAndCancelButtons
        ImGui::SameLine();
#endif
    }

    return false;
}

bool IGFD::FileDialog::m_drawCancelButton() {
    if (IMGUI_BUTTON(cancelButtonString "##validationdialog", ImVec2(cancelButtonWidth, 0.0f)) || m_fileDialogInternal.needToExitDialog)  // dialog exit asked
    {
        m_fileDialogInternal.isOk = false;
        return true;
    }

#if invertOkAndCancelButtons
    ImGui::SameLine();
#endif

    return false;
}

bool IGFD::FileDialog::m_drawValidationButtons() {
    bool res = false;

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (ImGui::GetContentRegionAvail().x - m_okCancelButtonWidth) * okCancelButtonAlignement);

    ImGui::BeginGroup();

    if (invertOkAndCancelButtons) {
        res |= m_drawCancelButton();
        res |= m_drawOkButton();
    } else {
        res |= m_drawOkButton();
        res |= m_drawCancelButton();
    }

    ImGui::EndGroup();

    m_okCancelButtonWidth = ImGui::GetItemRectSize().x;

    return res;
}

bool IGFD::FileDialog::m_drawFooter() {
    auto& fdFile = m_fileDialogInternal.fileManager;

    float posY = ImGui::GetCursorPos().y;  // height of last bar calc
    ImGui::AlignTextToFramePadding();
    if (!fdFile.dialogDirectoryMode)
        ImGui::Text(fileNameString);
    else  // directory chooser
        ImGui::Text(dirNameString);
    ImGui::SameLine();

    // Input file fields
    float width = ImGui::GetContentRegionAvail().x;
    if (!fdFile.dialogDirectoryMode) {
        ImGuiContext& context = *GImGui;
        width -= m_fileDialogInternal.filterManager.getFilterComboBoxWidth() + context.Style.ItemSpacing.x;
    }

    ImGui::PushItemWidth(width);
    ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue;
    if (m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_ReadOnlyFileNameField) {
        flags |= ImGuiInputTextFlags_ReadOnly;
    }
    if (ImGui::InputText("##FileName", fdFile.fileNameBuffer, MAX_FILE_DIALOG_NAME_BUFFER, flags)) {
        m_fileDialogInternal.isOk = true;
    }
    if (ImGui::GetItemID() == ImGui::GetActiveID()) m_fileDialogInternal.fileInputIsActive = true;
    ImGui::PopItemWidth();

    // combobox of filters
    m_fileDialogInternal.filterManager.drawFilterComboBox(m_fileDialogInternal);

    bool res                          = m_drawValidationButtons();
    m_fileDialogInternal.footerHeight = ImGui::GetCursorPosY() - posY;
    return res;
}

bool IGFD::FileDialog::m_selectable(int aRowIdx, const char* aLabel, bool aSelected, ImGuiSelectableFlags aFlags, const ImVec2& aSizeArg) {
    bool res = false;
#ifdef USE_EXPLORATION_BY_KEYS
    bool flashed = m_beginFlashItem((size_t)aRowIdx);
    res = m_flashableSelectable(aLabel, aSelected, aFlags, flashed, aSizeArg);
    if (flashed) {
        m_endFlashItem();
    }
#else   // USE_EXPLORATION_BY_KEYS
    (void)aRowIdx;  // remove a warnings for unused var
    res = ImGui::Selectable(aLabel, aSelected, aFlags, aSizeArg);
#endif  // USE_EXPLORATION_BY_KEYS
    return res;
}

void IGFD::FileDialog::m_selectableItem(int aRowIdx, std::shared_ptr<FileInfos> apInfos, bool aSelected, const char* aFmt, ...) {
    if (!apInfos.use_count()) return;

    auto& fdi = m_fileDialogInternal.fileManager;

    static ImGuiSelectableFlags selectableFlags = ImGuiSelectableFlags_AllowDoubleClick | ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_SpanAvailWidth;

    va_list args;
    va_start(args, aFmt);
    vsnprintf(fdi.variadicBuffer, MAX_FILE_DIALOG_NAME_BUFFER, aFmt, args);
    va_end(args);

    if (m_selectable(aRowIdx, fdi.variadicBuffer, aSelected, selectableFlags, ImVec2(-1.0f, m_getNameRowHeight()))) {
        m_handleItemClick(apInfos);
    }
}

void IGFD::FileDialog::m_handleItemClick(const std::shared_ptr<FileInfos>& apInfos) {
    auto& fdi = m_fileDialogInternal.fileManager;
    if (apInfos->fileType.isDir()) {
        // nav system, selectable cause open directory or select directory
        if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_NavEnableKeyboard) {
            // little fix for get back the mouse behavior in nav system
            if (ImGui::IsMouseDoubleClicked(0)) {  // 0 -> left mouse button double click
                fdi.pathClicked = fdi.selectDirectory(apInfos);
            } else if (fdi.dialogDirectoryMode) {  // directory chooser
                fdi.selectOrDeselectFileName(m_fileDialogInternal, apInfos);
            } else {
                fdi.pathClicked = fdi.selectDirectory(apInfos);
            }
        } else {                                   // no nav system => classic behavior
            if (ImGui::IsMouseDoubleClicked(0)) {  // 0 -> left mouse button double click
                fdi.pathClicked = fdi.selectDirectory(apInfos);
            } else if (fdi.dialogDirectoryMode) {  // directory chooser
                fdi.selectOrDeselectFileName(m_fileDialogInternal, apInfos);
            }
        }
    } else {
        fdi.selectOrDeselectFileName(m_fileDialogInternal, apInfos);
        if (ImGui::IsMouseDoubleClicked(0)) {
            m_fileDialogInternal.isOk = true;
        }
    }
}

void IGFD::FileDialog::m_displayFileInfosTooltip(const int32_t& aRowIdx, const int32_t& aColumnIdx, std::shared_ptr<FileInfos> apFileInfos) {
    // IsItemHovered is not sufficient since file size have two calls to Text
    if ((ImGui::TableGetHoveredColumn() == aColumnIdx) &&  // column hovered
        (ImGui::TableGetHoveredRow() == (aRowIdx + 1)) &&  // row hovered
        (apFileInfos != nullptr) &&                         // fileinfo not null
        (apFileInfos->tooltipColumn == aColumnIdx) &&       // good tooltip column
        (!apFileInfos->tooltipMessage.empty())) {           // tooltip not empty
        ImGui::SetTooltip("%s", apFileInfos->tooltipMessage.c_str());
    }
}

void IGFD::FileDialog::m_beginFileColorIconStyle(std::shared_ptr<FileInfos> apFileInfos, bool& aoShowColor, std::string& aoStr, ImFont** aoFont) {
    aoStr.clear();
    aoShowColor = false;

    if (apFileInfos->fileStyle != nullptr) {
        aoShowColor = true;
        *aoFont     = apFileInfos->fileStyle->font;
    }

    aoStr = m_getEntryIconText(apFileInfos) + " " + apFileInfos->fileNameExt;

    if (aoShowColor) {
        ImGui::PushStyleColor(ImGuiCol_Text, apFileInfos->fileStyle->color);
    }
    if (*aoFont) {
#if IMGUI_VERSION_NUM < 19201
        ImGui::PushFont(*aoFont);
#else
        ImGui::PushFont(*aoFont, 0.0f);
#endif
    }
}

std::string IGFD::FileDialog::m_getEntryIconText(const std::shared_ptr<FileInfos>& apInfos) const {
    if ((apInfos->fileStyle != nullptr) && !apInfos->fileStyle->icon.empty()) {
        return apInfos->fileStyle->icon;
    } else if (apInfos->fileType.isDir()) {
        return dirEntryString;
    } else if (apInfos->fileType.isLinkToUnknown()) {
        return linkEntryString;
    } else if (apInfos->fileType.isFile()) {
        return fileEntryString;
    }
    return std::string();
}

float IGFD::FileDialog::m_getNameRowHeight() const {
    if ((m_fileDialogInternal.displayMode == IGFD_DisplayMode_Thumbnails) && !(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableThumbnailMode)) {
        return static_cast<float>(DisplayModeLadder::IconSize(m_fileDialogInternal.displayMode, m_fileDialogInternal.displayZoom));
    }
    return 0.0f;
}

void IGFD::FileDialog::m_drawNameCell(int aRowIdx, const std::shared_ptr<FileInfos>& apInfos, bool aSelected, const std::string& aLabel) {
#ifdef USE_SYSTEM_ICONS
    const float iconSide = ImGui::GetTextLineHeight();
    const auto* iconPtr  = m_getSystemIcon(apInfos, iconSide);
    if (iconPtr != nullptr) {
        // the system icon takes the place of the font icon, left of the name, on the text line (placed like the selectable places its text)
        const float rowHeight = ImMax(m_getNameRowHeight(), iconSide);
        const ImVec2 iconMin  = ImGui::GetCursorScreenPos() + ImVec2(0.0f, (rowHeight - iconSide) * ImGui::GetStyle().SelectableTextAlign.y);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + iconSide + ImGui::GetStyle().ItemInnerSpacing.x);
        std::string name = apInfos->fileNameExt;
        if (!apInfos->deviceInfos.empty()) {
            name += " " + apInfos->deviceInfos;
        }
        m_selectableItem(aRowIdx, apInfos, aSelected, "%s", name.c_str());
        const ImVec2 imageSize = fitInSquare(iconPtr->width, iconPtr->height, iconSide);
        const ImVec2 imageMin  = iconMin + (ImVec2(iconSide, iconSide) - imageSize) * 0.5f;
        ImGui::GetWindowDrawList()->AddImage(iconPtr->textureId, imageMin, imageMin + imageSize);
        return;
    }
#endif  // USE_SYSTEM_ICONS
    m_selectableItem(aRowIdx, apInfos, aSelected, aLabel.c_str());
}

#ifdef USE_SYSTEM_ICONS
bool IGFD::FileDialog::m_isSystemIconsEnabled() const {
    return (m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableSystemIcons) == 0;
}

const IGFD::SystemIconCache::SystemIcon* IGFD::FileDialog::m_getSystemIcon(const std::shared_ptr<FileInfos>& apInfos, float aSide) {
    if ((apInfos == nullptr) || !m_isSystemIconsEnabled()) {
        return nullptr;
    }
    return m_fileDialogInternal.systemIcons.getIcon(*apInfos, static_cast<int32_t>(aSide), m_fileDialogInternal.gpuTextures);
}
#endif  // USE_SYSTEM_ICONS

void IGFD::FileDialog::m_endFileColorIconStyle(const bool aShowColor, ImFont* apFont) {
    if (apFont) {
        ImGui::PopFont();
    }
    if (aShowColor) {
        ImGui::PopStyleColor();
    }
}

void IGFD::FileDialog::m_drawColumnText(int /*aColIdx*/, const char* aFmt, const char* aLabel, bool /*aSelected*/, bool /*aHovered*/) {
    ImGui::Text(aFmt, aLabel);
}

void IGFD::FileDialog::m_rightAlignText(const char* aText, const char* aMaxWidthText) {
    const auto maxWidth    = ImGui::CalcTextSize(aMaxWidthText).x;
    const auto actualWidth = ImGui::CalcTextSize(aText).x;
    const auto spacing     = maxWidth - actualWidth;
    if (spacing > 0.0f) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + spacing);
    }
    ImGui::TextUnformatted(aText);
}

void IGFD::FileDialog::m_drawFileListView(ImVec2 aSize) {
    auto& fdi = m_fileDialogInternal.fileManager;

    ImGui::PushID(this);

    static ImGuiTableFlags flags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_NoHostExtendY
#ifndef USE_CUSTOM_SORTING_ICON
                                   | ImGuiTableFlags_Sortable
#endif  // USE_CUSTOM_SORTING_ICON
        ;
    const auto listViewID = ImGui::GetID("FileTable");
    if (ImGui::BeginTableEx("FileTable", listViewID, 4, flags, aSize, 0.0f)) {
        ImGui::TableSetupScrollFreeze(0, 1);  // Make header always visible
        ImGui::TableSetupColumn(fdi.headerFileName.c_str(), ImGuiTableColumnFlags_WidthStretch | (defaultSortOrderFilename ? ImGuiTableColumnFlags_PreferSortAscending : ImGuiTableColumnFlags_PreferSortDescending), -1, 0);
        ImGui::TableSetupColumn(fdi.headerFileType.c_str(),
                                ImGuiTableColumnFlags_WidthFixed | (defaultSortOrderType ? ImGuiTableColumnFlags_PreferSortAscending : ImGuiTableColumnFlags_PreferSortDescending) |
                                    ((m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_HideColumnType) ? ImGuiTableColumnFlags_DefaultHide : 0),
                                -1, 1);
        ImGui::TableSetupColumn(fdi.headerFileSize.c_str(),
                                ImGuiTableColumnFlags_WidthFixed | (defaultSortOrderSize ? ImGuiTableColumnFlags_PreferSortAscending : ImGuiTableColumnFlags_PreferSortDescending) |
                                    ((m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_HideColumnSize) ? ImGuiTableColumnFlags_DefaultHide : 0),
                                -1, 2);
        ImGui::TableSetupColumn(fdi.headerFileDate.c_str(),
                                ImGuiTableColumnFlags_WidthFixed | (defaultSortOrderDate ? ImGuiTableColumnFlags_PreferSortAscending : ImGuiTableColumnFlags_PreferSortDescending) |
                                    ((m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_HideColumnDate) ? ImGuiTableColumnFlags_DefaultHide : 0),
                                -1, 3);

#ifndef USE_CUSTOM_SORTING_ICON
        // Sort our data if sort specs have been changed!
        if (ImGuiTableSortSpecs* sorts_specs = ImGui::TableGetSortSpecs()) {
            if (sorts_specs->SpecsDirty && !fdi.isFileListEmpty()) {
                bool direction = sorts_specs->Specs->SortDirection == ImGuiSortDirection_Ascending;

                if (sorts_specs->Specs->ColumnUserID == 0) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_FILENAME;
                    fdi.sortingDirection[0] = direction;
                    fdi.sortFields(m_fileDialogInternal);
                } else if (sorts_specs->Specs->ColumnUserID == 1) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_TYPE;
                    fdi.sortingDirection[1] = direction;
                    fdi.sortFields(m_fileDialogInternal);
                } else if (sorts_specs->Specs->ColumnUserID == 2) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_SIZE;
                    fdi.sortingDirection[2] = direction;
                    fdi.sortFields(m_fileDialogInternal);
                } else  // if (sorts_specs->Specs->ColumnUserID == 3) => alwayd true for the moment, to uncomment if we
                        // add a fourth column
                {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_DATE;
                    fdi.sortingDirection[3] = direction;
                    fdi.sortFields(m_fileDialogInternal);
                }

                sorts_specs->SpecsDirty = false;
            }
        }

        ImGui::TableHeadersRow();
#else   // USE_CUSTOM_SORTING_ICON
        ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
        for (int column = 0; column < 4; column++)  //-V112
        {
            ImGui::TableSetColumnIndex(column);
            const char* column_name = ImGui::TableGetColumnName(column);  // Retrieve name passed to TableSetupColumn()
            ImGui::PushID(column);
            ImGui::TableHeader(column_name);
            ImGui::PopID();
            if (ImGui::IsItemClicked()) {
                if (column == 0) {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_FILENAME)
                        fdi.sortingDirection[0] = !fdi.sortingDirection[0];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_FILENAME;

                    fdi.sortFields(m_fileDialogInternal);
                } else if (column == 1) {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_TYPE)
                        fdi.sortingDirection[1] = !fdi.sortingDirection[1];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_TYPE;

                    fdi.sortFields(m_fileDialogInternal);
                } else if (column == 2) {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_SIZE)
                        fdi.sortingDirection[2] = !fdi.sortingDirection[2];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_SIZE;

                    fdi.sortFields(m_fileDialogInternal);
                } else  // if (column == 3) => alwayd true for the moment, to uncomment if we add a fourth column
                {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_DATE)
                        fdi.sortingDirection[3] = !fdi.sortingDirection[3];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_DATE;

                    fdi.sortFields(m_fileDialogInternal);
                }
            }
        }
#endif  // USE_CUSTOM_SORTING_ICON
        if (!fdi.isFilteredListEmpty()) {
            std::string _str;
            ImFont* _font   = nullptr;
            bool _showColor = false;

            int column_id = 0;
            bool _rowHovered = false;
            m_fileListClipper.Begin((int)fdi.getFilteredListSize(), ImGui::GetTextLineHeight() + 2.f * ImGui::GetStyle().CellPadding.y);
            while (m_fileListClipper.Step()) {
                for (int idx = m_fileListClipper.DisplayStart; idx < m_fileListClipper.DisplayEnd; idx++) {
                    if (idx < 0) {
                        continue;
                    }

                    auto pInfos = fdi.getFilteredFileAt((size_t)idx);
                    if (pInfos == nullptr) {
                        continue;
                    }

                    m_beginFileColorIconStyle(pInfos, _showColor, _str, &_font);

                    const bool selected = fdi.isFileNameSelected(pInfos->fileNameExt);  // found

                    ImGui::TableNextRow();

                    column_id = 0;
                    _rowHovered = false;
                    if (ImGui::TableNextColumn()) {  // file name
                        if (!pInfos->deviceInfos.empty()) {
                            _str += " " + pInfos->deviceInfos;
                        }
                        m_drawNameCell(idx, pInfos, selected, _str);
                        _rowHovered = ImGui::IsItemHovered();
                        m_displayFileInfosTooltip(idx, column_id, pInfos);
                    }
                    column_id++;                     // some columns can be hidden, but the id must keep good
                    if (ImGui::TableNextColumn()) {  // file type
                        m_drawColumnText(column_id, "%s", pInfos->fileExtLevels[0].c_str(), selected, _rowHovered);
                        m_displayFileInfosTooltip(idx, column_id, pInfos);
                    }
                    column_id++;                     // some columns can be hidden, but the id must keep good
                    if (ImGui::TableNextColumn()) {  // file size
                        if (!pInfos->fileType.isDir()) {
                            m_rightAlignText(pInfos->formatedFileSize.first.c_str(), "9999.99");
                            ImGui::SameLine(0.0f, 0.0f);
                            m_drawColumnText(column_id, " %s ", pInfos->formatedFileSize.second.c_str(), selected, _rowHovered);
                        } else {
                            ImGui::TextUnformatted("");
                        }
                        m_displayFileInfosTooltip(idx, column_id, pInfos);
                    }
                    column_id++;                     // some columns can be hidden, but the id must keep good
                    if (ImGui::TableNextColumn()) {  // file date + time
                        m_drawColumnText(column_id, "%s", pInfos->fileModifDate.c_str(), selected, _rowHovered);
                        m_displayFileInfosTooltip(idx, column_id, pInfos);
                    }
                    m_endFileColorIconStyle(_showColor, _font);
                }
            }
            m_fileListClipper.End();
        }

#ifdef USE_EXPLORATION_BY_KEYS
        if (!fdi.inputPathActivated) {
            m_locateByInputKey(m_fileDialogInternal);
            m_exploreWithkeys(m_fileDialogInternal, listViewID);
        }
#endif  // USE_EXPLORATION_BY_KEYS

        ImGuiContext& context = *GImGui;
        if (context.LastActiveId - 1 == listViewID || context.LastActiveId == listViewID) {
            m_fileDialogInternal.fileListViewIsActive = true;
        }

        ImGui::EndTable();
    }

    ImGui::PopID();
}

#ifdef USE_THUMBNAILS

void IGFD::FileDialog::m_touchThumbnailsAround(int32_t aFirstVisibleIdx, int32_t aLastVisibleIdx, int32_t aMargin) {
    if ((aFirstVisibleIdx < 0) || (aLastVisibleIdx < 0)) {
        return;
    }
    auto& fdi           = m_fileDialogInternal.fileManager;
    const int32_t count = static_cast<int32_t>(fdi.getFilteredListSize());
    for (int32_t idx = ImMax(0, aFirstVisibleIdx - aMargin); idx < aFirstVisibleIdx; ++idx) {
        m_touchThumbnail(fdi.getFilteredFileAt(static_cast<size_t>(idx)));
    }
    for (int32_t idx = aLastVisibleIdx + 1; idx <= ImMin(count - 1, aLastVisibleIdx + aMargin); ++idx) {
        m_touchThumbnail(fdi.getFilteredFileAt(static_cast<size_t>(idx)));
    }
}

void IGFD::FileDialog::m_drawThumbnailsListView(ImVec2 aSize) {
    auto& fdi = m_fileDialogInternal.fileManager;

    ImGui::PushID(this);

    static ImGuiTableFlags flags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_NoHostExtendY
#ifndef USE_CUSTOM_SORTING_ICON
                                   | ImGuiTableFlags_Sortable
#endif  // USE_CUSTOM_SORTING_ICON
        ;
    auto listViewID = ImGui::GetID("##FileDialog_fileTable");
    if (ImGui::BeginTableEx("##FileDialog_fileTable", listViewID, 5, flags, aSize, 0.0f)) {
        ImGui::TableSetupScrollFreeze(0, 1);  // Make header always visible
        ImGui::TableSetupColumn(fdi.headerFileName.c_str(), ImGuiTableColumnFlags_WidthStretch | (defaultSortOrderFilename ? ImGuiTableColumnFlags_PreferSortAscending : ImGuiTableColumnFlags_PreferSortDescending), -1, 0);
        ImGui::TableSetupColumn(fdi.headerFileType.c_str(),
                                ImGuiTableColumnFlags_WidthFixed | (defaultSortOrderType ? ImGuiTableColumnFlags_PreferSortAscending : ImGuiTableColumnFlags_PreferSortDescending) |
                                    ((m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_HideColumnType) ? ImGuiTableColumnFlags_DefaultHide : 0),
                                -1, 1);
        ImGui::TableSetupColumn(fdi.headerFileSize.c_str(),
                                ImGuiTableColumnFlags_WidthFixed | (defaultSortOrderSize ? ImGuiTableColumnFlags_PreferSortAscending : ImGuiTableColumnFlags_PreferSortDescending) |
                                    ((m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_HideColumnSize) ? ImGuiTableColumnFlags_DefaultHide : 0),
                                -1, 2);
        ImGui::TableSetupColumn(fdi.headerFileDate.c_str(),
                                ImGuiTableColumnFlags_WidthFixed | (defaultSortOrderDate ? ImGuiTableColumnFlags_PreferSortAscending : ImGuiTableColumnFlags_PreferSortDescending) |
                                    ((m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_HideColumnDate) ? ImGuiTableColumnFlags_DefaultHide : 0),
                                -1, 3);
        // not needed to have an option for hide the thumbnails since this is why this view is used
        ImGui::TableSetupColumn(fdi.headerFileThumbnails.c_str(), ImGuiTableColumnFlags_WidthFixed | (defaultSortOrderThumbnails ? ImGuiTableColumnFlags_PreferSortAscending : ImGuiTableColumnFlags_PreferSortDescending), -1, 4);  //-V112

#ifndef USE_CUSTOM_SORTING_ICON
        // Sort our data if sort specs have been changed!
        if (ImGuiTableSortSpecs* sorts_specs = ImGui::TableGetSortSpecs()) {
            if (sorts_specs->SpecsDirty && !fdi.isFileListEmpty()) {
                bool direction = sorts_specs->Specs->SortDirection == ImGuiSortDirection_Ascending;

                if (sorts_specs->Specs->ColumnUserID == 0) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_FILENAME;
                    fdi.sortingDirection[0] = direction;
                    fdi.sortFields(m_fileDialogInternal);
                } else if (sorts_specs->Specs->ColumnUserID == 1) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_TYPE;
                    fdi.sortingDirection[1] = direction;
                    fdi.sortFields(m_fileDialogInternal);
                } else if (sorts_specs->Specs->ColumnUserID == 2) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_SIZE;
                    fdi.sortingDirection[2] = direction;
                    fdi.sortFields(m_fileDialogInternal);
                } else if (sorts_specs->Specs->ColumnUserID == 3) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_DATE;
                    fdi.sortingDirection[3] = direction;
                    fdi.sortFields(m_fileDialogInternal);
                } else  // if (sorts_specs->Specs->ColumnUserID == 4) = > always true for the moment, to uncomment if we
                        // add another column
                {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_THUMBNAILS;
                    fdi.sortingDirection[4] = direction;
                    fdi.sortFields(m_fileDialogInternal);
                }

                sorts_specs->SpecsDirty = false;
            }
        }

        ImGui::TableHeadersRow();
#else   // USE_CUSTOM_SORTING_ICON
        ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
        for (int column = 0; column < 5; column++) {
            ImGui::TableSetColumnIndex(column);
            const char* column_name = ImGui::TableGetColumnName(column);  // Retrieve name passed to TableSetupColumn()
            ImGui::PushID(column);
            ImGui::TableHeader(column_name);
            ImGui::PopID();
            if (ImGui::IsItemClicked()) {
                if (column == 0) {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_FILENAME)
                        fdi.sortingDirection[0] = !fdi.sortingDirection[0];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_FILENAME;

                    fdi.sortFields(m_fileDialogInternal);
                } else if (column == 1) {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_TYPE)
                        fdi.sortingDirection[1] = !fdi.sortingDirection[1];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_TYPE;

                    fdi.sortFields(m_fileDialogInternal);
                } else if (column == 2) {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_SIZE)
                        fdi.sortingDirection[2] = !fdi.sortingDirection[2];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_SIZE;

                    fdi.sortFields(m_fileDialogInternal);
                } else if (column == 3) {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_DATE)
                        fdi.sortingDirection[3] = !fdi.sortingDirection[3];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_DATE;

                    fdi.sortFields(m_fileDialogInternal);
                } else  // if (sorts_specs->Specs->ColumnUserID == 4) = > always true for the moment, to uncomment if we
                        // add another column
                {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_THUMBNAILS)
                        fdi.sortingDirection[4] = !fdi.sortingDirection[4];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_THUMBNAILS;

                    fdi.sortFields(m_fileDialogInternal);
                }
            }
        }
#endif  // USE_CUSTOM_SORTING_ICON
        if (!fdi.isFilteredListEmpty()) {
            std::string _str;
            ImFont* _font   = nullptr;
            bool _showColor = false;

            ImGuiContext& context        = *GImGui;
            const float imageHeight = static_cast<float>(DisplayModeLadder::IconSize(m_fileDialogInternal.displayMode, m_fileDialogInternal.displayZoom));
            const float itemHeight  = ImMax(context.FontSize, imageHeight) + context.Style.ItemSpacing.y;
            int32_t firstVisibleIdx = -1;
            int32_t lastVisibleIdx  = -1;

            int column_id = 0;
            m_fileListClipper.Begin((int)fdi.getFilteredListSize(), itemHeight);
            while (m_fileListClipper.Step()) {
                for (int idx = m_fileListClipper.DisplayStart; idx < m_fileListClipper.DisplayEnd; idx++) {
                    if (idx < 0) continue;

                    auto pInfos = fdi.getFilteredFileAt((size_t)idx);
                    if (!pInfos.use_count()) continue;

                    m_beginFileColorIconStyle(pInfos, _showColor, _str, &_font);

                    bool selected = fdi.isFileNameSelected(pInfos->fileNameExt);  // found

                    ImGui::TableNextRow();

                    column_id = 0;
                    if (ImGui::TableNextColumn()) {  // file name
                        if (!pInfos->deviceInfos.empty()) {
                            _str += " " + pInfos->deviceInfos;
                        }
                        m_drawNameCell(idx, pInfos, selected, _str);
                        m_displayFileInfosTooltip(idx, column_id, pInfos);
                    }
                    column_id++;                     // some columns can be hidden, but the id must keep good
                    if (ImGui::TableNextColumn()) {  // file type
                        ImGui::Text("%s", pInfos->fileExtLevels[0].c_str());
                        m_displayFileInfosTooltip(idx, column_id, pInfos);
                    }
                    column_id++;                     // some columns can be hidden, but the id must keep good
                    if (ImGui::TableNextColumn()) {  // file size
                        if (!pInfos->fileType.isDir()) {
                            m_rightAlignText(pInfos->formatedFileSize.first.c_str(), "9999.99");
                            ImGui::SameLine(0.0f, 0.0f);
                            ImGui::Text(" %s ", pInfos->formatedFileSize.second.c_str());
                        } else {
                            ImGui::TextUnformatted("");
                        }
                        m_displayFileInfosTooltip(idx, column_id, pInfos);
                    }
                    column_id++;                     // some columns can be hidden, but the id must keep good
                    if (ImGui::TableNextColumn()) {  // file date + time
                        ImGui::Text("%s", pInfos->fileModifDate.c_str());
                        m_displayFileInfosTooltip(idx, column_id, pInfos);
                    }
                    column_id++;                     // some columns can be hidden, but the id must keep good
                    if (ImGui::TableNextColumn()) {  // file thumbnails
                        m_touchThumbnail(pInfos);
                        firstVisibleIdx       = (firstVisibleIdx < 0) ? idx : ImMin(firstVisibleIdx, idx);
                        lastVisibleIdx        = ImMax(lastVisibleIdx, idx);
                        const auto& thumbnail = pInfos->thumbnailInfo;
                        if (thumbnail.isReadyToDisplay && thumbnail.textureID && (thumbnail.textureWidth > 0) && (thumbnail.textureHeight > 0)) {
                            // the decoded size is fixed, the zoom scales it into the row square keeping its ratio
                            ImGui::Image(thumbnail.textureID, fitInSquare(thumbnail.textureWidth, thumbnail.textureHeight, imageHeight));
                        }
                        m_displayFileInfosTooltip(idx, column_id, pInfos);
                    }

                    m_endFileColorIconStyle(_showColor, _font);
                }
            }
            m_fileListClipper.End();
            m_touchThumbnailsAround(firstVisibleIdx, lastVisibleIdx, 2);
        }

#ifdef USE_EXPLORATION_BY_KEYS
        if (!fdi.inputPathActivated) {
            m_locateByInputKey(m_fileDialogInternal);
            m_exploreWithkeys(m_fileDialogInternal, listViewID);
        }
#endif  // USE_EXPLORATION_BY_KEYS

        ImGuiContext& context = *GImGui;
        if (context.LastActiveId - 1 == listViewID || context.LastActiveId == listViewID) {
            m_fileDialogInternal.fileListViewIsActive = true;
        }

        ImGui::EndTable();
    }

    ImGui::PopID();
}

#endif

// cuts aText with "..." so it fits in aMaxWidth with the current font
static std::string ellipsizeToWidth(const std::string& aText, float aMaxWidth) {
    if (ImGui::CalcTextSize(aText.c_str()).x <= aMaxWidth) {
        return aText;
    }
    static const char* s_ellipsis = "...";
    const float ellipsisWidth     = ImGui::CalcTextSize(s_ellipsis).x;
    std::string res               = aText;
    while (!res.empty() && ((ImGui::CalcTextSize(res.c_str()).x + ellipsisWidth) > aMaxWidth)) {
        res.pop_back();
    }
    return res + s_ellipsis;
}

void IGFD::FileDialog::m_drawCellsView(ImVec2 aSize) {
    auto& fdi = m_fileDialogInternal.fileManager;

    ImGui::PushID(this);
    if (ImGui::BeginChild("##FileCells", aSize)) {
        const auto& style      = ImGui::GetStyle();
        const auto mode        = m_fileDialogInternal.displayMode;
        const float iconSize   = static_cast<float>(DisplayModeLadder::IconSize(mode, m_fileDialogInternal.displayZoom));
        const float lineHeight = ImGui::GetTextLineHeight();
        const float availWidth = ImGui::GetContentRegionAvail().x;

        // the cell anatomy of the mode : icon above the name (icon grids), or icon left of the text lines
        bool iconAbove     = false;
        uint32_t textLines = 1U;
        float cellWidth    = 0.0f;
        switch (mode) {
            case IGFD_DisplayMode_List:
                cellWidth = iconSize + style.ItemInnerSpacing.x + lineHeight * 12.0f;
                textLines = 1U;
                break;
            case IGFD_DisplayMode_Tiles:
                cellWidth = iconSize + style.ItemInnerSpacing.x + lineHeight * 14.0f;
                textLines = 3U;
                break;
            case IGFD_DisplayMode_Content:
                cellWidth = availWidth;
                textLines = 2U;
                break;
            default:  // the four icon grids
                iconAbove = true;
                cellWidth = ImMax(iconSize, lineHeight * 4.0f) + style.FramePadding.x * 2.0f;
                textLines = 2U;
                break;
        }
        cellWidth              = ImMin(cellWidth, ImMax(availWidth, 1.0f));
        const float textHeight = lineHeight * static_cast<float>(textLines);
        const float cellHeight = (iconAbove ? (iconSize + style.ItemInnerSpacing.y + textHeight) : ImMax(iconSize, textHeight)) + style.FramePadding.y * 2.0f;
        const int32_t columns  = ImMax(1, static_cast<int32_t>((availWidth + style.ItemSpacing.x) / (cellWidth + style.ItemSpacing.x)));
        const int32_t count    = static_cast<int32_t>(fdi.getFilteredListSize());
        const int32_t rows     = (count + columns - 1) / columns;

        const ImU32 dimmedColor = ImGui::GetColorU32(ImGuiCol_TextDisabled);
        const ImU32 frameColor  = ImGui::GetColorU32(ImGuiCol_Border);
        std::string styleText;
        ImFont* styleFont = nullptr;
        bool showColor    = false;
#ifdef USE_THUMBNAILS
        // below the minimal size, an image content is unreadable : the entry icon stays
        const bool showImages   = (iconSize >= static_cast<float>(thumbnailsMinDisplaySize));
        int32_t firstVisibleIdx = -1;
        int32_t lastVisibleIdx  = -1;
#endif  // USE_THUMBNAILS

        m_fileListClipper.Begin(rows, cellHeight + style.ItemSpacing.y);
        while (m_fileListClipper.Step()) {
            for (int32_t row = m_fileListClipper.DisplayStart; row < m_fileListClipper.DisplayEnd; ++row) {
                for (int32_t column = 0; column < columns; ++column) {
                    const int32_t idx = row * columns + column;
                    if (idx >= count) {
                        break;
                    }
                    auto pInfos = fdi.getFilteredFileAt(static_cast<size_t>(idx));
                    if (pInfos == nullptr) {
                        continue;
                    }
                    if (column > 0) {
                        ImGui::SameLine();
                    }
                    ImGui::PushID(idx);
                    styleFont = nullptr;
                    m_beginFileColorIconStyle(pInfos, showColor, styleText, &styleFont);

                    const ImVec2 cellMin = ImGui::GetCursorScreenPos();
                    const bool selected  = fdi.isFileNameSelected(pInfos->fileNameExt);
                    if (ImGui::Selectable("##FileCell", selected, ImGuiSelectableFlags_AllowDoubleClick, ImVec2(cellWidth, cellHeight))) {
                        m_handleItemClick(pInfos);
                    }
                    if (ImGui::IsItemHovered()) {
                        ImGui::SetTooltip("%s", pInfos->tooltipMessage.empty() ? pInfos->fileNameExt.c_str() : pInfos->tooltipMessage.c_str());
                    }

                    // the image area : a frame holding the entry text image, until the images come
                    auto* drawList     = ImGui::GetWindowDrawList();
                    const ImVec2 inner = cellMin + style.FramePadding;
                    ImVec2 iconMin     = inner;
                    if (iconAbove) {
                        iconMin.x = cellMin.x + (cellWidth - iconSize) * 0.5f;
                    } else {
                        iconMin.y = cellMin.y + (cellHeight - iconSize) * 0.5f;
                    }
                    const ImVec2 iconMax = iconMin + ImVec2(iconSize, iconSize);
                    bool imageDrawn      = false;
#ifdef USE_THUMBNAILS
                    if (showImages) {
                        m_touchThumbnail(pInfos);
                        firstVisibleIdx       = (firstVisibleIdx < 0) ? idx : ImMin(firstVisibleIdx, idx);
                        lastVisibleIdx        = ImMax(lastVisibleIdx, idx);
                        const auto& thumbnail = pInfos->thumbnailInfo;
                        if (thumbnail.isReadyToDisplay && thumbnail.textureID && (thumbnail.textureWidth > 0) && (thumbnail.textureHeight > 0)) {
                            const ImVec2 imageSize = fitInSquare(thumbnail.textureWidth, thumbnail.textureHeight, iconSize);
                            const ImVec2 imageMin  = iconMin + (ImVec2(iconSize, iconSize) - imageSize) * 0.5f;
                            drawList->AddImage(thumbnail.textureID, imageMin, imageMin + imageSize);
                            imageDrawn = true;
                        }
                    }
#endif  // USE_THUMBNAILS
#ifdef USE_SYSTEM_ICONS
                    if (!imageDrawn) {
                        const auto* iconPtr = m_getSystemIcon(pInfos, iconSize);
                        if (iconPtr != nullptr) {
                            const ImVec2 imageSize = fitInSquare(iconPtr->width, iconPtr->height, iconSize);
                            const ImVec2 imageMin  = iconMin + (ImVec2(iconSize, iconSize) - imageSize) * 0.5f;
                            drawList->AddImage(iconPtr->textureId, imageMin, imageMin + imageSize);
                            imageDrawn = true;
                        }
                    }
#endif  // USE_SYSTEM_ICONS
                    if (!imageDrawn) {
                        if (iconSize >= lineHeight) {
                            drawList->AddRect(iconMin, iconMax, frameColor, style.FrameRounding);
                        }
                        const std::string iconText = m_getEntryIconText(pInfos);
                        const ImVec2 iconTextSize  = ImGui::CalcTextSize(iconText.c_str());
                        if (iconTextSize.x <= iconSize) {
                            drawList->AddText(iconMin + (ImVec2(iconSize, iconSize) - iconTextSize) * 0.5f, ImGui::GetColorU32(ImGuiCol_Text), iconText.c_str());
                        }
                    }

                    // the text lines : the name, then the metadata in dimmed ink
                    std::string typeText = pInfos->fileType.isDir() ? std::string(displayModeFolderTypeString) : pInfos->fileExtLevels[0];
#ifdef USE_SYSTEM_ICONS
                    if (m_isSystemIconsEnabled()) {
                        std::string systemTypeName;
                        if (m_fileDialogInternal.systemIcons.getTypeName(*pInfos, systemTypeName)) {
                            typeText = systemTypeName;
                        }
                    }
#endif  // USE_SYSTEM_ICONS
                    std::string sizeText;
                    if (!pInfos->fileType.isDir()) {
                        sizeText = pInfos->formatedFileSize.first + " " + pInfos->formatedFileSize.second;
                    }
                    if (iconAbove) {
                        const float textWidth  = cellWidth - style.FramePadding.x * 2.0f;
                        const std::string name = ellipsizeToWidth(pInfos->fileNameExt, textWidth);
                        const float nameWidth  = ImGui::CalcTextSize(name.c_str()).x;
                        drawList->AddText(ImVec2(cellMin.x + (cellWidth - nameWidth) * 0.5f, iconMax.y + style.ItemInnerSpacing.y), ImGui::GetColorU32(ImGuiCol_Text), name.c_str());
                    } else {
                        const float textX     = iconMax.x + style.ItemInnerSpacing.x;
                        const float textWidth = cellMin.x + cellWidth - style.FramePadding.x - textX;
                        float textY           = cellMin.y + (cellHeight - textHeight) * 0.5f;
                        drawList->AddText(ImVec2(textX, textY), ImGui::GetColorU32(ImGuiCol_Text), ellipsizeToWidth(pInfos->fileNameExt, textWidth).c_str());
                        if (mode == IGFD_DisplayMode_Tiles) {
                            textY += lineHeight;
                            drawList->AddText(ImVec2(textX, textY), dimmedColor, ellipsizeToWidth(typeText, textWidth).c_str());
                            textY += lineHeight;
                            drawList->AddText(ImVec2(textX, textY), dimmedColor, ellipsizeToWidth(sizeText, textWidth).c_str());
                        } else if (mode == IGFD_DisplayMode_Content) {
                            textY += lineHeight;
                            const std::string metadata = typeText + "    " + sizeText + "    " + pInfos->fileModifDate;
                            drawList->AddText(ImVec2(textX, textY), dimmedColor, ellipsizeToWidth(metadata, textWidth).c_str());
                        }
                    }

                    m_endFileColorIconStyle(showColor, styleFont);
                    ImGui::PopID();
                }
            }
        }
        m_fileListClipper.End();
#ifdef USE_THUMBNAILS
        if (showImages) {
            m_touchThumbnailsAround(firstVisibleIdx, lastVisibleIdx, 2 * columns);  // two rows around the view stay warm
        }
#endif  // USE_THUMBNAILS
    }
    ImGui::EndChild();
    ImGui::PopID();
}

void IGFD::FileDialog::m_drawDisplayModeToolBar() {
    static const char* s_modeLabels[IGFD_DisplayMode_Count] = {
        displayModeExtraLargeIconsString,  //
        displayModeLargeIconsString,       //
        displayModeMediumIconsString,      //
        displayModeSmallIconsString,       //
        displayModeListString,             //
        displayModeTilesString,            //
        displayModeContentString,          //
        displayModeThumbnailsString,       //
        displayModeDetailsString,          //
    };
    const auto mode = m_fileDialogInternal.displayMode;
    float comboWidth = 0.0f;
    for (const char* label : s_modeLabels) {
        comboWidth = ImMax(comboWidth, ImGui::CalcTextSize(label).x);
    }
    ImGui::SetNextItemWidth(comboWidth + ImGui::GetFrameHeight() + ImGui::GetStyle().FramePadding.x * 2.0f);
    if (IMGUI_BEGIN_COMBO("##DisplayMode", s_modeLabels[mode], ImGuiComboFlags_None)) {
        for (int32_t modeIdx = 0; modeIdx < IGFD_DisplayMode_Count; ++modeIdx) {
            if (ImGui::Selectable(s_modeLabels[modeIdx], modeIdx == mode)) {
                m_fileDialogInternal.setDisplayMode(modeIdx, m_fileDialogInternal.displayZoom);
            }
        }
        ImGui::EndCombo();
    }
    if (DisplayModeLadder::HasZoom(mode)) {
        // the slider walks the zoom steps of the mode, its label tells the size in px
        ImGui::SameLine();
        int zoom = static_cast<int>(m_fileDialogInternal.displayZoom);
        char sizeLabel[32];
        ImFormatString(sizeLabel, IM_ARRAYSIZE(sizeLabel), "%d px", DisplayModeLadder::IconSize(mode, m_fileDialogInternal.displayZoom));
        ImGui::SetNextItemWidth(ImGui::CalcTextSize("0000 px").x + ImGui::GetStyle().FramePadding.x * 4.0f);
        if (ImGui::SliderInt("##DisplayZoom", &zoom, 0, static_cast<int>(DisplayModeLadder::ZoomCount(mode)) - 1, sizeLabel)) {
            m_fileDialogInternal.setDisplayMode(mode, static_cast<uint32_t>(zoom));
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", displayModeZoomHelpString);
        }
    }
#ifdef USE_THUMBNAILS
    ImGui::SameLine();
    m_drawThumbnailGenerationProgress();
#endif  // USE_THUMBNAILS
}

void IGFD::FileDialog::m_drawSidePane(float aHeight) {
    ImGui::SameLine();

    ImGui::BeginChild("##FileTypes", ImVec2(0, aHeight));

    m_fileDialogInternal.getDialogConfig().sidePane(m_fileDialogInternal.filterManager.getSelectedFilter().getFirstFilter().c_str(), m_fileDialogInternal.getDialogConfigRef().userDatas, &m_fileDialogInternal.canWeContinue);
    ImGui::EndChild();
}

void IGFD::FileDialog::close() {
    m_fileDialogInternal.dialogKey.clear();
    m_fileDialogInternal.showDialog = false;
}

bool IGFD::FileDialog::wasOpenedThisFrame(const std::string& aKey) const {
    bool res = m_fileDialogInternal.showDialog && m_fileDialogInternal.dialogKey == aKey;
    if (res) {
        res &= m_fileDialogInternal.lastImGuiFrameCount == GImGui->FrameCount;  // return true if a dialog was displayed in this frame
    }
    return res;
}

bool IGFD::FileDialog::wasOpenedThisFrame() const {
    bool res = m_fileDialogInternal.showDialog;
    if (res) {
        res &= m_fileDialogInternal.lastImGuiFrameCount == GImGui->FrameCount;  // return true if a dialog was displayed in this frame
    }
    return res;
}

bool IGFD::FileDialog::isOpened(const std::string& aKey) const {
    return (m_fileDialogInternal.showDialog && m_fileDialogInternal.dialogKey == aKey);
}

void IGFD::FileDialog::setDisplayMode(IGFD_DisplayMode aMode, uint32_t aZoom) {
    m_fileDialogInternal.setDisplayMode(aMode, aZoom);
}

IGFD_DisplayMode IGFD::FileDialog::getDisplayMode() const {
    return m_fileDialogInternal.displayMode;
}

uint32_t IGFD::FileDialog::getDisplayZoom() const {
    return m_fileDialogInternal.displayZoom;
}

#ifdef IGFD_USE_GPU_TEXTURES
void IGFD::FileDialog::manageGPUTextures() {
    m_fileDialogInternal.gpuTextures.manageGPUTextures();
}
#endif  // IGFD_USE_GPU_TEXTURES

bool IGFD::FileDialog::isOpened() const {
    return m_fileDialogInternal.showDialog;
}

std::string IGFD::FileDialog::getOpenedKey() const {
    if (m_fileDialogInternal.showDialog) {
        return m_fileDialogInternal.dialogKey;
    }
    return "";
}

std::string IGFD::FileDialog::getFilePathName(IGFD_ResultMode aFlag) {
    return m_fileDialogInternal.fileManager.getResultingFilePathName(m_fileDialogInternal, aFlag);
}

std::string IGFD::FileDialog::getCurrentPath() {
    return m_fileDialogInternal.fileManager.getResultingPath();
}

std::string IGFD::FileDialog::getCurrentFileName(IGFD_ResultMode aFlag) {
    return m_fileDialogInternal.fileManager.getResultingFileName(m_fileDialogInternal, aFlag);
}

std::string IGFD::FileDialog::getCurrentFilter() {
    return m_fileDialogInternal.filterManager.getSelectedFilter().title;
}

std::map<std::string, std::string> IGFD::FileDialog::getSelection(IGFD_ResultMode aFlag) {
    return m_fileDialogInternal.fileManager.getResultingSelection(m_fileDialogInternal, aFlag);
}

IGFD::UserDatas IGFD::FileDialog::getUserDatas() const {
    return m_fileDialogInternal.getDialogConfig().userDatas;
}

bool IGFD::FileDialog::isOk() const {
    return m_fileDialogInternal.isOk;
}

void IGFD::FileDialog::setFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const FileStyle& aInfos) {
    m_fileDialogInternal.filterManager.setFileStyle(aFlags, aCriteria, aInfos);
}

void IGFD::FileDialog::setFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const ImVec4& aColor, const std::string& aIcon, ImFont* apFont) {
    m_fileDialogInternal.filterManager.setFileStyle(aFlags, aCriteria, aColor, aIcon, apFont);
}

void IGFD::FileDialog::setFileStyle(FileStyle::FileStyleFunctor aFunctor) {
    m_fileDialogInternal.filterManager.setFileStyle(aFunctor);
}

bool IGFD::FileDialog::getFileStyle(const IGFD_FileStyleFlags& aFlags, const std::string& aCriteria, ImVec4* aoColor, std::string* aoIcon, ImFont** aoFont) {
    return m_fileDialogInternal.filterManager.getFileStyle(aFlags, aCriteria, aoColor, aoIcon, aoFont);
}

void IGFD::FileDialog::clearFilesStyle() {
    m_fileDialogInternal.filterManager.clearFilesStyle();
}

void IGFD::FileDialog::setLocales(const int& /*aLocaleCategory*/, const std::string& aLocaleBegin, const std::string& aLocaleEnd) {
    m_fileDialogInternal.useCustomLocale = true;
    m_fileDialogInternal.localeBegin       = aLocaleBegin;
    m_fileDialogInternal.localeEnd         = aLocaleEnd;
}

//////////////////////////////////////////////////////////////////////////////
//// OVERWRITE DIALOG ////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////

bool IGFD::FileDialog::m_confirmOrOpenOverWriteFileDialogIfNeeded(bool aLastAction, ImGuiWindowFlags aFlags) {
    // if confirmation => return true for confirm the overwrite et quit the dialog
    // if cancel => return false && set IsOk to false for keep inside the dialog

    // if IsOk == false => return false for quit the dialog
    if (!m_fileDialogInternal.isOk && aLastAction) {
        m_quitFrame();
        return true;
    }

    // if IsOk == true && no check of overwrite => return true for confirm the dialog
    if (m_fileDialogInternal.isOk && aLastAction && !(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_ConfirmOverwrite)) {
        m_quitFrame();
        return true;
    }

    // if IsOk == true && check of overwrite => return false and show confirm to overwrite dialog
    if ((m_fileDialogInternal.okResultToConfirm || (m_fileDialogInternal.isOk && aLastAction)) && (m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_ConfirmOverwrite)) {
        if (m_fileDialogInternal.isOk)  // catched only one time
        {
            if (!m_fileDialogInternal.fileManager.getFileSystemInstance()->isFileExist(getFilePathName()))  // not existing => quit dialog
            {
                m_quitFrame();
                return true;
            } else  // existing => confirm dialog to open
            {
                m_fileDialogInternal.isOk              = false;
                m_fileDialogInternal.okResultToConfirm = true;
            }
        }

        std::string name = OverWriteDialogTitleString "##" + m_fileDialogInternal.dialogTitle + m_fileDialogInternal.dialogKey + "OverWriteDialog";

        bool res = false;

        ImGui::OpenPopup(name.c_str());
        if (ImGui::BeginPopupModal(name.c_str(), (bool*)0, aFlags | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
            ImGui::SetWindowPos(m_fileDialogInternal.dialogCenterPos - ImGui::GetWindowSize() * 0.5f);  // next frame needed for GetWindowSize to work

            ImGui::Text("%s", OverWriteDialogMessageString);

            if (IMGUI_BUTTON(OverWriteDialogConfirmButtonString)) {
                m_fileDialogInternal.okResultToConfirm = false;
                m_fileDialogInternal.isOk              = true;
                res                                    = true;
                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();

            if (IMGUI_BUTTON(OverWriteDialogCancelButtonString)) {
                m_fileDialogInternal.okResultToConfirm = false;
                m_fileDialogInternal.isOk              = false;
                res                                    = false;
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }

        if (res) {
            m_quitFrame();
        }
        return res;
    }

    return false;
}

#endif  // __cplusplus

// return an initialized IGFD_FileDialog_Config
IGFD_C_API IGFD_FileDialog_Config IGFD_FileDialog_Config_Get() {
    IGFD_FileDialog_Config res = {};
    res.path                   = "";
    res.fileName               = "";
    res.filePathName           = "";
    res.countSelectionMax      = 1;
    res.defaultFilterIdx       = -1;
    res.displayMode            = IGFD_DisplayMode_Details;
    res.userDatas              = nullptr;
    res.sidePane               = nullptr;
    res.sidePaneWidth          = 250.0f;
    res.flags                  = ImGuiFileDialogFlags_Default;
    return res;
}

// Return an initialized IGFD_Selection_Pair
IGFD_C_API IGFD_Selection_Pair IGFD_Selection_Pair_Get(void) {
    IGFD_Selection_Pair res = {};
    res.fileName            = nullptr;
    res.filePathName        = nullptr;
    return res;
}

// destroy only the content of apSelectionPair
IGFD_C_API void IGFD_Selection_Pair_DestroyContent(IGFD_Selection_Pair* apSelectionPair) {
    if (apSelectionPair) {
        delete[] apSelectionPair->fileName;
        delete[] apSelectionPair->filePathName;
    }
}

// Return an initialized IGFD_Selection
IGFD_C_API IGFD_Selection IGFD_Selection_Get(void) {
    return {nullptr, 0U};
}

// destroy only the content of apSelection
IGFD_C_API void IGFD_Selection_DestroyContent(IGFD_Selection* apSelection) {
    if (apSelection) {
        if (apSelection->table) {
            for (size_t idx = 0U; idx < apSelection->count; idx++) {
                IGFD_Selection_Pair_DestroyContent(&apSelection->table[idx]);
            }
            delete[] apSelection->table;
        }
        apSelection->count = 0U;
    }
}

// create an instance of ImGuiFileDialog
IGFD_C_API ImGuiFileDialog* IGFD_Create(void) {
    return new ImGuiFileDialog();
}

// destroy the instance of ImGuiFileDialog
IGFD_C_API void IGFD_Destroy(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        delete apContextPtr;
        apContextPtr = nullptr;
    }
}

IGFD_C_API void IGFD_OpenDialog(             // open a standard dialog
    ImGuiFileDialog* apContextPtr,            // ImGuiFileDialog context
    const char* aKey,                        // key dialog
    const char* aTitle,                      // title
    const char* aFilters,                    // filters/filter collections. set it to null for directory mode
    const IGFD_FileDialog_Config aConfig) {  // path
    if (apContextPtr != nullptr) {
        IGFD::FileDialogConfig config;
        config.path              = aConfig.path;
        config.fileName          = aConfig.fileName;
        config.filePathName      = aConfig.filePathName;
        config.countSelectionMax = aConfig.countSelectionMax;
        config.defaultFilterIdx  = aConfig.defaultFilterIdx;
        config.displayMode       = aConfig.displayMode;
        config.userDatas         = aConfig.userDatas;
        config.flags             = aConfig.flags;
        config.sidePane          = aConfig.sidePane;
        config.sidePaneWidth     = aConfig.sidePaneWidth;
        apContextPtr->openDialog(aKey, aTitle, aFilters, config);
    }
}

IGFD_C_API bool IGFD_DisplayDialog(ImGuiFileDialog* apContextPtr, const char* aKey, ImGuiWindowFlags aFlags, ImVec2 aMinSize, ImVec2 aMaxSize) {
    if (apContextPtr != nullptr) {
        return apContextPtr->display(aKey, aFlags, aMinSize, aMaxSize);
    }
    return false;
}

IGFD_C_API void IGFD_CloseDialog(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        apContextPtr->close();
    }
}

IGFD_C_API bool IGFD_IsOk(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        return apContextPtr->isOk();
    }
    return false;
}

IGFD_C_API bool IGFD_WasKeyOpenedThisFrame(ImGuiFileDialog* apContextPtr, const char* aKey) {
    if (apContextPtr != nullptr) {
        return apContextPtr->wasOpenedThisFrame(aKey);
    }
    return false;
}

IGFD_C_API bool IGFD_WasOpenedThisFrame(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        return apContextPtr->wasOpenedThisFrame();
    }

    return false;
}

IGFD_C_API bool IGFD_IsKeyOpened(ImGuiFileDialog* apContextPtr, const char* aCurrentOpenedKey) {
    if (apContextPtr != nullptr) {
        return apContextPtr->isOpened(aCurrentOpenedKey);
    }

    return false;
}

IGFD_C_API bool IGFD_IsOpened(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        return apContextPtr->isOpened();
    }

    return false;
}

IGFD_C_API IGFD_Selection IGFD_GetSelection(ImGuiFileDialog* apContextPtr, IGFD_ResultMode aMode) {
    IGFD_Selection res = IGFD_Selection_Get();
    if (apContextPtr != nullptr) {
        auto sel = apContextPtr->getSelection(aMode);
        if (!sel.empty()) {
            res.count = sel.size();
            res.table = new IGFD_Selection_Pair[res.count];

            size_t idx = 0U;
            for (const auto& selectionEntry : sel) {
                IGFD_Selection_Pair* pair = res.table + idx++;

                // fileNameExt
                if (!selectionEntry.first.empty()) {
                    size_t siz     = selectionEntry.first.size() + 1U;
                    pair->fileName = new char[siz];
#ifndef _MSC_VER
                    strncpy(pair->fileName, selectionEntry.first.c_str(), siz);
#else   // _MSC_VER
                    strncpy_s(pair->fileName, siz, selectionEntry.first.c_str(), siz);
#endif  // _MSC_VER
                    pair->fileName[siz - 1U] = '\0';
                }

                // filePathName
                if (!selectionEntry.second.empty()) {
                    size_t siz         = selectionEntry.second.size() + 1U;
                    pair->filePathName = new char[siz];
#ifndef _MSC_VER
                    strncpy(pair->filePathName, selectionEntry.second.c_str(), siz);
#else   // _MSC_VER
                    strncpy_s(pair->filePathName, siz, selectionEntry.second.c_str(), siz);
#endif  // _MSC_VER
                    pair->filePathName[siz - 1U] = '\0';
                }
            }

            return res;
        }
    }

    return res;
}

IGFD_C_API char* IGFD_GetFilePathName(ImGuiFileDialog* apContextPtr, IGFD_ResultMode aMode) {
    char* res = nullptr;

    if (apContextPtr != nullptr) {
        auto result = apContextPtr->getFilePathName(aMode);
        if (!result.empty()) {
            size_t siz = result.size() + 1U;
            res        = (char*)malloc(siz);
            if (res) {
#ifndef _MSC_VER
                strncpy(res, result.c_str(), siz);
#else   // _MSC_VER
                strncpy_s(res, siz, result.c_str(), siz);
#endif  // _MSC_VER
                res[siz - 1U] = '\0';
            }
        }
    }

    return res;
}

IGFD_C_API char* IGFD_GetCurrentFileName(ImGuiFileDialog* apContextPtr, IGFD_ResultMode aMode) {
    char* res = nullptr;

    if (apContextPtr != nullptr) {
        auto result = apContextPtr->getCurrentFileName(aMode);
        if (!result.empty()) {
            size_t siz = result.size() + 1U;
            res        = (char*)malloc(siz);
            if (res) {
#ifndef _MSC_VER
                strncpy(res, result.c_str(), siz);
#else   // _MSC_VER
                strncpy_s(res, siz, result.c_str(), siz);
#endif  // _MSC_VER
                res[siz - 1U] = '\0';
            }
        }
    }

    return res;
}

IGFD_C_API char* IGFD_GetCurrentPath(ImGuiFileDialog* apContextPtr) {
    char* res = nullptr;

    if (apContextPtr != nullptr) {
        auto result = apContextPtr->getCurrentPath();
        if (!result.empty()) {
            size_t siz = result.size() + 1U;
            res        = (char*)malloc(siz);
            if (res) {
#ifndef _MSC_VER
                strncpy(res, result.c_str(), siz);
#else   // _MSC_VER
                strncpy_s(res, siz, result.c_str(), siz);
#endif  // _MSC_VER
                res[siz - 1U] = '\0';
            }
        }
    }

    return res;
}

IGFD_C_API char* IGFD_GetCurrentFilter(ImGuiFileDialog* apContextPtr) {
    char* res = nullptr;

    if (apContextPtr != nullptr) {
        auto result = apContextPtr->getCurrentFilter();
        if (!result.empty()) {
            size_t siz = result.size() + 1U;
            res        = (char*)malloc(siz);
            if (res) {
#ifndef _MSC_VER
                strncpy(res, result.c_str(), siz);
#else   // _MSC_VER
                strncpy_s(res, siz, result.c_str(), siz);
#endif  // _MSC_VER
                res[siz - 1U] = '\0';
            }
        }
    }

    return res;
}

IGFD_C_API void* IGFD_GetUserDatas(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        return apContextPtr->getUserDatas();
    }

    return nullptr;
}

IGFD_C_API void IGFD_SetFileStyle(ImGuiFileDialog* apContextPtr, IGFD_FileStyleFlags aFlags, const char* aCriteria, ImVec4 aColor, const char* aIcon,
                                  ImFont* apFont)  //-V813
{
    if (apContextPtr != nullptr) {
        apContextPtr->setFileStyle(aFlags, aCriteria, aColor, aIcon, apFont);
    }
}

IGFD_C_API void IGFD_SetFileStyle2(ImGuiFileDialog* apContextPtr, IGFD_FileStyleFlags aFlags, const char* aCriteria, float aR, float aG, float aB, float aA, const char* aIcon, ImFont* apFont) {
    if (apContextPtr != nullptr) {
        apContextPtr->setFileStyle(aFlags, aCriteria, ImVec4(aR, aG, aB, aA), aIcon, apFont);
    }
}

IGFD_C_API bool IGFD_GetFileStyle(ImGuiFileDialog* apContextPtr, IGFD_FileStyleFlags aFlags, const char* aCriteria, ImVec4* aoColor, char** aoIconText, ImFont** aoFont) {
    if (apContextPtr != nullptr) {
        std::string icon;
        bool res = apContextPtr->getFileStyle(aFlags, aCriteria, aoColor, &icon, aoFont);
        if (!icon.empty() && aoIconText) {
            size_t siz    = icon.size() + 1U;
            *aoIconText = (char*)malloc(siz);
            if (*aoIconText) {
#ifndef _MSC_VER
                strncpy(*aoIconText, icon.c_str(), siz);
#else   // _MSC_VER
                strncpy_s(*aoIconText, siz, icon.c_str(), siz);
#endif  // _MSC_VER
                (*aoIconText)[siz - 1U] = '\0';
            }
        }
        return res;
    }

    return false;
}

IGFD_C_API void IGFD_ClearFilesStyle(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        apContextPtr->clearFilesStyle();
    }
}

IGFD_C_API void setLocales(ImGuiFileDialog* apContextPtr, const int aCategory, const char* aBeginLocale, const char* aEndLocale) {
    if (apContextPtr != nullptr) {
        apContextPtr->setLocales(aCategory, (aBeginLocale ? aBeginLocale : ""), (aEndLocale ? aEndLocale : ""));
    }
}

#ifdef USE_EXPLORATION_BY_KEYS
IGFD_C_API void IGFD_SetFlashingAttenuationInSeconds(ImGuiFileDialog* apContextPtr, float aAttenValue) {
    if (apContextPtr != nullptr) {
        apContextPtr->setFlashingAttenuationInSeconds(aAttenValue);
    }
}
#endif

#ifdef USE_PLACES_FEATURE
IGFD_C_API char* IGFD_SerializePlaces(ImGuiFileDialog* apContextPtr, bool aDontSerializeCodeBasedPlaces) {
    char* res = nullptr;

    if (apContextPtr != nullptr) {
        auto serializedPlaces = apContextPtr->serializePlaces(aDontSerializeCodeBasedPlaces);
        if (!serializedPlaces.empty()) {
            size_t siz = serializedPlaces.size() + 1U;
            res        = (char*)malloc(siz);
            if (res) {
#ifndef _MSC_VER
                strncpy(res, serializedPlaces.c_str(), siz);
#else   // _MSC_VER
                strncpy_s(res, siz, serializedPlaces.c_str(), siz);
#endif  // _MSC_VER
                res[siz - 1U] = '\0';
            }
        }
    }

    return res;
}

IGFD_C_API void IGFD_DeserializePlaces(ImGuiFileDialog* apContextPtr, const char* aPlaces) {
    if (apContextPtr != nullptr) {
        apContextPtr->deserializePlaces(aPlaces);
    }
}

IGFD_C_API bool IGFD_AddPlacesGroup(ImGuiFileDialog* apContextPtr, const char* aGroupName, size_t aDisplayOrder, bool aCanBeEdited) {
    if (apContextPtr != nullptr) {
        return apContextPtr->addPlacesGroup(aGroupName, aDisplayOrder, aCanBeEdited);
    }
    return false;
}

IGFD_C_API bool IGFD_RemovePlacesGroup(ImGuiFileDialog* apContextPtr, const char* aGroupName) {
    if (apContextPtr != nullptr) {
        return apContextPtr->removePlacesGroup(aGroupName);
    }
    return false;
}

IGFD_C_API bool IGFD_AddPlace(ImGuiFileDialog* apContextPtr, const char* aGroupName, const char* aPlaceName, const char* aPlacePath, bool aCanBeSaved, const char* aIconText) {
    if (apContextPtr != nullptr) {
        auto group_ptr = apContextPtr->getPlacesGroupPtr(aGroupName);
        if (group_ptr != nullptr) {
            IGFD::FileStyle style;
            style.icon = aIconText;
            return group_ptr->addPlace(aPlaceName, aPlacePath, aCanBeSaved, style);
        }
    }
    return false;
}

IGFD_C_API bool IGFD_RemovePlace(ImGuiFileDialog* apContextPtr, const char* aGroupName, const char* aPlaceName) {
    if (apContextPtr != nullptr) {
        auto group_ptr = apContextPtr->getPlacesGroupPtr(aGroupName);
        if (group_ptr != nullptr) {
            return group_ptr->removePlace(aPlaceName);
        }
    }
    return false;
}

#endif

#ifdef IGFD_USE_GPU_TEXTURES
IGFD_C_API void manageGPUTextures(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        apContextPtr->manageGPUTextures();
    }
}
#endif  // IGFD_USE_GPU_TEXTURES

#pragma endregion
