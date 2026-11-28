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

    // default behavior when no flags is defined. seems to be the more common cases
    ImGuiFileDialogFlags_Default = ImGuiFileDialogFlags_ConfirmOverwrite |  //
        ImGuiFileDialogFlags_Modal |                                        //
        ImGuiFileDialogFlags_HideColumnType
};

// flags used for GetFilePathName(flag) or GetSelection(flag)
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

///////////////////////////////////////////////////////////
/////////////// STRUCTS ///////////////////////////////////
///////////////////////////////////////////////////////////

#ifdef USE_THUMBNAILS
struct IGFD_Thumbnail_Info {
    int isReadyToDisplay            = 0;  // ready to be rendered, so texture created
    int isReadyToUpload             = 0;  // ready to upload to gpu
    int isLoadingOrLoaded           = 0;  // was sent to laoding or loaded
    int textureWidth                = 0;  // width of the texture to upload
    int textureHeight               = 0;  // height of the texture to upload
    int textureChannels             = 0;  // count channels of the texture to upload
    unsigned char* textureFileDatas = 0;  // file texture datas, will be rested to null after gpu upload
    void* textureID                 = 0;  // 2d texture id (void* is like ImtextureID type) (GL, DX, VK, Etc..)
    void* userDatas                 = 0;  // user datas
};
#endif  // USE_THUMBNAILS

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

namespace IGFD {

template <typename T>
class SearchableVector {
private:
    std::unordered_map<T, size_t> m_Dico;
    std::vector<T> m_Array;

public:
    void clear() {
        m_Dico.clear();
        m_Array.clear();
    }
    bool empty() const {
        return m_Array.empty();
    }
    size_t size() const {
        return m_Array.size();
    }
    T& operator[](const size_t& aIdx) {
        return m_Array[aIdx];
    }
    T& at(const size_t& aIdx) {
        return m_Array.at(aIdx);
    }
    typename std::vector<T>::iterator begin() {
        return m_Array.begin();
    }
    typename std::vector<T>::const_iterator begin() const {
        return m_Array.begin();
    }
    typename std::vector<T>::iterator end() {
        return m_Array.end();
    }
    typename std::vector<T>::const_iterator end() const {
        return m_Array.end();
    }

    bool try_add(T aKey) {
        if (!exist(aKey)) {
            m_Dico[aKey] = m_Array.size();
            m_Array.push_back(aKey);
            return true;
        }
        return false;
    }

    bool try_set_existing(T aKey) {
        if (exist(aKey)) {
            auto row     = m_Dico.at(aKey);
            m_Array[row] = aKey;
            return true;
        }
        return false;
    }

