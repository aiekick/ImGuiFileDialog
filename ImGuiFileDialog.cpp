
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

#ifdef USE_THUMBNAILS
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
#endif  // USE_THUMBNAILS

///////////////////////////////
// FLOAT MACROS
///////////////////////////////

// float comparisons
#ifndef IS_FLOAT_DIFFERENT
#define IS_FLOAT_DIFFERENT(a, b) (fabs((a) - (b)) > FLT_EPSILON)
#endif  // IS_FLOAT_DIFFERENT
#ifndef IS_FLOAT_EQUAL
#define IS_FLOAT_EQUAL(a, b) (fabs((a) - (b)) < FLT_EPSILON)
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

#ifdef USE_THUMBNAILS
#ifndef tableHeaderFileThumbnailsString
#define tableHeaderFileThumbnailsString "Thumbnails"
#endif  // tableHeaderFileThumbnailsString
#ifndef DisplayMode_FilesList_ButtonString
#define DisplayMode_FilesList_ButtonString "FL"
#endif  // DisplayMode_FilesList_ButtonString
#ifndef DisplayMode_FilesList_ButtonHelp
#define DisplayMode_FilesList_ButtonHelp "File List"
#endif  // DisplayMode_FilesList_ButtonHelp
#ifndef DisplayMode_ThumbailsList_ButtonString
#define DisplayMode_ThumbailsList_ButtonString "TL"
#endif  // DisplayMode_ThumbailsList_ButtonString
#ifndef DisplayMode_ThumbailsList_ButtonHelp
#define DisplayMode_ThumbailsList_ButtonHelp "Thumbnails List"
#endif  // DisplayMode_ThumbailsList_ButtonHelp
#ifndef DisplayMode_ThumbailsGrid_ButtonString
#define DisplayMode_ThumbailsGrid_ButtonString "TG"
#endif  // DisplayMode_ThumbailsGrid_ButtonString
#ifndef DisplayMode_ThumbailsGrid_ButtonHelp
#define DisplayMode_ThumbailsGrid_ButtonHelp "Thumbnails Grid"
#endif  // DisplayMode_ThumbailsGrid_ButtonHelp
#ifndef DisplayMode_ThumbailsList_ImageHeight
#define DisplayMode_ThumbailsList_ImageHeight 32.0f
#endif  // DisplayMode_ThumbailsList_ImageHeight
#ifndef IMGUI_RADIO_BUTTON
inline bool inRadioButton(const char* aLabel, bool aToggled) {
    bool pressed = false;
    if (aToggled) {
        ImVec4 bua = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
        ImVec4 te  = ImGui::GetStyleColorVec4(ImGuiCol_Text);
        ImGui::PushStyleColor(ImGuiCol_Button, te);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, te);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, te);
        ImGui::PushStyleColor(ImGuiCol_Text, bua);
    }
    pressed = IMGUI_BUTTON(aLabel);
    if (aToggled) {
        ImGui::PopStyleColor(4);  //-V112
    }
    return pressed;
}
#define IMGUI_RADIO_BUTTON inRadioButton
#endif  // IMGUI_RADIO_BUTTON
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

static std::string pathToString(const std::filesystem::aPath& aPath) {
#ifdef _IGFD_WIN_
    return IGFD::Utils::UTF8Encode(aPath.wstring());
#else
    return aPath.string();
#endif
}

