/*
  _____              _____         _  ______  _  _        _____   _         _
 |_   _|            / ____|       (_)|  ____|(_)| |      |  __ \ (_)       | |
   | |   _ __ ___  | |  __  _   _  _ | |__    _ | |  ___ | |  | | _   __ _ | |  ___    __ _
   | |  | '_ ` _ \ | | |_ || | | || ||  __|  | || | / _ \| |  | || | / _` || | / _ \  / _` |
  _| |_ | | | | | || |__| || |_| || || |     | || ||  __/| |__| || || (_| || || (_) || (_| |
 |_____||_| |_| |_| \_____| \__,_||_||_|     |_||_| \___||_____/ |_| \__,_||_| \___/  \__, |
                                                                                       __/ |
                                                                                      |___/
                                      ___      __    ___
                                     / _ \    / /   / _ \
                             __   __| | | |  / /_  | (_) |
                             \ \ / /| | | | | '_ \  \__, |
                              \ V / | |_| |_| (_) |_  / /
                               \_/   \___/(_)\___/(_)/_/


GITHUB REPOT : https://github.com/aiekick/ImGuiFileDialog
DOCUMENTATION : see the attached Documentation.md

generated with "Text to ASCII Art Generator (TAAG)"
https://patorjk.com/software/taag/#p=display&h=1&v=0&f=Big&t=ImGuiFileDialog%0Av0.6.9

MIT License

Copyright (c) 2018-2025 Stephane Cuillerdier (aka aiekick)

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

#pragma once

#define IGFD_VERSION "v0.6.9 WIP"
#define IGFD_IMGUI_SUPPORTED_VERSION "1.92.3"

// Config file
#ifndef CUSTOM_IMGUIFILEDIALOG_CONFIG
#include "ImGuiFileDialogConfig.h"
#else  // CUSTOM_IMGUIFILEDIALOG_CONFIG
#include CUSTOM_IMGUIFILEDIALOG_CONFIG
#endif  // CUSTOM_IMGUIFILEDIALOG_CONFIG

// the textures pipeline (IGpuProvider) serves the thumbnails and the system icons
#if defined(USE_THUMBNAILS) || defined(USE_SYSTEM_ICONS)
#define IGFD_USE_GPU_TEXTURES
#endif

// Define attributes of all API symbols declarations (e.g. for DLL under Windows)
// Using ImGuiFileDialog via a shared library is not recommended, because we don't guarantee
// backward nor forward ABI compatibility and also function call overhead. If you
// do use ImGuiFileDialog as a DLL, be sure to call ImGui::SetImGuiContext (see ImGui doc Miscellanous section).

#ifndef IGFD_API
#define IGFD_API
#endif  // IGFD_API

///////////////////////////////////////////////////////////
/////////////// FLAGS /////////////////////////////////////
///////////////////////////////////////////////////////////

// file style enum for file display (color, icon, font)
typedef int IGFD_FileStyleFlags;  // -> enum IGFD_FileStyleFlags_
enum IGFD_FileStyleFlags_         // by evaluation / priority order
{
    IGFD_FileStyle_None                 = 0,         // define none style
    IGFD_FileStyleByTypeFile            = (1 << 0),  // define style for all files
    IGFD_FileStyleByTypeDir             = (1 << 1),  // define style for all dir
    IGFD_FileStyleByTypeLink            = (1 << 2),  // define style for all link
    IGFD_FileStyleByExtention           = (1 << 3),  // define style by extention, for files or links
    IGFD_FileStyleByFullName            = (1 << 4),  // define style for particular file/dir/link full name (filename + extention)
    IGFD_FileStyleByContainedInFullName = (1 << 5),  // define style for file/dir/link when criteria is contained in full name
};

typedef int ImGuiFileDialogFlags;  // -> enum ImGuiFileDialogFlags_
enum ImGuiFileDialogFlags_ {
    ImGuiFileDialogFlags_None = 0,                                      // define none default flag
    ImGuiFileDialogFlags_ConfirmOverwrite = (1 << 0),                   // show confirm to overwrite dialog
    ImGuiFileDialogFlags_DontShowHiddenFiles = (1 << 1),                // dont show hidden file (file starting with a .)
    ImGuiFileDialogFlags_DisableCreateDirectoryButton = (1 << 2),       // disable the create directory button
    ImGuiFileDialogFlags_HideColumnType = (1 << 3),                     // hide column file type
    ImGuiFileDialogFlags_HideColumnSize = (1 << 4),                     // hide column file size
    ImGuiFileDialogFlags_HideColumnDate = (1 << 5),                     // hide column file date
    ImGuiFileDialogFlags_NoDialog = (1 << 6),                           // let the dialog embedded in your own imgui begin / end scope
    ImGuiFileDialogFlags_ReadOnlyFileNameField = (1 << 7),              // don't let user type in filename field for file open style dialogs
    ImGuiFileDialogFlags_CaseInsensitiveExtentionFiltering = (1 << 8),  // the file extentions filtering will not take into account the case
    ImGuiFileDialogFlags_Modal = (1 << 9),                              // modal
    ImGuiFileDialogFlags_DisableThumbnailMode = (1 << 10),              // disable the thumbnail mode
    ImGuiFileDialogFlags_DisablePlaceMode = (1 << 11),                  // disable the place mode
    ImGuiFileDialogFlags_DisableQuickPathSelection = (1 << 12),         // disable the quick path selection
    ImGuiFileDialogFlags_ShowDevicesButton = (1 << 13),                 // show the devices selection button
    ImGuiFileDialogFlags_NaturalSorting = (1 << 14),                    // enable the antural sorting for filenames and extentions, slower than standard sorting
    ImGuiFileDialogFlags_OptionalFileName = (1 << 15),                  // the input filename is optional, so the dialog can be validated even if the filebname input is empty
    ImGuiFileDialogFlags_DisableSystemIcons = (1 << 16),                // keep the font icons in the file views, even with USE_SYSTEM_ICONS

    // default behavior when no flags is defined. seems to be the more common cases
    ImGuiFileDialogFlags_Default = ImGuiFileDialogFlags_ConfirmOverwrite |  //
        ImGuiFileDialogFlags_Modal |                                        //
        ImGuiFileDialogFlags_HideColumnType
};

// flags used for getFilePathName(flag) or getSelection(flag)
typedef int IGFD_ResultMode;  // -> enum IGFD_ResultMode_
enum IGFD_ResultMode_ {
    // IGFD_ResultMode_AddIfNoFileExt
    // add the file ext only if there is no file ext
    //   filter {.cpp,.h} with file :
    //     toto.h => toto.h
    //     toto.a.h => toto.a.h
    //     toto.a. => toto.a.cpp
    //     toto. => toto.cpp
    //     toto => toto.cpp
    //   filter {.z,.a.b} with file :
    //     toto.a.h => toto.a.h
    //     toto. => toto.z
    //     toto => toto.z
    //   filter {.g.z,.a} with file :
    //     toto.a.h => toto.a.h
    //     toto. => toto.g.z
    //     toto => toto.g.z
    IGFD_ResultMode_AddIfNoFileExt = 0,  // default

    // IGFD_ResultMode_OverwriteFileExt
    // Overwrite the file extention by the current filter :
    //   filter {.cpp,.h} with file :
    //     toto.h => toto.cpp
    //     toto.a.h => toto.a.cpp
    //     toto.a. => toto.a.cpp
    //     toto.a.h.t => toto.a.h.cpp
    //     toto. => toto.cpp
    //     toto => toto.cpp
    //   filter {.z,.a.b} with file :
    //     toto.a.h => toto.z
    //     toto.a.h.t => toto.a.z
    //     toto. => toto.z
    //     toto => toto.z
    //   filter {.g.z,.a} with file :
    //     toto.a.h => toto.g.z
    //     toto.a.h.y => toto.a.g.z
    //     toto.a. => toto.g.z
    //     toto. => toto.g.z
    //     toto => toto.g.z
    IGFD_ResultMode_OverwriteFileExt = 1,  // behavior pre IGFD v0.6.6

    // IGFD_ResultMode_KeepInputFile
    // keep the input file => no modification :
    //   filter {.cpp,.h} with file :
    //      toto.h => toto.h
    //      toto. => toto.
    //      toto => toto
    //   filter {.z,.a.b} with file :
    //      toto.a.h => toto.a.h
    //      toto. => toto.
    //      toto => toto
    //   filter {.g.z,.a} with file :
    //      toto.a.h => toto.a.h
    //      toto. => toto.
    //      toto => toto
    IGFD_ResultMode_KeepInputFile = 2
};

// the file list display mode : the file explorers set, in their ctrl+wheel order
// (wheel up walks towards the biggest icons). the four icon modes share one layout
// and differ by their size ; details is the last one and the default
typedef int IGFD_DisplayMode;  // -> enum IGFD_DisplayMode_
enum IGFD_DisplayMode_ {
    IGFD_DisplayMode_ExtraLargeIcons = 0,  // a grid of cells : big icon above, name below
    IGFD_DisplayMode_LargeIcons,           // same grid, smaller
    IGFD_DisplayMode_MediumIcons,          // same grid, smaller
    IGFD_DisplayMode_SmallIcons,           // same grid, the smallest
    IGFD_DisplayMode_List,                 // small icon + name, in columns
    IGFD_DisplayMode_Tiles,                // icon left, name / type / size stacked right
    IGFD_DisplayMode_Content,              // full width rows : icon left, name and metadata right
    IGFD_DisplayMode_Thumbnails,           // the columns table with taller rows and an image left of the name
    IGFD_DisplayMode_Details,              // the columns table (default)
    IGFD_DisplayMode_Count
};

///////////////////////////////////////////////////////////
/////////////// STRUCTS ///////////////////////////////////
///////////////////////////////////////////////////////////

// stdint is used for cpp and c apî (cstdint is only for cpp)
#include <stdint.h>

#ifdef __cplusplus

#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif  // IMGUI_DEFINE_MATH_OPERATORS

#ifdef IMGUI_INCLUDE
#include IMGUI_INCLUDE
#else  // IMGUI_INCLUDE
#include <imgui.h>
#endif  // IMGUI_INCLUDE

#include <set>
#include <map>
#include <list>
#include <regex>
#include <array>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <cfloat>
#include <memory>
#include <string>
#include <vector>
#include <utility>
#include <fstream>
#include <functional>
#include <unordered_map>

#ifndef defaultSortField
#define defaultSortField FIELD_FILENAME
#endif  // defaultSortField

#ifndef defaultSortOrderFilename
#define defaultSortOrderFilename true
#endif  // defaultSortOrderFilename
#ifndef defaultSortOrderType
#define defaultSortOrderType true
#endif  // defaultSortOrderType
#ifndef defaultSortOrderSize
#define defaultSortOrderSize true
#endif  // defaultSortOrderSize
#ifndef defaultSortOrderDate
#define defaultSortOrderDate true
#endif  // defaultSortOrderDate
#ifndef defaultSortOrderThumbnails
#define defaultSortOrderThumbnails true
#endif  // defaultSortOrderThumbnails

#ifndef MAX_FILE_DIALOG_NAME_BUFFER
#define MAX_FILE_DIALOG_NAME_BUFFER 1024
#endif  // MAX_FILE_DIALOG_NAME_BUFFER

#ifndef MAX_PATH_BUFFER_SIZE
#define MAX_PATH_BUFFER_SIZE 1024
#endif  // MAX_PATH_BUFFER_SIZE

#ifndef EXT_MAX_LEVEL
#define EXT_MAX_LEVEL 10U
#endif  // EXT_MAX_LEVEL

#ifdef USE_THUMBNAILS
#ifndef thumbnailsDecodeSize
#define thumbnailsDecodeSize 256  // the longest side of a decoded thumbnail in px, the views scale it down
#endif  // thumbnailsDecodeSize
#ifndef thumbnailsMinDisplaySize
#define thumbnailsMinDisplaySize 32  // below this icon size in px, the views show the entry icon instead of the image content
#endif  // thumbnailsMinDisplaySize
struct IGFD_Thumbnail_Info {
    int isReadyToDisplay       = 0;   // the texture is created, the image can be drawn
    int isLoadingOrLoaded      = 0;   // the image was asked (decoding, waiting for the gpu zone, or displayed)
    int textureWidth           = 0;   // width of the texture
    int textureHeight          = 0;   // height of the texture
    ImTextureID textureID      = {};  // the texture given by the IGpuProvider
    unsigned int lastSeenFrame = 0;   // internal : the last frame the entry was visible (texture eviction)
    unsigned int requestToken  = 0;   // internal : the token of the pending decode, a result with another token is stale
};
#endif  // USE_THUMBNAILS

namespace IGFD {

template <typename TElement>
class SearchableVector {
private:
    std::unordered_map<TElement, size_t> m_dico;
    std::vector<TElement> m_array;

public:
    void clear() {
        m_dico.clear();
        m_array.clear();
    }
    bool empty() const {
        return m_array.empty();
    }
    size_t size() const {
        return m_array.size();
    }
    TElement& operator[](const size_t& aIdx) {
        return m_array[aIdx];
    }
    TElement& at(const size_t& aIdx) {
        return m_array.at(aIdx);
    }
    typename std::vector<TElement>::iterator begin() {
        return m_array.begin();
    }
    typename std::vector<TElement>::const_iterator begin() const {
        return m_array.begin();
    }
    typename std::vector<TElement>::iterator end() {
        return m_array.end();
    }
    typename std::vector<TElement>::const_iterator end() const {
        return m_array.end();
    }

    bool tryAdd(TElement aKey) {
        if (!exist(aKey)) {
            m_dico[aKey] = m_array.size();
            m_array.push_back(aKey);
            return true;
        }
        return false;
    }

    bool trySetExisting(TElement aKey) {
        if (exist(aKey)) {
            auto row     = m_dico.at(aKey);
            m_array[row] = aKey;
            return true;
        }
        return false;
    }

    bool exist(const std::string& aKey) const {
        return (m_dico.find(aKey) != m_dico.end());
    }
};

class IGFD_API FileInfos;
class IGFD_API FileDialogInternal;

class IGFD_API Utils {
    friend class TestUtils;

public:
    struct PathStruct {
        std::string path;
        std::string name;
        std::string ext;
        bool isOk = false;
    };

public:
    static bool ImSplitter(bool aSplitVertically, float aThickness, float* apSize1, float* apSize2, float aMinSize1, float aMinSize2, float aSplitterLongAxisSize = -1.0f);
    static bool ReplaceString(std::string& aoStr, const std::string& aOldStr, const std::string& aNewStr, const size_t& aMaxRecursion = 10U);
    static void AppendToBuffer(char* aBuffer, size_t aBufferLen, const std::string& aStr);
    static void ResetBuffer(char* aBuffer);
    static void SetBuffer(char* aBuffer, size_t aBufferLen, const std::string& aStr);
    static std::string UTF8Encode(const std::wstring& aWstr);
    static std::wstring UTF8Decode(const std::string& aStr);
    static std::vector<std::string> SplitStringToVector(const std::string& aText, const std::string& aDelimiterPattern, const bool aPushEmpty);
    static std::vector<std::string> SplitStringToVector(const std::string& aText, const char& aDelimiter, const bool aPushEmpty);
    static std::string LowerCaseString(const std::string& aString);  // turn all text in lower case for search facilitie
    static size_t GetCharCountInString(const std::string& aString, const char& aChar);
    static size_t GetLastCharPosWithMinCharCount(const std::string& aString, const char& aChar, const size_t& aMinCharCount);
    static std::string GetPathSeparator();                                                                              // return the slash for any OS ( \\ win, / unix)
    static std::string RoundNumber(double aValue, int aDecimals);                                                               // custom rounding number
    static std::pair<std::string, std::string> FormatFileSize(size_t aByteSize);                                        // format file size field. return pair(number, unit)
    static bool NaturalCompare(const std::string& aA, const std::string& aB, bool aInsensitiveCase, bool aDescending);  // natural sorting : complete numbers, 1.9 < 1.10

private:
    static bool m_extractNumFromStringAtPos(const std::string& aStr, size_t& aoPos, std::string& aoDigits);  // the run of digits at aoPos, without its leading zeros
};

class IGFD_API FileStyle {
public:
    typedef std::function<bool(const FileInfos&, FileStyle&)> FileStyleFunctor;

public:
    ImVec4 color = ImVec4(0, 0, 0, 0);
    std::string icon;
    ImFont* font              = nullptr;
    IGFD_FileStyleFlags flags = 0;

public:
    FileStyle();
    FileStyle(const FileStyle& aStyle);
    FileStyle(const ImVec4& aColor, const std::string& aIcon = "", ImFont* apFont = nullptr);
};

class IGFD_API SearchManager {
public:
    std::string searchTag;
    char searchBuffer[MAX_FILE_DIALOG_NAME_BUFFER] = "";
    bool searchInputIsActive                       = false;

public:
    void clear();                                                 // clear datas
    void drawSearchBar(FileDialogInternal& aoFileDialogInternal);  // draw the search bar
};

class IGFD_API FilterInfos {
private:
    // just for return a default const std::string& in getFirstFilter.
    // cannot be const, because FilterInfos must be affected to an another FilterInfos
    // must stay empty all time
    std::string m_emptyString;

public:
    std::string title;                                // displayed filter.can be different than rela filter
    SearchableVector<std::string> filters;            // filters
    SearchableVector<std::string> filtersOptimized;  // optimized filters for case insensitive search
    std::vector<std::regex> filtersRegex;            // collection of regex filter type
    size_t countDots = 0U;                           // the max count dot the max per filter of all filters

public:
    void clear();                                                                        // clear the datas
    bool empty() const;                                                                  // is filter empty
    const std::string& getFirstFilter() const;                                           // get the first filter
    bool regexExist(const std::string& aFilter) const;                                   // is regex filter exist
    bool exist(const FileInfos& aFileInfos, bool aIsCaseInsensitive) const;              // is filter exist
    void setCollectionTitle(const std::string& aTitle);                                  // set the collection title
    void addFilter(const std::string& aFilter, const bool aIsRegex);                    // add a filter
    void addCollectionFilter(const std::string& aFilter, const bool aIsRegex);          // add a filter in collection
    static std::string TransformAsteriskBasedFilterToRegex(const std::string& aFilter);  // will transform a filter who contain * to a regex
};

class IGFD_API FilterManager {
    friend class TestFilterManager;
private:
    // a style given by setFileStyle, its criteria regex compiled once
    struct FileStyleEntry {
        IGFD_FileStyleFlags flags = 0;
        std::string criteria;
        bool isRegex      = false;  // a criteria between (( and ))
        bool isRegexValid = false;  // false for a broken regex : it styles nothing
        std::regex regex;
        std::shared_ptr<FileStyle> stylePtr;
    };

private:
    std::vector<FilterInfos> m_parsedFilters;
    std::vector<FileStyleEntry> m_filesStyle;                       // the registration order is the priority : the first matching style wins
    std::vector<FileStyle::FileStyleFunctor> m_filesStyleFunctors;  // file style via lambda function, they win over m_filesStyle
    FilterInfos m_selectedFilter;

public:
    std::string dialogFilters;
    std::string dialogDefaultExt;

public:
    const FilterInfos& getSelectedFilter() const;
    void parseFilters(const char* aFilters);                                                               // Parse filter syntax, detect and parse filter collection
    void setSelectedFilterWithExt(const std::string& aFilter);                                             // Select filter
    void setSelectedFilterCoveringFile(const std::string& aFileNameExt, bool aIsCaseInsensitive);          // Select the first filter that would display this file
    bool setSelectedFilterAt(int32_t aFilterIdx);                                                          // Select the filter combo item at this index, false if out of range
    bool fillFileStyle(std::shared_ptr<FileInfos> apFileInfos) const;                                       // fill with the good style
    void setFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const FileStyle& aInfos);  // Set FileStyle
    void setFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const ImVec4& aColor, const std::string& aIcon,
                      ImFont* apFont);                         // link file style to Color and Icon and Font
    void setFileStyle(FileStyle::FileStyleFunctor aFunctor);  // lambda functor for set file style.
    bool getFileStyle(const IGFD_FileStyleFlags& aFlags, const std::string& aCriteria, ImVec4* aoColor, std::string* aoIcon,
                      ImFont** aoFont);  // Get Color and Icon for Filter
    void clearFilesStyle();                // clear m_filesStyle
    bool isCoveredByFilters(const FileInfos& aFileInfos,
                            bool aIsCaseInsensitive) const;            // check if current file extention (aExt) is covered by current filter, or by regex (aNameExt)
    float getFilterComboBoxWidth() const;                              // will return the current combo box widget width
    bool drawFilterComboBox(FileDialogInternal& aoFileDialogInternal);  // draw the filter combobox 	// get the current selected filter
    std::string replaceExtentionWithCurrentFilterIfNeeded(const std::string& aFileName,
                                                          IGFD_ResultMode aFlag) const;  // replace the extention of the current file by the selected filter
    void setDefaultFilterIfNotDefined();                                                 // define the first filter if no filter is selected

private:
    void m_setFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const std::shared_ptr<FileStyle>& apStyle);
    static bool m_isCriteriaMatching(const FileStyleEntry& aEntry, const std::string& aText);
    static bool m_isFileStyleMatching(const FileStyleEntry& aEntry, const FileInfos& aFileInfos);
};

class IGFD_API FileType {
public:
    enum class ContentType {
        // The ordering will be used during sort.
        Invalid       = -1,
        Directory     = 0,
        File          = 1,
        LinkToUnknown = 2,  // link to something that is not a regular file or directory.
    };

private:
    ContentType m_content = ContentType::Invalid;
    bool m_symlink        = false;

public:
    FileType();
    FileType(const ContentType& aContentType, const bool aIsSymlink);

    void setContent(const ContentType& aContentType);
    void setSymLink(const bool aIsSymlink);

    bool isValid() const;
    bool isDir() const;
    bool isFile() const;
    bool isLinkToUnknown() const;
    bool isSymLink() const;

    // Comparisons only care about the content type, ignoring whether it's a symlink or not.
    bool operator==(const FileType& rhs) const;
    bool operator!=(const FileType& rhs) const;
    bool operator<(const FileType& rhs) const;
    bool operator>(const FileType& aRhs) const;
};

class IGFD_API FileInfos {
public:
    static std::shared_ptr<FileInfos> Create();

public:
    // extention of the file, the array is the levels of ext, by ex : .a.b.c, will be save in {.a.b.c, .b.c, .c}
    // 10 level max are sufficient i guess. the others levels will be checked if countExtDot > 1
    std::array<std::string, EXT_MAX_LEVEL> fileExtLevels;
    std::array<std::string, EXT_MAX_LEVEL> fileExtLevelsOptimized;  // optimized for search => insensitivecase
    // same for file name, can be sued in userFileAttributesFun
    std::array<std::string, EXT_MAX_LEVEL> fileNameLevels;
    std::array<std::string, EXT_MAX_LEVEL> fileNameLevelsOptimized;  // optimized for search => insensitivecase
    size_t countExtDot = 0U;                                          // count dots in file extention. this count will give the levels in fileExtLevels
    FileType fileType;                                                // fileType
    std::string filePath;                                             // path of the file
    std::string fileName;                                             // file name only
    std::string fileNameExt;                                          // filename of the file (file name + extention) (but no path)
    std::string fileNameExtOptimized;                                // optimized for search => insensitivecase
    std::string deviceInfos;                                          // quick infos to display after name for devices
    std::string tooltipMessage;                                       // message to display on the tooltip, is not empty
    int32_t tooltipColumn = -1;                                       // the tooltip will appears only when the mouse is over the tooltipColumn if > -1
    size_t fileSize       = 0U;                                       // for sorting operations
    std::pair<std::string, std::string> formatedFileSize;             // file size formated (10 o, 10 ko, 10 mo, 10 go)
    std::string fileModifDate;                                        // file user defined format of the date (data + time by default)
    std::shared_ptr<FileStyle> fileStyle = nullptr;                   // style of the file
#ifdef USE_THUMBNAILS
    IGFD_Thumbnail_Info thumbnailInfo;  // structre for the display for image file tetxure
#endif                                  // USE_THUMBNAILS

public:
    bool searchForTag(const std::string& aTag) const;  // will search a tag in fileNameExt and fileNameExtOptimized
    bool searchForExt(const std::string& aExt, const bool aIsCaseInsensitive,
                      const size_t& aMaxLevel = EXT_MAX_LEVEL) const;  // will check the fileExtLevels levels for aExt, until aMaxLevel
    bool searchForExts(const std::string& aComaSepExts, const bool aIsCaseInsensitive,
                       const size_t& aMaxLevel = EXT_MAX_LEVEL) const;  // will check the fileExtLevels levels for aExts (ext are coma separated), until aMaxLevel
    bool finalizeFileTypeParsing(const size_t& aMaxDotToExtract);       // finalize the parsing the file (only a file or link to file. no dir)
};

typedef std::pair<std::string, std::string> PathDisplayedName;

class IFileSystem {
public:
    virtual ~IFileSystem() = default;
    // say if a directory can be openened or for any reason locked
    virtual bool isDirectoryCanBeOpened(const std::string& aName) = 0;
    // say if a directory exist
    virtual bool isDirectoryExist(const std::string& aName) = 0;
    // say if a file exist
    virtual bool isFileExist(const std::string& aName) = 0;
    // say if a directory was created, return false if aName is invalid or alreayd exist
    virtual bool createDirectoryIfNotExist(const std::string& aName) = 0;
    // extract the component of a file path name, like path, name, ext
    virtual IGFD::Utils::PathStruct parsePathFileName(const std::string& aPathFileName) = 0;
    // will return a list of files inside a path
    virtual std::vector<IGFD::FileInfos> scanDirectory(const std::string& aPath) = 0;
    // say if the path is well a directory
    virtual bool isDirectory(const std::string& aFilePathName) = 0;
    // return a device list (<path, device name>) on windows, but can be used on other platforms for give to the user a list of devices paths.
    virtual std::vector<IGFD::PathDisplayedName> getDevicesList() = 0;
    // return via argument the date and the size of a file (for solve issue regarding apis and widechars)
    virtual void getFileDateAndSize(const std::string& aFilePathName, const IGFD::FileType& aFileType, std::string& aoDate, size_t& aoSize) = 0;
    // read the whole file content in aoBytes (cleared first) ; false when unreadable or not supported (the default).
    // the thumbnails read the images through it, from their own thread : an implementation must be thread safe
    virtual bool readFileBytes(const std::string& aPathFileName, std::vector<uint8_t>& aoBytes) {
        (void)aPathFileName;
        aoBytes.clear();
        return false;
    }
};

class IGFD_API FileManager {
    friend class TestFileManager;
public:                            // types
    enum class SortingFieldEnum {  // sorting for filetering of the file lsit
        FIELD_NONE = 0,            // no sorting reference, result indetermined haha..
        FIELD_FILENAME,            // sorted by filename
        FIELD_TYPE,                // sorted by filetype
        FIELD_SIZE,                // sorted by filesize (formated file size)
        FIELD_DATE,                // sorted by filedate
        FIELD_THUMBNAILS,          // sorted by thumbnails (comparaison by width then by height)
    };

private:
    std::string m_currentPath;                                    // current path (to be decomposed in m_currentPathDecomposition
    std::vector<std::string> m_currentPathDecomposition;          // part words
    std::vector<std::shared_ptr<FileInfos> > m_fileList;          // base container
    std::vector<std::shared_ptr<FileInfos> > m_filteredFileList;  // filtered container (search, sorting, etc..)
    std::vector<std::shared_ptr<FileInfos> > m_pathList;          // base container for path selection
    std::vector<std::shared_ptr<FileInfos> > m_filteredPathList;  // filtered container for path selection (search, sorting, etc..)
    std::vector<std::string>::iterator m_popupComposedPath;       // iterator on m_currentPathDecomposition for Current Path popup
    std::string m_lastSelectedFileName;                           // for shift multi selection
    std::set<std::string> m_selectedFileNames;                    // the user selection of FilePathNames
    bool m_createDirectoryMode = false;                           // for create directory widget
    std::string m_fileSystemName;
    std::unique_ptr<IFileSystem> mp_fileSystem = nullptr;

public:
    bool inputPathActivated                               = false;  // show input for path edition
    bool devicesClicked                                   = false;  // event when a drive button is clicked
    bool pathClicked                                      = false;  // event when a path button was clicked
    char inputPathBuffer[MAX_PATH_BUFFER_SIZE]            = "";     // input path buffer for imgui widget input text (displayed in palce of composer)
    char variadicBuffer[MAX_FILE_DIALOG_NAME_BUFFER]      = "";     // called by m_SelectableItem
    char fileNameBuffer[MAX_FILE_DIALOG_NAME_BUFFER]      = "";     // file name buffer in footer for imgui widget input text
    char directoryNameBuffer[MAX_FILE_DIALOG_NAME_BUFFER] = "";     // directory name buffer (when in directory mode)
    std::string headerFileName;                                     // detail view name of column file
    std::string headerFileType;                                     // detail view name of column type
    std::string headerFileSize;                                     // detail view name of column size
    std::string headerFileDate;                                     // detail view name of column date + time
#ifdef USE_THUMBNAILS
    std::string headerFileThumbnails;  // detail view name of column thumbnails
    bool sortingDirection[5] = {       // true => Ascending, false => Descending
        defaultSortOrderFilename, defaultSortOrderType, defaultSortOrderSize, defaultSortOrderDate, defaultSortOrderThumbnails};
#else
    bool sortingDirection[4] = {  // true => Ascending, false => Descending
        defaultSortOrderFilename, defaultSortOrderType, defaultSortOrderSize, defaultSortOrderDate};
#endif
    SortingFieldEnum sortingField = SortingFieldEnum::FIELD_FILENAME;  // detail view sorting column
    bool showDevices              = false;                             // devices are shown (only on os windows)

    std::string dialogPath;                  // base path set by user when OpenDialog was called
    std::string dialogDefaultFileName;       // base default file path name set by user when OpenDialog was called
    bool dialogDirectoryMode       = false;  // is directory mode (defiend like : dialogDirectoryMode = (filters.empty()))

    std::string fsRoot;

private:
    void m_completeFileInfos(const std::shared_ptr<FileInfos>& apInfos);                    // set time and date infos of a file (detail view mode)
    void m_removeFileNameInSelection(const std::string& aFileName);                               // selection : remove a file name
    void m_addFileNameInSelection(const std::string& aFileName, bool aSetLastSelectionFileName);  // selection : add a file name
    static void m_appendPathSegment(std::string& aoPath, const std::string& aSegment);            // the separator only when aoPath does not end with one (a root)
    void m_addFile(const FileDialogInternal& aFileDialogInternal, const std::string& aPath, const std::string& aFileName,
                   const FileType& aFileType);  // add file called by scandir
    void m_addPath(const FileDialogInternal& aFileDialogInternal, const std::string& aPath, const std::string& aFileName,
                   const FileType& aFileType);  // add file called by scandir
    void m_scanDirForPathSelection(const FileDialogInternal& aFileDialogInternal,
                                   const std::string& aPath);  // scan the directory for retrieve the path list
    void m_openPathPopup(const FileDialogInternal& aFileDialogInternal,
                         std::vector<std::string>::iterator aPathIter);   // open the popup list of paths
    void m_setCurrentPath(std::vector<std::string>::iterator aPathIter);  // set the current path, update the path bar
    void m_applyFilteringOnFileList(const FileDialogInternal& aFileDialogInternal, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosList, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosFilteredList);
    static bool m_sortStrings(const FileDialogInternal& aFileDialogInternal,             //
                              const bool aInsensitiveCase, const bool aDescendingOrder,  //
                              const std::string& aA, const std::string& aB);
    void m_sortFields(const FileDialogInternal& aFileDialogInternal, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosList,
                      std::vector<std::shared_ptr<FileInfos> >& aoFileInfosFilteredList);  // will sort a column
    bool m_completeFileInfosWithUserFileAttirbutes(const FileDialogInternal& aFileDialogInternal, const std::shared_ptr<FileInfos>& apInfos);

public:
    FileManager();
    bool isComposerEmpty() const;
    size_t getComposerSize() const;
    bool isFileListEmpty() const;
    bool isPathListEmpty() const;
    bool isFilteredListEmpty() const;
    bool isPathFilteredListEmpty() const;
    size_t getFullFileListSize() const;
    std::shared_ptr<FileInfos> getFullFileAt(size_t aIdx);
    size_t getFilteredListSize() const;
    size_t getPathFilteredListSize() const;
    std::shared_ptr<FileInfos> getFilteredFileAt(size_t aIdx);
    std::shared_ptr<FileInfos> getFilteredPathAt(size_t aIdx);
    std::vector<std::string>::iterator getCurrentPopupComposedPath() const;
    bool isFileNameSelected(const std::string& aFileName);
    std::string getBack();
    void clearComposer();
    void clearFileLists();  // clear file list, will destroy thumbnail textures
    void clearPathLists();  // clear path list, will destroy thumbnail textures
    void clearAll();
    void applyFilteringOnFileList(const FileDialogInternal& aFileDialogInternal);
    void sortFields(const FileDialogInternal& aFileDialogInternal);        // will sort a column
    void openCurrentPath(const FileDialogInternal& aFileDialogInternal);   // set the path of the dialog, will launch the scandir for populate the file listview
    bool getDevices();                                                     // list devices
    bool createDir(const std::string& aPath);                              // create a directory on the file system
    std::string composeNewPath(std::vector<std::string>::iterator aIter);  // compose a path from the compose path widget
    bool setPathOnParentDirectoryIfAny();                                  // compose paht on parent directory
    std::string getCurrentPath();                                          // get the current path
    void setCurrentPath(const std::string& aCurrentPath);                  // set the current path
    void setDefaultFileName(const std::string& aFileName);
    bool selectDirectory(const std::shared_ptr<FileInfos>& apInfos);  // enter directory
    void selectAllFileNames(const FileDialogInternal& aFileDialogInternal);  // the displayed entries a mouse can select (the directories only in directory mode, never . nor ..), up to countSelectionMax
    void selectFileName(const std::shared_ptr<FileInfos>& apInfos);            // add a filename in selection
    void selectOrDeselectFileName(const FileDialogInternal& aFileDialogInternal, const std::shared_ptr<FileInfos>& apInfos,  // add/remove a filename in selection
                                  const bool aIsCtrlDown, const bool aIsShiftDown);  // ctrl toggles, shift selects the range from the last selected entry
    void setCurrentDir(const std::string& aPath);                                                                            // define current directory for scan
    void scanDir(const FileDialogInternal& aFileDialogInternal,
                 const std::string& aPath);  // scan the directory for retrieve the file list
    std::string getResultingPath();
    std::string getResultingFileName(FileDialogInternal& aoFileDialogInternal, IGFD_ResultMode aFlag);
    std::string getResultingFilePathName(FileDialogInternal& aoFileDialogInternal, IGFD_ResultMode aFlag);
    std::map<std::string, std::string> getResultingSelection(FileDialogInternal& aoFileDialogInternal, IGFD_ResultMode aFlag);

    void drawDirectoryCreation(const FileDialogInternal& aFileDialogInternal);  // draw directory creation widget
    void drawPathComposer(const FileDialogInternal& aFileDialogInternal);

    IFileSystem* getFileSystemInstance() const {
        return mp_fileSystem.get();
    }
    const std::string& getFileSystemName() const {
        return m_fileSystemName;
    }
};

typedef void* UserDatas;
typedef std::function<void(const char*, UserDatas, bool*)> PaneFun;        // side pane function binding
typedef std::function<bool(FileInfos*, UserDatas)> UserFileAttributesFun;  // custom file Attributes call back, reject file if false

// the zoom ladder of the display modes : the icon modes and the thumbnails table own
// a few zoom steps, the other modes one fixed size. all the (mode, zoom) pairs chain
// into one walk, biggest icons first, walked by ctrl+wheel
class IGFD_API DisplayModeLadder {
public:
    static bool IsTableMode(IGFD_DisplayMode aMode);                               // details and thumbnails draw the columns table
    static bool HasZoom(IGFD_DisplayMode aMode);                                   // the mode owns a zoom ladder
    static uint32_t ZoomCount(IGFD_DisplayMode aMode);                             // its zoom steps, 1 for a fixed mode
    static uint32_t DefaultZoom();                                                 // the middle step
    static int32_t IconSize(IGFD_DisplayMode aMode, uint32_t aZoom);               // the icon size in px at a zoom step
    static int32_t StepCount();                                                    // the steps of the whole walk
    static int32_t StepOf(IGFD_DisplayMode aMode, uint32_t aZoom);                 // the step of a (mode, zoom) pair
    static void FromStep(int32_t aStep, IGFD_DisplayMode& aoMode, uint32_t& aoZoom);  // the (mode, zoom) pair of a step, clamped
};

struct IGFD_API FileDialogConfig {
    std::string path;                                        // path
    std::string fileName;                                    // defaut file name
    std::string filePathName;                                // if not empty, the filename and the path will be obtained from filePathName
    int32_t countSelectionMax  = 1;                          // count selection max, 0 for infinite
    int32_t defaultFilterIdx   = -1;                         // index of the filter combo item to preselect, -1 for none (wins over filePathName)
    IGFD_DisplayMode displayMode = IGFD_DisplayMode_Details;  // the display mode at opening
    UserDatas userDatas        = nullptr;                    // user datas (can be retrieved in pane)
    ImGuiFileDialogFlags flags = ImGuiFileDialogFlags_None;  // ImGuiFileDialogFlags
    PaneFun sidePane;                                        // side pane callback
    float sidePaneWidth = 250.0f;                            // side pane width
    UserFileAttributesFun userFileAttributes;                // user file Attibutes callback
};

#ifdef IGFD_USE_GPU_TEXTURES
// the pixels of a texture to create : rgba8, rows from top to bottom, width * height * 4 bytes
struct GpuTextureDatas {
    const uint8_t* pixels = nullptr;
    int32_t width         = 0;
    int32_t height        = 0;
};

// the gpu side of the dialog, implemented by the app for its backend (opengl, vulkan, directx, metal...)
// chosen at compile time like the IFileSystem : CUSTOM_GPU_PROVIDER_INCLUDE gives the file defining GPU_PROVIDER_OVERRIDE
// called only from manageGPUTextures(), so in the gpu zone of the app
class IGpuProvider {
public:
    virtual ~IGpuProvider() = default;
    virtual bool createTexture(const GpuTextureDatas& aDatas, ImTextureID& aoTextureId) = 0;  // false = no texture, the entry stays without image
    virtual void destroyTexture(ImTextureID aTextureId)                                  = 0;
};

// the textures waiting for the gpu zone : the cpu zone queues, manageGPUTextures() creates and destroys
class IGFD_API GpuTextureQueue {
public:
    // a texture to create : its id is given to onCreated, which returns false when the texture is not wanted anymore
    struct TextureToCreate {
        const void* owner = nullptr;  // the key of dropOwner
        std::vector<uint8_t> pixels;  // rgba8
        int32_t width  = 0;
        int32_t height = 0;
        std::function<bool(ImTextureID)> onCreated;
    };

private:
    std::unique_ptr<IGpuProvider> mp_gpuProvider = nullptr;  // GPU_PROVIDER_OVERRIDE, none without CUSTOM_GPU_PROVIDER_INCLUDE
    std::list<TextureToCreate> m_texturesToCreate;
    std::list<ImTextureID> m_texturesToDestroy;
    std::mutex m_texturesMutex;
    bool m_missingProviderTold = false;

public:
    GpuTextureQueue();
    IGpuProvider* getGpuProviderInstance() const;
    void addTextureToCreate(TextureToCreate&& aoTexture);
    void dropOwner(const void* aOwner);  // the textures of aOwner not created yet never reach the gpu
    void addTextureToDestroy(ImTextureID aTextureId);
    void manageGPUTextures();  // gpu zone : creates and destroys the queued textures
};
#endif  // IGFD_USE_GPU_TEXTURES

#ifdef USE_SYSTEM_ICONS
// what a system icon provider is asked for
struct SystemIconRequest {
    std::string pathFileName;  // the entry, it does not need to exist on disk (unless isSpecific)
    bool isDirectory = false;
    bool isSpecific  = false;  // the icon of this very path, read on the disk (a drive, a special folder), else the icon of its type
    int32_t size     = 0;      // the wanted icon side in px
};

// an icon given by a system icon provider : rgba8, rows from top to bottom
struct SystemIconImage {
    std::vector<uint8_t> pixels;
    int32_t width  = 0;
    int32_t height = 0;
};

// the icons of the system, replacing the font icons in the file views
// chosen at compile time like the IFileSystem : the native provider of the platform (windows for now),
// or CUSTOM_SYSTEM_ICON_PROVIDER_INCLUDE giving the file defining SYSTEM_ICON_PROVIDER_OVERRIDE
class ISystemIconProvider {
public:
    virtual ~ISystemIconProvider() = default;
    virtual bool iconForFile(const SystemIconRequest& aRequest, SystemIconImage& aoImage) = 0;  // false = no icon, the font icon stays
    // the type name shown by the tiles and content views ("PNG image", "File folder"), false = the extension
    virtual bool typeNameForFile(const SystemIconRequest& aRequest, std::string& aoTypeName) {
        (void)aRequest;
        (void)aoTypeName;
        return false;
    }
};

#ifdef _WIN32
// the native provider of windows : the shell icon of the type (the file does not need to exist) and its type name
class IGFD_API SystemIconProviderWin : public ISystemIconProvider {
public:
    // a type without big artwork comes in the big shell lists as its small icon in the top left corner of a transparent image :
    // the image is cropped to this small icon (16, 32 or 48 px), so it can be centered
    static void CropSmallArtwork(SystemIconImage& aoImage);

public:
    bool iconForFile(const SystemIconRequest& aRequest, SystemIconImage& aoImage) override;
    bool typeNameForFile(const SystemIconRequest& aRequest, std::string& aoTypeName) override;
};
#endif  // _WIN32

// the native provider of linux : the freedesktop icon themes (png and svg icons) and the shared mime database
// (an extension gives its mime type, the mime type its icon names and its type name)
// it only reads files : it is compiled on every platform (its tests run everywhere), and is the default provider on linux
class IGFD_API SystemIconProviderLinux : public ISystemIconProvider {
public:
    // where the provider looks : the XDG directories, read from the process environment by default
    struct Environment {
        std::string home;                   // $HOME
        std::string dataHome;               // $XDG_DATA_HOME, else ~/.local/share
        std::vector<std::string> dataDirs;  // $XDG_DATA_DIRS, else /usr/local/share and /usr/share
        std::string configHome;             // $XDG_CONFIG_HOME, else ~/.config
    };
    static Environment GetProcessEnvironment();

private:
    // a directory of a theme (index.theme) : the icons of one size, or scalable ones
    struct ThemeDirectory {
        std::string path;  // relative to the theme : "16x16/mimetypes", "scalable/places"...
        int32_t size      = 0;
        int32_t minSize   = 0;
        int32_t maxSize   = 0;
        int32_t threshold = 2;
        bool isScalable   = false;
        bool isThreshold  = false;
    };
    struct Theme {
        std::string name;
        std::vector<std::string> folders;  // the existing <base>/<name> folders, the first ones first
        std::vector<ThemeDirectory> directories;
        std::vector<std::string> inherits;
    };

private:
    Environment m_environment;
    bool m_isLoaded = false;
    std::map<std::string, std::string> m_globs;          // a lowercase extension ("png", "tar.gz") -> its mime type
    std::map<std::string, std::string> m_mimeIcons;      // a mime type -> its own icon name (mime/icons)
    std::map<std::string, std::string> m_genericIcons;   // a mime type -> its generic icon name (mime/generic-icons)
    std::vector<Theme> m_themes;                         // the session theme, the ones it inherits, the usual ones, hicolor
    std::map<std::string, std::string> m_specialFolders;  // the path of a special folder (desktop, downloads...) -> its icon name

public:
    SystemIconProviderLinux();
    void setEnvironment(const Environment& aEnvironment);  // the next lookup reads this one (the tests give a fake tree)
    bool iconForFile(const SystemIconRequest& aRequest, SystemIconImage& aoImage) override;
    bool typeNameForFile(const SystemIconRequest& aRequest, std::string& aoTypeName) override;

private:
    void m_load();  // once : the mime database, the theme chain, the special folders
    void m_loadMimeDatabase();
    void m_loadThemes();
    void m_loadTheme(const std::string& aName);  // with the themes it inherits, once each
    void m_loadSpecialFolders();
    std::vector<std::string> m_getDataDirs() const;  // the data home first, then the data dirs
    std::string m_getMimeType(const std::string& aPathFileName, bool aIsDirectory) const;  // empty when unknown
    std::vector<std::string> m_getIconNames(const SystemIconRequest& aRequest) const;    // the names to look for, the best first
    static int32_t m_getSizeDistance(const ThemeDirectory& aDirectory, int32_t aSize);
    bool m_findIconFile(const std::string& aIconName, int32_t aSize, std::string& aoPathFileName) const;
};

// the system icons of a dialog : one texture per (type, size bucket), kept until the dialog is closed
// a type is the extension, or a folder, a link, a file without extension
class IGFD_API SystemIconCache {
public:
    static int32_t SizeBucket(int32_t aSize);                // the icon side asked to the provider : the smallest bucket holding aSize
    static std::string TypeKey(const FileInfos& aInfos);     // the type of an entry, its icon is shared by all the entries of this type

public:
    struct SystemIcon {
        ImTextureID textureId = {};
        int32_t width         = 0;
        int32_t height        = 0;
        bool isReady          = false;  // the texture is created
    };

private:
    struct TypeName {
        std::string name;
        bool isFound = false;
    };

private:
    std::unique_ptr<ISystemIconProvider> mp_systemIconProvider = nullptr;  // SYSTEM_ICON_PROVIDER_OVERRIDE, none on a platform without provider
    std::map<std::string, std::shared_ptr<SystemIcon> > m_icons;           // key : type (or path) + size bucket
    std::map<std::string, TypeName> m_typeNames;                           // key : type

public:
    SystemIconCache();
    ISystemIconProvider* getSystemIconProviderInstance() const;
    const SystemIcon* getIcon(const FileInfos& aInfos, int32_t aSize, GpuTextureQueue& aoGpuTextures);  // the icon of the type of an entry (a drive has its own), nullptr = no icon (yet)
    const SystemIcon* getPathIcon(const std::string& aPath, int32_t aSize, GpuTextureQueue& aoGpuTextures);  // the icon of this very folder (places, devices), nullptr = no icon (yet)
    bool getTypeName(const FileInfos& aInfos, std::string& aoTypeName);
    void clear(GpuTextureQueue& aoGpuTextures);  // every texture is destroyed

private:
    const SystemIcon* m_getIcon(const std::string& aKey, const SystemIconRequest& aRequest, GpuTextureQueue& aoGpuTextures);
};
#endif  // USE_SYSTEM_ICONS

class IGFD_API FileDialogInternal {
public:
    FileManager fileManager;      // the file manager
    FilterManager filterManager;  // the filter manager
    SearchManager searchManager;  // the search manager
#ifdef IGFD_USE_GPU_TEXTURES
    GpuTextureQueue gpuTextures;  // the textures waiting for the gpu zone
#endif  // IGFD_USE_GPU_TEXTURES
#ifdef USE_SYSTEM_ICONS
    SystemIconCache systemIcons;  // the system icons of the entries
#endif  // USE_SYSTEM_ICONS

public:
    std::string name;                          // the internal dialog name (title + ##word)
    bool showDialog           = false;         // the dialog is shown
    ImVec2 dialogCenterPos    = ImVec2(0, 0);  // center pos for display the confirm overwrite dialog
    int lastImGuiFrameCount   = 0;             // to be sure than only one dialog displayed per frame
    float footerHeight        = 0.0f;          // footer height
    bool canWeContinue        = true;          // events
    bool okResultToConfirm    = false;         // to confim if ok for OverWrite
    bool isOk                 = false;         // is dialog ok button click
    bool fileInputIsActive    = false;         // when input text for file or directory is active
    bool fileListViewIsActive = false;         // when list view is active
    std::string dialogKey;                        // the dialog key
    std::string dialogTitle;                      // the dialog title
    bool needToExitDialog  = false;            // we need to exit the dialog
    bool useCustomLocale = false;            // custom user locale
    int localeCategory     = LC_ALL;           // locale category to use
    std::string localeBegin;                   // the locale who will be applied at start of the display dialog
    std::string localeEnd;                     // the locale who will be applaied at end of the display dialog
    IGFD_DisplayMode displayMode = IGFD_DisplayMode_Details;  // the current display mode
    uint32_t displayZoom         = 1U;                        // the current zoom step of the display mode

private:
    FileDialogConfig m_dialogConfig;

public:
    void newFrame();           // new frame, so maybe neded to do somethings, like reset events
    void endFrame();           // end frame, so maybe neded to do somethings fater all
    void resetForNewDialog();  // reset what is needed to reset for the openging of a new dialog

    void configureDialog(                  // open simple dialog
        const std::string& aKey,           // key dialog
        const std::string& aTitle,         // title
        const char* aFilters,              // filters, if null, will display only directories
        const FileDialogConfig& aConfig);  // FileDialogConfig
    const FileDialogConfig& getDialogConfig() const;
    FileDialogConfig& getDialogConfigRef();
    void setDisplayMode(IGFD_DisplayMode aMode, uint32_t aZoom);  // a mode or a zoom out of range is clamped
    void stepDisplayMode(int32_t aStepDelta);                     // walks the zoom ladder, stops at both ends (ctrl+wheel)
};

class IGFD_API ThumbnailFeature {
    friend class TestThumbnails;

protected:
    ThumbnailFeature();
    ~ThumbnailFeature();

    void m_newThumbnailFrame(FileDialogInternal& aoFileDialogInternal);
    void m_endThumbnailFrame(FileDialogInternal& aoFileDialogInternal);
    void m_quitThumbnailFrame(FileDialogInternal& aoFileDialogInternal);

#ifdef USE_THUMBNAILS
private:
    // a decode asked by the ui thread : the decode thread reads the path, never the FileInfos
    struct ThumbnailRequest {
        std::shared_ptr<FileInfos> target;
        std::string filePathName;
        uint32_t token = 0U;
    };
    // a decoded image handed back to the ui thread, which alone writes the FileInfos
    struct ThumbnailResult {
        std::shared_ptr<FileInfos> target;
        uint32_t token = 0U;
        std::vector<uint8_t> pixels;  // rgba8, empty when the decode failed
        int32_t width  = 0;
        int32_t height = 0;
    };

private:
    std::atomic<bool> m_stopRequested{false};
    bool m_threaded                                           = true;
    IFileSystem* m_fileSystemPtr                              = nullptr;  // observing : the file system of the dialog, it outlives the thread
    GpuTextureQueue* m_gpuTexturesPtr                         = nullptr;  // observing : the gpu queue of the dialog
    uint32_t m_frameIndex                                     = 0U;
    uint32_t m_nextToken                                      = 0U;
    uint32_t m_countRequested                                 = 0U;
    uint32_t m_countDone                                      = 0U;
    std::shared_ptr<std::thread> mp_thumbnailGenerationThread = nullptr;
    std::list<ThumbnailRequest> m_requests;  // ui -> decode thread
    std::mutex m_requestsMutex;
    std::condition_variable m_requestsCv;
    std::list<ThumbnailResult> m_results;  // decode thread -> ui
    std::mutex m_resultsMutex;
    std::list<std::shared_ptr<FileInfos> > m_liveThumbnails;  // the entries asked or holding a texture (ui thread only)

private:
    void m_variadicProgressBar(float aFraction, const ImVec2& aSizeArg, const char* aFmt, ...);
    static bool m_decodeThumbnail(IFileSystem* apFileSystem, const std::string& aPathFileName, ThumbnailResult& aoResult);  // read + decode + resize
    void m_applyThumbnailResult(ThumbnailResult& aoResult);  // ui thread : the image goes to the gpu queue
    void m_applyThumbnailResults();                          // ui thread : every result handed back by the decode thread
    void m_releaseThumbnail(const std::shared_ptr<FileInfos>& apFileInfos);  // ui thread : texture destroyed, pending work dropped
    void m_evictUnseenThumbnails(bool aEvictAll);            // ui thread : the entries not visible lately lose their texture

protected:
    // will be call in cpu zone (imgui computations, will call a texture file retrieval thread)
    void m_startThumbnailFileDatasExtraction();                                // start the thread who will decode the image files
    bool m_stopThumbnailFileDatasExtraction();                                 // stop and join the decode thread
    void m_threadThumbnailFileDatasExtractionFunc(IFileSystem* apFileSystem);  // the decode thread loop
    void m_drawThumbnailGenerationProgress();                                  // a little progressbar who will display the texture gen status
    void m_touchThumbnail(const std::shared_ptr<FileInfos>& apFileInfos);      // the entry is visible : asks its image once, keeps its texture alive
    static bool m_isThumbnailFile(const FileInfos& aFileInfos);                // an image file the decoder can read

public:
    void setThumbnailsThreaded(bool aThreaded);  // false decodes at the request on the ui thread (deterministic, for the tests)
#endif
};

class IGFD_API PlacesFeature {
protected:
    PlacesFeature();

#ifdef USE_PLACES_FEATURE
private:
    struct PlaceStruct {
        std::string name;  // name of the place
        // todo: the path could be relative, better if the app is moved but place path can be outside of the app
        std::string path;        // absolute path of the place
        bool canBeSaved = true;  // defined by code, can be used for prevent serialization / deserialization
        FileStyle style;
        float thickness = 0.0f;  // when more than 0.0f, is a separator
    };

    struct GroupStruct {
        bool canBeSaved                              = false;  // defined by code, can be used for prevent serialization / deserialization
        size_t displayOrder                          = 0U;     // the display order will be usedf first, then alphanumeric
        bool defaultOpened                           = false;  // the group is opened by default
        bool canBeEdited                             = false;  // will show +/- button for add/remove place in the group
        char editBuffer[MAX_FILE_DIALOG_NAME_BUFFER] = "";     // temp buffer for name edition
        int32_t selectedPlaceForEdition              = -1;
        ImGuiTreeNodeFlags collapsingHeaderFlag      = ImGuiTreeNodeFlags_None;
        ImGuiListClipper clipper;           // the list clipper of the grou
        std::string name;                   // the group name, will be displayed
        std::vector<PlaceStruct> places;    // the places (name + path)
        bool addPlace(                      // add a place by code, a place with the same name and path is updated (no duplicate)
            const std::string& aPlaceName,  // place name
            const std::string& aPlacePath,  // place path
            const bool aCanBeSaved,        // prevent serialization
            const FileStyle& aStyle = {});  // style
        void addPlaceSeparator(const float& aThickness = 1.0f);
        bool removePlace(                    // remove a place by code, return true if succeed
            const std::string& aPlaceName);  // place name to remove
        bool renamePlace(                    // rename a place, false when the name is empty or worn by another place of the same path
            const size_t aPlaceIdx,          // the place index in places
            const std::string& aNewName);    // the new name
    };

private:
    std::unordered_map<std::string, std::shared_ptr<GroupStruct> > m_groups;

protected:
    std::vector<std::weak_ptr<GroupStruct> > m_orderedGroups;  // by display order, the registration order for equal orders

protected:
    float m_placesPaneWidth = 200.0f;
    bool m_placesPaneShown  = false;

protected:
    void m_initPlaces(FileDialogInternal& aoFileDialogInternal);
    void m_drawPlacesButton();                                                            // draw place button
    bool m_drawPlacesPane(FileDialogInternal& aoFileDialogInternal, const ImVec2& aSize);  // draw place Pane

public:
    std::string serializePlaces(                                    // serialize place : return place buffer to save in a file
        const bool aForceSerialisationForAll = true);              // for avoid serialization of places with flag 'canBeSaved to false'
    void deserializePlaces(                                         // deserialize place : load place buffer to load in the dialog (saved from
        const std::string& aPlaces);                                // previous use with serializePlaces()) place buffer to load
    bool addPlacesGroup(                                            // add a group, or update an existing one (its places are kept)
        const std::string& aGroupName,                              // the group name
        const size_t& aDisplayOrder,                                // the display roder of the group
        const bool aCanBeEdited     = false,                       // let the user add/remove place in the group
        const bool aOpenedByDefault = true);                       // hte group is opened by default
    bool removePlacesGroup(const std::string& aGroupName);          // remove the group
    GroupStruct* getPlacesGroupPtr(const std::string& aGroupName);  // get the group, nullptr if not existing
#endif                                                              // USE_PLACES_FEATURE
};

// file localization by input chat // widget flashing
class IGFD_API KeyExplorerFeature {
protected:
    KeyExplorerFeature();

#ifdef USE_EXPLORATION_BY_KEYS
private:
    bool m_locateFileByInputCharLastFound               = false;
    ImWchar m_locateFileByInputCharLastChar             = 0;
    float m_flashAlpha                                   = 0.0f;  // flash when select by char
    float m_flashAlphaAttenInSecs                        = 1.0f;  // fps display dependant
    int m_locateFileByInputCharInputQueueCharactersSize = 0;
    size_t m_flashedItem                                 = 0;  // flash when select by char
    size_t m_locateFileByInputCharLastFileIdx           = 0;

protected:
    void m_locateByInputKey(FileDialogInternal& aoFileDialogInternal);  // select a file line in listview according to char key
    bool m_locateItemLoop(FileDialogInternal& aoFileDialogInternal,
                           ImWchar aC);  // restrat for start of list view if not found a corresponding file
    void m_exploreWithkeys(FileDialogInternal& aoFileDialogInternal,
                           ImGuiID aListViewID);  // select file/directory line in listview accroding to up/down enter/backspace keys
    void m_startFlashItem(size_t aIdx);           // define than an item must be flashed
    bool m_beginFlashItem(size_t aIdx);           // start the flashing of a line in lsit view
    static void m_endFlashItem();                 // end the fleshing accrdoin to var m_flashAlphaAttenInSecs
    static bool m_flashableSelectable(const char* aLabel, bool aSelected = false, ImGuiSelectableFlags aFlags = 0, bool aFlashing = false,
                                      const ImVec2& aSize = ImVec2(0, 0));  // custom flashing selectable widgets, for flash the selected line in a short time

public:
    void setFlashingAttenuationInSeconds(  // set the flashing time of the line in file list when use exploration keys
        float aAttenValue);                // set the attenuation (from flashed to not flashed) in seconds
#endif                                     // USE_EXPLORATION_BY_KEYS
};

class IGFD_API FileDialog : public PlacesFeature, public KeyExplorerFeature, public ThumbnailFeature {
protected:
    FileDialogInternal m_fileDialogInternal;
    ImGuiListClipper m_fileListClipper;
    ImGuiListClipper m_pathListClipper;
    float m_okCancelButtonWidth = 0.0f;
    ImGuiWindowFlags m_currentDisplayedFlags;

public:
#ifndef NEW_SINGLETON
    // Singleton for easier accces form anywhere but only one dialog at a time
    // apCopy or aForce can be used for share a memory pointer in a new memory space like a dll module
    static FileDialog* Instance(FileDialog* apCopy = nullptr, bool aForce = false) {
        static FileDialog _instance;
        static FileDialog* _instance_copy = nullptr;
        if (apCopy || aForce) {
            _instance_copy = apCopy;
        }
        if (_instance_copy) {
            return _instance_copy;
        }
        return &_instance;
    }
#else   // NEW_SINGLETON
    static std::unique_ptr<FileDialog>& InitSingleton(FileDialog* apCopy = nullptr, bool aForce = false) {
        static auto mp_instance = std::unique_ptr<FileDialog>(new FileDialog());
        static std::unique_ptr<FileDialog> mp_instance_copy;
        if (apCopy != nullptr || aForce) {
            if (apCopy != nullptr) {
                mp_instance_copy = std::unique_ptr<FileDialog>(apCopy);
            } else {
                mp_instance_copy.release();  // frees the internal borrowed pointer without deletion
            }
        }
        if (mp_instance_copy != nullptr) {
            return mp_instance_copy;
        }
        return mp_instance;
    }
    static FileDialog& Ref() { return *InitSingleton().get(); }
    static void UnitSingleton() {
        InitSingleton(nullptr, true); // frees the borrowed pointer in case
        InitSingleton().reset(); // else the reset with destroy the borrowed pointer
    }
#endif  // NEW_SINGLETON

public:
    FileDialog();           // ImGuiFileDialog Constructor. can be used for have many dialog at same time (not possible with singleton)
    virtual ~FileDialog();  // ImGuiFileDialog Destructor

    //  standard dialog
    virtual void openDialog(                    // open simple dialog
        const std::string& aKey,                // key dialog
        const std::string& aTitle,              // title
        const char* aFilters,                   // filters, if null, will display only directories
        const FileDialogConfig& aConfig = {});  // FileDialogConfig

    // Display / Close dialog form
    bool display(                                               // Display the dialog. return true if a result was obtained (Ok or not)
        const std::string& aKey,                                // key dialog to display (if not the same key as defined by OpenDialog => no opening)
        ImGuiWindowFlags aFlags = ImGuiWindowFlags_NoCollapse,  // ImGuiWindowFlags
        ImVec2 aMinSize         = ImVec2(0, 0),                 // mininmal size contraint for the ImGuiWindow
        ImVec2 aMaxSize         = ImVec2(FLT_MAX, FLT_MAX));    // maximal size contraint for the ImGuiWindow

    void close();  // close dialog

    // queries
    bool wasOpenedThisFrame(const std::string& aKey) const;  // say if the dialog key was already opened this frame
    bool wasOpenedThisFrame() const;                         // say if the dialog was already opened this frame
    bool isOpened(const std::string& aKey) const;            // say if the key is opened
    bool isOpened() const;                                   // say if the dialog is opened somewhere
    void setDisplayMode(IGFD_DisplayMode aMode, uint32_t aZoom);  // change the display mode and its zoom step (clamped)
    IGFD_DisplayMode getDisplayMode() const;                      // the current display mode
    uint32_t getDisplayZoom() const;                              // the current zoom step
#ifdef IGFD_USE_GPU_TEXTURES
    void manageGPUTextures();  // must be called in the gpu zone (rendering, possibly a rendering thread) : creates / destroys the textures
#endif  // IGFD_USE_GPU_TEXTURES
    std::string getOpenedKey() const;                        // return the dialog key who is opened, return nothing if not opened

    // get result
    bool isOk() const;                                                                                       // true => Dialog Closed with Ok result / false : Dialog closed with cancel result
    std::map<std::string, std::string> getSelection(IGFD_ResultMode aFlag = IGFD_ResultMode_KeepInputFile);  // Open File behavior : will return selection via a
                                                                                                             // map<FileName, FilePathName>
    std::string getFilePathName(IGFD_ResultMode aFlag = IGFD_ResultMode_AddIfNoFileExt);                     // Save File behavior : will return the current file path name
    std::string getCurrentFileName(IGFD_ResultMode aFlag = IGFD_ResultMode_AddIfNoFileExt);                  // Save File behavior : will return the content file name
    std::string getCurrentPath();                                                                            // will return current file path
    std::string getCurrentFilter();                                                                          // will return current filter
    UserDatas getUserDatas() const;                                                                          // will return user datas send with Open Dialog

    // file style by extentions
    void setFileStyle(                                        // SetExtention datas for have custom display of particular file type
        const IGFD_FileStyleFlags& aFlags,                    // file style
        const char* aCriteria,                                // extention filter to tune
        const FileStyle& aInfos);                             // Filter Extention Struct who contain Color and Icon/Text for the display of the
                                                              // file with extention filter
    void setFileStyle(                                        // SetExtention datas for have custom display of particular file type
        const IGFD_FileStyleFlags& aFlags,                    // file style
        const char* aCriteria,                                // extention filter to tune
        const ImVec4& aColor,                                 // wanted color for the display of the file with extention filter
        const std::string& aIcon = "",                        // wanted text or icon of the file with extention filter
        ImFont* apFont            = nullptr);                             // wanted font
    void setFileStyle(FileStyle::FileStyleFunctor aFunctor);  // set file style via lambda function
    bool getFileStyle(                                        // GetExtention datas. return true is extention exist
        const IGFD_FileStyleFlags& aFlags,                    // file style
        const std::string& aCriteria,                         // extention filter (same as used in SetExtentionInfos)
        ImVec4* aoColor,                                    // color to retrieve
        std::string* aoIcon = nullptr,                      // icon or text to retrieve
        ImFont** aoFont     = nullptr);                         // font to retreive
    void clearFilesStyle();                                   // clear extentions setttings

    void setLocales(                      // set locales to use before and after the dialog display
        const int& aLocaleCategory,       // set local category
        const std::string& aLocaleBegin,  // locale to use at begining of the dialog display
        const std::string& aLocaleEnd);   // locale to use at the end of the dialog display

protected:
    void m_newFrame();   // new frame just at begining of display
    void m_endFrame();   // end frame just at end of display
    void m_quitFrame();  // quit frame when qui quit the dialog

    // others
    bool m_confirmOrOpenOverWriteFileDialogIfNeeded(bool aLastAction, ImGuiWindowFlags aFlags);  // treatment of the result, start the confirm to overwrite dialog
                                                                                                    // if needed (if defined with flag)

    // dialog parts
    virtual void m_drawHeader();   // draw header part of the dialog (place btn, dir creation, path composer, search bar)
    virtual void m_drawContent();  // draw content part of the dialog (place pane, file list, side pane)
    virtual bool m_drawFooter();   // draw footer part of the dialog (file field, fitler combobox, ok/cancel btn's)

    // widgets components
    virtual void m_displayPathPopup(ImVec2 aSize);  // draw path popup when click on a \ or /
    virtual bool m_drawValidationButtons();         // draw validations btns, ok, cancel buttons
    virtual bool m_drawOkButton();                  // draw ok button
    virtual bool m_drawCancelButton();              // draw cancel button
    virtual void m_drawSidePane(float aHeight);     // draw side pane
    virtual bool m_selectable(int aRowIdx, const char* aLabel, bool aSelected, ImGuiSelectableFlags aFlags, const ImVec2& aSizeArg);
    virtual void m_selectableItem(int aRowIdx, std::shared_ptr<FileInfos> apInfos, bool aSelected, const char* aFmt, ...);  // draw a custom selectable behavior item
    virtual void m_drawColumnText(int aColIdx, const char* aFmt, const char* aLabel, bool aSelected, bool aHovered);
    virtual void m_rightAlignText(const char* aText, const char* aMaxWidthText);  // align a text on right
    virtual void m_drawFileListView(ImVec2 aSize);  // draw file list view (default mode)

#ifdef USE_THUMBNAILS
    virtual void m_drawThumbnailsListView(ImVec2 aSize);  // draw file list view with small thumbnails on the same line
    void m_touchThumbnailsAround(int32_t aFirstVisibleIdx, int32_t aLastVisibleIdx, int32_t aMargin);  // the entries just out of the view stay warm
#endif
    virtual void m_drawCellsView(ImVec2 aSize);   // draw the cell modes : icons grids, list, tiles, content
    virtual void m_drawDisplayModeToolBar();      // draw the display mode combo and its zoom slider
    void m_handleItemClick(const std::shared_ptr<FileInfos>& apInfos);              // selection / navigation of a clicked entry
    std::string m_getEntryIconText(const std::shared_ptr<FileInfos>& apInfos) const;  // the text standing for the entry image
    void m_drawNameCell(int aRowIdx, const std::shared_ptr<FileInfos>& apInfos, bool aSelected, const std::string& aLabel);  // the name cell of the table views
    float m_getNameRowHeight() const;  // the height of the name selectable of the table views, 0 = the text height
#ifdef USE_SYSTEM_ICONS
    bool m_isSystemIconsEnabled() const;
    const SystemIconCache::SystemIcon* m_getSystemIcon(const std::shared_ptr<FileInfos>& apInfos, float aSide);  // nullptr = the font icon stays
#endif  // USE_SYSTEM_ICONS

    // to be called only by these function and theirs overrides
    // - m_DrawFileListView
    // - m_DrawThumbnailsListView
    // - m_DrawThumbnailsGridView
    void m_beginFileColorIconStyle(std::shared_ptr<FileInfos> apFileInfos, bool& aoShowColor, std::string& aoStr,
                                   ImFont** aoFont);                    // begin style apply of filter with color an icon if any
    void m_endFileColorIconStyle(const bool aShowColor, ImFont* apFont);  // end style apply of filter

    void m_displayFileInfosTooltip(const int32_t& aRowIdx, const int32_t& aColumnIdx, std::shared_ptr<FileInfos> apFileInfos);
};

}  // namespace IGFD

#endif  // __cplusplus

/////////////////////////////////////////////////
////// C LANG API ///////////////////////////////
/////////////////////////////////////////////////

#ifdef __cplusplus
#define IGFD_C_API extern "C" IGFD_API
typedef IGFD::UserDatas IGFDUserDatas;
typedef IGFD::PaneFun IGFDPaneFun;
typedef IGFD::FileDialog ImGuiFileDialog;
#else  // __cplusplus
#define IGFD_C_API
typedef struct ImGuiFileDialog ImGuiFileDialog;
typedef struct IGFD_Selection_Pair IGFD_Selection_Pair;
typedef struct IGFD_Selection IGFD_Selection;
#endif  // __cplusplus

typedef void (*IGFD_PaneFun)(const char*, void*, bool*);  // callback fucntion for display the pane

struct IGFD_FileDialog_Config {
    const char* path;            // path
    const char* fileName;        // defaut file name
    const char* filePathName;    // if not empty, the filename and the path will be obtained from filePathName
    int32_t countSelectionMax;   // count selection max
    int32_t defaultFilterIdx;    // index of the filter combo item to preselect, -1 for none
    IGFD_DisplayMode displayMode;  // the display mode at opening
    void* userDatas;             // user datas (can be retrieved in pane)
    IGFD_PaneFun sidePane;       // side pane callback
    float sidePaneWidth;         // side pane width};
    ImGuiFileDialogFlags flags;  // ImGuiFileDialogFlags
};
IGFD_C_API struct IGFD_FileDialog_Config IGFD_FileDialog_Config_Get();  // return an initialized IGFD_FileDialog_Config

struct IGFD_Selection_Pair {
    char* fileName;
    char* filePathName;
};

IGFD_C_API IGFD_Selection_Pair IGFD_Selection_Pair_Get();                                  // return an initialized IGFD_Selection_Pair
IGFD_C_API void IGFD_Selection_Pair_DestroyContent(IGFD_Selection_Pair* apSelectionPair);  // destroy the content of a IGFD_Selection_Pair

struct IGFD_Selection {
    IGFD_Selection_Pair* table;  // 0
    size_t count;                // 0U
};

IGFD_C_API IGFD_Selection IGFD_Selection_Get();                             // return an initialized IGFD_Selection
IGFD_C_API void IGFD_Selection_DestroyContent(IGFD_Selection* apSelection);  // destroy the content of a IGFD_Selection

// constructor / destructor
IGFD_C_API ImGuiFileDialog* IGFD_Create(void);               // create the filedialog context
IGFD_C_API void IGFD_Destroy(ImGuiFileDialog* apContextPtr);  // destroy the filedialog context

IGFD_C_API void IGFD_OpenDialog(                   // open a standard dialog
    ImGuiFileDialog* apContextPtr,                  // ImGuiFileDialog context
    const char* aKey,                              // key dialog
    const char* aTitle,                            // title
    const char* aFilters,                          // filters/filter collections. set it to null for directory mode
    const struct IGFD_FileDialog_Config aConfig);  // config

IGFD_C_API bool IGFD_DisplayDialog(  // Display the dialog
    ImGuiFileDialog* apContextPtr,    // ImGuiFileDialog context
    const char* aKey,                // key dialog to display (if not the same key as defined by OpenDialog => no opening)
    ImGuiWindowFlags aFlags,         // ImGuiWindowFlags
    ImVec2 aMinSize,                 // mininmal size contraint for the ImGuiWindow
    ImVec2 aMaxSize);                // maximal size contraint for the ImGuiWindow

IGFD_C_API void IGFD_CloseDialog(   // Close the dialog
    ImGuiFileDialog* apContextPtr);  // ImGuiFileDialog context

IGFD_C_API bool IGFD_IsOk(          // true => Dialog Closed with Ok result / false : Dialog closed with cancel result
    ImGuiFileDialog* apContextPtr);  // ImGuiFileDialog context

IGFD_C_API bool IGFD_WasKeyOpenedThisFrame(  // say if the dialog key was already opened this frame
    ImGuiFileDialog* apContextPtr,            // ImGuiFileDialog context
    const char* aKey);

IGFD_C_API bool IGFD_WasOpenedThisFrame(  // say if the dialog was already opened this frame
    ImGuiFileDialog* apContextPtr);        // ImGuiFileDialog context

IGFD_C_API bool IGFD_IsKeyOpened(    // say if the dialog key is opened
    ImGuiFileDialog* apContextPtr,    // ImGuiFileDialog context
    const char* aCurrentOpenedKey);  // the dialog key

IGFD_C_API bool IGFD_IsOpened(      // say if the dialog is opened somewhere
    ImGuiFileDialog* apContextPtr);  // ImGuiFileDialog context

IGFD_C_API IGFD_Selection IGFD_GetSelection(  // Open File behavior : will return selection via a map<FileName, FilePathName>
    ImGuiFileDialog* apContextPtr,             // user datas (can be retrieved in pane)
    IGFD_ResultMode aMode);                   // Result Mode

IGFD_C_API char* IGFD_GetFilePathName(  // Save File behavior : will always return the content of the field with current
                                        // filter extention and current path, WARNINGS you are responsible to free it
    ImGuiFileDialog* apContextPtr,       // ImGuiFileDialog context
    IGFD_ResultMode aMode);             // Result Mode

IGFD_C_API char* IGFD_GetCurrentFileName(  // Save File behavior : will always return the content of the field with
                                           // current filter extention, WARNINGS you are responsible to free it
    ImGuiFileDialog* apContextPtr,          // ImGuiFileDialog context
    IGFD_ResultMode aMode);                // Result Mode

IGFD_C_API char* IGFD_GetCurrentPath(  // will return current path, WARNINGS you are responsible to free it
    ImGuiFileDialog* apContextPtr);     // ImGuiFileDialog context

IGFD_C_API char* IGFD_GetCurrentFilter(  // will return selected filter, WARNINGS you are responsible to free it
    ImGuiFileDialog* apContextPtr);       // ImGuiFileDialog context

IGFD_C_API void* IGFD_GetUserDatas(  // will return user datas send with Open Dialog
    ImGuiFileDialog* apContextPtr);   // ImGuiFileDialog context

IGFD_C_API void IGFD_SetFileStyle(        // SetExtention datas for have custom display of particular file type
    ImGuiFileDialog* apContextPtr,         // ImGuiFileDialog context
    IGFD_FileStyleFlags aFileStyleFlags,  // file style type
    const char* aFilter,                  // extention filter to tune
    ImVec4 aColor,                        // wanted color for the display of the file with extention filter
    const char* aIconText,                // wanted text or icon of the file with extention filter (can be sued with font icon)
    ImFont* apFont);                       // wanted font pointer

IGFD_C_API void IGFD_SetFileStyle2(       // SetExtention datas for have custom display of particular file type
    ImGuiFileDialog* apContextPtr,         // ImGuiFileDialog context
    IGFD_FileStyleFlags aFileStyleFlags,  // file style type
    const char* aFilter,                  // extention filter to tune
    float aR, float aG, float aB,
    float aA,               // wanted color channels RGBA for the display of the file with extention filter
    const char* aIconText,  // wanted text or icon of the file with extention filter (can be sued with font icon)
    ImFont* apFont);         // wanted font pointer

IGFD_C_API bool IGFD_GetFileStyle(ImGuiFileDialog* apContextPtr,         // ImGuiFileDialog context
                                  IGFD_FileStyleFlags aFileStyleFlags,  // file style type
                                  const char* aFilter,                  // extention filter (same as used in SetExtentionInfos)
                                  ImVec4* aoColor,                    // color to retrieve
                                  char** aoIconText,                  // icon or text to retrieve, WARNINGS you are responsible to free it
                                  ImFont** aoFont);                   // font pointer to retrived

IGFD_C_API void IGFD_ClearFilesStyle(  // clear extentions setttings
    ImGuiFileDialog* apContextPtr);     // ImGuiFileDialog context

IGFD_C_API void setLocales(        // set locales to use before and after display
    ImGuiFileDialog* apContextPtr,  // ImGuiFileDialog context
    const int aCategory,           // set local category
    const char* aBeginLocale,      // locale to use at begining of the dialog display
    const char* aEndLocale);       // locale to set at end of the dialog display

#ifdef USE_EXPLORATION_BY_KEYS
IGFD_C_API void IGFD_SetFlashingAttenuationInSeconds(  // set the flashing time of the line in file list when use
                                                       // exploration keys
    ImGuiFileDialog* apContextPtr,                      // ImGuiFileDialog context
    float aAttenValue);                                // set the attenuation (from flashed to not flashed) in seconds
#endif

#ifdef USE_PLACES_FEATURE
IGFD_C_API char* IGFD_SerializePlaces(    // serialize place : return place buffer to save in a file, WARNINGS
                                          // you are responsible to free it
    ImGuiFileDialog* apContextPtr,         // ImGuiFileDialog context
    bool aDontSerializeCodeBasedPlaces);  // for avoid serialization of place added by code

IGFD_C_API void IGFD_DeserializePlaces(  // deserialize place : load bookmar buffer to load in the dialog (saved
                                         // from previous use with serializePlaces())
    ImGuiFileDialog* apContextPtr,        // ImGuiFileDialog context
    const char* aPlaces);                // place buffer to load

IGFD_C_API bool IGFD_AddPlacesGroup(  // add a places group by code
    ImGuiFileDialog* apContextPtr,     // ImGuiFileDialog context
    const char* aGroupName,           // the group name
    size_t aDisplayOrder,             // the display roder of the group
    bool aCanBeEdited);               // let the user add/remove place in the group

IGFD_C_API bool IGFD_RemovePlacesGroup(  // remove a place group by code, return true if succeed
    ImGuiFileDialog* apContextPtr,        // ImGuiFileDialog context
    const char* aGroupName);             // place name to remove

IGFD_C_API bool IGFD_AddPlace(     // add a place by code
    ImGuiFileDialog* apContextPtr,  // ImGuiFileDialog context
    const char* aGroupName,        // the group name
    const char* aPlaceName,        // place name
    const char* aPlacePath,        // place path
    bool aCanBeSaved,              // place can be saved
    const char* aIconText);        // wanted text or icon of the file with extention filter (can be used with font icon)

IGFD_C_API bool IGFD_RemovePlace(  // remove a place by code, return true if succeed
    ImGuiFileDialog* apContextPtr,  // ImGuiFileDialog context
    const char* aGroupName,        // the group name
    const char* aPlaceName);       // place name to remove

#endif

#ifdef IGFD_USE_GPU_TEXTURES
IGFD_C_API void manageGPUTextures(  // must be call in gpu zone, possibly a thread, will call the callbacks for create
                                    // / destroy the textures
    ImGuiFileDialog* apContextPtr);  // ImGuiFileDialog context
#endif  // IGFD_USE_GPU_TEXTURES