    bool exist(const std::string& aKey) const {
        return (m_Dico.find(aKey) != m_Dico.end());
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
    static std::string RoundNumber(double aValue, int n);                                                               // custom rounding number
    static std::pair<std::string, std::string> FormatFileSize(size_t aByteSize);                                        // format file size field. return pair(number, unit)
    static bool NaturalCompare(const std::string& aA, const std::string& aB, bool aInsensitiveCase, bool aDescending);  // natural sorting

private:
    static bool M_IsAValidCharExt(const char& c);
    static bool M_IsAValidCharSuffix(const char& c);
    static bool M_ExtractNumFromStringAtPos(const std::string& aStr, size_t& aoPos, double& aoNum);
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
    void Clear();                                                 // clear datas
    void DrawSearchBar(FileDialogInternal& aoFileDialogInternal);  // draw the search bar
};

class IGFD_API FilterInfos {
private:
    // just for return a default const std::string& in getFirstFilter.
    // cannot be const, because FilterInfos must be affected to an another FilterInfos
    // must stay empty all time
    std::string empty_string;

public:
    std::string title;                                // displayed filter.can be different than rela filter
    SearchableVector<std::string> filters;            // filters
    SearchableVector<std::string> filters_optimized;  // optimized filters for case insensitive search
    std::vector<std::regex> filters_regex;            // collection of regex filter type
    size_t count_dots = 0U;                           // the max count dot the max per filter of all filters

public:
    void clear();                                                                        // clear the datas
    bool empty() const;                                                                  // is filter empty
    const std::string& getFirstFilter() const;                                           // get the first filter
    bool regexExist(const std::string& aFilter) const;                                   // is regex filter exist
    bool exist(const FileInfos& aFileInfos, bool aIsCaseInsensitive) const;              // is filter exist
    void setCollectionTitle(const std::string& aTitle);                                  // set the collection title
    void addFilter(const std::string& aFilter, const bool aIsRegex);                    // add a filter
    void addCollectionFilter(const std::string& aFilter, const bool aIsRegex);          // add a filter in collection
    static std::string transformAsteriskBasedFilterToRegex(const std::string& aFilter);  // will transform a filter who contain * to a regex
};

class IGFD_API FilterManager {
    friend class TestFilterManager;
private:
    std::vector<FilterInfos> m_ParsedFilters;
    std::unordered_map<IGFD_FileStyleFlags, std::unordered_map<std::string, std::shared_ptr<FileStyle> > > m_FilesStyle;  // file infos for file
                                                                                                                          // extention only
    std::vector<FileStyle::FileStyleFunctor> m_FilesStyleFunctors;                                                        // file style via lambda function
    FilterInfos m_SelectedFilter;

public:
    std::string dLGFilters;
    std::string dLGdefaultExt;

public:
    const FilterInfos& GetSelectedFilter() const;
    void ParseFilters(const char* aFilters);                                                               // Parse filter syntax, detect and parse filter collection
    void SetSelectedFilterWithExt(const std::string& aFilter);                                             // Select filter
    bool FillFileStyle(std::shared_ptr<FileInfos> apFileInfos) const;                                       // fill with the good style
    void SetFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const FileStyle& aInfos);  // Set FileStyle
    void SetFileStyle(const IGFD_FileStyleFlags& aFlags, const char* aCriteria, const ImVec4& aColor, const std::string& aIcon,
                      ImFont* apFont);                         // link file style to Color and Icon and Font
    void SetFileStyle(FileStyle::FileStyleFunctor aFunctor);  // lambda functor for set file style.
    bool GetFileStyle(const IGFD_FileStyleFlags& aFlags, const std::string& aCriteria, ImVec4* aoColor, std::string* aoIcon,
                      ImFont** aoFont);  // Get Color and Icon for Filter
    void ClearFilesStyle();                // clear m_FileStyle
    bool IsCoveredByFilters(const FileInfos& aFileInfos,
                            bool aIsCaseInsensitive) const;            // check if current file extention (aExt) is covered by current filter, or by regex (aNameExt)
    float GetFilterComboBoxWidth() const;                              // will return the current combo box widget width
    bool DrawFilterComboBox(FileDialogInternal& aoFileDialogInternal);  // draw the filter combobox 	// get the current selected filter
    std::string ReplaceExtentionWithCurrentFilterIfNeeded(const std::string& aFileName,
                                                          IGFD_ResultMode aFlag) const;  // replace the extention of the current file by the selected filter
    void SetDefaultFilterIfNotDefined();                                                 // define the first filter if no filter is selected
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
    ContentType m_Content = ContentType::Invalid;
    bool m_Symlink        = false;

public:
    FileType();
    FileType(const ContentType& aContentType, const bool aIsSymlink);