class FileSystemStd : public IGFD::IFileSystem {
public:
    bool IsDirectoryCanBeOpened(const std::string& aName) override {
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
    bool IsDirectoryExist(const std::string& aName) override {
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
    bool IsDirectory(const std::string& aFilePathName) override {
        return IsDirectoryExist(aFilePathName);
    }
    bool IsFileExist(const std::string& aName) override {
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
    bool CreateDirectoryIfNotExist(const std::string& aName) override {
        if (aName.empty()) {
            return false;
        }
        if (IsDirectoryExist(aName)) {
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

    std::vector<IGFD::PathDisplayedName> GetDevicesList() override {
        std::vector<IGFD::PathDisplayedName> res;
#ifdef _IGFD_WIN_
        const DWORD mydevices = 2048;
        char lpBuffer[2048];
#define mini(a, b) (((a) < (b)) ? (a) : (b))
        const DWORD countChars = mini(GetLogicalDriveStringsA(mydevices, lpBuffer), 2047);
#undef mini
        if (countChars > 0U && countChars < 2049U) {
            std::string var = std::string(lpBuffer, (size_t)countChars);
            IGFD::Utils::ReplaceString(var, "\\", "");
            auto arr = IGFD::Utils::SplitStringToVector(var, '\0', false);
            wchar_t szVolumeName[2048];
            IGFD::PathDisplayedName path_name;
            for (auto& a : arr) {
                path_name.first = a;
                path_name.second.clear();
                std::wstring wpath = IGFD::Utils::UTF8Decode(a);
                if (GetVolumeInformationW(wpath.c_str(), szVolumeName, 2048, nullptr, nullptr, nullptr, nullptr, 0)) {
                    path_name.second = IGFD::Utils::UTF8Encode(szVolumeName);
                    res.push_back(path_name);
                }
            }
        }
#endif  // _IGFD_WIN_
        return res;
    }

    IGFD::Utils::PathStruct ParsePathFileName(const std::string& aPathFileName) override {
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
            } else if (fs::is_regular_file(fsPath)) {
                res.name = pathToString(fsPath.filename());
                res.path = pathToString(fsPath.parent_path());
                res.isOk = true;
            }
        } catch (const std::exception& ex) {
            IGFD_COUT << "IGFD : " << ex.what() << std::endl;
        }
        return res;
    }

    std::vector<IGFD::FileInfos> ScanDirectory(const std::string& aPath) override {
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
                        fileType.SetSymLink(file.is_symlink());
                        fileType.SetContent(IGFD::FileType::ContentType::LinkToUnknown);
                    }
                    if (file.is_directory()) {
                        fileType.SetContent(IGFD::FileType::ContentType::Directory);
                    }  // directory or symlink to directory
                    else if (file.is_regular_file()) {
                        fileType.SetContent(IGFD::FileType::ContentType::File);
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
    void GetFileDateAndSize(const std::string& aFilePathName, const IGFD::FileType& aFileType, std::string& aoDate, size_t& aoSize) override {
        namespace fs = std::filesystem;
        try {
            fs::path fpath(aFilePathName);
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
};
#define FILE_SYSTEM_OVERRIDE FileSystemStd
#else
class FileSystemDirent : public IGFD::IFileSystem {
public:
    bool IsDirectoryCanBeOpened(const std::string& aName) override {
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
    bool IsDirectoryExist(const std::string& aName) override {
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
    bool IsFileExist(const std::string& aName) override {
        std::ifstream docFile(aName, std::ios::in);
        if (docFile.is_open()) {
            docFile.close();
            return true;
        }
        return false;
    }
    bool CreateDirectoryIfNotExist(const std::string& aName) override {
        bool res = false;
        if (!aName.empty()) {
            if (!IsDirectoryExist(aName)) {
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

    std::vector<IGFD::PathDisplayedName> GetDevicesList() override {
        std::vector<IGFD::PathDisplayedName> res;
#ifdef _IGFD_WIN_
        const DWORD mydevices = 2048;
        char lpBuffer[2048];
#define mini(a, b) (((a) < (b)) ? (a) : (b))
        const DWORD countChars = mini(GetLogicalDriveStringsA(mydevices, lpBuffer), 2047);
#undef mini
        if (countChars > 0U && countChars < 2049U) {
            std::string var = std::string(lpBuffer, (size_t)countChars);
            IGFD::Utils::ReplaceString(var, "\\", "");
            auto arr = IGFD::Utils::SplitStringToVector(var, '\0', false);
            wchar_t szVolumeName[2048];
            IGFD::PathDisplayedName path_name;
            for (auto& a : arr) {
                path_name.first = a;
                path_name.second.clear();
                std::wstring wpath = IGFD::Utils::UTF8Decode(a);
                if (GetVolumeInformationW(wpath.c_str(), szVolumeName, 2048, nullptr, nullptr, nullptr, nullptr, 0)) {
                    path_name.second = IGFD::Utils::UTF8Encode(szVolumeName);
                    res.push_back(path_name);
                }
            }
        }
#endif  // _IGFD_WIN_
        return res;
    }

    IGFD::Utils::PathStruct ParsePathFileName(const std::string& aPathFileName) override {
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

    std::vector<IGFD::FileInfos> ScanDirectory(const std::string& aPath) override {
        std::vector<IGFD::FileInfos> res;
        struct dirent** files = nullptr;
        size_t n              = scandir(aPath.c_str(), &files, nullptr,                         //
                                        [](const struct dirent** a, const struct dirent** b) {  //
                               return strcoll((*a)->d_name, (*b)->d_name);
                           });
        if (n && files) {
            for (size_t i = 0; i < n; ++i) {
                struct dirent* ent = files[i];
                IGFD::FileType fileType;
                switch (ent->d_type) {
                    case DT_DIR: fileType.SetContent(IGFD::FileType::ContentType::Directory); break;
                    case DT_REG: fileType.SetContent(IGFD::FileType::ContentType::File); break;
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
                                fileType.SetSymLink(true);
                                // by default if we can't figure out the target type.
                                fileType.SetContent(IGFD::FileType::ContentType::LinkToUnknown);
                            }
                            if (sb.st_mode & S_IFREG) {
                                fileType.SetContent(IGFD::FileType::ContentType::File);
                                break;
                            } else if (sb.st_mode & S_IFDIR) {
                                fileType.SetContent(IGFD::FileType::ContentType::Directory);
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
            for (size_t i = 0; i < n; ++i) {
                free(files[i]);
            }
            free(files);
        }
        return res;
    }
    bool IsDirectory(const std::string& aFilePathName) override {
        DIR* pDir = opendir(aFilePathName.c_str());
        if (pDir) {
            (void)closedir(pDir);
            return true;
        }
        return false;
    }
    void GetFileDateAndSize(const std::string& aFilePathName, const IGFD::FileType& aFileType, std::string& aoDate, size_t& aoSize) override {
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
};
#define FILE_SYSTEM_OVERRIDE FileSystemDirent
#endif  // USE_STD_FILESYSTEM
#else
#include CUSTOM_FILESYSTEM_INCLUDE
#endif  // USE_CUSTOM_FILESYSTEM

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
    for (char& c : str) {
        c = (char)std::tolower(c);
    }

    return str;
}

size_t IGFD::Utils::GetCharCountInString(const std::string& aString, const char& aChar) {
    size_t res = 0U;
    for (const auto& c : aString) {
        if (c == aChar) {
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

std::string IGFD::Utils::RoundNumber(double aValue, int n) {
    std::stringstream tmp;
    tmp << std::setprecision(n) << std::fixed << aValue;
    return tmp.str();
}

std::pair<std::string, std::string> IGFD::Utils::FormatFileSize(size_t aByteSize) {
    if (aByteSize != 0) {
        static auto lo = 1024.0;
        static auto ko = 1024.0 * 1024.0;
        static auto mo = 1024.0 * 1024.0 * 1024.0;
        const auto v   = static_cast<double>(aByteSize);
        if (v < lo) {
            return {RoundNumber(v, 0), fileSizeBytes};  // octet
        } else if (v < ko) {
            return {RoundNumber(v / lo, 2), fileSizeKiloBytes};  // ko
        } else if (v < mo) {
            return {RoundNumber(v / ko, 2), fileSizeMegaBytes};  // Mo
        } else {
            return {RoundNumber(v / mo, 2), fileSizeGigaBytes};  // Go
        }
    }
    return {"0", fileSizeBytes};
}

// https://cplusplus.com/reference/cstdlib/strtod
bool IGFD::Utils::M_IsAValidCharExt(const char& c) {
    return c == '.' ||            // .5
           c == '-' || c == '+';  // -2.5 or +2.5;
}

// https://cplusplus.com/reference/cstdlib/strtod
bool IGFD::Utils::M_IsAValidCharSuffix(const char& c) {
    return c == 'e' || c == 'E' ||  // 1e5 or 1E5
           c == 'x' || c == 'X' ||  // 0x14 or 0X14
           c == 'p' || c == 'P';    // 6.2p2 or 3.2P-5
}

bool IGFD::Utils::M_ExtractNumFromStringAtPos(const std::string& aStr, size_t& aoPos, double& aoNum) {
    if (!aStr.empty() && aoPos < aStr.size()) {
        const char fc = aStr.at(aoPos);  // first char
        // if the first char is not possible for a number we quit
        if (std::isdigit(fc) || M_IsAValidCharExt(fc)) {
            static constexpr size_t COUNT_CHAR = 64;
            char buf[COUNT_CHAR + 1];
            size_t buf_p        = 0;
            bool is_last_digit  = false;
            bool is_last_suffix = false;
            const auto& ss      = aStr.size();
            while (ss > 1 && aoPos < ss && buf_p < COUNT_CHAR) {
                const char& c = aStr.at(aoPos);
                // a suffix must be after a number
                if (is_last_digit && M_IsAValidCharSuffix(c)) {
                    is_last_suffix = true;
                    buf[buf_p++]   = c;
                } else if (std::isdigit(c)) {
                    is_last_suffix = false;
                    is_last_digit  = true;
                    buf[buf_p++]   = c;
                } else if (M_IsAValidCharExt(c)) {
                    is_last_digit = false;
                    buf[buf_p++]  = c;
                } else {
                    break;
                }
                ++aoPos;
            }
            // if the last char is a suffix so its not a number
            if (buf_p != 0 && !is_last_suffix) {
                buf[buf_p] = '\0';
                char* endPtr;
                aoNum = strtod(buf, &endPtr);
                // the edge cases for numbers will be next filtered by strtod
                if (endPtr != buf) {
                    return true;
                }
            }
        }
    }
    return false;
}

// Fonction de comparaison naturelle entre deux cha�nes
bool IGFD::Utils::NaturalCompare(const std::string& aA, const std::string& aB, bool aInsensitiveCase, bool aDescending) {
    std::size_t ia = 0, ib = 0;
    double nA, nB;
    const auto& as = aA.size();
    const auto& bs = aB.size();
    while (ia < as && ib < bs) {
        const char& ca = aInsensitiveCase ? std::tolower(aA[ia]) : aA[ia];
        const char& cb = aInsensitiveCase ? std::tolower(aB[ib]) : aB[ib];
        // we cannot start a number extraction from suffixs
        const auto rA = M_ExtractNumFromStringAtPos(aA, ia, nA);
        const auto rB = M_ExtractNumFromStringAtPos(aB, ib, nB);
        if (rA && rB) {
            if (nA != nB) {
                return aDescending ? nA > nB : nA < nB;
            }
        } else {
            if (ca != cb) {
                return aDescending ? ca > cb : ca < cb;
            }
            ++ia;
            ++ib;
        }
    }
    return aDescending ? as > bs : as < bs;  // toto1 < toto1+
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

void IGFD::SearchManager::Clear() {
    searchTag.clear();
    IGFD::Utils::ResetBuffer(searchBuffer);
}

void IGFD::SearchManager::DrawSearchBar(FileDialogInternal& aoFileDialogInternal) {
    // search field
    if (IMGUI_BUTTON(resetButtonString "##BtnImGuiFileDialogSearchField")) {
        Clear();
        aoFileDialogInternal.fileManager.ApplyFilteringOnFileList(aoFileDialogInternal);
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
        aoFileDialogInternal.fileManager.ApplyFilteringOnFileList(aoFileDialogInternal);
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
        if (_count_dots > IGFD::FilterInfos::count_dots) {
            IGFD::FilterInfos::count_dots = _count_dots;
        }
        if (aFilter.find('*') != std::string::npos) {
            const auto& regex_string = transformAsteriskBasedFilterToRegex(aFilter);
            addCollectionFilter(regex_string, true);
            return;
        }
        filters.try_add(aFilter);
        filters_optimized.try_add(Utils::LowerCaseString(aFilter));
    } else {
        try {
            auto rx = std::regex(aFilter);
            filters.try_add(aFilter);
            filters_regex.emplace_back(rx);
        } catch (std::exception& e) {
            const std::string msg = "IGFD : The regex \"" + aFilter + "\" parsing was failed with msg : " + e.what();
            throw IGFDException(msg.c_str());
        }
    }
}

void IGFD::FilterInfos::clear() {
    title.clear();
    filters.clear();
    filters_optimized.clear();
    filters_regex.clear();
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
        if (aFileInfos.SearchForExt(filter, aIsCaseInsensitive, count_dots)) {
            return true;
        }
    }
    return false;
}

bool IGFD::FilterInfos::regexExist(const std::string& aFilter) const {
    for (const auto& regex : filters_regex) {
        if (std::regex_search(aFilter, regex)) {
            return true;
        }
    }
    return false;
}

std::string IGFD::FilterInfos::transformAsteriskBasedFilterToRegex(const std::string& aFilter) {
    std::string res;
    if (!aFilter.empty() && aFilter.find('*') != std::string::npos) {
        res = "((";
        for (const auto& c : aFilter) {
            if (c == '.') {
                res += "[.]";  // [.] => a dot
            } else if (c == '*') {
                res += ".*";  // .* => any char zero or many
            } else {
                res += c;  // other chars
            }
        }
        res += "$))";  // $ => end fo the string
    }
    return res;
}

const IGFD::FilterInfos& IGFD::FilterManager::GetSelectedFilter() const {
    return m_selectedFilter;
}

void IGFD::FilterManager::ParseFilters(const char* aFilters) {
    m_parsedFilters.clear();

    if (aFilters) {
        dLGFilters = aFilters;  // file mode
    } else {
        dLGFilters.clear();  // directory mode
    }

    if (!dLGFilters.empty()) {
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
        for (char c : dLGFilters) {
            if (c == '{') {
                if (regex_started) {
                    word += c;
                } else {
                    started = true;
                    m_parsedFilters.emplace_back();
                    m_parsedFilters.back().setCollectionTitle(filter_name);
                    filter_name.clear();
                    word.clear();
                }
            } else if (c == '}') {
                if (regex_started) {
                    word += c;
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
            } else if (c == '(') {
                word += c;
                if (last_char == '(') {
                    regex_started = true;
                }
                parenthesis_started = true;
                if (!started) {
                    filter_name += c;
                }
            } else if (c == ')') {
                word += c;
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
                    filter_name += c;
                }
            } else if (c == '.') {
                word += c;
                if (!started) {
                    filter_name += c;
                }
            } else if (c == ',') {
                if (regex_started) {
                    word += c;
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
                            filter_name += c;
                        }
                    }
                }
            } else {
                if (c != ' ') {
                    word += c;
                }
                if (!started) {
                    filter_name += c;
                }
            }
            last_char = c;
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

void IGFD::FilterManager::SetSelectedFilterWithExt(const std::string& aFilter) {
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

void IGFD::FilterManager::SetFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const FileStyle& aInfos) {
    std::string _criteria                  = (aCriteria != nullptr) ? std::string(aCriteria) : "";
    m_filesStyle[aFlags][_criteria]        = std::make_shared<FileStyle>(aInfos);
    m_filesStyle[aFlags][_criteria]->flags = aFlags;
}

// will be called internally
// will not been exposed to IGFD API
bool IGFD::FilterManager::FillFileStyle(std::shared_ptr<FileInfos> apFileInfos) const {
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
                    } else if (apFileInfos->SearchForExt(_file.first, false)) {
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

void IGFD::FilterManager::SetFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const ImVec4& aColor, const std::string& aIcon, ImFont* apFont) {
    std::string _criteria;
    if (aCriteria) _criteria = std::string(aCriteria);
    m_filesStyle[aFlags][_criteria]        = std::make_shared<FileStyle>(aColor, aIcon, apFont);
    m_filesStyle[aFlags][_criteria]->flags = aFlags;
}

void IGFD::FilterManager::SetFileStyle(FileStyle::FileStyleFunctor aFunctor) {
    if (aFunctor) {
        m_filesStyleFunctors.push_back(aFunctor);
    }
}

// todo : refactor this fucking function
bool IGFD::FilterManager::GetFileStyle(const IGFD_FileStyleFlags& aFlags, const std::string& aCriteria, ImVec4* aoColor, std::string* aoIcon, ImFont** aoFont) {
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

void IGFD::FilterManager::ClearFilesStyle() {
    m_filesStyle.clear();
}

bool IGFD::FilterManager::IsCoveredByFilters(const FileInfos& aFileInfos, bool aIsCaseInsensitive) const {
    if (!dLGFilters.empty() && !m_selectedFilter.empty()) {
        return (m_selectedFilter.exist(aFileInfos, aIsCaseInsensitive) || m_selectedFilter.regexExist(aFileInfos.fileNameExt));
    }

    return false;
}

float IGFD::FilterManager::GetFilterComboBoxWidth() const {
#if FILTER_COMBO_AUTO_SIZE
    const auto& combo_width = ImGui::CalcTextSize(m_selectedFilter.title.c_str()).x + ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x;
    return ImMax(combo_width, FILTER_COMBO_MIN_WIDTH);
#else
    return FILTER_COMBO_MIN_WIDTH;
#endif
}

bool IGFD::FilterManager::DrawFilterComboBox(FileDialogInternal& aoFileDialogInternal) {
    if (!dLGFilters.empty()) {
        ImGui::SameLine();
        bool needToApllyNewFilter = false;
        ImGui::PushItemWidth(GetFilterComboBoxWidth());
        if (IMGUI_BEGIN_COMBO("##Filters", m_selectedFilter.title.c_str(), ImGuiComboFlags_None)) {
            intptr_t i = 0;
            for (const auto& filter : m_parsedFilters) {
                const bool item_selected = (filter.title == m_selectedFilter.title);
                ImGui::PushID((void*)(intptr_t)i++);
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
            aoFileDialogInternal.fileManager.OpenCurrentPath(aoFileDialogInternal);
        }
        return needToApllyNewFilter;
    }
    return false;
}

std::string IGFD::FilterManager::ReplaceExtentionWithCurrentFilterIfNeeded(const std::string& aFileName, IGFD_ResultMode aFlag) const {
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
                    const auto& min_dots   = ImMin<size_t>(count_dots, m_selectedFilter.count_dots);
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
                    const auto& min_dots   = ImMin<size_t>(count_dots, m_selectedFilter.count_dots);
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

void IGFD::FilterManager::SetDefaultFilterIfNotDefined() {
    if (m_selectedFilter.empty() &&                   // no filter selected
        !m_parsedFilters.empty()) {                   // filter exist
        m_selectedFilter = *m_parsedFilters.begin();  // we take the first filter
    }
}

IGFD::FileType::FileType() = default;
IGFD::FileType::FileType(const ContentType& aContentType, const bool aIsSymlink) : m_content(aContentType), m_symlink(aIsSymlink) {
}
void IGFD::FileType::SetContent(const ContentType& aContentType) {
    m_content = aContentType;
}
void IGFD::FileType::SetSymLink(const bool aIsSymlink) {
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

std::shared_ptr<IGFD::FileInfos> IGFD::FileInfos::create() {
    return std::make_shared<IGFD::FileInfos>();
}

bool IGFD::FileInfos::SearchForTag(const std::string& aTag) const {
    if (!aTag.empty()) {
        if (fileNameExt_optimized == "..") return true;
        return fileNameExt_optimized.find(aTag) != std::string::npos ||  // first try without case and accents
               fileNameExt.find(aTag) != std::string::npos;              // second if searched with case and accents
    }

    // if tag is empty => its a special case but all is found
    return true;
}

bool IGFD::FileInfos::SearchForExt(const std::string& aExt, const bool aIsCaseInsensitive, const size_t& aMaxLevel) const {
    if (!aExt.empty()) {
        const auto& ext_to_check = aIsCaseInsensitive ? Utils::LowerCaseString(aExt) : aExt;
        const auto& ext_levels   = aIsCaseInsensitive ? fileExtLevels_optimized : fileExtLevels;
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

bool IGFD::FileInfos::SearchForExts(const std::string& aComaSepExts, const bool aIsCaseInsensitive, const size_t& aMaxLevel) const {
    if (!aComaSepExts.empty()) {
        const auto& arr = Utils::SplitStringToVector(aComaSepExts, ',', false);
        for (const auto& a : arr) {
            if (SearchForExt(a, aIsCaseInsensitive, aMaxLevel)) {
                return true;
            }
        }
    }
    return false;
}

bool IGFD::FileInfos::FinalizeFileTypeParsing(const size_t& aMaxDotToExtract) {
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
            fileExtLevels_optimized[lvl] = Utils::LowerCaseString(fileExtLevels[lvl]);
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
                            fileExtLevels_optimized[lvl] = Utils::LowerCaseString(fileExtLevels[lvl]);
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
#define STR(x) #x
#define STR_AFTER_EXPAND(x) STR(x)
    m_fileSystemName = STR_AFTER_EXPAND(FILE_SYSTEM_OVERRIDE);
#undef STR_AFTER_EXPAND
#undef STR
    // std::make_unique is not available un cpp11
    mp_fileSystem = std::unique_ptr<FILE_SYSTEM_OVERRIDE>(new FILE_SYSTEM_OVERRIDE());
    // mp_fileSystem = std::make_unique<FILE_SYSTEM_OVERRIDE>();
}

void IGFD::FileManager::OpenCurrentPath(const FileDialogInternal& aFileDialogInternal) {
    showDevices = false;
    ClearComposer();
    ClearFileLists();
    if (dLGDirectoryMode) {  // directory mode
        SetDefaultFileName(".");
    } else {
        SetDefaultFileName(dLGDefaultFileName);
    }
    ScanDir(aFileDialogInternal, GetCurrentPath());
}

void IGFD::FileManager::SortFields(const FileDialogInternal& aFileDialogInternal) {
    m_SortFields(aFileDialogInternal, m_fileList, m_filteredFileList);
}

bool IGFD::FileManager::M_SortStrings(const FileDialogInternal& aFileDialogInternal, const bool aInsensitiveCase, const bool aDescendingOrder, const std::string& aA, const std::string& aB) {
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

void IGFD::FileManager::m_SortFields(const FileDialogInternal& aFileDialogInternal, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosList, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosFilteredList) {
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
                      [&aFileDialogInternal](const std::shared_ptr<FileInfos>& a, const std::shared_ptr<FileInfos>& b) -> bool {
                          if (!a.use_count() || !b.use_count()) return false;
                          if (a->fileType != b->fileType) return (a->fileType < b->fileType);                      // directories first
                          return M_SortStrings(aFileDialogInternal, true, false, a->fileNameExt, b->fileNameExt);  // sort in insensitive case
                      });
        } else {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileName = tableHeaderDescendingIcon + headerFileName;
#endif                                                               // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(),  //
                      [&aFileDialogInternal](const std::shared_ptr<FileInfos>& a, const std::shared_ptr<FileInfos>& b) -> bool {
                          if (!a.use_count() || !b.use_count()) return false;
                          if (a->fileType != b->fileType) return (a->fileType > b->fileType);                     // directories last
                          return M_SortStrings(aFileDialogInternal, true, true, a->fileNameExt, b->fileNameExt);  // sort in insensitive case
                      });
        }
    } else if (sortingField == SortingFieldEnum::FIELD_TYPE) {
        if (sortingDirection[1]) {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileType = tableHeaderAscendingIcon + headerFileType;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [&aFileDialogInternal](const std::shared_ptr<FileInfos>& a, const std::shared_ptr<FileInfos>& b) -> bool {
                if (!a.use_count() || !b.use_count()) return false;
                if (a->fileType != b->fileType) return (a->fileType < b->fileType);                                // directory in first
                return M_SortStrings(aFileDialogInternal, true, false, a->fileExtLevels[0], b->fileExtLevels[0]);  // sort in sensitive case
            });
        } else {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileType = tableHeaderDescendingIcon + headerFileType;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [&aFileDialogInternal](const std::shared_ptr<FileInfos>& a, const std::shared_ptr<FileInfos>& b) -> bool {
                if (!a.use_count() || !b.use_count()) return false;
                if (a->fileType != b->fileType) return (a->fileType > b->fileType);                               // directory in last
                return M_SortStrings(aFileDialogInternal, true, true, a->fileExtLevels[0], b->fileExtLevels[0]);  // sort in sensitive case
            });
        }
    } else if (sortingField == SortingFieldEnum::FIELD_SIZE) {
        if (sortingDirection[2]) {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileSize = tableHeaderAscendingIcon + headerFileSize;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& a, const std::shared_ptr<FileInfos>& b) -> bool {
                if (!a.use_count() || !b.use_count()) return false;
                if (a->fileType != b->fileType) return (a->fileType < b->fileType);  // directory in first
                return (a->fileSize < b->fileSize);                                  // else
            });
        } else {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileSize = tableHeaderDescendingIcon + headerFileSize;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& a, const std::shared_ptr<FileInfos>& b) -> bool {
                if (!a.use_count() || !b.use_count()) return false;
                if (a->fileType != b->fileType) return (a->fileType > b->fileType);  // directory in last
                return (a->fileSize > b->fileSize);                                  // else
            });
        }
    } else if (sortingField == SortingFieldEnum::FIELD_DATE) {
        if (sortingDirection[3]) {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileDate = tableHeaderAscendingIcon + headerFileDate;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& a, const std::shared_ptr<FileInfos>& b) -> bool {
                if (!a.use_count() || !b.use_count()) return false;
                if (a->fileType != b->fileType) return (a->fileType < b->fileType);  // directory in first
                return (a->fileModifDate < b->fileModifDate);                        // else
            });
        } else {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileDate = tableHeaderDescendingIcon + headerFileDate;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& a, const std::shared_ptr<FileInfos>& b) -> bool {
                if (!a.use_count() || !b.use_count()) return false;
                if (a->fileType != b->fileType) return (a->fileType > b->fileType);  // directory in last
                return (a->fileModifDate > b->fileModifDate);                        // else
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
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& a, const std::shared_ptr<FileInfos>& b) -> bool {
                if (!a.use_count() || !b.use_count()) return false;
                if (a->fileType != b->fileType) return (a->fileType.isDir());  // directory in first
                if (a->thumbnailInfo.textureWidth == b->thumbnailInfo.textureWidth) return (a->thumbnailInfo.textureHeight < b->thumbnailInfo.textureHeight);
                return (a->thumbnailInfo.textureWidth < b->thumbnailInfo.textureWidth);
            });
        }

        else {
#ifdef USE_CUSTOM_SORTING_ICON
            headerFileThumbnails = tableHeaderDescendingIcon + headerFileThumbnails;
#endif  // USE_CUSTOM_SORTING_ICON
            std::sort(aoFileInfosList.begin(), aoFileInfosList.end(), [](const std::shared_ptr<FileInfos>& a, const std::shared_ptr<FileInfos>& b) -> bool {
                if (!a.use_count() || !b.use_count()) return false;
                if (a->fileType != b->fileType) return (!a->fileType.isDir());  // directory in last
                if (a->thumbnailInfo.textureWidth == b->thumbnailInfo.textureWidth) return (a->thumbnailInfo.textureHeight > b->thumbnailInfo.textureHeight);
                return (a->thumbnailInfo.textureWidth > b->thumbnailInfo.textureWidth);
            });
        }
    }
#endif  // USE_THUMBNAILS

    m_ApplyFilteringOnFileList(aFileDialogInternal, aoFileInfosList, aoFileInfosFilteredList);
}

bool IGFD::FileManager::m_CompleteFileInfosWithUserFileAttirbutes(const FileDialogInternal& aFileDialogInternal, const std::shared_ptr<FileInfos>& apInfos) {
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

void IGFD::FileManager::ClearFileLists() {
    m_filteredFileList.clear();
    m_fileList.clear();
    m_selectedFileNames.clear();
}

void IGFD::FileManager::ClearPathLists() {
    m_filteredPathList.clear();
    m_pathList.clear();
    m_selectedFileNames.clear();
}

void IGFD::FileManager::m_AddFile(const FileDialogInternal& aFileDialogInternal, const std::string& aPath, const std::string& aFileName, const FileType& aFileType) {
    auto pInfos = FileInfos::create();

    pInfos->filePath              = aPath;
    pInfos->fileNameExt           = aFileName;
    pInfos->fileNameExt_optimized = Utils::LowerCaseString(pInfos->fileNameExt);
    pInfos->fileType              = aFileType;

    if (pInfos->fileNameExt.empty() || (pInfos->fileNameExt == "." && !aFileDialogInternal.filterManager.dLGFilters.empty())) {  // filename empty or filename is the current dir '.' //-V807
        return;
    }

    if (pInfos->fileNameExt != ".." && (aFileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DontShowHiddenFiles) && pInfos->fileNameExt[0] == '.') {  // dont show hidden files
        if (!aFileDialogInternal.filterManager.dLGFilters.empty() || (aFileDialogInternal.filterManager.dLGFilters.empty() && pInfos->fileNameExt != ".")) {            // except "." if in directory mode //-V728
            return;
        }
    }

    if (pInfos->FinalizeFileTypeParsing(aFileDialogInternal.filterManager.GetSelectedFilter().count_dots)) {
        if (!aFileDialogInternal.filterManager.IsCoveredByFilters(*pInfos.get(),  //
                                                                  (aFileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_CaseInsensitiveExtentionFiltering) != 0)) {
            return;
        }
    }

    aFileDialogInternal.filterManager.FillFileStyle(pInfos);

    m_CompleteFileInfos(pInfos);

    if (m_CompleteFileInfosWithUserFileAttirbutes(aFileDialogInternal, pInfos)) {
        m_fileList.push_back(pInfos);
    }
}

void IGFD::FileManager::m_AddPath(const FileDialogInternal& aFileDialogInternal, const std::string& aPath, const std::string& aFileName, const FileType& aFileType) {
    if (!aFileType.isDir()) return;

    auto pInfos = FileInfos::create();

    pInfos->filePath              = aPath;
    pInfos->fileNameExt           = aFileName;
    pInfos->fileNameExt_optimized = Utils::LowerCaseString(pInfos->fileNameExt);
    pInfos->fileType              = aFileType;

    if (pInfos->fileNameExt.empty() || (pInfos->fileNameExt == "." && !aFileDialogInternal.filterManager.dLGFilters.empty())) {  // filename empty or filename is the current dir '.' //-V807
        return;
    }

    if (pInfos->fileNameExt != ".." && (aFileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DontShowHiddenFiles) && pInfos->fileNameExt[0] == '.') {  // dont show hidden files
        if (!aFileDialogInternal.filterManager.dLGFilters.empty() || (aFileDialogInternal.filterManager.dLGFilters.empty() && pInfos->fileNameExt != ".")) {            // except "." if in directory mode //-V728
            return;
        }
    }

    aFileDialogInternal.filterManager.FillFileStyle(pInfos);

    m_CompleteFileInfos(pInfos);

    if (m_CompleteFileInfosWithUserFileAttirbutes(aFileDialogInternal, pInfos)) {
        m_pathList.push_back(pInfos);
    }
}

void IGFD::FileManager::ScanDir(const FileDialogInternal& aFileDialogInternal, const std::string& aPath) {
    std::string path = aPath;

    if (m_currentPathDecomposition.empty()) {
        SetCurrentDir(path);
    }

    if (!m_currentPathDecomposition.empty()) {
#ifdef _IGFD_WIN_
        if (path == fsRoot) {
            path += IGFD::Utils::GetPathSeparator();
        }
#endif  // _IGFD_WIN_

        ClearFileLists();

        const auto& files = mp_fileSystem->ScanDirectory(path);
        for (const auto& file : files) {
            m_AddFile(aFileDialogInternal, path, file.fileNameExt, file.fileType);
        }

        m_SortFields(aFileDialogInternal, m_fileList, m_filteredFileList);
    }
}

void IGFD::FileManager::m_ScanDirForPathSelection(const FileDialogInternal& aFileDialogInternal, const std::string& aPath) {
    std::string path = aPath;

    if (!path.empty()) {
#ifdef _IGFD_WIN_
        if (path == fsRoot) path += IGFD::Utils::GetPathSeparator();
#endif  // _IGFD_WIN_

        ClearPathLists();

        const auto& files = mp_fileSystem->ScanDirectory(path);
        for (const auto& file : files) {
            if (file.fileType.isDir()) {
                m_AddPath(aFileDialogInternal, path, file.fileNameExt, file.fileType);
            }
        }

        m_SortFields(aFileDialogInternal, m_pathList, m_filteredPathList);
    }
}

void IGFD::FileManager::m_OpenPathPopup(const FileDialogInternal& aFileDialogInternal, std::vector<std::string>::iterator aPathIter) {
    const auto path = ComposeNewPath(aPathIter);
    m_ScanDirForPathSelection(aFileDialogInternal, path);
    m_popupComposedPath = aPathIter;
    ImGui::OpenPopup("IGFD_Path_Popup");
}

bool IGFD::FileManager::GetDevices() {
    const auto devices = mp_fileSystem->GetDevicesList();
    if (!devices.empty()) {
        m_currentPath.clear();
        m_currentPathDecomposition.clear();
        ClearFileLists();
        for (const auto& drive : devices) {
            auto pInfo                   = FileInfos::create();
            pInfo->fileNameExt           = drive.first;
            pInfo->fileNameExt_optimized = Utils::LowerCaseString(drive.first);
            pInfo->deviceInfos           = drive.second;
            pInfo->fileType.SetContent(FileType::ContentType::Directory);
            if (!pInfo->fileNameExt.empty()) {
                m_fileList.push_back(pInfo);
                showDevices = true;
            }
        }
        return true;
    }
    return false;
}

bool IGFD::FileManager::IsComposerEmpty() const {
    return m_currentPathDecomposition.empty();
}

size_t IGFD::FileManager::GetComposerSize() const {
    return m_currentPathDecomposition.size();
}

bool IGFD::FileManager::IsFileListEmpty() const {
    return m_fileList.empty();
}

bool IGFD::FileManager::IsPathListEmpty() const {
    return m_pathList.empty();
}

size_t IGFD::FileManager::GetFullFileListSize() const {
    return m_fileList.size();
}

std::shared_ptr<IGFD::FileInfos> IGFD::FileManager::GetFullFileAt(size_t aIdx) {
    if (aIdx < m_fileList.size()) return m_fileList[aIdx];
    return nullptr;
}

bool IGFD::FileManager::IsFilteredListEmpty() const {
    return m_filteredFileList.empty();
}

bool IGFD::FileManager::IsPathFilteredListEmpty() const {
    return m_filteredPathList.empty();
}

size_t IGFD::FileManager::GetFilteredListSize() const {
    return m_filteredFileList.size();
}

size_t IGFD::FileManager::GetPathFilteredListSize() const {
    return m_filteredPathList.size();
}

std::shared_ptr<IGFD::FileInfos> IGFD::FileManager::GetFilteredFileAt(size_t aIdx) {
    if (aIdx < m_filteredFileList.size()) return m_filteredFileList[aIdx];
    return nullptr;
}

std::shared_ptr<IGFD::FileInfos> IGFD::FileManager::GetFilteredPathAt(size_t aIdx) {
    if (aIdx < m_filteredPathList.size()) return m_filteredPathList[aIdx];
    return nullptr;
}

std::vector<std::string>::iterator IGFD::FileManager::GetCurrentPopupComposedPath() const {
    return m_popupComposedPath;
}

bool IGFD::FileManager::IsFileNameSelected(const std::string& aFileName) {
    return m_selectedFileNames.find(aFileName) != m_selectedFileNames.end();
}

std::string IGFD::FileManager::GetBack() {
    return m_currentPathDecomposition.back();
}

void IGFD::FileManager::ClearComposer() {
    m_currentPathDecomposition.clear();
}

void IGFD::FileManager::ClearAll() {
    ClearComposer();
    ClearFileLists();
    ClearPathLists();
}
void IGFD::FileManager::ApplyFilteringOnFileList(const FileDialogInternal& aFileDialogInternal) {
    m_ApplyFilteringOnFileList(aFileDialogInternal, m_fileList, m_filteredFileList);
}

void IGFD::FileManager::m_ApplyFilteringOnFileList(const FileDialogInternal& aFileDialogInternal, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosList, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosFilteredList) {
    aoFileInfosFilteredList.clear();
    for (const auto& file : aoFileInfosList) {
        if (!file.use_count()) continue;
        bool show = true;
        if (!file->SearchForTag(aFileDialogInternal.searchManager.searchTag))  // if search tag
            show = false;
        if (dLGDirectoryMode && !file->fileType.isDir()) show = false;
        if (show) aoFileInfosFilteredList.push_back(file);
    }
}

void IGFD::FileManager::m_CompleteFileInfos(const std::shared_ptr<FileInfos>& apInfos) {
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

    mp_fileSystem->GetFileDateAndSize(fpn, apInfos->fileType, apInfos->fileModifDate, apInfos->fileSize);

    if (!apInfos->fileType.isDir()) {
        apInfos->formatedFileSize = IGFD::Utils::FormatFileSize(apInfos->fileSize);
    }
}

void IGFD::FileManager::m_RemoveFileNameInSelection(const std::string& aFileName) {
    m_selectedFileNames.erase(aFileName);

    if (m_selectedFileNames.size() == 1) {
        snprintf(fileNameBuffer, MAX_FILE_DIALOG_NAME_BUFFER, "%s", aFileName.c_str());
    } else {
        snprintf(fileNameBuffer, MAX_FILE_DIALOG_NAME_BUFFER, "%zu files Selected", m_selectedFileNames.size());
    }
}

void IGFD::FileManager::m_AddFileNameInSelection(const std::string& aFileName, bool aSetLastSelectionFileName) {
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

void IGFD::FileManager::SetCurrentDir(const std::string& aPath) {
    std::string path = aPath;
#ifdef _IGFD_WIN_
    if (fsRoot == path) path += IGFD::Utils::GetPathSeparator();
#endif  // _IGFD_WIN_

    bool dir_opened = mp_fileSystem->IsDirectory(path);
    if (!dir_opened) {
        path       = ".";
        dir_opened = mp_fileSystem->IsDirectory(path);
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

bool IGFD::FileManager::CreateDir(const std::string& aPath) {
    if (!aPath.empty()) {
        std::string path = m_currentPath + IGFD::Utils::GetPathSeparator() + aPath;
        return mp_fileSystem->CreateDirectoryIfNotExist(path);
    }
    return false;
}

std::string IGFD::FileManager::ComposeNewPath(std::vector<std::string>::iterator aIter) {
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

bool IGFD::FileManager::SetPathOnParentDirectoryIfAny() {
    if (m_currentPathDecomposition.size() > 1) {
        m_currentPath = ComposeNewPath(m_currentPathDecomposition.end() - 2);
        return true;
    }
    return false;
}

std::string IGFD::FileManager::GetCurrentPath() {
    if (m_currentPath.empty()) {
        m_currentPath = ".";
    }
    return m_currentPath;
}

void IGFD::FileManager::SetCurrentPath(const std::string& aCurrentPath) {
    if (aCurrentPath.empty())
        m_currentPath = ".";
    else
        m_currentPath = aCurrentPath;
}

void IGFD::FileManager::SetDefaultFileName(const std::string& aFileName) {
    dLGDefaultFileName = aFileName;
    IGFD::Utils::SetBuffer(fileNameBuffer, MAX_FILE_DIALOG_NAME_BUFFER, aFileName);
}

bool IGFD::FileManager::SelectDirectory(const std::shared_ptr<FileInfos>& apInfos) {
    if (!apInfos.use_count()) return false;

    bool pathClick = false;

    if (apInfos->fileNameExt == "..") {
        pathClick = SetPathOnParentDirectoryIfAny();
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

        if (mp_fileSystem->IsDirectoryCanBeOpened(newPath)) {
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

void IGFD::FileManager::SelectAllFileNames() {
    m_selectedFileNames.clear();
    for (const auto& pInfos : m_filteredFileList) {
        if (pInfos != nullptr) {
            m_AddFileNameInSelection(pInfos->fileNameExt, true);
        }
    }
}

void IGFD::FileManager::SelectFileName(const std::shared_ptr<FileInfos>& apInfos) {
    if (!apInfos.use_count()) {
        return;
    }
    m_AddFileNameInSelection(apInfos->fileNameExt, true);
}

void IGFD::FileManager::SelectOrDeselectFileName(const FileDialogInternal& aFileDialogInternal, const std::shared_ptr<FileInfos>& apInfos) {
    if (!apInfos.use_count()) {
        return;
    }

    if (ImGui::IsKeyDown(ImGuiMod_Ctrl)) {
        if (dLGcountSelectionMax == 0) {                                                       // infinite selection
            if (m_selectedFileNames.find(apInfos->fileNameExt) == m_selectedFileNames.end()) {  // not found +> add
                m_AddFileNameInSelection(apInfos->fileNameExt, true);
            } else {  // found +> remove
                m_RemoveFileNameInSelection(apInfos->fileNameExt);
            }
        } else {  // selection limited by size
            if (m_selectedFileNames.size() < dLGcountSelectionMax) {
                if (m_selectedFileNames.find(apInfos->fileNameExt) == m_selectedFileNames.end()) {  // not found +> add
                    m_AddFileNameInSelection(apInfos->fileNameExt, true);
                } else {  // found +> remove
                    m_RemoveFileNameInSelection(apInfos->fileNameExt);
                }
            }
        }
    } else if (ImGui::IsKeyDown(ImGuiMod_Shift)) {
        if (dLGcountSelectionMax != 1) {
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
                if (!file->SearchForTag(aFileDialogInternal.searchManager.searchTag)) canTake = false;
                if (canTake) {  // if not filtered, we will take files who are filtered by the dialog
                    if (file->fileNameExt == m_lastSelectedFileName) {
                        startMultiSelection = true;
                        m_AddFileNameInSelection(m_lastSelectedFileName, false);
                    } else if (startMultiSelection) {
                        if (dLGcountSelectionMax == 0) {  // infinite selection
                            m_AddFileNameInSelection(file->fileNameExt, false);
                        } else {  // selection limited by size
                            if (m_selectedFileNames.size() < dLGcountSelectionMax) {
                                m_AddFileNameInSelection(file->fileNameExt, false);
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
                            m_AddFileNameInSelection(m_lastSelectedFileName, false);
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
        m_AddFileNameInSelection(apInfos->fileNameExt, true);
    }
}

void IGFD::FileManager::DrawDirectoryCreation(const FileDialogInternal& aFileDialogInternal) {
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
            if (CreateDir(newDir)) {
                SetCurrentPath(m_currentPath + IGFD::Utils::GetPathSeparator() + newDir);
                OpenCurrentPath(aFileDialogInternal);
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

void IGFD::FileManager::DrawPathComposer(const FileDialogInternal& aFileDialogInternal) {
    if (IMGUI_BUTTON(resetButtonString)) {
        SetCurrentPath(".");
        OpenCurrentPath(aFileDialogInternal);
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
                m_currentPath = ComposeNewPath(--endIt);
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
                                m_OpenPathPopup(aFileDialogInternal, itPathDecomp - 1);
                            } else if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
                                m_SetCurrentPath(itPathDecomp - 1);
                                break;
                            }
                        }
                    }
                }

                ImGui::PushID(_id++);
                bool click = IMGUI_PATH_BUTTON((*itPathDecomp).c_str());
                ImGui::PopID();
                if (click) {
                    m_currentPath = ComposeNewPath(itPathDecomp);
                    pathClicked   = true;
                    break;
                } else if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {  // activate input for path
                    m_SetCurrentPath(itPathDecomp);
                    break;
                }
            }
        }
    }
}

void IGFD::FileManager::m_SetCurrentPath(std::vector<std::string>::iterator aPathIter) {
    m_currentPath = ComposeNewPath(aPathIter);
    IGFD::Utils::SetBuffer(inputPathBuffer, MAX_PATH_BUFFER_SIZE, m_currentPath);
    inputPathActivated = true;
}

std::string IGFD::FileManager::GetResultingPath() {
    if (dLGDirectoryMode && m_selectedFileNames.size() == 1) {  // if directory mode with selection 1
        std::string selectedDirectory = fileNameBuffer;
        std::string path              = m_currentPath;
        if (!selectedDirectory.empty() && selectedDirectory != ".") {
            path += IGFD::Utils::GetPathSeparator() + selectedDirectory;
        }
        return path;
    }
    return m_currentPath;  // if file mode
}

std::string IGFD::FileManager::GetResultingFileName(FileDialogInternal& aoFileDialogInternal, IGFD_ResultMode aFlag) {
    if (!dLGDirectoryMode) {  // if not directory mode
        const auto& filename = std::string(fileNameBuffer);
        return aoFileDialogInternal.filterManager.ReplaceExtentionWithCurrentFilterIfNeeded(filename, aFlag);
    }
    return "";  // directory mode
}

std::string IGFD::FileManager::GetResultingFilePathName(FileDialogInternal& aoFileDialogInternal, IGFD_ResultMode aFlag) {
    if (!dLGDirectoryMode) {  // if not directory mode
        auto result                = GetResultingPath();
        const auto& file_path_name = GetResultingFileName(aoFileDialogInternal, aFlag);
        if (!file_path_name.empty()) {
            if (mp_fileSystem != nullptr && file_path_name.find(IGFD::Utils::GetPathSeparator()) != std::string::npos &&  // check if a path
                mp_fileSystem->IsFileExist(file_path_name)) {                                                             // do that only if filename is a path, not only a file name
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

std::map<std::string, std::string> IGFD::FileManager::GetResultingSelection(FileDialogInternal& aoFileDialogInternal, IGFD_ResultMode aFlag) {
    std::map<std::string, std::string> res;
    const auto& result_path = GetResultingPath();
    if (!m_selectedFileNames.empty()) {
        for (const auto& selectedFileName : m_selectedFileNames) {
            auto result = result_path;
#ifdef _IGFD_UNIX_
            if (fsRoot != result)
#endif  // _IGFD_UNIX_
            {
                result += IGFD::Utils::GetPathSeparator();
            }
            result += aoFileDialogInternal.filterManager.ReplaceExtentionWithCurrentFilterIfNeeded(selectedFileName, aFlag);
            res[selectedFileName] = result;
        }
    } else {                                                     // opened directory with no selection
        if (aoFileDialogInternal.fileManager.dLGDirectoryMode) {  // directory mode
            res["."] = result_path;
        }
    }
    return res;
}

void IGFD::FileDialogInternal::NewFrame() {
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

void IGFD::FileDialogInternal::EndFrame() {
    // directory change
    if (fileManager.pathClicked) {
        fileManager.OpenCurrentPath(*this);
    }

    if (fileManager.devicesClicked) {
        if (fileManager.GetDevices()) {
            fileManager.ApplyFilteringOnFileList(*this);
        }
    }

    if (fileManager.inputPathActivated) {
        auto gio = ImGui::GetIO();
        if (ImGui::IsKeyReleased(ImGuiKey_Enter)) {
            fileManager.SetCurrentPath(std::string(fileManager.inputPathBuffer));
            fileManager.OpenCurrentPath(*this);
            fileManager.inputPathActivated = false;
        }
        if (ImGui::IsKeyReleased(ImGuiKey_Escape)) {
            fileManager.inputPathActivated = false;
        }
    }

    if (ImGui::IsKeyDown(ImGuiMod_Ctrl)) {
        if (ImGui::IsKeyDown(SelectAllFilesKey)) {
            fileManager.SelectAllFileNames();
        }
    }
}

void IGFD::FileDialogInternal::ResetForNewDialog() {
}

void IGFD::FileDialogInternal::configureDialog(const std::string& aKey, const std::string& aTitle, const char* aFilters, const FileDialogConfig& aConfig) {
    m_dialogConfig = aConfig;
    ResetForNewDialog();
    dLGkey   = aKey;
    dLGtitle = aTitle;

    // treatment
    if (m_dialogConfig.sidePane == nullptr) {
        m_dialogConfig.sidePaneWidth = 0.0f;
    }

    if (m_dialogConfig.filePathName.empty()) {
        if (m_dialogConfig.path.empty()) {
            fileManager.dLGpath = fileManager.GetCurrentPath();
        } else {
            fileManager.dLGpath = m_dialogConfig.path;
        }
        fileManager.SetCurrentPath(m_dialogConfig.path);
        fileManager.dLGcountSelectionMax = (size_t)m_dialogConfig.countSelectionMax;
        fileManager.SetDefaultFileName(m_dialogConfig.fileName);
    } else {
        auto ps = fileManager.GetFileSystemInstance()->ParsePathFileName(m_dialogConfig.filePathName);
        if (ps.isOk) {
            fileManager.dLGpath = ps.path;
            fileManager.SetDefaultFileName(ps.name);
            filterManager.dLGdefaultExt = "." + ps.ext;
        } else {
            fileManager.dLGpath = fileManager.GetCurrentPath();
            fileManager.SetDefaultFileName("");
            filterManager.dLGdefaultExt.clear();
        }
    }

    filterManager.dLGdefaultExt.clear();
    filterManager.ParseFilters(aFilters);
    filterManager.SetSelectedFilterWithExt(filterManager.dLGdefaultExt);
    fileManager.SetCurrentPath(fileManager.dLGpath);
    fileManager.dLGDirectoryMode     = (aFilters == nullptr);
    fileManager.dLGcountSelectionMax = m_dialogConfig.countSelectionMax;  //-V101
    fileManager.ClearAll();
    showDialog = true;
}

const IGFD::FileDialogConfig& IGFD::FileDialogInternal::getDialogConfig() const {
    return m_dialogConfig;
}

IGFD::FileDialogConfig& IGFD::FileDialogInternal::getDialogConfigRef() {
    return m_dialogConfig;
}

IGFD::ThumbnailFeature::ThumbnailFeature() {
#ifdef USE_THUMBNAILS
    m_displayMode = DisplayModeEnum::FILE_LIST;
#endif
}

IGFD::ThumbnailFeature::~ThumbnailFeature() = default;

void IGFD::ThumbnailFeature::m_NewThumbnailFrame(FileDialogInternal& /*aoFileDialogInternal*/) {
#ifdef USE_THUMBNAILS
    m_StartThumbnailFileDatasExtraction();
#endif
}

void IGFD::ThumbnailFeature::m_EndThumbnailFrame(FileDialogInternal& aoFileDialogInternal) {
#ifdef USE_THUMBNAILS
    m_ClearThumbnails(aoFileDialogInternal);
#else
    (void)aoFileDialogInternal;
#endif
}

void IGFD::ThumbnailFeature::m_QuitThumbnailFrame(FileDialogInternal& aoFileDialogInternal) {
#ifdef USE_THUMBNAILS
    m_StopThumbnailFileDatasExtraction();
    m_ClearThumbnails(aoFileDialogInternal);
#else
    (void)aoFileDialogInternal;
#endif
}

#ifdef USE_THUMBNAILS
void IGFD::ThumbnailFeature::m_StartThumbnailFileDatasExtraction() {
    const bool res = mp_thumbnailGenerationThread.use_count() && mp_thumbnailGenerationThread->joinable();
    if (!res) {
        m_isWorking                 = true;
        m_countFiles                = 0U;
        mp_thumbnailGenerationThread = std::shared_ptr<std::thread>(new std::thread(&IGFD::ThumbnailFeature::m_ThreadThumbnailFileDatasExtractionFunc, this), [this](std::thread* apObjPtr) {
            m_isWorking = false;
            if (apObjPtr != nullptr) {
                m_thumbnailFileDatasToGetCv.notify_all();
                apObjPtr->join();
            }
        });
    }
}

bool IGFD::ThumbnailFeature::m_StopThumbnailFileDatasExtraction() {
    const bool res = mp_thumbnailGenerationThread.use_count() && mp_thumbnailGenerationThread->joinable();
    if (res) {
        mp_thumbnailGenerationThread.reset();
    }
    return res;
}

void IGFD::ThumbnailFeature::m_ThreadThumbnailFileDatasExtractionFunc() {
    m_countFiles = 0U;
    m_isWorking  = true;
    // infinite loop while is thread working
    while (m_isWorking) {
        std::unique_lock<std::mutex> thumbnailFileDatasToGetLock(m_thumbnailFileDatasToGetMutex);
        m_thumbnailFileDatasToGetCv.wait(thumbnailFileDatasToGetLock);
        if (!m_thumbnailFileDatasToGet.empty()) {
            std::shared_ptr<FileInfos> file = nullptr;
            // get the first file in the list
            file = (*m_thumbnailFileDatasToGet.begin());
            m_thumbnailFileDatasToGet.pop_front();
            thumbnailFileDatasToGetLock.unlock();
            // retrieve datas of the texture file if its an image file
            if (file.use_count()) {
                if (file->fileType.isFile()) {  //-V522
                    //|| file->fileExtLevels == ".hdr" => format float so in few times
                    if (file->SearchForExts(".png,.bmp,.tga,.jpg,.jpeg,.gif,.psd,.pic,.ppm,.pgm", true)) {
                        auto fpn       = file->filePath + IGFD::Utils::GetPathSeparator() + file->fileNameExt;
                        int w          = 0;
                        int h          = 0;
                        int chans      = 0;
                        uint8_t* datas = stbi_load(fpn.c_str(), &w, &h, &chans, STBI_rgb_alpha);
                        if (datas != nullptr) {
                            if (w != 0 && h != 0) {
                                // resize with respect to glyph ratio
                                const float ratioX = (float)w / (float)h;
                                const float newX   = DisplayMode_ThumbailsList_ImageHeight * ratioX;
                                float newY         = w / ratioX;
                                if (newX < w) {
                                    newY = DisplayMode_ThumbailsList_ImageHeight;
                                }
                                const auto newWidth         = (int)newX;
                                const auto newHeight        = (int)newY;
                                const auto newBufSize       = (size_t)(newWidth * newHeight * 4U);  //-V112 //-V1028
                                auto resizedData            = new uint8_t[newBufSize];
                                const auto* resizeSucceeded = stbir_resize_uint8_linear(datas, w, h, 0, resizedData, newWidth, newHeight, 0, stbir_pixel_layout::STBIR_RGBA);  //-V112
                                if (resizeSucceeded != nullptr) {
                                    auto th              = &file->thumbnailInfo;
                                    th->textureFileDatas = resizedData;
                                    th->textureWidth     = newWidth;
                                    th->textureHeight    = newHeight;
                                    th->textureChannels  = 4;  //-V112
                                    // we set that at least, because will launch the gpu creation of the texture in the
                                    // main thread
                                    th->isReadyToUpload = true;
                                    // need gpu loading
                                    m_AddThumbnailToCreate(file);
                                } else {
                                    delete[] resizedData;
                                }
                            } else {
                                printf("image loading fail : w:%i h:%i c:%i\n", w, h, 4);  //-V112
                            }
                            stbi_image_free(datas);
                        }
                    }
                }
            }
        } else {
            thumbnailFileDatasToGetLock.unlock();
        }
    }
}

void IGFD::ThumbnailFeature::m_VariadicProgressBar(float aFraction, const ImVec2& aSizeArg, const char* aFmt, ...) {
    va_list args;
    va_start(args, aFmt);
    char TempBuffer[512];
    const int w = vsnprintf(TempBuffer, 511, aFmt, args);
    va_end(args);
    if (w) {
        ImGui::ProgressBar(aFraction, aSizeArg, TempBuffer);
    }
}

void IGFD::ThumbnailFeature::m_DrawThumbnailGenerationProgress() {
    if (mp_thumbnailGenerationThread.use_count() && mp_thumbnailGenerationThread->joinable()) {
        m_thumbnailFileDatasToGetMutex.lock();
        if (!m_thumbnailFileDatasToGet.empty()) {
            const auto p = (float)((double)m_countFiles / (double)m_thumbnailFileDatasToGet.size());                     // read => no thread concurency issues
            m_VariadicProgressBar(p, ImVec2(50, 0), "%u/%u", m_countFiles, (uint32_t)m_thumbnailFileDatasToGet.size());  // read => no thread concurency issues
            ImGui::SameLine();
        }
        m_thumbnailFileDatasToGetMutex.unlock();
        m_thumbnailFileDatasToGetCv.notify_all();
    }
}

void IGFD::ThumbnailFeature::m_AddThumbnailToLoad(const std::shared_ptr<FileInfos>& apFileInfos) {
    if (apFileInfos.use_count()) {
        if (apFileInfos->fileType.isFile()) {
            //|| file->fileExtLevels == ".hdr" => format float so in few times
            if (apFileInfos->SearchForExts(".png,.bmp,.tga,.jpg,.jpeg,.gif,.psd,.pic,.ppm,.pgm", true)) {
                // write => thread concurency issues
                m_thumbnailFileDatasToGetMutex.lock();
                m_thumbnailFileDatasToGet.push_back(apFileInfos);
                apFileInfos->thumbnailInfo.isLoadingOrLoaded = true;
                m_thumbnailFileDatasToGetMutex.unlock();
            }
            m_thumbnailFileDatasToGetCv.notify_all();
        }
    }
}

void IGFD::ThumbnailFeature::m_AddThumbnailToCreate(const std::shared_ptr<FileInfos>& apFileInfos) {
    if (apFileInfos.use_count()) {
        // write => thread concurency issues
        m_thumbnailToCreateMutex.lock();
        m_thumbnailToCreate.push_back(apFileInfos);
        m_thumbnailToCreateMutex.unlock();
    }
}

void IGFD::ThumbnailFeature::m_AddThumbnailToDestroy(const IGFD_Thumbnail_Info& aIGFDThumbnailInfo) {
    // write => thread concurency issues
    m_thumbnailToDestroyMutex.lock();
    m_thumbnailToDestroy.push_back(aIGFDThumbnailInfo);
    m_thumbnailToDestroyMutex.unlock();
}

void IGFD::ThumbnailFeature::m_DrawDisplayModeToolBar() {
    if (IMGUI_RADIO_BUTTON(DisplayMode_FilesList_ButtonString, m_displayMode == DisplayModeEnum::FILE_LIST)) m_displayMode = DisplayModeEnum::FILE_LIST;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(DisplayMode_FilesList_ButtonHelp);
    ImGui::SameLine();
    if (IMGUI_RADIO_BUTTON(DisplayMode_ThumbailsList_ButtonString, m_displayMode == DisplayModeEnum::THUMBNAILS_LIST)) m_displayMode = DisplayModeEnum::THUMBNAILS_LIST;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(DisplayMode_ThumbailsList_ButtonHelp);
    ImGui::SameLine();
    /* todo
    if (IMGUI_RADIO_BUTTON(DisplayMode_ThumbailsGrid_ButtonString,
        m_displayMode == DisplayModeEnum::THUMBNAILS_GRID))
        m_displayMode = DisplayModeEnum::THUMBNAILS_GRID;
    if (ImGui::IsItemHovered())	ImGui::SetTooltip(DisplayMode_ThumbailsGrid_ButtonHelp);
    ImGui::SameLine();
    */
    m_DrawThumbnailGenerationProgress();
}

void IGFD::ThumbnailFeature::m_ClearThumbnails(FileDialogInternal& aoFileDialogInternal) {
    // directory wil be changed so the file list will be erased
    if (aoFileDialogInternal.fileManager.pathClicked) {
        size_t count = aoFileDialogInternal.fileManager.GetFullFileListSize();
        for (size_t idx = 0U; idx < count; idx++) {
            auto file = aoFileDialogInternal.fileManager.GetFullFileAt(idx);
            if (file.use_count()) {
                if (file->thumbnailInfo.isReadyToDisplay)  //-V522
                {
                    m_AddThumbnailToDestroy(file->thumbnailInfo);
                }
            }
        }
    }
}

void IGFD::ThumbnailFeature::SetCreateThumbnailCallback(const CreateThumbnailFun& aCreateThumbnailFun) {
    m_createThumbnailFun = aCreateThumbnailFun;
}

void IGFD::ThumbnailFeature::SetDestroyThumbnailCallback(const DestroyThumbnailFun& aCreateThumbnailFun) {
    m_destroyThumbnailFun = aCreateThumbnailFun;
}

void IGFD::ThumbnailFeature::ManageGPUThumbnails() {
    if (m_createThumbnailFun) {
        m_thumbnailToCreateMutex.lock();
        if (!m_thumbnailToCreate.empty()) {
            for (const auto& file : m_thumbnailToCreate) {
                if (file.use_count()) {
                    m_createThumbnailFun(&file->thumbnailInfo);
                }
            }
            m_thumbnailToCreate.clear();
        }
        m_thumbnailToCreateMutex.unlock();
    } else {
        printf(
            "No Callback found for create texture\nYou need to define the callback with a call to "
            "SetCreateThumbnailCallback\n");
    }

    if (m_destroyThumbnailFun) {
        m_thumbnailToDestroyMutex.lock();
        if (!m_thumbnailToDestroy.empty()) {
            for (auto thumbnail : m_thumbnailToDestroy) {
                m_destroyThumbnailFun(&thumbnail);
            }
            m_thumbnailToDestroy.clear();
        }
        m_thumbnailToDestroyMutex.unlock();
    } else {
        printf(
            "No Callback found for destroy texture\nYou need to define the callback with a call to "
            "SetCreateThumbnailCallback\n");
    }
}

#endif  // USE_THUMBNAILS

IGFD::PlacesFeature::PlacesFeature() {
#ifdef USE_PLACES_FEATURE
    m_placesPaneWidth = defaultPlacePaneWith;
    m_placesPaneShown = PLACES_PANE_DEFAULT_SHOWN;
#endif  // USE_PLACES_FEATURE
}

#ifdef USE_PLACES_FEATURE
void IGFD::PlacesFeature::m_InitPlaces(FileDialogInternal& aoFileDialogInternal) {
#ifdef USE_PLACES_BOOKMARKS
    (void)aoFileDialogInternal;  // for disable compiler warning about unused var
    AddPlacesGroup(placesBookmarksGroupName, placesBookmarksDisplayOrder, true, PLACES_BOOKMARK_DEFAULT_OPEPEND);
#endif  // USE_PLACES_BOOKMARK
#ifdef USE_PLACES_DEVICES
    AddPlacesGroup(placesDevicesGroupName, placesDevicesDisplayOrder, false, PLACES_DEVICES_DEFAULT_OPEPEND);
    auto devices_ptr = GetPlacesGroupPtr(placesDevicesGroupName);
    if (devices_ptr != nullptr && aoFileDialogInternal.fileManager.GetFileSystemInstance() != nullptr) {
        const auto& devices = aoFileDialogInternal.fileManager.GetFileSystemInstance()->GetDevicesList();
        for (const auto& device : devices) {
            devices_ptr->AddPlace(device.first + " " + device.second, device.first + IGFD::Utils::GetPathSeparator(), false);
        }
        devices_ptr = nullptr;
    }
#endif  // USE_PLACES_DEVICES
}

void IGFD::PlacesFeature::m_DrawPlacesButton() {
    IMGUI_TOGGLE_BUTTON(placesButtonString, &m_placesPaneShown);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(placesButtonHelpString);
}

bool IGFD::PlacesFeature::m_DrawPlacesPane(FileDialogInternal& aoFileDialogInternal, const ImVec2& aSize) {
    bool res = false;
    ImGui::BeginChild("##placespane", aSize);
    for (const auto& group : m_orderedGroups) {
        auto group_ptr = group.second.lock();
        if (group_ptr != nullptr) {
            if (ImGui::CollapsingHeader(group_ptr->name.c_str(), group_ptr->collapsingHeaderFlag)) {
                ImGui::BeginChild(group_ptr->name.c_str(), ImVec2(0, 0), ImGuiChildFlags_AutoResizeY);
                if (group_ptr->canBeEdited) {
                    ImGui::PushID(group_ptr.get());
                    if (IMGUI_BUTTON(addPlaceButtonString "##ImGuiFileDialogAddPlace")) {
                        if (!aoFileDialogInternal.fileManager.IsComposerEmpty()) {
                            group_ptr->AddPlace(aoFileDialogInternal.fileManager.GetBack(), aoFileDialogInternal.fileManager.GetCurrentPath(), true);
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
                            if (IMGUI_BUTTON(validatePlaceButtonString "##ImGuiFileDialogOkPlace")) {
                                group_ptr->places[(size_t)group_ptr->selectedPlaceForEdition].name = std::string(group_ptr->editBuffer);
                                group_ptr->selectedPlaceForEdition                                 = -1;
                            }
                            ImGui::SameLine();
                            ImGui::PushItemWidth(aSize.x - ImGui::GetCursorPosX());
                            if (ImGui::InputText("##ImGuiFileDialogPlaceEdit", group_ptr->editBuffer, MAX_FILE_DIALOG_NAME_BUFFER)) {
                                group_ptr->places[(size_t)group_ptr->selectedPlaceForEdition].name = std::string(group_ptr->editBuffer);
                            }
                            ImGui::PopItemWidth();
                        }
                    }
                    ImGui::PopID();
                    ImGui::Separator();
                }
                if (!group_ptr->places.empty()) {
                    const auto& current_path = aoFileDialogInternal.fileManager.GetCurrentPath();
                    group_ptr->clipper.Begin((int)group_ptr->places.size(), ImGui::GetTextLineHeightWithSpacing());
                    while (group_ptr->clipper.Step()) {
                        for (int i = group_ptr->clipper.DisplayStart; i < group_ptr->clipper.DisplayEnd; i++) {
                            if (i < 0) {
                                continue;
                            }
                            const PlaceStruct& place = group_ptr->places[(size_t)i];
                            if (place.thickness > 0.0f) {
                                ImGui::SeparatorEx(ImGuiSeparatorFlags_Horizontal, place.thickness);
                            } else {
                                ImGui::PushID(i);
                                std::string place_name = place.name;
                                if (!place.style.icon.empty()) {
                                    place_name = place.style.icon + " " + place_name;
                                }
                                if (group_ptr->canBeEdited) {
                                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
                                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
                                    if (ImGui::SmallButton(editPlaceButtonString "##ImGuiFileDialogPlaceEditButton")) {
                                        group_ptr->selectedPlaceForEdition = i;
                                        IGFD::Utils::ResetBuffer(group_ptr->editBuffer);
                                        IGFD::Utils::AppendToBuffer(group_ptr->editBuffer, MAX_FILE_DIALOG_NAME_BUFFER, place.name);
                                    }
                                    ImGui::PopStyleVar();
                                    ImGui::PopStyleColor();
                                    ImGui::SameLine();
                                }
                                if (ImGui::Selectable(place_name.c_str(), current_path == place.path || group_ptr->selectedPlaceForEdition == i, ImGuiSelectableFlags_AllowDoubleClick)) {  // select if path is current
                                    if (ImGui::IsMouseDoubleClicked(0)) {
                                        group_ptr->selectedPlaceForEdition = -1;  // stop edition
                                        // apply path
                                        aoFileDialogInternal.fileManager.SetCurrentPath(place.path);
                                        aoFileDialogInternal.fileManager.OpenCurrentPath(aoFileDialogInternal);
                                        res = true;
                                    }
                                }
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

std::string IGFD::PlacesFeature::SerializePlaces(const bool /*aForceSerialisationForAll*/) {
    std::string res;
    size_t idx = 0;
    for (const auto& group : m_groups) {
        if (group.second->canBeSaved) {
            // ## is used because reserved by imgui, so an input text cannot have ##
            res += "###" + group.first + "###";
            for (const auto& place : group.second->places) {
                if (place.canBeSaved) {
                    if (idx++ != 0) res += "##";
                    res += place.name + "##" + place.path;
                }
            }
        }
    }
    return res;
}

void IGFD::PlacesFeature::DeserializePlaces(const std::string& aPlaces) {
    if (!aPlaces.empty()) {
        const auto& groups = IGFD::Utils::SplitStringToVector(aPlaces, "###", false);
        if (groups.size() > 1) {
            for (size_t i = 0; i < groups.size(); i += 2) {
                auto group_ptr = GetPlacesGroupPtr(groups[i]);
                if (group_ptr != nullptr) {
                    const auto& places = IGFD::Utils::SplitStringToVector(groups[i + 1], "##", false);
                    if (places.size() > 1) {
                        for (size_t j = 0; j < places.size(); j += 2) {
                            group_ptr->AddPlace(places[j], places[j + 1], true);  // was saved so we set canBeSaved to true
                        }
                    }
                }
            }
        }
    }
}

bool IGFD::PlacesFeature::AddPlacesGroup(const std::string& aGroupName, const size_t& aDisplayOrder, const bool aCanBeEdited, const bool aOpenedByDefault) {
    if (aGroupName.empty()) {
        return false;
    }
    auto group_ptr           = std::make_shared<GroupStruct>();
    group_ptr->displayOrder  = aDisplayOrder;
    group_ptr->name          = aGroupName;
    group_ptr->defaultOpened = aOpenedByDefault;
    if (group_ptr->defaultOpened) {
        group_ptr->collapsingHeaderFlag = ImGuiTreeNodeFlags_DefaultOpen;
    }
    group_ptr->canBeSaved = group_ptr->canBeEdited = aCanBeEdited;  // can be user edited mean can be saved
    m_groups[aGroupName]                           = group_ptr;
    m_orderedGroups[group_ptr->displayOrder]       = group_ptr;  // an exisitng display order will be overwrote for code simplicity
    return true;
}

bool IGFD::PlacesFeature::RemovePlacesGroup(const std::string& aGroupName) {
    for (auto it = m_groups.begin(); it != m_groups.end(); ++it) {
        if ((*it).second->name == aGroupName) {
            m_groups.erase(it);
            return true;
        }
    }
    return false;
}

IGFD::PlacesFeature::GroupStruct* IGFD::PlacesFeature::GetPlacesGroupPtr(const std::string& aGroupName) {
    if (m_groups.find(aGroupName) != m_groups.end()) {
        return m_groups.at(aGroupName).get();
    }
    return nullptr;
}

bool IGFD::PlacesFeature::GroupStruct::AddPlace(const std::string& aPlaceName, const std::string& aPlacePath, const bool aCanBeSaved, const FileStyle& aStyle) {
    if (aPlaceName.empty() || aPlacePath.empty()) {
        return false;
    }
    canBeSaved |= aCanBeSaved;  // if one place must be saved so we mark the group to be saved
    PlaceStruct place;
    place.name       = aPlaceName;
    place.path       = aPlacePath;
    place.canBeSaved = aCanBeSaved;
    place.style      = aStyle;
    places.push_back(place);
    return true;
}

void IGFD::PlacesFeature::GroupStruct::AddPlaceSeparator(const float& aThickness) {
    PlaceStruct place;
    place.thickness = aThickness;
    places.push_back(place);
}

bool IGFD::PlacesFeature::GroupStruct::RemovePlace(const std::string& aPlaceName) {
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
bool IGFD::KeyExplorerFeature::m_LocateItem_Loop(FileDialogInternal& aoFileDialogInternal, ImWchar aC) {
    bool found = false;

    auto& fdi = aoFileDialogInternal.fileManager;
    if (!fdi.IsFilteredListEmpty()) {
        auto countFiles = fdi.GetFilteredListSize();
        for (size_t i = m_locateFileByInputCharLastFileIdx; i < countFiles; i++) {
            auto nfo = fdi.GetFilteredFileAt(i);
            if (nfo.use_count()) {
                if (nfo->fileNameExt_optimized[0] == aC ||  // lower case search //-V522
                    nfo->fileNameExt[0] == aC)              // maybe upper case search
                {
                    // float p = ((float)i) * ImGui::GetTextLineHeightWithSpacing();
                    float p = (float)((double)i / (double)countFiles) * ImGui::GetScrollMaxY();
                    ImGui::SetScrollY(p);
                    m_locateFileByInputCharLastFound   = true;
                    m_locateFileByInputCharLastFileIdx = i;
                    m_StartFlashItem(m_locateFileByInputCharLastFileIdx);

                    auto pInfos = fdi.GetFilteredFileAt(m_locateFileByInputCharLastFileIdx);
                    if (pInfos.use_count()) {
                        if (pInfos->fileType.isDir())  //-V522
                        {
                            if (fdi.dLGDirectoryMode)  // directory chooser
                            {
                                fdi.SelectFileName(pInfos);
                            }
                        } else {
                            fdi.SelectFileName(pInfos);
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

void IGFD::KeyExplorerFeature::m_LocateByInputKey(FileDialogInternal& aoFileDialogInternal) {
    ImGuiContext& g = *GImGui;
    auto& fdi       = aoFileDialogInternal.fileManager;
    if (!g.ActiveId && !fdi.IsFilteredListEmpty()) {
        auto& queueChar = ImGui::GetIO().InputQueueCharacters;
        auto countFiles = fdi.GetFilteredListSize();

        // point by char
        if (!queueChar.empty()) {
            ImWchar c = queueChar.back();
            if (m_locateFileByInputCharInputQueueCharactersSize != queueChar.size()) {
                if (c == m_locateFileByInputCharLastChar)  // next file starting with same char until
                {
                    if (m_locateFileByInputCharLastFileIdx < countFiles - 1U)
                        m_locateFileByInputCharLastFileIdx++;
                    else
                        m_locateFileByInputCharLastFileIdx = 0;
                }

                if (!m_LocateItem_Loop(aoFileDialogInternal, c)) {
                    // not found, loop again from 0 this time
                    m_locateFileByInputCharLastFileIdx = 0;
                    m_LocateItem_Loop(aoFileDialogInternal, c);
                }

                m_locateFileByInputCharLastChar = c;
            }
        }

        m_locateFileByInputCharInputQueueCharactersSize = queueChar.size();
    }
}

void IGFD::KeyExplorerFeature::m_ExploreWithkeys(FileDialogInternal& aoFileDialogInternal, ImGuiID aListViewID) {
    auto& fdi = aoFileDialogInternal.fileManager;
    if (!fdi.IsFilteredListEmpty()) {
        bool canWeExplore = false;
        bool hasNav       = (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_NavEnableKeyboard);

        ImGuiContext& g = *GImGui;
        if (!hasNav && !g.ActiveId)  // no nav and no activated inputs
            canWeExplore = true;

        if (g.NavId && g.NavId == aListViewID) {
            if (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter) || ImGui::IsKeyPressed(ImGuiKey_Space)) {
                ImGui::ActivateItemByID(aListViewID);
                ImGui::SetActiveID(aListViewID, g.CurrentWindow);
            }
        }

        if (aListViewID == g.LastActiveId - 1)  // if listview id is the last acticated nav id (ImGui::ActivateItemByID(aListViewID);)
            canWeExplore = true;

        if (canWeExplore && ImGui::IsWindowFocused()) {
            if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                ImGui::ClearActiveID();
                g.LastActiveId = 0;
            }

            auto countFiles = fdi.GetFilteredListSize();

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
                float p = (float)((double)m_locateFileByInputCharLastFileIdx / (double)(countFiles - 1U)) * ImGui::GetScrollMaxY();  // seems not udpated in tables version outside tables
                // float p = ((float)locateFileByInputChar_lastFileIdx) * ImGui::GetTextLineHeightWithSpacing();
                ImGui::SetScrollY(p);
                m_StartFlashItem(m_locateFileByInputCharLastFileIdx);

                auto pInfos = fdi.GetFilteredFileAt(m_locateFileByInputCharLastFileIdx);
                if (pInfos.use_count()) {
                    if (pInfos->fileType.isDir())  //-V522
                    {
                        if (!fdi.dLGDirectoryMode || enterInDirectory) {
                            if (enterInDirectory) {
                                if (fdi.SelectDirectory(pInfos)) {
                                    // changement de repertoire
                                    aoFileDialogInternal.fileManager.OpenCurrentPath(aoFileDialogInternal);
                                    if (m_locateFileByInputCharLastFileIdx > countFiles - 1U) {
                                        m_locateFileByInputCharLastFileIdx = 0;
                                    }
                                }
                            }
                        } else  // directory chooser
                        {
                            fdi.SelectFileName(pInfos);
                        }
                    } else {
                        fdi.SelectFileName(pInfos);

                        if (enterInDirectory) {
                            aoFileDialogInternal.isOk = true;
                        }
                    }

                    if (exitDirectory) {
                        auto nfo_ptr         = FileInfos::create();
                        nfo_ptr->fileNameExt = "..";

                        if (fdi.SelectDirectory(nfo_ptr)) {
                            // changement de repertoire
                            aoFileDialogInternal.fileManager.OpenCurrentPath(aoFileDialogInternal);
                            if (m_locateFileByInputCharLastFileIdx > countFiles - 1U) {
                                m_locateFileByInputCharLastFileIdx = 0;
                            }
                        }
#ifdef _IGFD_WIN_
                        else {
                            if (fdi.GetComposerSize() == 1U) {
                                if (fdi.GetDevices()) {
                                    fdi.ApplyFilteringOnFileList(aoFileDialogInternal);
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

bool IGFD::KeyExplorerFeature::m_FlashableSelectable(const char* aLabel, bool aSelected, ImGuiSelectableFlags aFlags, bool aFlashing, const ImVec2& aSizeArg) {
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

void IGFD::KeyExplorerFeature::m_StartFlashItem(size_t aIdx) {
    m_flashAlpha  = 1.0f;
    m_flashedItem = aIdx;
}

bool IGFD::KeyExplorerFeature::m_BeginFlashItem(size_t aIdx) {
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

void IGFD::KeyExplorerFeature::m_EndFlashItem() {
    ImGui::PopStyleColor();
}

void IGFD::KeyExplorerFeature::SetFlashingAttenuationInSeconds(float aAttenValue) {
    m_flashAlphaAttenInSecs = 1.0f / ImMax(aAttenValue, 0.01f);
}
#endif  // USE_EXPLORATION_BY_KEYS

IGFD::FileDialog::FileDialog() : PlacesFeature(), KeyExplorerFeature(), ThumbnailFeature() {
}
IGFD::FileDialog::~FileDialog() = default;

//////////////////////////////////////////////////////////////////////////////////////////////////
///// FILE DIALOG STANDARD DIALOG ////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////

// path and fileNameExt can be specified
void IGFD::FileDialog::OpenDialog(const std::string& aKey, const std::string& aTitle, const char* aFilters, const FileDialogConfig& aConfig) {
    if (m_fileDialogInternal.showDialog)  // if already opened, quit
        return;
    m_fileDialogInternal.configureDialog(aKey, aTitle, aFilters, aConfig);
#ifdef USE_PLACES_FEATURE
    m_InitPlaces(m_fileDialogInternal);
#endif
}

//////////////////////////////////////////////////////////////////////////////////////////////////
///// FILE DIALOG DISPLAY FUNCTION ///////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////

bool IGFD::FileDialog::Display(const std::string& aKey, ImGuiWindowFlags aFlags, ImVec2 aMinSize, ImVec2 aMaxSize) {
    bool res = false;

    if (m_fileDialogInternal.showDialog && m_fileDialogInternal.dLGkey == aKey) {
        if (m_fileDialogInternal.puUseCustomLocale) setlocale(m_fileDialogInternal.localeCategory, m_fileDialogInternal.localeBegin.c_str());

        auto& fdFile   = m_fileDialogInternal.fileManager;
        auto& fdFilter = m_fileDialogInternal.filterManager;

        // to be sure than only one dialog is displayed per frame
        ImGuiContext& g = *GImGui;
        if (g.FrameCount == m_fileDialogInternal.lastImGuiFrameCount) {  // one instance was displayed this frame before
            return res;                                                  // for this key +> quit
        }
        m_fileDialogInternal.lastImGuiFrameCount = g.FrameCount;  // mark this instance as used this frame

        m_currentDisplayedFlags = aFlags;
        std::string name        = m_fileDialogInternal.dLGtitle + "##" + m_fileDialogInternal.dLGkey;
        if (m_fileDialogInternal.name != name) {
            fdFile.ClearComposer();
            fdFile.ClearFileLists();
        }

        m_NewFrame();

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
                if (fdFile.dLGpath.empty()) {
                    fdFile.dLGpath = ".";  // defaut path is '.'
                }
                fdFilter.SetDefaultFilterIfNotDefined();

                // init list of files
                if (fdFile.IsFileListEmpty() && !fdFile.showDevices) {
                    if (fdFile.dLGpath != ".")                                                      // Removes extension seperator in filename if we don't check
                        IGFD::Utils::ReplaceString(fdFile.dLGDefaultFileName, fdFile.dLGpath, "");  // local path

                    if (!fdFile.dLGDefaultFileName.empty()) {
                        fdFile.SetDefaultFileName(fdFile.dLGDefaultFileName);
                        fdFilter.SetSelectedFilterWithExt(fdFilter.dLGdefaultExt);
                    } else if (fdFile.dLGDirectoryMode)  // directory mode
                        fdFile.SetDefaultFileName(".");
                    fdFile.ScanDir(m_fileDialogInternal, fdFile.dLGpath);
                }

                // draw dialog parts
                m_DrawHeader();        // place, directory, path
                m_DrawContent();       // place, files view, side pane
                res = m_DrawFooter();  // file field, filter combobox, ok/cancel buttons

                m_EndFrame();
            }
            ImGui::EndChild();

            // for display in dialog center, the confirm to overwrite dlg
            auto* win = ImGui::GetCurrentWindowRead();
            if(win){
                m_fileDialogInternal.dialogCenterPos = win->ContentRegionRect.GetCenter();
            }

            // when the confirm to overwrite dialog will appear we need to
            // disable the modal mode of the main file dialog
            // see prOkResultToConfirm under
            if (m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_Modal && !m_fileDialogInternal.okResultToConfirm) {
                ImGui::EndPopup();
            }
        }

        if (m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_NoDialog) {  // disable our own dialog system (standard or modal)
        } else {
            // same things here regarding prOkResultToConfirm
            if (!(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_Modal) || m_fileDialogInternal.okResultToConfirm) {
                ImGui::End();
            }
        }
        // confirm the result and show the confirm to overwrite dialog if needed
        res = m_Confirm_Or_OpenOverWriteFileDialog_IfNeeded(res, aFlags);

        if (m_fileDialogInternal.puUseCustomLocale) setlocale(m_fileDialogInternal.localeCategory, m_fileDialogInternal.localeEnd.c_str());
    }

    return res;
}

void IGFD::FileDialog::m_NewFrame() {
    m_fileDialogInternal.NewFrame();
    m_NewThumbnailFrame(m_fileDialogInternal);
}

void IGFD::FileDialog::m_EndFrame() {
    m_EndThumbnailFrame(m_fileDialogInternal);
    m_fileDialogInternal.EndFrame();
}
void IGFD::FileDialog::m_QuitFrame() {
    m_QuitThumbnailFrame(m_fileDialogInternal);
}

void IGFD::FileDialog::m_DrawHeader() {
#ifdef USE_PLACES_FEATURE
    if (!(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisablePlaceMode)) {
        m_DrawPlacesButton();
        ImGui::SameLine();
    }

#endif  // USE_PLACES_FEATURE

    m_fileDialogInternal.fileManager.DrawDirectoryCreation(m_fileDialogInternal);

    if (
#ifdef USE_PLACES_FEATURE
        !(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisablePlaceMode) ||
#endif  // USE_PLACES_FEATURE
        !(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableCreateDirectoryButton)) {
        ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
        ImGui::SameLine();
    }
    m_fileDialogInternal.fileManager.DrawPathComposer(m_fileDialogInternal);

#ifdef USE_THUMBNAILS
    if (!(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableThumbnailMode)) {
        m_DrawDisplayModeToolBar();
        ImGui::SameLine();
        ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
        ImGui::SameLine();
    }
#endif  // USE_THUMBNAILS

    m_fileDialogInternal.searchManager.DrawSearchBar(m_fileDialogInternal);
}

void IGFD::FileDialog::m_DrawContent() {
    ImVec2 size = ImGui::GetContentRegionAvail() - ImVec2(0.0f, m_fileDialogInternal.footerHeight);

#ifdef USE_PLACES_FEATURE
    if (!(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisablePlaceMode)) {
        if (m_placesPaneShown) {
            float otherWidth = size.x - m_placesPaneWidth;
            ImGui::PushID("splitterplaces");
            IGFD::Utils::ImSplitter(true, 4.0f, &m_placesPaneWidth, &otherWidth, 10.0f, 10.0f + m_fileDialogInternal.getDialogConfig().sidePaneWidth, size.y);
            ImGui::PopID();
            size.x -= otherWidth;
            m_DrawPlacesPane(m_fileDialogInternal, size);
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

#ifdef USE_THUMBNAILS
    if (m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableThumbnailMode) {
        m_DrawFileListView(size);
    } else {
        switch (m_displayMode) {
            case DisplayModeEnum::FILE_LIST: m_DrawFileListView(size); break;
            case DisplayModeEnum::THUMBNAILS_LIST: m_DrawThumbnailsListView(size); break;
            case DisplayModeEnum::THUMBNAILS_GRID: m_DrawThumbnailsGridView(size);
        }
    }
#else   // USE_THUMBNAILS
    m_DrawFileListView(size);
#endif  // USE_THUMBNAILS

    if (m_fileDialogInternal.getDialogConfig().sidePane) {
        m_DrawSidePane(size.y);
    }

    if (!(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableQuickPathSelection)) {
        m_DisplayPathPopup(size);
    }
}

void IGFD::FileDialog::m_DisplayPathPopup(ImVec2 aSize) {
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

            if (!fdi.IsPathFilteredListEmpty()) {
                std::string _str;
                ImFont* _font   = nullptr;
                bool _showColor = false;

                m_pathListClipper.Begin((int)fdi.GetPathFilteredListSize(), ImGui::GetTextLineHeightWithSpacing());
                while (m_pathListClipper.Step()) {
                    for (int i = m_pathListClipper.DisplayStart; i < m_pathListClipper.DisplayEnd; i++) {
                        if (i < 0) continue;

                        auto pInfos = fdi.GetFilteredPathAt((size_t)i);
                        if (!pInfos.use_count()) continue;

                        m_BeginFileColorIconStyle(pInfos, _showColor, _str, &_font);

                        bool selected = fdi.IsFileNameSelected(pInfos->fileNameExt);  // found

                        ImGui::TableNextRow();

                        if (ImGui::TableNextColumn())  // file name
                        {
                            if (ImGui::Selectable(pInfos->fileNameExt.c_str(), &selected, static_cast<int>(ImGuiSelectableFlags_SpanAllColumns) | static_cast<int>(ImGuiSelectableFlags_SpanAvailWidth))) {
                                fdi.SetCurrentPath(fdi.ComposeNewPath(fdi.GetCurrentPopupComposedPath()));
                                fdi.pathClicked = fdi.SelectDirectory(pInfos);
                                ImGui::CloseCurrentPopup();
                            }
                        }

                        m_EndFileColorIconStyle(_showColor, _font);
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

bool IGFD::FileDialog::m_DrawOkButton() {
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

bool IGFD::FileDialog::m_DrawCancelButton() {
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

bool IGFD::FileDialog::m_DrawValidationButtons() {
    bool res = false;

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (ImGui::GetContentRegionAvail().x - m_okCancelButtonWidth) * okCancelButtonAlignement);

    ImGui::BeginGroup();

    if (invertOkAndCancelButtons) {
        res |= m_DrawCancelButton();
        res |= m_DrawOkButton();
    } else {
        res |= m_DrawOkButton();
        res |= m_DrawCancelButton();
    }

    ImGui::EndGroup();

    m_okCancelButtonWidth = ImGui::GetItemRectSize().x;

    return res;
}

bool IGFD::FileDialog::m_DrawFooter() {
    auto& fdFile = m_fileDialogInternal.fileManager;

    float posY = ImGui::GetCursorPos().y;  // height of last bar calc
    ImGui::AlignTextToFramePadding();
    if (!fdFile.dLGDirectoryMode)
        ImGui::Text(fileNameString);
    else  // directory chooser
        ImGui::Text(dirNameString);
    ImGui::SameLine();

    // Input file fields
    float width = ImGui::GetContentRegionAvail().x;
    if (!fdFile.dLGDirectoryMode) {
        ImGuiContext& g = *GImGui;
        width -= m_fileDialogInternal.filterManager.GetFilterComboBoxWidth() + g.Style.ItemSpacing.x;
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
    m_fileDialogInternal.filterManager.DrawFilterComboBox(m_fileDialogInternal);

    bool res                          = m_DrawValidationButtons();
    m_fileDialogInternal.footerHeight = ImGui::GetCursorPosY() - posY;
    return res;
}

bool IGFD::FileDialog::m_Selectable(int aRowIdx, const char* aLabel, bool aSelected, ImGuiSelectableFlags aFlags, const ImVec2& aSizeArg) {
    bool res = false;
#ifdef USE_EXPLORATION_BY_KEYS
    bool flashed = m_BeginFlashItem((size_t)aRowIdx);
    res = m_FlashableSelectable(aLabel, aSelected, aFlags, flashed, aSizeArg);
    if (flashed) {
        m_EndFlashItem();
    }
#else   // USE_EXPLORATION_BY_KEYS
    (void)aRowIdx;  // remove a warnings for unused var
    res = ImGui::Selectable(aLabel, aSelected, aFlags, aSizeArg);
#endif  // USE_EXPLORATION_BY_KEYS
    return res;
}

void IGFD::FileDialog::m_SelectableItem(int aRowIdx, std::shared_ptr<FileInfos> apInfos, bool aSelected, const char* aFmt, ...) {
    if (!apInfos.use_count()) return;

    auto& fdi = m_fileDialogInternal.fileManager;

    static ImGuiSelectableFlags selectableFlags = ImGuiSelectableFlags_AllowDoubleClick | ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_SpanAvailWidth;

    va_list args;
    va_start(args, aFmt);
    vsnprintf(fdi.variadicBuffer, MAX_FILE_DIALOG_NAME_BUFFER, aFmt, args);
    va_end(args);

    float h = 0.0f;
#ifdef USE_THUMBNAILS
    if (m_displayMode == DisplayModeEnum::THUMBNAILS_LIST && !(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_DisableThumbnailMode)) {
        h = DisplayMode_ThumbailsList_ImageHeight;
    }
#endif  // USE_THUMBNAILS
    if (m_Selectable(aRowIdx, fdi.variadicBuffer, aSelected, selectableFlags, ImVec2(-1.0f, h))) {
        if (apInfos->fileType.isDir()) {
            // nav system, selectable cause open directory or select directory
            if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_NavEnableKeyboard) {
                // little fix for get back the mouse behavior in nav system
                if (ImGui::IsMouseDoubleClicked(0)) {  // 0 -> left mouse button double click
                    fdi.pathClicked = fdi.SelectDirectory(apInfos);
                } else if (fdi.dLGDirectoryMode) {  // directory chooser
                    fdi.SelectOrDeselectFileName(m_fileDialogInternal, apInfos);
                } else {
                    fdi.pathClicked = fdi.SelectDirectory(apInfos);
                }
            } else {                                   // no nav system => classic behavior
                if (ImGui::IsMouseDoubleClicked(0)) {  // 0 -> left mouse button double click
                    fdi.pathClicked = fdi.SelectDirectory(apInfos);
                } else if (fdi.dLGDirectoryMode) {  // directory chooser
                    fdi.SelectOrDeselectFileName(m_fileDialogInternal, apInfos);
                }
            }
        } else {
            fdi.SelectOrDeselectFileName(m_fileDialogInternal, apInfos);
            if (ImGui::IsMouseDoubleClicked(0)) {
                m_fileDialogInternal.isOk = true;
            }
        }
    }
}

void IGFD::FileDialog::m_DisplayFileInfosTooltip(const int32_t& aRowIdx, const int32_t& aColumnIdx, std::shared_ptr<FileInfos> apFileInfos) {
    // IsItemHovered is not sufficient since file size have two calls to Text
    if ((ImGui::TableGetHoveredColumn() == aColumnIdx) &&  // column hovered
        (ImGui::TableGetHoveredRow() == (aRowIdx + 1)) &&  // row hovered
        (apFileInfos != nullptr) &&                         // fileinfo not null
        (apFileInfos->tooltipColumn == aColumnIdx) &&       // good tooltip column
        (!apFileInfos->tooltipMessage.empty())) {           // tooltip not empty
        ImGui::SetTooltip("%s", apFileInfos->tooltipMessage.c_str());
    }
}

void IGFD::FileDialog::m_BeginFileColorIconStyle(std::shared_ptr<FileInfos> apFileInfos, bool& aoShowColor, std::string& aoStr, ImFont** aoFont) {
    aoStr.clear();
    aoShowColor = false;

    if (apFileInfos->fileStyle != nullptr) {
        aoShowColor = true;
        *aoFont     = apFileInfos->fileStyle->font;
    }

    if (aoShowColor && !apFileInfos->fileStyle->icon.empty()) {
        aoStr = apFileInfos->fileStyle->icon;
    } else if (apFileInfos->fileType.isDir()) {
        aoStr = dirEntryString;
    } else if (apFileInfos->fileType.isLinkToUnknown()) {
        aoStr = linkEntryString;
    } else if (apFileInfos->fileType.isFile()) {
        aoStr = fileEntryString;
    }

    aoStr += " " + apFileInfos->fileNameExt;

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

void IGFD::FileDialog::m_EndFileColorIconStyle(const bool aShowColor, ImFont* apFont) {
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

void IGFD::FileDialog::m_DrawFileListView(ImVec2 aSize) {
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
            if (sorts_specs->SpecsDirty && !fdi.IsFileListEmpty()) {
                bool direction = sorts_specs->Specs->SortDirection == ImGuiSortDirection_Ascending;

                if (sorts_specs->Specs->ColumnUserID == 0) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_FILENAME;
                    fdi.sortingDirection[0] = direction;
                    fdi.SortFields(m_fileDialogInternal);
                } else if (sorts_specs->Specs->ColumnUserID == 1) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_TYPE;
                    fdi.sortingDirection[1] = direction;
                    fdi.SortFields(m_fileDialogInternal);
                } else if (sorts_specs->Specs->ColumnUserID == 2) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_SIZE;
                    fdi.sortingDirection[2] = direction;
                    fdi.SortFields(m_fileDialogInternal);
                } else  // if (sorts_specs->Specs->ColumnUserID == 3) => alwayd true for the moment, to uncomment if we
                        // add a fourth column
                {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_DATE;
                    fdi.sortingDirection[3] = direction;
                    fdi.SortFields(m_fileDialogInternal);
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

                    fdi.SortFields(m_fileDialogInternal);
                } else if (column == 1) {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_TYPE)
                        fdi.sortingDirection[1] = !fdi.sortingDirection[1];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_TYPE;

                    fdi.SortFields(m_fileDialogInternal);
                } else if (column == 2) {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_SIZE)
                        fdi.sortingDirection[2] = !fdi.sortingDirection[2];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_SIZE;

                    fdi.SortFields(m_fileDialogInternal);
                } else  // if (column == 3) => alwayd true for the moment, to uncomment if we add a fourth column
                {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_DATE)
                        fdi.sortingDirection[3] = !fdi.sortingDirection[3];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_DATE;

                    fdi.SortFields(m_fileDialogInternal);
                }
            }
        }
#endif  // USE_CUSTOM_SORTING_ICON
        if (!fdi.IsFilteredListEmpty()) {
            std::string _str;
            ImFont* _font   = nullptr;
            bool _showColor = false;

            int column_id = 0;
            bool _rowHovered = false;
            m_fileListClipper.Begin((int)fdi.GetFilteredListSize(), ImGui::GetTextLineHeight() + 2.f * ImGui::GetStyle().CellPadding.y);
            while (m_fileListClipper.Step()) {
                for (int i = m_fileListClipper.DisplayStart; i < m_fileListClipper.DisplayEnd; i++) {
                    if (i < 0) {
                        continue;
                    }

                    auto pInfos = fdi.GetFilteredFileAt((size_t)i);
                    if (pInfos == nullptr) {
                        continue;
                    }

                    m_BeginFileColorIconStyle(pInfos, _showColor, _str, &_font);

                    const bool selected = fdi.IsFileNameSelected(pInfos->fileNameExt);  // found

                    ImGui::TableNextRow();

                    column_id = 0;
                    _rowHovered = false;
                    if (ImGui::TableNextColumn()) {  // file name
                        if (!pInfos->deviceInfos.empty()) {
                            _str += " " + pInfos->deviceInfos;
                        }
                        m_SelectableItem(i, pInfos, selected, _str.c_str());
                        _rowHovered = ImGui::IsItemHovered();
                        m_DisplayFileInfosTooltip(i, column_id, pInfos);
                    }
                    column_id++;                     // some columns can be hidden, but the id must keep good
                    if (ImGui::TableNextColumn()) {  // file type
                        m_drawColumnText(column_id, "%s", pInfos->fileExtLevels[0].c_str(), selected, _rowHovered);
                        m_DisplayFileInfosTooltip(i, column_id, pInfos);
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
                        m_DisplayFileInfosTooltip(i, column_id, pInfos);
                    }
                    column_id++;                     // some columns can be hidden, but the id must keep good
                    if (ImGui::TableNextColumn()) {  // file date + time
                        m_drawColumnText(column_id, "%s", pInfos->fileModifDate.c_str(), selected, _rowHovered);
                        m_DisplayFileInfosTooltip(i, column_id, pInfos);
                    }
                    m_EndFileColorIconStyle(_showColor, _font);
                }
            }
            m_fileListClipper.End();
        }

#ifdef USE_EXPLORATION_BY_KEYS
        if (!fdi.inputPathActivated) {
            m_LocateByInputKey(m_fileDialogInternal);
            m_ExploreWithkeys(m_fileDialogInternal, listViewID);
        }
#endif  // USE_EXPLORATION_BY_KEYS

        ImGuiContext& g = *GImGui;
        if (g.LastActiveId - 1 == listViewID || g.LastActiveId == listViewID) {
            m_fileDialogInternal.fileListViewIsActive = true;
        }

        ImGui::EndTable();
    }

    ImGui::PopID();
}

#ifdef USE_THUMBNAILS
void IGFD::FileDialog::m_DrawThumbnailsListView(ImVec2 aSize) {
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
            if (sorts_specs->SpecsDirty && !fdi.IsFileListEmpty()) {
                bool direction = sorts_specs->Specs->SortDirection == ImGuiSortDirection_Ascending;

                if (sorts_specs->Specs->ColumnUserID == 0) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_FILENAME;
                    fdi.sortingDirection[0] = direction;
                    fdi.SortFields(m_fileDialogInternal);
                } else if (sorts_specs->Specs->ColumnUserID == 1) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_TYPE;
                    fdi.sortingDirection[1] = direction;
                    fdi.SortFields(m_fileDialogInternal);
                } else if (sorts_specs->Specs->ColumnUserID == 2) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_SIZE;
                    fdi.sortingDirection[2] = direction;
                    fdi.SortFields(m_fileDialogInternal);
                } else if (sorts_specs->Specs->ColumnUserID == 3) {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_DATE;
                    fdi.sortingDirection[3] = direction;
                    fdi.SortFields(m_fileDialogInternal);
                } else  // if (sorts_specs->Specs->ColumnUserID == 4) = > always true for the moment, to uncomment if we
                        // add another column
                {
                    fdi.sortingField        = IGFD::FileManager::SortingFieldEnum::FIELD_THUMBNAILS;
                    fdi.sortingDirection[4] = direction;
                    fdi.SortFields(m_fileDialogInternal);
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

                    fdi.SortFields(m_fileDialogInternal);
                } else if (column == 1) {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_TYPE)
                        fdi.sortingDirection[1] = !fdi.sortingDirection[1];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_TYPE;

                    fdi.SortFields(m_fileDialogInternal);
                } else if (column == 2) {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_SIZE)
                        fdi.sortingDirection[2] = !fdi.sortingDirection[2];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_SIZE;

                    fdi.SortFields(m_fileDialogInternal);
                } else if (column == 3) {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_DATE)
                        fdi.sortingDirection[3] = !fdi.sortingDirection[3];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_DATE;

                    fdi.SortFields(m_fileDialogInternal);
                } else  // if (sorts_specs->Specs->ColumnUserID == 4) = > always true for the moment, to uncomment if we
                        // add another column
                {
                    if (fdi.sortingField == IGFD::FileManager::SortingFieldEnum::FIELD_THUMBNAILS)
                        fdi.sortingDirection[4] = !fdi.sortingDirection[4];
                    else
                        fdi.sortingField = IGFD::FileManager::SortingFieldEnum::FIELD_THUMBNAILS;

                    fdi.SortFields(m_fileDialogInternal);
                }
            }
        }
#endif  // USE_CUSTOM_SORTING_ICON
        if (!fdi.IsFilteredListEmpty()) {
            std::string _str;
            ImFont* _font   = nullptr;
            bool _showColor = false;

            ImGuiContext& g        = *GImGui;
            const float itemHeight = ImMax(g.FontSize, DisplayMode_ThumbailsList_ImageHeight) + g.Style.ItemSpacing.y;

            int column_id = 0;
            m_fileListClipper.Begin((int)fdi.GetFilteredListSize(), itemHeight);
            while (m_fileListClipper.Step()) {
                for (int i = m_fileListClipper.DisplayStart; i < m_fileListClipper.DisplayEnd; i++) {
                    if (i < 0) continue;

                    auto pInfos = fdi.GetFilteredFileAt((size_t)i);
                    if (!pInfos.use_count()) continue;

                    m_BeginFileColorIconStyle(pInfos, _showColor, _str, &_font);

                    bool selected = fdi.IsFileNameSelected(pInfos->fileNameExt);  // found

                    ImGui::TableNextRow();

                    column_id = 0;
                    if (ImGui::TableNextColumn()) {  // file name
                        if (!pInfos->deviceInfos.empty()) {
                            _str += " " + pInfos->deviceInfos;
                        }
                        m_SelectableItem(i, pInfos, selected, _str.c_str());
                        m_DisplayFileInfosTooltip(i, column_id, pInfos);
                    }
                    column_id++;                     // some columns can be hidden, but the id must keep good
                    if (ImGui::TableNextColumn()) {  // file type
                        ImGui::Text("%s", pInfos->fileExtLevels[0].c_str());
                        m_DisplayFileInfosTooltip(i, column_id, pInfos);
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
                        m_DisplayFileInfosTooltip(i, column_id, pInfos);
                    }
                    column_id++;                     // some columns can be hidden, but the id must keep good
                    if (ImGui::TableNextColumn()) {  // file date + time
                        ImGui::Text("%s", pInfos->fileModifDate.c_str());
                        m_DisplayFileInfosTooltip(i, column_id, pInfos);
                    }
                    column_id++;                     // some columns can be hidden, but the id must keep good
                    if (ImGui::TableNextColumn()) {  // file thumbnails
                        auto th = &pInfos->thumbnailInfo;

                        if (!th->isLoadingOrLoaded) {
                            m_AddThumbnailToLoad(pInfos);
                        }
                        if (th->isReadyToDisplay && th->textureID) {
                            ImGui::Image((ImTextureID)th->textureID, ImVec2((float)th->textureWidth, (float)th->textureHeight));
                        }
                        m_DisplayFileInfosTooltip(i, column_id, pInfos);
                    }

                    m_EndFileColorIconStyle(_showColor, _font);
                }
            }
            m_fileListClipper.End();
        }

#ifdef USE_EXPLORATION_BY_KEYS
        if (!fdi.inputPathActivated) {
            m_LocateByInputKey(m_fileDialogInternal);
            m_ExploreWithkeys(m_fileDialogInternal, listViewID);
        }
#endif  // USE_EXPLORATION_BY_KEYS

        ImGuiContext& g = *GImGui;
        if (g.LastActiveId - 1 == listViewID || g.LastActiveId == listViewID) {
            m_fileDialogInternal.fileListViewIsActive = true;
        }

        ImGui::EndTable();
    }

    ImGui::PopID();
}

void IGFD::FileDialog::m_DrawThumbnailsGridView(ImVec2 aSize) {
    if (ImGui::BeginChild("##thumbnailsGridsFiles", aSize)) {
        // todo
    }

    ImGui::EndChild();
}

#endif

void IGFD::FileDialog::m_DrawSidePane(float aHeight) {
    ImGui::SameLine();

    ImGui::BeginChild("##FileTypes", ImVec2(0, aHeight));

    m_fileDialogInternal.getDialogConfig().sidePane(m_fileDialogInternal.filterManager.GetSelectedFilter().getFirstFilter().c_str(), m_fileDialogInternal.getDialogConfigRef().userDatas, &m_fileDialogInternal.canWeContinue);
    ImGui::EndChild();
}

void IGFD::FileDialog::Close() {
    m_fileDialogInternal.dLGkey.clear();
    m_fileDialogInternal.showDialog = false;
}

bool IGFD::FileDialog::WasOpenedThisFrame(const std::string& aKey) const {
    bool res = m_fileDialogInternal.showDialog && m_fileDialogInternal.dLGkey == aKey;
    if (res) {
        res &= m_fileDialogInternal.lastImGuiFrameCount == GImGui->FrameCount;  // return true if a dialog was displayed in this frame
    }
    return res;
}

bool IGFD::FileDialog::WasOpenedThisFrame() const {
    bool res = m_fileDialogInternal.showDialog;
    if (res) {
        res &= m_fileDialogInternal.lastImGuiFrameCount == GImGui->FrameCount;  // return true if a dialog was displayed in this frame
    }
    return res;
}

bool IGFD::FileDialog::IsOpened(const std::string& aKey) const {
    return (m_fileDialogInternal.showDialog && m_fileDialogInternal.dLGkey == aKey);
}

bool IGFD::FileDialog::IsOpened() const {
    return m_fileDialogInternal.showDialog;
}

std::string IGFD::FileDialog::GetOpenedKey() const {
    if (m_fileDialogInternal.showDialog) {
        return m_fileDialogInternal.dLGkey;
    }
    return "";
}

std::string IGFD::FileDialog::GetFilePathName(IGFD_ResultMode aFlag) {
    return m_fileDialogInternal.fileManager.GetResultingFilePathName(m_fileDialogInternal, aFlag);
}

std::string IGFD::FileDialog::GetCurrentPath() {
    return m_fileDialogInternal.fileManager.GetResultingPath();
}

std::string IGFD::FileDialog::GetCurrentFileName(IGFD_ResultMode aFlag) {
    return m_fileDialogInternal.fileManager.GetResultingFileName(m_fileDialogInternal, aFlag);
}

std::string IGFD::FileDialog::GetCurrentFilter() {
    return m_fileDialogInternal.filterManager.GetSelectedFilter().title;
}

std::map<std::string, std::string> IGFD::FileDialog::GetSelection(IGFD_ResultMode aFlag) {
    return m_fileDialogInternal.fileManager.GetResultingSelection(m_fileDialogInternal, aFlag);
}

IGFD::UserDatas IGFD::FileDialog::GetUserDatas() const {
    return m_fileDialogInternal.getDialogConfig().userDatas;
}

bool IGFD::FileDialog::IsOk() const {
    return m_fileDialogInternal.isOk;
}

void IGFD::FileDialog::SetFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const FileStyle& aInfos) {
    m_fileDialogInternal.filterManager.SetFileStyle(aFlags, aCriteria, aInfos);
}

void IGFD::FileDialog::SetFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const ImVec4& aColor, const std::string& aIcon, ImFont* apFont) {
    m_fileDialogInternal.filterManager.SetFileStyle(aFlags, aCriteria, aColor, aIcon, apFont);
}

void IGFD::FileDialog::SetFileStyle(FileStyle::FileStyleFunctor aFunctor) {
    m_fileDialogInternal.filterManager.SetFileStyle(aFunctor);
}

bool IGFD::FileDialog::GetFileStyle(const IGFD_FileStyleFlags& aFlags, const std::string& aCriteria, ImVec4* aoColor, std::string* aoIcon, ImFont** aoFont) {
    return m_fileDialogInternal.filterManager.GetFileStyle(aFlags, aCriteria, aoColor, aoIcon, aoFont);
}

void IGFD::FileDialog::ClearFilesStyle() {
    m_fileDialogInternal.filterManager.ClearFilesStyle();
}

void IGFD::FileDialog::SetLocales(const int& /*aLocaleCategory*/, const std::string& aLocaleBegin, const std::string& aLocaleEnd) {
    m_fileDialogInternal.puUseCustomLocale = true;
    m_fileDialogInternal.localeBegin       = aLocaleBegin;
    m_fileDialogInternal.localeEnd         = aLocaleEnd;
}

//////////////////////////////////////////////////////////////////////////////
//// OVERWRITE DIALOG ////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////

bool IGFD::FileDialog::m_Confirm_Or_OpenOverWriteFileDialog_IfNeeded(bool aLastAction, ImGuiWindowFlags aFlags) {
    // if confirmation => return true for confirm the overwrite et quit the dialog
    // if cancel => return false && set IsOk to false for keep inside the dialog

    // if IsOk == false => return false for quit the dialog
    if (!m_fileDialogInternal.isOk && aLastAction) {
        m_QuitFrame();
        return true;
    }

    // if IsOk == true && no check of overwrite => return true for confirm the dialog
    if (m_fileDialogInternal.isOk && aLastAction && !(m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_ConfirmOverwrite)) {
        m_QuitFrame();
        return true;
    }

    // if IsOk == true && check of overwrite => return false and show confirm to overwrite dialog
    if ((m_fileDialogInternal.okResultToConfirm || (m_fileDialogInternal.isOk && aLastAction)) && (m_fileDialogInternal.getDialogConfig().flags & ImGuiFileDialogFlags_ConfirmOverwrite)) {
        if (m_fileDialogInternal.isOk)  // catched only one time
        {
            if (!m_fileDialogInternal.fileManager.GetFileSystemInstance()->IsFileExist(GetFilePathName()))  // not existing => quit dialog
            {
                m_QuitFrame();
                return true;
            } else  // existing => confirm dialog to open
            {
                m_fileDialogInternal.isOk              = false;
                m_fileDialogInternal.okResultToConfirm = true;
            }
        }

        std::string name = OverWriteDialogTitleString "##" + m_fileDialogInternal.dLGtitle + m_fileDialogInternal.dLGkey + "OverWriteDialog";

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
            m_QuitFrame();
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
            for (size_t i = 0U; i < apSelection->count; i++) {
                IGFD_Selection_Pair_DestroyContent(&apSelection->table[i]);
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
        config.userDatas         = aConfig.userDatas;
        config.flags             = aConfig.flags;
        config.sidePane          = aConfig.sidePane;
        config.sidePaneWidth     = aConfig.sidePaneWidth;
        apContextPtr->OpenDialog(aKey, aTitle, aFilters, config);
    }
}

IGFD_C_API bool IGFD_DisplayDialog(ImGuiFileDialog* apContextPtr, const char* aKey, ImGuiWindowFlags aFlags, ImVec2 aMinSize, ImVec2 aMaxSize) {
    if (apContextPtr != nullptr) {
        return apContextPtr->Display(aKey, aFlags, aMinSize, aMaxSize);
    }
    return false;
}

IGFD_C_API void IGFD_CloseDialog(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        apContextPtr->Close();
    }
}

IGFD_C_API bool IGFD_IsOk(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        return apContextPtr->IsOk();
    }
    return false;
}

IGFD_C_API bool IGFD_WasKeyOpenedThisFrame(ImGuiFileDialog* apContextPtr, const char* aKey) {
    if (apContextPtr != nullptr) {
        return apContextPtr->WasOpenedThisFrame(aKey);
    }
    return false;
}

IGFD_C_API bool IGFD_WasOpenedThisFrame(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        return apContextPtr->WasOpenedThisFrame();
    }

    return false;
}

IGFD_C_API bool IGFD_IsKeyOpened(ImGuiFileDialog* apContextPtr, const char* aCurrentOpenedKey) {
    if (apContextPtr != nullptr) {
        return apContextPtr->IsOpened(aCurrentOpenedKey);
    }

    return false;
}

IGFD_C_API bool IGFD_IsOpened(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        return apContextPtr->IsOpened();
    }

    return false;
}

IGFD_C_API IGFD_Selection IGFD_GetSelection(ImGuiFileDialog* apContextPtr, IGFD_ResultMode aMode) {
    IGFD_Selection res = IGFD_Selection_Get();
    if (apContextPtr != nullptr) {
        auto sel = apContextPtr->GetSelection(aMode);
        if (!sel.empty()) {
            res.count = sel.size();
            res.table = new IGFD_Selection_Pair[res.count];

            size_t idx = 0U;
            for (const auto& s : sel) {
                IGFD_Selection_Pair* pair = res.table + idx++;

                // fileNameExt
                if (!s.first.empty()) {
                    size_t siz     = s.first.size() + 1U;
                    pair->fileName = new char[siz];
#ifndef _MSC_VER
                    strncpy(pair->fileName, s.first.c_str(), siz);
#else   // _MSC_VER
                    strncpy_s(pair->fileName, siz, s.first.c_str(), siz);
#endif  // _MSC_VER
                    pair->fileName[siz - 1U] = '\0';
                }

                // filePathName
                if (!s.second.empty()) {
                    size_t siz         = s.second.size() + 1U;
                    pair->filePathName = new char[siz];
#ifndef _MSC_VER
                    strncpy(pair->filePathName, s.second.c_str(), siz);
#else   // _MSC_VER
                    strncpy_s(pair->filePathName, siz, s.second.c_str(), siz);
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
        auto s = apContextPtr->GetFilePathName(aMode);
        if (!s.empty()) {
            size_t siz = s.size() + 1U;
            res        = (char*)malloc(siz);
            if (res) {
#ifndef _MSC_VER
                strncpy(res, s.c_str(), siz);
#else   // _MSC_VER
                strncpy_s(res, siz, s.c_str(), siz);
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
        auto s = apContextPtr->GetCurrentFileName(aMode);
        if (!s.empty()) {
            size_t siz = s.size() + 1U;
            res        = (char*)malloc(siz);
            if (res) {
#ifndef _MSC_VER
                strncpy(res, s.c_str(), siz);
#else   // _MSC_VER
                strncpy_s(res, siz, s.c_str(), siz);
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
        auto s = apContextPtr->GetCurrentPath();
        if (!s.empty()) {
            size_t siz = s.size() + 1U;
            res        = (char*)malloc(siz);
            if (res) {
#ifndef _MSC_VER
                strncpy(res, s.c_str(), siz);
#else   // _MSC_VER
                strncpy_s(res, siz, s.c_str(), siz);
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
        auto s = apContextPtr->GetCurrentFilter();
        if (!s.empty()) {
            size_t siz = s.size() + 1U;
            res        = (char*)malloc(siz);
            if (res) {
#ifndef _MSC_VER
                strncpy(res, s.c_str(), siz);
#else   // _MSC_VER
                strncpy_s(res, siz, s.c_str(), siz);
#endif  // _MSC_VER
                res[siz - 1U] = '\0';
            }
        }
    }

    return res;
}

IGFD_C_API void* IGFD_GetUserDatas(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        return apContextPtr->GetUserDatas();
    }

    return nullptr;
}

IGFD_C_API void IGFD_SetFileStyle(ImGuiFileDialog* apContextPtr, IGFD_FileStyleFlags aFlags, const char* aCriteria, ImVec4 aColor, const char* aIcon,
                                  ImFont* apFont)  //-V813
{
    if (apContextPtr != nullptr) {
        apContextPtr->SetFileStyle(aFlags, aCriteria, aColor, aIcon, apFont);
    }
}

IGFD_C_API void IGFD_SetFileStyle2(ImGuiFileDialog* apContextPtr, IGFD_FileStyleFlags aFlags, const char* aCriteria, float aR, float aG, float aB, float aA, const char* aIcon, ImFont* apFont) {
    if (apContextPtr != nullptr) {
        apContextPtr->SetFileStyle(aFlags, aCriteria, ImVec4(aR, aG, aB, aA), aIcon, apFont);
    }
}

IGFD_C_API bool IGFD_GetFileStyle(ImGuiFileDialog* apContextPtr, IGFD_FileStyleFlags aFlags, const char* aCriteria, ImVec4* aoColor, char** aoIconText, ImFont** aoFont) {
    if (apContextPtr != nullptr) {
        std::string icon;
        bool res = apContextPtr->GetFileStyle(aFlags, aCriteria, aoColor, &icon, aoFont);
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
        apContextPtr->ClearFilesStyle();
    }
}

IGFD_C_API void SetLocales(ImGuiFileDialog* apContextPtr, const int aCategory, const char* aBeginLocale, const char* aEndLocale) {
    if (apContextPtr != nullptr) {
        apContextPtr->SetLocales(aCategory, (aBeginLocale ? aBeginLocale : ""), (aEndLocale ? aEndLocale : ""));
    }
}

#ifdef USE_EXPLORATION_BY_KEYS
IGFD_C_API void IGFD_SetFlashingAttenuationInSeconds(ImGuiFileDialog* apContextPtr, float aAttenValue) {
    if (apContextPtr != nullptr) {
        apContextPtr->SetFlashingAttenuationInSeconds(aAttenValue);
    }
}
#endif

#ifdef USE_PLACES_FEATURE
IGFD_C_API char* IGFD_SerializePlaces(ImGuiFileDialog* apContextPtr, bool aDontSerializeCodeBasedPlaces) {
    char* res = nullptr;

    if (apContextPtr != nullptr) {
        auto s = apContextPtr->SerializePlaces(aDontSerializeCodeBasedPlaces);
        if (!s.empty()) {
            size_t siz = s.size() + 1U;
            res        = (char*)malloc(siz);
            if (res) {
#ifndef _MSC_VER
                strncpy(res, s.c_str(), siz);
#else   // _MSC_VER
                strncpy_s(res, siz, s.c_str(), siz);
#endif  // _MSC_VER
                res[siz - 1U] = '\0';
            }
        }
    }

    return res;
}

IGFD_C_API void IGFD_DeserializePlaces(ImGuiFileDialog* apContextPtr, const char* aPlaces) {
    if (apContextPtr != nullptr) {
        apContextPtr->DeserializePlaces(aPlaces);
    }
}

IGFD_C_API bool IGFD_AddPlacesGroup(ImGuiFileDialog* apContextPtr, const char* aGroupName, size_t aDisplayOrder, bool aCanBeEdited) {
    if (apContextPtr != nullptr) {
        return apContextPtr->AddPlacesGroup(aGroupName, aDisplayOrder, aCanBeEdited);
    }
    return false;
}

IGFD_C_API bool IGFD_RemovePlacesGroup(ImGuiFileDialog* apContextPtr, const char* aGroupName) {
    if (apContextPtr != nullptr) {
        return apContextPtr->RemovePlacesGroup(aGroupName);
    }
    return false;
}

IGFD_C_API bool IGFD_AddPlace(ImGuiFileDialog* apContextPtr, const char* aGroupName, const char* aPlaceName, const char* aPlacePath, bool aCanBeSaved, const char* aIconText) {
    if (apContextPtr != nullptr) {
        auto group_ptr = apContextPtr->GetPlacesGroupPtr(aGroupName);
        if (group_ptr != nullptr) {
            IGFD::FileStyle style;
            style.icon = aIconText;
            return group_ptr->AddPlace(aPlaceName, aPlacePath, aCanBeSaved, style);
        }
    }
    return false;
}

IGFD_C_API bool IGFD_RemovePlace(ImGuiFileDialog* apContextPtr, const char* aGroupName, const char* aPlaceName) {
    if (apContextPtr != nullptr) {
        auto group_ptr = apContextPtr->GetPlacesGroupPtr(aGroupName);
        if (group_ptr != nullptr) {
            return group_ptr->RemovePlace(aPlaceName);
        }
    }
    return false;
}

#endif

#ifdef USE_THUMBNAILS
IGFD_C_API void SetCreateThumbnailCallback(ImGuiFileDialog* apContextPtr, const IGFD_CreateThumbnailFun aCreateThumbnailFun) {
    if (apContextPtr != nullptr) {
        apContextPtr->SetCreateThumbnailCallback(aCreateThumbnailFun);
    }
}

IGFD_C_API void SetDestroyThumbnailCallback(ImGuiFileDialog* apContextPtr, const IGFD_DestroyThumbnailFun aDestroyThumbnailFun) {
    if (apContextPtr != nullptr) {
        apContextPtr->SetDestroyThumbnailCallback(aDestroyThumbnailFun);
    }
}

IGFD_C_API void ManageGPUThumbnails(ImGuiFileDialog* apContextPtr) {
    if (apContextPtr != nullptr) {
        apContextPtr->ManageGPUThumbnails();
    }
}
#endif  // USE_THUMBNAILS

#pragma endregion