    void SetContent(const ContentType& aContentType);
    void SetSymLink(const bool aIsSymlink);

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
    static std::shared_ptr<FileInfos> create();

public:
    // extention of the file, the array is the levels of ext, by ex : .a.b.c, will be save in {.a.b.c, .b.c, .c}
    // 10 level max are sufficient i guess. the others levels will be checked if countExtDot > 1
    std::array<std::string, EXT_MAX_LEVEL> fileExtLevels;
    std::array<std::string, EXT_MAX_LEVEL> fileExtLevels_optimized;  // optimized for search => insensitivecase
    // same for file name, can be sued in userFileAttributesFun
    std::array<std::string, EXT_MAX_LEVEL> fileNameLevels;
    std::array<std::string, EXT_MAX_LEVEL> fileNameLevels_optimized;  // optimized for search => insensitivecase
    size_t countExtDot = 0U;                                          // count dots in file extention. this count will give the levels in fileExtLevels
    FileType fileType;                                                // fileType
    std::string filePath;                                             // path of the file
    std::string fileName;                                             // file name only
    std::string fileNameExt;                                          // filename of the file (file name + extention) (but no path)
    std::string fileNameExt_optimized;                                // optimized for search => insensitivecase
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
    bool SearchForTag(const std::string& aTag) const;  // will search a tag in fileNameExt and fileNameExt_optimized
    bool SearchForExt(const std::string& aExt, const bool aIsCaseInsensitive,
                      const size_t& aMaxLevel = EXT_MAX_LEVEL) const;  // will check the fileExtLevels levels for aExt, until aMaxLevel
    bool SearchForExts(const std::string& aComaSepExts, const bool aIsCaseInsensitive,
                       const size_t& aMaxLevel = EXT_MAX_LEVEL) const;  // will check the fileExtLevels levels for aExts (ext are coma separated), until aMaxLevel
    bool FinalizeFileTypeParsing(const size_t& aMaxDotToExtract);       // finalize the parsing the file (only a file or link to file. no dir)
};

typedef std::pair<std::string, std::string> PathDisplayedName;

class IFileSystem {
public:
    virtual ~IFileSystem() = default;
    // say if a directory can be openened or for any reason locked
    virtual bool IsDirectoryCanBeOpened(const std::string& aName) = 0;
    // say if a directory exist
    virtual bool IsDirectoryExist(const std::string& aName) = 0;
    // say if a file exist
    virtual bool IsFileExist(const std::string& aName) = 0;
    // say if a directory was created, return false if aName is invalid or alreayd exist
    virtual bool CreateDirectoryIfNotExist(const std::string& aName) = 0;
    // extract the component of a file path name, like path, name, ext
    virtual IGFD::Utils::PathStruct ParsePathFileName(const std::string& aPathFileName) = 0;
    // will return a list of files inside a path
    virtual std::vector<IGFD::FileInfos> ScanDirectory(const std::string& aPath) = 0;
    // say if the path is well a directory
    virtual bool IsDirectory(const std::string& aFilePathName) = 0;
    // return a device list (<path, device name>) on windows, but can be used on other platforms for give to the user a list of devices paths.
    virtual std::vector<IGFD::PathDisplayedName> GetDevicesList() = 0;
    // return via argument the date and the size of a file (for solve issue regarding apis and widechars)
    virtual void GetFileDateAndSize(const std::string& aFilePathName, const IGFD::FileType& aFileType, std::string& aoDate, size_t& aoSize) = 0;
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
    std::string m_CurrentPath;                                    // current path (to be decomposed in m_CurrentPathDecomposition
    std::vector<std::string> m_CurrentPathDecomposition;          // part words
    std::vector<std::shared_ptr<FileInfos> > m_FileList;          // base container
    std::vector<std::shared_ptr<FileInfos> > m_FilteredFileList;  // filtered container (search, sorting, etc..)
    std::vector<std::shared_ptr<FileInfos> > m_PathList;          // base container for path selection
    std::vector<std::shared_ptr<FileInfos> > m_FilteredPathList;  // filtered container for path selection (search, sorting, etc..)
    std::vector<std::string>::iterator m_PopupComposedPath;       // iterator on m_CurrentPathDecomposition for Current Path popup
    std::string m_LastSelectedFileName;                           // for shift multi selection
    std::set<std::string> m_SelectedFileNames;                    // the user selection of FilePathNames
    bool m_CreateDirectoryMode = false;                           // for create directory widget
    std::string m_FileSystemName;
    std::unique_ptr<IFileSystem> m_FileSystemPtr = nullptr;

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

    std::string dLGpath;                  // base path set by user when OpenDialog was called
    std::string dLGDefaultFileName;       // base default file path name set by user when OpenDialog was called
    size_t dLGcountSelectionMax = 1U;     // 0 for infinite				// base max selection count set by user when OpenDialog was called
    bool dLGDirectoryMode       = false;  // is directory mode (defiend like : dLGDirectoryMode = (filters.empty()))

    std::string fsRoot;

private:
    void m_CompleteFileInfos(const std::shared_ptr<FileInfos>& apInfos);                    // set time and date infos of a file (detail view mode)
    void m_RemoveFileNameInSelection(const std::string& aFileName);                               // selection : remove a file name
    void m_AddFileNameInSelection(const std::string& aFileName, bool aSetLastSelectionFileName);  // selection : add a file name
    void m_AddFile(const FileDialogInternal& aFileDialogInternal, const std::string& aPath, const std::string& aFileName,
                   const FileType& aFileType);  // add file called by scandir
    void m_AddPath(const FileDialogInternal& aFileDialogInternal, const std::string& aPath, const std::string& aFileName,
                   const FileType& aFileType);  // add file called by scandir
    void m_ScanDirForPathSelection(const FileDialogInternal& aFileDialogInternal,
                                   const std::string& aPath);  // scan the directory for retrieve the path list
    void m_OpenPathPopup(const FileDialogInternal& aFileDialogInternal,
                         std::vector<std::string>::iterator aPathIter);   // open the popup list of paths
    void m_SetCurrentPath(std::vector<std::string>::iterator aPathIter);  // set the current path, update the path bar
    void m_ApplyFilteringOnFileList(const FileDialogInternal& aFileDialogInternal, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosList, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosFilteredList);
    static bool M_SortStrings(const FileDialogInternal& aFileDialogInternal,             //
                              const bool aInsensitiveCase, const bool aDescendingOrder,  //
                              const std::string& aA, const std::string& aB);
    void m_SortFields(const FileDialogInternal& aFileDialogInternal, std::vector<std::shared_ptr<FileInfos> >& aoFileInfosList,
                      std::vector<std::shared_ptr<FileInfos> >& aoFileInfosFilteredList);  // will sort a column
    bool m_CompleteFileInfosWithUserFileAttirbutes(const FileDialogInternal& aFileDialogInternal, const std::shared_ptr<FileInfos>& apInfos);

public:
    FileManager();
    bool IsComposerEmpty() const;
    size_t GetComposerSize() const;
    bool IsFileListEmpty() const;
    bool IsPathListEmpty() const;
    bool IsFilteredListEmpty() const;
    bool IsPathFilteredListEmpty() const;
    size_t GetFullFileListSize() const;
    std::shared_ptr<FileInfos> GetFullFileAt(size_t aIdx);
    size_t GetFilteredListSize() const;
    size_t GetPathFilteredListSize() const;
    std::shared_ptr<FileInfos> GetFilteredFileAt(size_t aIdx);
    std::shared_ptr<FileInfos> GetFilteredPathAt(size_t aIdx);
    std::vector<std::string>::iterator GetCurrentPopupComposedPath() const;
    bool IsFileNameSelected(const std::string& aFileName);
    std::string GetBack();
    void ClearComposer();
    void ClearFileLists();  // clear file list, will destroy thumbnail textures
    void ClearPathLists();  // clear path list, will destroy thumbnail textures
    void ClearAll();
    void ApplyFilteringOnFileList(const FileDialogInternal& aFileDialogInternal);
    void SortFields(const FileDialogInternal& aFileDialogInternal);        // will sort a column
    void OpenCurrentPath(const FileDialogInternal& aFileDialogInternal);   // set the path of the dialog, will launch the scandir for populate the file listview
    bool GetDevices();                                                     // list devices
    bool CreateDir(const std::string& aPath);                              // create a directory on the file system
    std::string ComposeNewPath(std::vector<std::string>::iterator aIter);  // compose a path from the compose path widget
    bool SetPathOnParentDirectoryIfAny();                                  // compose paht on parent directory
    std::string GetCurrentPath();                                          // get the current path
    void SetCurrentPath(const std::string& aCurrentPath);                  // set the current path
    void SetDefaultFileName(const std::string& aFileName);
    bool SelectDirectory(const std::shared_ptr<FileInfos>& apInfos);  // enter directory
    void SelectAllFileNames();
    void SelectFileName(const std::shared_ptr<FileInfos>& apInfos);            // add a filename in selection
    void SelectOrDeselectFileName(const FileDialogInternal& aFileDialogInternal, const std::shared_ptr<FileInfos>& apInfos);  // add/remove a filename in selection
    void SetCurrentDir(const std::string& aPath);                                                                            // define current directory for scan
    void ScanDir(const FileDialogInternal& aFileDialogInternal,
                 const std::string& aPath);  // scan the directory for retrieve the file list
    std::string GetResultingPath();
    std::string GetResultingFileName(FileDialogInternal& aoFileDialogInternal, IGFD_ResultMode aFlag);
    std::string GetResultingFilePathName(FileDialogInternal& aoFileDialogInternal, IGFD_ResultMode aFlag);
    std::map<std::string, std::string> GetResultingSelection(FileDialogInternal& aoFileDialogInternal, IGFD_ResultMode aFlag);

    void DrawDirectoryCreation(const FileDialogInternal& aFileDialogInternal);  // draw directory creation widget
    void DrawPathComposer(const FileDialogInternal& aFileDialogInternal);

    IFileSystem* GetFileSystemInstance() const {
        return m_FileSystemPtr.get();
    }
    const std::string& GetFileSystemName() const {
        return m_FileSystemName;
    }
};

typedef void* UserDatas;
typedef std::function<void(const char*, UserDatas, bool*)> PaneFun;        // side pane function binding
typedef std::function<bool(FileInfos*, UserDatas)> UserFileAttributesFun;  // custom file Attributes call back, reject file if false

struct IGFD_API FileDialogConfig {
    std::string path;                                        // path
    std::string fileName;                                    // defaut file name
    std::string filePathName;                                // if not empty, the filename and the path will be obtained from filePathName
    int32_t countSelectionMax  = 1;                          // count selection max, 0 for infinite
    UserDatas userDatas        = nullptr;                    // user datas (can be retrieved in pane)
    ImGuiFileDialogFlags flags = ImGuiFileDialogFlags_None;  // ImGuiFileDialogFlags
    PaneFun sidePane;                                        // side pane callback
    float sidePaneWidth = 250.0f;                            // side pane width
    UserFileAttributesFun userFileAttributes;                // user file Attibutes callback
};

class IGFD_API FileDialogInternal {
public:
    FileManager fileManager;      // the file manager
    FilterManager filterManager;  // the filter manager
    SearchManager searchManager;  // the search manager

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
    std::string dLGkey;                        // the dialog key
    std::string dLGtitle;                      // the dialog title
    bool needToExitDialog  = false;            // we need to exit the dialog
    bool puUseCustomLocale = false;            // custom user locale
    int localeCategory     = LC_ALL;           // locale category to use
    std::string localeBegin;                   // the locale who will be applied at start of the display dialog
    std::string localeEnd;                     // the locale who will be applaied at end of the display dialog

private:
    FileDialogConfig m_DialogConfig;

public:
    void NewFrame();           // new frame, so maybe neded to do somethings, like reset events
    void EndFrame();           // end frame, so maybe neded to do somethings fater all
    void ResetForNewDialog();  // reset what is needed to reset for the openging of a new dialog

    void configureDialog(                  // open simple dialog
        const std::string& aKey,           // key dialog
        const std::string& aTitle,         // title
        const char* aFilters,              // filters, if null, will display only directories
        const FileDialogConfig& aConfig);  // FileDialogConfig
    const FileDialogConfig& getDialogConfig() const;
    FileDialogConfig& getDialogConfigRef();
};

class IGFD_API ThumbnailFeature {
protected:
    ThumbnailFeature();
    ~ThumbnailFeature();

    void m_NewThumbnailFrame(FileDialogInternal& aoFileDialogInternal);
    void m_EndThumbnailFrame(FileDialogInternal& aoFileDialogInternal);
    void m_QuitThumbnailFrame(FileDialogInternal& aoFileDialogInternal);

#ifdef USE_THUMBNAILS
public:
    typedef std::function<void(IGFD_Thumbnail_Info*)> CreateThumbnailFun;   // texture 2d creation function binding
    typedef std::function<void(IGFD_Thumbnail_Info*)> DestroyThumbnailFun;  // texture 2d destroy function binding

protected:
    enum class DisplayModeEnum { FILE_LIST = 0, THUMBNAILS_LIST, THUMBNAILS_GRID };

private:
    uint32_t m_CountFiles                                    = 0U;
    bool m_IsWorking                                         = false;
    std::shared_ptr<std::thread> m_ThumbnailGenerationThread = nullptr;
    std::list<std::shared_ptr<FileInfos> > m_ThumbnailFileDatasToGet;  // base container
    std::mutex m_ThumbnailFileDatasToGetMutex;
    std::condition_variable m_ThumbnailFileDatasToGetCv;
    std::list<std::shared_ptr<FileInfos> > m_ThumbnailToCreate;  // base container
    std::mutex m_ThumbnailToCreateMutex;
    std::list<IGFD_Thumbnail_Info> m_ThumbnailToDestroy;  // base container
    std::mutex m_ThumbnailToDestroyMutex;

    CreateThumbnailFun m_CreateThumbnailFun   = nullptr;
    DestroyThumbnailFun m_DestroyThumbnailFun = nullptr;

protected:
    DisplayModeEnum m_DisplayMode = DisplayModeEnum::FILE_LIST;

private:
    void m_VariadicProgressBar(float aFraction, const ImVec2& aSizeArg, const char* aFmt, ...);

protected:
    // will be call in cpu zone (imgui computations, will call a texture file retrieval thread)
    void m_StartThumbnailFileDatasExtraction();                               // start the thread who will get byte buffer from image files
    bool m_StopThumbnailFileDatasExtraction();                                // stop the thread who will get byte buffer from image files
    void m_ThreadThumbnailFileDatasExtractionFunc();                          // the thread who will get byte buffer from image files
    void m_DrawThumbnailGenerationProgress();                                 // a little progressbar who will display the texture gen status
    void m_AddThumbnailToLoad(const std::shared_ptr<FileInfos>& apFileInfos);  // add texture to load in the thread
    void m_AddThumbnailToCreate(const std::shared_ptr<FileInfos>& apFileInfos);
    void m_AddThumbnailToDestroy(const IGFD_Thumbnail_Info& aIGFDThumbnailInfo);
    void m_DrawDisplayModeToolBar();  // draw display mode toolbar (file list, thumbnails list, small thumbnails grid, big thumbnails grid)
    void m_ClearThumbnails(FileDialogInternal& aoFileDialogInternal);

public:
    void SetCreateThumbnailCallback(const CreateThumbnailFun& aCreateThumbnailFun);
    void SetDestroyThumbnailCallback(const DestroyThumbnailFun& aCreateThumbnailFun);

    // must be call in gpu zone (rendering, possibly one rendering thread)
    void ManageGPUThumbnails();  // in gpu rendering zone, whill create or destroy texture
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
        bool AddPlace(                      // add a place by code
            const std::string& aPlaceName,  // place name
            const std::string& aPlacePath,  // place path
            const bool aCanBeSaved,        // prevent serialization
            const FileStyle& aStyle = {});  // style
        void AddPlaceSeparator(const float& aThickness = 1.0f);
        bool RemovePlace(                    // remove a place by code, return true if succeed
            const std::string& aPlaceName);  // place name to remove
    };

private:
    std::unordered_map<std::string, std::shared_ptr<GroupStruct> > m_Groups;
    std::map<size_t, std::weak_ptr<GroupStruct> > m_OrderedGroups;

protected:
    float m_PlacesPaneWidth = 200.0f;
    bool m_PlacesPaneShown  = false;

protected:
    void m_InitPlaces(FileDialogInternal& aoFileDialogInternal);
    void m_DrawPlacesButton();                                                            // draw place button
    bool m_DrawPlacesPane(FileDialogInternal& aoFileDialogInternal, const ImVec2& aSize);  // draw place Pane

public:
    std::string SerializePlaces(                                    // serialize place : return place buffer to save in a file
        const bool aForceSerialisationForAll = true);              // for avoid serialization of places with flag 'canBeSaved to false'
    void DeserializePlaces(                                         // deserialize place : load place buffer to load in the dialog (saved from
        const std::string& aPlaces);                                // previous use with SerializePlaces()) place buffer to load
    bool AddPlacesGroup(                                            // add a group
        const std::string& aGroupName,                              // the group name
        const size_t& aDisplayOrder,                                // the display roder of the group
        const bool aCanBeEdited     = false,                       // let the user add/remove place in the group
        const bool aOpenedByDefault = true);                       // hte group is opened by default
    bool RemovePlacesGroup(const std::string& aGroupName);          // remove the group
    GroupStruct* GetPlacesGroupPtr(const std::string& aGroupName);  // get the group, if not existed, will be created
#endif                                                              // USE_PLACES_FEATURE
};

// file localization by input chat // widget flashing
class IGFD_API KeyExplorerFeature {
protected:
    KeyExplorerFeature();

#ifdef USE_EXPLORATION_BY_KEYS
private:
    bool m_LocateFileByInputChar_lastFound               = false;
    ImWchar m_LocateFileByInputChar_lastChar             = 0;
    float m_FlashAlpha                                   = 0.0f;  // flash when select by char
    float m_FlashAlphaAttenInSecs                        = 1.0f;  // fps display dependant
    int m_LocateFileByInputChar_InputQueueCharactersSize = 0;
    size_t m_FlashedItem                                 = 0;  // flash when select by char
    size_t m_LocateFileByInputChar_lastFileIdx           = 0;

protected:
    void m_LocateByInputKey(FileDialogInternal& aoFileDialogInternal);  // select a file line in listview according to char key
    bool m_LocateItem_Loop(FileDialogInternal& aoFileDialogInternal,
                           ImWchar aC);  // restrat for start of list view if not found a corresponding file
    void m_ExploreWithkeys(FileDialogInternal& aoFileDialogInternal,
                           ImGuiID aListViewID);  // select file/directory line in listview accroding to up/down enter/backspace keys
    void m_StartFlashItem(size_t aIdx);           // define than an item must be flashed
    bool m_BeginFlashItem(size_t aIdx);           // start the flashing of a line in lsit view
    static void m_EndFlashItem();                 // end the fleshing accrdoin to var m_FlashAlphaAttenInSecs
    static bool m_FlashableSelectable(const char* aLabel, bool aSelected = false, ImGuiSelectableFlags aFlags = 0, bool aFlashing = false,
                                      const ImVec2& aSize = ImVec2(0, 0));  // custom flashing selectable widgets, for flash the selected line in a short time

public:
    void SetFlashingAttenuationInSeconds(  // set the flashing time of the line in file list when use exploration keys
        float aAttenValue);                // set the attenuation (from flashed to not flashed) in seconds
#endif                                     // USE_EXPLORATION_BY_KEYS
};

class IGFD_API FileDialog : public PlacesFeature, public KeyExplorerFeature, public ThumbnailFeature {
protected:
    FileDialogInternal m_FileDialogInternal;
    ImGuiListClipper m_FileListClipper;
    ImGuiListClipper m_PathListClipper;
    float prOkCancelButtonWidth = 0.0f;
    ImGuiWindowFlags m_CurrentDisplayedFlags;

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
    static std::unique_ptr<FileDialog>& initSingleton(FileDialog* apCopy = nullptr, bool aForce = false) {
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
    static FileDialog& ref() { return *initSingleton().get(); }
    static void unitSingleton() {
        initSingleton(nullptr, true); // frees the borrowed pointer in case
        initSingleton().reset(); // else the reset with destroy the borrowed pointer
    }
#endif  // NEW_SINGLETON

public:
    FileDialog();           // ImGuiFileDialog Constructor. can be used for have many dialog at same time (not possible with singleton)
    virtual ~FileDialog();  // ImGuiFileDialog Destructor

    //  standard dialog
    virtual void OpenDialog(                    // open simple dialog
        const std::string& aKey,                // key dialog
        const std::string& aTitle,              // title
        const char* aFilters,                   // filters, if null, will display only directories
        const FileDialogConfig& aConfig = {});  // FileDialogConfig

    // Display / Close dialog form
    bool Display(                                               // Display the dialog. return true if a result was obtained (Ok or not)
        const std::string& aKey,                                // key dialog to display (if not the same key as defined by OpenDialog => no opening)
        ImGuiWindowFlags aFlags = ImGuiWindowFlags_NoCollapse,  // ImGuiWindowFlags
        ImVec2 aMinSize         = ImVec2(0, 0),                 // mininmal size contraint for the ImGuiWindow
        ImVec2 aMaxSize         = ImVec2(FLT_MAX, FLT_MAX));    // maximal size contraint for the ImGuiWindow

    void Close();  // close dialog

    // queries
    bool WasOpenedThisFrame(const std::string& aKey) const;  // say if the dialog key was already opened this frame
    bool WasOpenedThisFrame() const;                         // say if the dialog was already opened this frame
    bool IsOpened(const std::string& aKey) const;            // say if the key is opened
    bool IsOpened() const;                                   // say if the dialog is opened somewhere
    std::string GetOpenedKey() const;                        // return the dialog key who is opened, return nothing if not opened

    // get result
    bool IsOk() const;                                                                                       // true => Dialog Closed with Ok result / false : Dialog closed with cancel result
    std::map<std::string, std::string> GetSelection(IGFD_ResultMode aFlag = IGFD_ResultMode_KeepInputFile);  // Open File behavior : will return selection via a
                                                                                                             // map<FileName, FilePathName>
    std::string GetFilePathName(IGFD_ResultMode aFlag = IGFD_ResultMode_AddIfNoFileExt);                     // Save File behavior : will return the current file path name
    std::string GetCurrentFileName(IGFD_ResultMode aFlag = IGFD_ResultMode_AddIfNoFileExt);                  // Save File behavior : will return the content file name
    std::string GetCurrentPath();                                                                            // will return current file path
    std::string GetCurrentFilter();                                                                          // will return current filter
    UserDatas GetUserDatas() const;                                                                          // will return user datas send with Open Dialog

    // file style by extentions
    void SetFileStyle(                                        // SetExtention datas for have custom display of particular file type
        const IGFD_FileStyleFlags& aFlags,                    // file style
        const char* aCriteria,                                // extention filter to tune
        const FileStyle& aInfos);                             // Filter Extention Struct who contain Color and Icon/Text for the display of the
                                                              // file with extention filter
    void SetFileStyle(                                        // SetExtention datas for have custom display of particular file type
        const IGFD_FileStyleFlags& aFlags,                    // file style
        const char* aCriteria,                                // extention filter to tune
        const ImVec4& aColor,                                 // wanted color for the display of the file with extention filter
        const std::string& aIcon = "",                        // wanted text or icon of the file with extention filter
        ImFont* apFont            = nullptr);                             // wanted font
    void SetFileStyle(FileStyle::FileStyleFunctor aFunctor);  // set file style via lambda function
    bool GetFileStyle(                                        // GetExtention datas. return true is extention exist
        const IGFD_FileStyleFlags& aFlags,                    // file style
        const std::string& aCriteria,                         // extention filter (same as used in SetExtentionInfos)
        ImVec4* aoColor,                                    // color to retrieve
        std::string* aoIcon = nullptr,                      // icon or text to retrieve
        ImFont** aoFont     = nullptr);                         // font to retreive
    void ClearFilesStyle();                                   // clear extentions setttings

    void SetLocales(                      // set locales to use before and after the dialog display
        const int& aLocaleCategory,       // set local category
        const std::string& aLocaleBegin,  // locale to use at begining of the dialog display
        const std::string& aLocaleEnd);   // locale to use at the end of the dialog display

protected:
    void m_NewFrame();   // new frame just at begining of display
    void m_EndFrame();   // end frame just at end of display
    void m_QuitFrame();  // quit frame when qui quit the dialog

    // others
    bool m_Confirm_Or_OpenOverWriteFileDialog_IfNeeded(bool aLastAction, ImGuiWindowFlags aFlags);  // treatment of the result, start the confirm to overwrite dialog
                                                                                                    // if needed (if defined with flag)

    // dialog parts
    virtual void m_DrawHeader();   // draw header part of the dialog (place btn, dir creation, path composer, search bar)
    virtual void m_DrawContent();  // draw content part of the dialog (place pane, file list, side pane)
    virtual bool m_DrawFooter();   // draw footer part of the dialog (file field, fitler combobox, ok/cancel btn's)

    // widgets components
    virtual void m_DisplayPathPopup(ImVec2 aSize);  // draw path popup when click on a \ or /
    virtual bool m_DrawValidationButtons();         // draw validations btns, ok, cancel buttons
    virtual bool m_DrawOkButton();                  // draw ok button
    virtual bool m_DrawCancelButton();              // draw cancel button
    virtual void m_DrawSidePane(float aHeight);     // draw side pane
    virtual bool m_Selectable(int aRowIdx, const char* aLabel, bool aSelected, ImGuiSelectableFlags aFlags, const ImVec2& aSizeArg);
    virtual void m_SelectableItem(int aRowIdx, std::shared_ptr<FileInfos> apInfos, bool aSelected, const char* aFmt, ...);  // draw a custom selectable behavior item
    virtual void m_drawColumnText(int aColIdx, const char* aFmt, const char* aLabel, bool aSelected, bool aHovered);
    virtual void m_rightAlignText(const char* aText, const char* aMaxWidthText);  // align a text on right
    virtual void m_DrawFileListView(ImVec2 aSize);  // draw file list view (default mode)

#ifdef USE_THUMBNAILS
    virtual void m_DrawThumbnailsListView(ImVec2 aSize);  // draw file list view with small thumbnails on the same line
    virtual void m_DrawThumbnailsGridView(ImVec2 aSize);  // draw a grid of small thumbnails
#endif

    // to be called only by these function and theirs overrides
    // - m_DrawFileListView
    // - m_DrawThumbnailsListView
    // - m_DrawThumbnailsGridView
    void m_BeginFileColorIconStyle(std::shared_ptr<FileInfos> apFileInfos, bool& aoShowColor, std::string& aoStr,
                                   ImFont** aoFont);                    // begin style apply of filter with color an icon if any
    void m_EndFileColorIconStyle(const bool aShowColor, ImFont* apFont);  // end style apply of filter

    void m_DisplayFileInfosTooltip(const int32_t& aRowIdx, const int32_t& aColumnIdx, std::shared_ptr<FileInfos> apFileInfos);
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

#ifdef USE_THUMBNAILS
typedef void (*IGFD_CreateThumbnailFun)(IGFD_Thumbnail_Info*);   // callback function for create thumbnail texture
typedef void (*IGFD_DestroyThumbnailFun)(IGFD_Thumbnail_Info*);  // callback fucntion for destroy thumbnail texture
#endif                                                           // USE_THUMBNAILS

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

IGFD_C_API void SetLocales(        // set locales to use before and after display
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
                                         // from previous use with SerializePlaces())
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

#ifdef USE_THUMBNAILS
IGFD_C_API void SetCreateThumbnailCallback(        // define the callback for create the thumbnails texture
    ImGuiFileDialog* apContextPtr,                  // ImGuiFileDialog context
    IGFD_CreateThumbnailFun aCreateThumbnailFun);  // the callback for create the thumbnails texture

IGFD_C_API void SetDestroyThumbnailCallback(         // define the callback for destroy the thumbnails texture
    ImGuiFileDialog* apContextPtr,                    // ImGuiFileDialog context
    IGFD_DestroyThumbnailFun aDestroyThumbnailFun);  // the callback for destroy the thumbnails texture

IGFD_C_API void ManageGPUThumbnails(  // must be call in gpu zone, possibly a thread, will call the callback for create
                                      // / destroy the textures
    ImGuiFileDialog* apContextPtr);    // ImGuiFileDialog context
#endif                                // USE_THUMBNAILS
