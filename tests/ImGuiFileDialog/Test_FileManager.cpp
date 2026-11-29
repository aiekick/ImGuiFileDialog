#include "Test_FileManager.h"

#include <cassert>

#include <ImGuiFileDialog/ImGuiFileDialog.cpp> // for let IGFD::FileManager find the FS on destroy

#include <imgui_internal.h>
// specific
#ifdef WIN32
#include <direct.h>  // _chdir
#define GetCurrentDir _getcwd
#else
#include <unistd.h>  // chdir
#define GetCurrentDir getcwd
#endif

#pragma region Helper

namespace IGFD {

class TestFileManager {
private:
    FileDialogInternal m_fileDialogInternal;
    std::set<std::string> m_fileNames;

private:
    void m_computeNameArray() {
        for (const auto& file_ptr : m_fileDialogInternal.fileManager.m_fileList) {
            if (file_ptr) {
                m_fileNames.emplace(file_ptr->fileNameExt);
            }
        }
    }

public:
    void addFilter(const std::string& aFilter) {
        m_fileDialogInternal.filterManager.parseFilters(aFilter.c_str());
        m_fileDialogInternal.filterManager.setSelectedFilterWithExt(aFilter);
    }

    void addFile(const std::string& aFile) {
        m_fileDialogInternal.fileManager.m_addFile(m_fileDialogInternal, ".", aFile, FileType(FileType::ContentType::File, false));
    };

    void addFiles(const std::vector<std::string>& aFiles) {
        for (const auto& file : aFiles) {
            addFile(file);
        }
    };

    void createDirectoryOnDisk(const std::string& aDirectory) {
        m_fileDialogInternal.fileManager.mp_fileSystem->createDirectoryIfNotExist(aDirectory);
    }
    
    void createFileOnDisk(const std::string& aFile) {
        std::ofstream fileWriter(aFile, std::ios::out);
        if (!fileWriter.bad()) {
            fileWriter << "for testing";
            fileWriter.close();
        }
    }
    
    bool isFileExist(const std::string& aFile) {
        if (m_fileNames.empty()) {
            m_computeNameArray();
        }
        return (m_fileNames.find(aFile) != m_fileNames.end());
    }

    void useFlags(ImGuiFileDialogFlags aFlags) {
        m_fileDialogInternal.getDialogConfigRef().flags = aFlags;
    }
    
    FilterInfos getSelectedFilter() const {
        return m_fileDialogInternal.filterManager.getSelectedFilter();
    }

    FileDialogInternal& getFileDialogInternal() {
        return m_fileDialogInternal;
    }

    void setInput(const std::string& aInput) {
        if (!aInput.empty()) {
            ImFormatString(m_fileDialogInternal.fileManager.fileNameBuffer, MAX_FILE_DIALOG_NAME_BUFFER, "%s", aInput.c_str());
        } else {
            m_fileDialogInternal.fileManager.fileNameBuffer[0] = '\0';
        }        
    }

    void setCurrentPath(const std::string& aPath) {
        m_fileDialogInternal.fileManager.m_currentPath = aPath;
    }

    std::string getCurrentDir() {
        char buffer[1024 + 1] = "\0";
        GetCurrentDir(buffer, 1024);
        return std::string(buffer);
    }

    void getFileDateAndSize(const std::string& aFilePathName, const FileType& aFileType, std::string& aoDate, size_t& aoSize) {
        m_fileDialogInternal.fileManager.mp_fileSystem->getFileDateAndSize(aFilePathName, aFileType, aoDate, aoSize);
    }

    // an entry straight in the file list, as a scan would give it
    void addEntry(const std::string& aFileNameExt, FileType::ContentType aContentType, size_t aFileSize, const std::string& aFileModifDate) {
        auto infosPtr           = FileInfos::Create();
        infosPtr->fileNameExt   = aFileNameExt;
        infosPtr->fileType      = FileType(aContentType, false);
        infosPtr->fileSize      = aFileSize;
        infosPtr->fileModifDate = aFileModifDate;
        infosPtr->finalizeFileTypeParsing(1U);
        m_fileDialogInternal.fileManager.m_fileList.push_back(infosPtr);
    }

    // sorts the file list on a field (0 name, 1 type, 2 size, 3 date) in a direction, returns the first entry name
    std::string sortAndGetFirst(FileManager::SortingFieldEnum aField, size_t aFieldIdx, bool aAscending) {
        auto& fileManager                        = m_fileDialogInternal.fileManager;
        fileManager.sortingField                 = aField;
        fileManager.sortingDirection[aFieldIdx]  = aAscending;
        fileManager.sortFields(m_fileDialogInternal);
        return fileManager.m_fileList.empty() ? std::string() : fileManager.m_fileList.front()->fileNameExt;
    }

    // ---- selection : the entries are the displayed list (m_fileList and m_filteredFileList), in their display order ----
    void setListedEntries(const std::vector<std::string>& aDirectories, const std::vector<std::string>& aFiles) {
        auto& fileManager = m_fileDialogInternal.fileManager;
        fileManager.m_fileList.clear();
        fileManager.m_filteredFileList.clear();
        for (const auto& name : aDirectories) {
            auto infosPtr         = FileInfos::Create();
            infosPtr->fileNameExt = name;
            infosPtr->fileType    = FileType(FileType::ContentType::Directory, false);
            fileManager.m_fileList.push_back(infosPtr);
            fileManager.m_filteredFileList.push_back(infosPtr);
        }
        for (const auto& name : aFiles) {
            auto infosPtr         = FileInfos::Create();
            infosPtr->fileNameExt = name;
            infosPtr->fileType    = FileType(FileType::ContentType::File, false);
            infosPtr->finalizeFileTypeParsing(1U);
            fileManager.m_fileList.push_back(infosPtr);
            fileManager.m_filteredFileList.push_back(infosPtr);
        }
    }

    // the entry leaves the displayed list (filtered out), it stays in the file list
    void hideEntry(const std::string& aName) {
        auto& filtered = m_fileDialogInternal.fileManager.m_filteredFileList;
        for (auto it = filtered.begin(); it != filtered.end(); ++it) {
            if ((*it)->fileNameExt == aName) {
                filtered.erase(it);
                return;
            }
        }
    }

    void setSelectionMax(int32_t aCountSelectionMax) {
        m_fileDialogInternal.getDialogConfigRef().countSelectionMax = aCountSelectionMax;
    }

    void setDirectoryMode(bool aIsDirectoryMode) {
        m_fileDialogInternal.fileManager.dialogDirectoryMode = aIsDirectoryMode;
    }

    void click(const std::string& aName, bool aIsCtrlDown, bool aIsShiftDown) {
        for (const auto& infosPtr : m_fileDialogInternal.fileManager.m_fileList) {
            if (infosPtr->fileNameExt == aName) {
                m_fileDialogInternal.fileManager.selectOrDeselectFileName(m_fileDialogInternal, infosPtr, aIsCtrlDown, aIsShiftDown);
                return;
            }
        }
    }

    void selectAll() {
        m_fileDialogInternal.fileManager.selectAllFileNames(m_fileDialogInternal);
    }

    // ---- file system : the backend of the file manager, on the disk ----
    IFileSystem* fileSystem() {
        return m_fileDialogInternal.fileManager.mp_fileSystem.get();
    }

    // a file written at an utf8 path
    static void writeUtf8File(const std::string& aPathFileName) {
#ifdef _IGFD_WIN_
        FILE* filePtr = _wfopen(Utils::UTF8Decode(aPathFileName).c_str(), L"wb");
#else
        FILE* filePtr = fopen(aPathFileName.c_str(), "wb");
#endif
        if (filePtr != nullptr) {
            fputs("for testing", filePtr);
            fclose(filePtr);
        }
    }

    std::set<std::string> selection() const {
        return m_fileDialogInternal.fileManager.m_selectedFileNames;
    }

    std::string fileNameField() const {
        return std::string(m_fileDialogInternal.fileManager.fileNameBuffer);
    }
};
}  // namespace IGFD

#pragma endregion

#pragma region Filtering for .* patterns

bool Test_IGFD_FileManager_Filtering_asterisk_0() {
    IGFD::TestFileManager mgr;
    mgr.addFilter(".*");
    mgr.addFiles({"toto.a", "toto.b","titi.c"});

    if (!mgr.isFileExist("toto.a")) return false;
    if (!mgr.isFileExist("toto.b")) return false;
    if (!mgr.isFileExist("titi.c")) return false;

    return true;
}

bool Test_IGFD_FileManager_Filtering_asterisk_1() {
    IGFD::TestFileManager mgr;
    mgr.addFilter(".*.*");
    mgr.addFiles({"toto.a.b", "toto.b.c", "titi.c"});

    if (!mgr.isFileExist("toto.a.b")) return false;
    if (!mgr.isFileExist("toto.b.c")) return false;
    if (mgr.isFileExist("titi.c")) return false;

    return true;
}

bool Test_IGFD_FileManager_Filtering_asterisk_2() {
    IGFD::TestFileManager mgr;
    mgr.addFilter(".a.*");
    mgr.addFiles({"toto.a.b", "toto.b.c", "titi.a.c"});

    if (!mgr.isFileExist("toto.a.b")) return false;
    if (mgr.isFileExist("toto.b.c")) return false;
    if (!mgr.isFileExist("titi.a.c")) return false;

    return true;
}

bool Test_IGFD_FileManager_Filtering_asterisk_3() {
    IGFD::TestFileManager mgr;
    mgr.addFilter(".*.b");
    mgr.addFiles({"toto.a.b", "toto.c.b", "titi.a.bb"});

    if (!mgr.isFileExist("toto.a.b")) return false;
    if (!mgr.isFileExist("toto.c.b")) return false;
    if (mgr.isFileExist("titi.a.bb")) return false;

    return true;
}

#pragma endregion

#pragma region Filtering Divers

bool Test_IGFD_FileManager_Filtering_divers_0() {
    IGFD::TestFileManager mgr;
    mgr.addFilter(".a.b");
    mgr.addFiles({"toto.a.b", "toto.b.c", "titi.a.c"});

    if (!mgr.isFileExist("toto.a.b")) return false;
    if (mgr.isFileExist("toto.b.c")) return false;
    if (mgr.isFileExist("titi.a.c")) return false;

    return true;
}

bool Test_IGFD_FileManager_Filtering_divers_1() {
    IGFD::TestFileManager mgr;
    mgr.addFilter("{.filters, .a.b}");
    mgr.addFiles({"toto.a.filters", "titi.a.b", "toto.c.a.b", "tata.t.o", "toto.filters"});

    if (!mgr.isFileExist("toto.filters")) return false;
    if (!mgr.isFileExist("titi.a.b")) return false;
    if (!mgr.isFileExist("toto.c.a.b")) return false;
    if (mgr.isFileExist("tata.t.o")) return false;
    if (!mgr.isFileExist("toto.a.filters")) return false;

    return true;
}

bool Test_IGFD_FileManager_Filtering_divers_2() {
    IGFD::TestFileManager mgr;
    mgr.addFilter("Shader files{.glsl,.comp,.vert,.frag}");
    mgr.addFiles({"toto.comp", "titi.vert", "toto.frag", "tata.glsl"});

    if (!mgr.isFileExist("toto.comp")) return false;
    if (!mgr.isFileExist("titi.vert")) return false;
    if (!mgr.isFileExist("toto.frag")) return false;
    if (!mgr.isFileExist("tata.glsl")) return false;
    if (mgr.getSelectedFilter().getFirstFilter() != ".glsl") return false;

    return true;
}

#pragma endregion

#pragma region Filtering Sensitive/Insensitive case

// issue #140
bool Test_IGFD_FileManager_Filtering_sensitive_case_0() {
    IGFD::TestFileManager mgr;
    mgr.addFilter(".cpp");
    mgr.addFiles({"toto.cpp", "titi.CPP"});

    if (!mgr.isFileExist("toto.cpp")) return false;
    if (mgr.isFileExist("titi.CPP")) return false;

    return true;
}

// issue #140
bool Test_IGFD_FileManager_Filtering_sensitive_case_1() {
    IGFD::TestFileManager mgr;
    mgr.addFilter(".CPP");
    mgr.addFiles({"toto.cpp", "titi.CPP"});

    if (mgr.isFileExist("toto.cpp")) return false;
    if (!mgr.isFileExist("titi.CPP")) return false;

    return true;
}

// issue #140
bool Test_IGFD_FileManager_Filtering_insensitive_case_0() {
    IGFD::TestFileManager mgr;
    mgr.useFlags(ImGuiFileDialogFlags_CaseInsensitiveExtentionFiltering);
    mgr.addFilter(".cpp");
    mgr.addFiles({"toto.cpp", "titi.CPP"});

    if (!mgr.isFileExist("toto.cpp")) return false;
    if (!mgr.isFileExist("titi.CPP")) return false;

    return true;
}

// issue #140
bool Test_IGFD_FileManager_Filtering_insensitive_case_1() {
    IGFD::TestFileManager mgr;
    mgr.useFlags(ImGuiFileDialogFlags_CaseInsensitiveExtentionFiltering);
    mgr.addFilter(".CPP");
    mgr.addFiles({"toto.cpp", "titi.CPP"});

    if (!mgr.isFileExist("toto.cpp")) return false;
    if (!mgr.isFileExist("titi.CPP")) return false;

    return true;
}

#pragma endregion

#pragma region FileInfos searchForExts

bool Test_IGFD_FileManager_FileInfos_SearchForExts_0() {
    auto infos_ptr = IGFD::FileInfos::Create();
    infos_ptr->fileType.setContent(IGFD::FileType::ContentType::File);
    const std::string& filters = ".png,.gif,.jpg";
    infos_ptr->fileNameExt = "toto_0.png";
    if (!infos_ptr->finalizeFileTypeParsing(1)) return false;
    if (!infos_ptr->searchForExts(filters, false)) return false;
    infos_ptr->fileNameExt = "toto_0.0.png";
    if (!infos_ptr->finalizeFileTypeParsing(1)) return false;
    if (!infos_ptr->searchForExts(filters, false)) return false;

    return true;
}

#pragma endregion

#pragma region getResultingFilePathName

// ensure #144
bool Test_IGFD_FileManager_GetResultingFilePathName_issue_144() {
    IGFD::TestFileManager mgr;
    auto& fd = mgr.getFileDialogInternal();
    mgr.setInput("toto.cpp");
    if (fd.fileManager.getResultingFileName(fd, IGFD_ResultMode_AddIfNoFileExt) != "toto.cpp") return false;
    mgr.createDirectoryOnDisk("TITI");
    const std::string& existing_path_file = "TITI" + IGFD::Utils::GetPathSeparator() + "toto.cpp ";
    mgr.createFileOnDisk(existing_path_file);
    mgr.setInput(existing_path_file);
    if (fd.fileManager.getResultingFilePathName(fd, IGFD_ResultMode_AddIfNoFileExt) != existing_path_file) return false;
    return true;
}

// ensure #184
bool Test_IGFD_FileManager_GetResultingFilePathName_issue_184() {
    IGFD::TestFileManager mgr;
    auto& fd = mgr.getFileDialogInternal();
    mgr.setInput("toto.cpp");
    if (fd.fileManager.getResultingFileName(fd, IGFD_ResultMode_AddIfNoFileExt) != "toto.cpp") return false;
    mgr.createFileOnDisk("toto.cpp");  // we create a local file toto.cpp
    mgr.createDirectoryOnDisk("TITI");
    const std::string& exisitng_path      = mgr.getCurrentDir() + IGFD::Utils::GetPathSeparator() + "TITI";
    const std::string& existing_path_file = exisitng_path + IGFD::Utils::GetPathSeparator() + "toto.cpp";
    mgr.createFileOnDisk(existing_path_file);  // we crate also a local file toto.cpp in the dir TITI
    mgr.setInput("toto.cpp");                  // we select the file toto.cpp
    mgr.setCurrentPath(exisitng_path);         // in the dir TITI
    // but we must ensure than the returned file path is TITI/toto.cpp and not the toto.cpp from the current dir
    if (fd.fileManager.getResultingFilePathName(fd, IGFD_ResultMode_AddIfNoFileExt) != existing_path_file) return false;
    return true;
}

#pragma endregion

#pragma region sortFields

namespace {

// a list whose ".." would never come first by its own name, size or date (natural sort or not)
void fillParentDirFixture(IGFD::TestFileManager& aoMgr) {
    aoMgr.addEntry("1", IGFD::FileType::ContentType::Directory, 0U, "2001/01/01 00:00");
    aoMgr.addEntry("-dir", IGFD::FileType::ContentType::Directory, 0U, "1999/01/01 00:00");
    aoMgr.addEntry("..", IGFD::FileType::ContentType::Directory, 0U, "2000/01/01 00:00");
    aoMgr.addEntry("zz", IGFD::FileType::ContentType::Directory, 0U, "2002/01/01 00:00");
    aoMgr.addEntry("a.txt", IGFD::FileType::ContentType::File, 10U, "1998/01/01 00:00");
    aoMgr.addEntry("b.cpp", IGFD::FileType::ContentType::File, 20U, "2003/01/01 00:00");
}

// ".." is the first entry for every sorted field, in both directions
bool isParentDirAlwaysFirst(ImGuiFileDialogFlags aFlags) {
    using Field = IGFD::FileManager::SortingFieldEnum;
    const Field fields[]       = {Field::FIELD_FILENAME, Field::FIELD_TYPE, Field::FIELD_SIZE, Field::FIELD_DATE};
    for (size_t fieldIdx = 0; fieldIdx < 4U; ++fieldIdx) {
        for (const bool ascending : {true, false}) {
            IGFD::TestFileManager mgr;
            mgr.useFlags(aFlags);
            fillParentDirFixture(mgr);
            if (mgr.sortAndGetFirst(fields[fieldIdx], fieldIdx, ascending) != "..") return false;
        }
    }
    return true;
}

}  // namespace

// ".." stays on top whatever the sort (see issue 223), with the standard sort
bool Test_IGFD_FileManager_SortFields_ParentDirFirst_0() {
    return isParentDirAlwaysFirst(ImGuiFileDialogFlags_None);
}

// ".." stays on top whatever the sort (see issue 223), with the natural sort
bool Test_IGFD_FileManager_SortFields_ParentDirFirst_1() {
    return isParentDirAlwaysFirst(ImGuiFileDialogFlags_NaturalSorting);
}

#pragma endregion

#pragma region getFileDateAndSize

// the date of an entry is read even when its utf8 name holds non-ascii chars (see issue 231)
bool Test_IGFD_FileManager_GetFileDateAndSize_Unicode_0() {
    IGFD::TestFileManager mgr;
    const std::string unicodeDir = "unicode_dir_\xC3\xA9\xE4\xB8\xAD";  // utf8 of "unicode_dir_" + e acute + a cjk char
    mgr.createDirectoryOnDisk(unicodeDir);
    std::string date;
    size_t size = 0U;
    mgr.getFileDateAndSize(unicodeDir, IGFD::FileType(IGFD::FileType::ContentType::Directory, false), date, size);
    if (date.empty()) return false;
    return true;
}

#pragma endregion

#pragma region configureDialog

// the extension of config.filePathName preselects the matching filter, wherever it is in the list
bool Test_IGFD_FileManager_ConfigureDialog_FilePathName_0() {
    const std::string filters = ".cpp,.h,.gltf";
    const std::string expectedFilter = ".gltf";
    IGFD::FileDialogConfig config;
    config.filePathName = std::string("meshs") + IGFD::Utils::GetPathSeparator() + "scene" + expectedFilter;
    IGFD::FileDialogInternal fd;
    fd.configureDialog("key", "title", filters.c_str(), config);
    if (fd.filterManager.getSelectedFilter().title != expectedFilter) return false;
    return true;
}

namespace {

// opens a dialog on aFilters with aFilePathName and returns the title of the preselected filter
std::string selectedFilterTitle(const std::string& aFilters, const std::string& aFilePathName, ImGuiFileDialogFlags aFlags) {
    IGFD::FileDialogConfig config;
    config.filePathName = aFilePathName;
    config.flags = aFlags;
    IGFD::FileDialogInternal fd;
    fd.configureDialog("key", "title", aFilters.c_str(), config);
    return fd.filterManager.getSelectedFilter().title;
}

}  // namespace

// a collection covering the extension of filePathName is preselected
bool Test_IGFD_FileManager_ConfigureDialog_FilePathName_2() {
    const std::string collectionTitle = "Sound";
    const std::string filters = ".cpp," + collectionTitle + "{.sf2,.sfz}";
    if (selectedFilterTitle(filters, "banks/piano.sfz", ImGuiFileDialogFlags_None) != collectionTitle) return false;
    return true;
}

// a regex filter covering the file name of filePathName is preselected
bool Test_IGFD_FileManager_ConfigureDialog_FilePathName_3() {
    const std::string regexFilter = "((scene.+[.]gltf))";
    const std::string filters = ".cpp," + regexFilter;
    if (selectedFilterTitle(filters, "meshs/scene_01.gltf", ImGuiFileDialogFlags_None) != regexFilter) return false;
    return true;
}

// an asterisk filter (it becomes a regex) covering the extension of filePathName is preselected
bool Test_IGFD_FileManager_ConfigureDialog_FilePathName_4() {
    const std::string asteriskFilter = ".sf*";
    const std::string filters = ".cpp," + asteriskFilter;
    if (selectedFilterTitle(filters, "banks/piano.sfz", ImGuiFileDialogFlags_None) != asteriskFilter) return false;
    return true;
}

// a multi level extension filter covering filePathName is preselected
bool Test_IGFD_FileManager_ConfigureDialog_FilePathName_5() {
    const std::string multiLevelFilter = ".mesh.gltf";
    const std::string filters = ".cpp," + multiLevelFilter;
    if (selectedFilterTitle(filters, "meshs/scene.mesh.gltf", ImGuiFileDialogFlags_None) != multiLevelFilter) return false;
    return true;
}

// the case of the extension follows the case insensitive filtering flag
bool Test_IGFD_FileManager_ConfigureDialog_FilePathName_6() {
    const std::string firstFilter = ".cpp";
    const std::string lowerFilter = ".sfz";
    const std::string filters = firstFilter + "," + lowerFilter;
    const std::string upperFile = "banks/piano.SFZ";
    if (selectedFilterTitle(filters, upperFile, ImGuiFileDialogFlags_CaseInsensitiveExtentionFiltering) != lowerFilter) return false;
    if (selectedFilterTitle(filters, upperFile, ImGuiFileDialogFlags_None) != firstFilter) return false;
    return true;
}

// a filePathName covered by no filter falls back to the first filter
bool Test_IGFD_FileManager_ConfigureDialog_FilePathName_7() {
    const std::string firstFilter = ".cpp";
    const std::string filters = firstFilter + ",.h";
    if (selectedFilterTitle(filters, "meshs/scene.gltf", ImGuiFileDialogFlags_None) != firstFilter) return false;
    return true;
}

// without filePathName, the first filter of the list is selected
bool Test_IGFD_FileManager_ConfigureDialog_FilePathName_1() {
    const std::string filters = ".cpp,.h,.gltf";
    const std::string firstFilter = ".cpp";
    IGFD::FileDialogConfig config;
    config.path = "meshs";
    IGFD::FileDialogInternal fd;
    fd.configureDialog("key", "title", filters.c_str(), config);
    if (fd.filterManager.getSelectedFilter().title != firstFilter) return false;
    return true;
}

#pragma endregion

#pragma region configureDialog defaultFilterIdx

namespace {

// opens aFd on aFilters with aDefaultFilterIdx (and an optional filePathName) and returns the title of the preselected filter
std::string selectedFilterTitleByIdx(IGFD::FileDialogInternal& aoFd, const char* aFilters, int32_t aDefaultFilterIdx, const std::string& aFilePathName) {
    IGFD::FileDialogConfig config;
    config.defaultFilterIdx = aDefaultFilterIdx;
    config.filePathName     = aFilePathName;
    aoFd.configureDialog("key", "title", aFilters, config);
    return aoFd.filterManager.getSelectedFilter().title;
}

std::string selectedFilterTitleByIdx(const char* aFilters, int32_t aDefaultFilterIdx) {
    IGFD::FileDialogInternal fd;
    return selectedFilterTitleByIdx(fd, aFilters, aDefaultFilterIdx, "");
}

}  // namespace

// the index designates the item of the combo, first, middle and last
bool Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_0() {
    const char* filters = ".sf2,.sfz,.SF2,.SFZ";
    if (selectedFilterTitleByIdx(filters, 0) != ".sf2") return false;
    if (selectedFilterTitleByIdx(filters, 1) != ".sfz") return false;
    if (selectedFilterTitleByIdx(filters, 3) != ".SFZ") return false;
    return true;
}

// a collection is one item of the combo
bool Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_1() {
    const std::string collectionTitle = "Sound";
    const std::string filters = ".cpp," + collectionTitle + "{.sf2,.sfz},.h";
    if (selectedFilterTitleByIdx(filters.c_str(), 1) != collectionTitle) return false;
    if (selectedFilterTitleByIdx(filters.c_str(), 2) != ".h") return false;
    return true;
}

// a regex filter is one item of the combo
bool Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_2() {
    const std::string regexFilter = "((scene.+[.]gltf))";
    const std::string filters = ".cpp," + regexFilter;
    if (selectedFilterTitleByIdx(filters.c_str(), 1) != regexFilter) return false;
    return true;
}

// -1 means no index : the first filter as before
bool Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_3() {
    const char* filters = ".cpp,.h,.gltf";
    if (selectedFilterTitleByIdx(filters, -1) != ".cpp") return false;
    return true;
}

// an index out of range falls back to the first filter
bool Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_4() {
    const char* filters = ".cpp,.h,.gltf";
    if (selectedFilterTitleByIdx(filters, 3) != ".cpp") return false;
    if (selectedFilterTitleByIdx(filters, -2) != ".cpp") return false;
    return true;
}

// the index wins over the filter covering filePathName
bool Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_5() {
    const char* filters = ".cpp,.h,.gltf";
    IGFD::FileDialogInternal fd;
    if (selectedFilterTitleByIdx(fd, filters, 1, "meshs/scene.gltf") != ".h") return false;
    return true;
}

// the index wins over the filter remembered from the last opening, and without index the memory comes back
bool Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_6() {
    const char* filters = ".cpp,.h,.gltf";
    IGFD::FileDialogInternal fd;
    if (selectedFilterTitleByIdx(fd, filters, 2, "") != ".gltf") return false;
    if (selectedFilterTitleByIdx(fd, filters, 1, "") != ".h") return false;   // the index overrides the remembered .gltf
    if (selectedFilterTitleByIdx(fd, filters, -1, "") != ".h") return false;  // no index : the remembered .h stays
    return true;
}

// in directory mode (no filters) the index has no effect
bool Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_7() {
    IGFD::FileDialogInternal fd;
    if (!selectedFilterTitleByIdx(fd, nullptr, 1, "").empty()) return false;
    if (!fd.fileManager.dialogDirectoryMode) return false;
    return true;
}

#pragma endregion

#pragma region Selection

namespace {
typedef std::set<std::string> NameSet;
}  // namespace

// ctrl toggles : a selected entry can always be removed, even at the max, a new one is added below the max only
bool Test_IGFD_FileManager_Selection_Ctrl_0() {
    IGFD::TestFileManager mgr;
    mgr.setListedEntries({}, {"a.txt", "b.txt", "c.txt"});
    mgr.setSelectionMax(2);
    mgr.click("a.txt", false, false);
    mgr.click("b.txt", true, false);
    if (mgr.selection() != NameSet({"a.txt", "b.txt"})) return false;
    mgr.click("c.txt", true, false);  // at the max
    if (mgr.selection() != NameSet({"a.txt", "b.txt"})) return false;
    mgr.click("a.txt", true, false);  // removed at the max
    if (mgr.selection() != NameSet({"b.txt"})) return false;
    if (mgr.fileNameField() != "b.txt") return false;  // the field shows the remaining one
    mgr.click("c.txt", true, false);
    if (mgr.selection() != NameSet({"b.txt", "c.txt"})) return false;
    mgr.click("b.txt", true, false);
    mgr.click("c.txt", true, false);
    if (!mgr.selection().empty() || !mgr.fileNameField().empty()) return false;
    return true;
}

// with a single selection, ctrl and shift clicks are plain clicks
bool Test_IGFD_FileManager_Selection_Ctrl_1() {
    IGFD::TestFileManager mgr;
    mgr.setListedEntries({}, {"a.txt", "b.txt", "c.txt"});
    mgr.setSelectionMax(1);
    mgr.click("a.txt", false, false);
    mgr.click("b.txt", true, false);
    if (mgr.selection() != NameSet({"b.txt"})) return false;
    mgr.click("c.txt", false, true);
    if (mgr.selection() != NameSet({"c.txt"})) return false;
    return true;
}

// shift selects the displayed range from the anchor, which stays ; the directories stay out in file mode
bool Test_IGFD_FileManager_Selection_Shift_0() {
    IGFD::TestFileManager mgr;
    mgr.setListedEntries({"..", "dir"}, {"a.txt", "b.txt", "c.txt", "d.txt"});
    mgr.setSelectionMax(0);  // infinite
    mgr.click("b.txt", false, false);
    mgr.click("d.txt", false, true);
    if (mgr.selection() != NameSet({"b.txt", "c.txt", "d.txt"})) return false;
    mgr.click("a.txt", false, true);  // the anchor is still b
    if (mgr.selection() != NameSet({"a.txt", "b.txt"})) return false;
    mgr.click("..", false, true);  // up to the top : the directories are skipped
    if (mgr.selection() != NameSet({"a.txt", "b.txt"})) return false;
    if (mgr.fileNameField() != "2 files Selected") return false;
    return true;
}

// in directory mode the range takes the directories, never . nor ..
bool Test_IGFD_FileManager_Selection_Shift_1() {
    IGFD::TestFileManager mgr;
    mgr.setDirectoryMode(true);
    mgr.setListedEntries({"..", "d1", "d2", "d3"}, {});
    mgr.setSelectionMax(0);  // infinite
    mgr.click("d1", false, false);
    mgr.click("d3", false, true);
    if (mgr.selection() != NameSet({"d1", "d2", "d3"})) return false;
    mgr.click("..", false, true);
    if (mgr.selection() != NameSet({"d1"})) return false;
    return true;
}

// the max cuts the far end of the range, the anchor side is kept
bool Test_IGFD_FileManager_Selection_Shift_2() {
    IGFD::TestFileManager mgr;
    mgr.setListedEntries({}, {"a.txt", "b.txt", "c.txt", "d.txt"});
    mgr.setSelectionMax(2);
    mgr.click("b.txt", false, false);
    mgr.click("d.txt", false, true);
    if (mgr.selection() != NameSet({"b.txt", "c.txt"})) return false;
    mgr.click("d.txt", false, false);
    mgr.click("a.txt", false, true);
    if (mgr.selection() != NameSet({"c.txt", "d.txt"})) return false;
    return true;
}

// the range only walks the displayed entries ; without the anchor in the view, it is a plain click
bool Test_IGFD_FileManager_Selection_Shift_3() {
    IGFD::TestFileManager mgr;
    mgr.setListedEntries({}, {"a.txt", "hidden.h", "b.txt", "c.txt"});
    mgr.setSelectionMax(0);  // infinite
    mgr.hideEntry("hidden.h");
    mgr.click("a.txt", false, false);
    mgr.click("c.txt", false, true);
    if (mgr.selection() != NameSet({"a.txt", "b.txt", "c.txt"})) return false;
    mgr.hideEntry("a.txt");  // the anchor leaves the view
    mgr.click("c.txt", false, true);
    if (mgr.selection() != NameSet({"c.txt"})) return false;
    return true;
}

// ctrl + A selects what the mouse can select among the displayed entries (the directories only in directory mode, never . nor ..), up to the max
bool Test_IGFD_FileManager_Selection_All_0() {
    IGFD::TestFileManager mgr;
    mgr.setListedEntries({".", "..", "dir"}, {"a.txt", "b.txt", "c.txt"});
    mgr.setSelectionMax(0);  // infinite
    mgr.click("a.txt", false, false);
    mgr.selectAll();
    if (mgr.selection() != NameSet({"a.txt", "b.txt", "c.txt"})) return false;
    mgr.setSelectionMax(2);
    mgr.selectAll();
    if (mgr.selection() != NameSet({"a.txt", "b.txt"})) return false;
    mgr.setSelectionMax(1);
    mgr.selectAll();
    if (mgr.selection() != NameSet({"a.txt"})) return false;
    if (mgr.fileNameField() != "a.txt") return false;
    mgr.setDirectoryMode(true);
    mgr.setSelectionMax(0);
    mgr.selectAll();
    if (mgr.selection() != NameSet({"dir", "a.txt", "b.txt", "c.txt"})) return false;
    mgr.setSelectionMax(2);
    mgr.selectAll();
    if (mgr.selection() != NameSet({"dir", "a.txt"})) return false;
    return true;
}

#pragma endregion

#pragma region Resulting paths

namespace {

// a dialog whose state the tests set directly, no imgui frame
class TestPathsDialog : public IGFD::FileDialog {
public:
    IGFD::FileDialogInternal& internal() {
        return m_fileDialogInternal;
    }
};

// a selected entry, as a click would give it
void selectEntry(IGFD::FileManager& aoFileManager, const std::string& aName, IGFD::FileType::ContentType aContentType) {
    auto infosPtr         = IGFD::FileInfos::Create();
    infosPtr->fileNameExt = aName;
    infosPtr->fileType    = IGFD::FileType(aContentType, false);
    aoFileManager.selectFileName(infosPtr);
}

}  // namespace

// a current path ending with the separator (a root) never gets a second one, a plain path gets one
bool Test_IGFD_FileManager_ResultingPaths_File_0() {
    const auto& separator = IGFD::Utils::GetPathSeparator();
    const std::string paths[] = {"base" + separator, "base"};
    for (const auto& currentPath : paths) {
        const std::string expected = "base" + separator + "a.txt";
        IGFD::TestFileManager mgr;
        auto& fd = mgr.getFileDialogInternal();
        mgr.setCurrentPath(currentPath);
        mgr.setInput("a.txt");
        if (fd.fileManager.getResultingFilePathName(fd, IGFD_ResultMode_AddIfNoFileExt) != expected) return false;
        mgr.setListedEntries({}, {"a.txt"});
        mgr.setSelectionMax(0);  // infinite
        mgr.click("a.txt", false, false);
        const auto selection = fd.fileManager.getResultingSelection(fd, IGFD_ResultMode_AddIfNoFileExt);
        if ((selection.size() != 1U) || (selection.at("a.txt") != expected)) return false;
    }
    return true;
}

// in directory mode the chosen directory is appended once : to the path, and to the selection
bool Test_IGFD_FileManager_ResultingPaths_Directory_0() {
    const auto& separator = IGFD::Utils::GetPathSeparator();
    const std::string paths[] = {"base" + separator, "base"};
    for (const auto& currentPath : paths) {
        const std::string expected = "base" + separator + "d1";
        IGFD::TestFileManager mgr;
        auto& fd = mgr.getFileDialogInternal();
        mgr.setDirectoryMode(true);
        mgr.setCurrentPath(currentPath);
        mgr.setListedEntries({"d1", "d2"}, {});
        mgr.setSelectionMax(0);  // infinite
        mgr.click("d1", false, false);
        if (fd.fileManager.getResultingPath() != expected) return false;
        const auto selection = fd.fileManager.getResultingSelection(fd, IGFD_ResultMode_AddIfNoFileExt);
        if ((selection.size() != 1U) || (selection.at("d1") != expected)) return false;  // not base/d1/d1
    }
    return true;
}

// getFilePathName gives the chosen directory in directory mode (the current one without selection), the file in file mode
bool Test_IGFD_FileManager_ResultingPaths_Directory_1() {
    const auto& separator = IGFD::Utils::GetPathSeparator();
    TestPathsDialog dialog;
    auto& fileManager = dialog.internal().fileManager;
    fileManager.dialogDirectoryMode = true;
    fileManager.setCurrentPath("base");
    if (dialog.getFilePathName() != "base") return false;
    selectEntry(fileManager, "d1", IGFD::FileType::ContentType::Directory);
    if (dialog.getFilePathName() != ("base" + separator + "d1")) return false;
    TestPathsDialog fileDialog;
    auto& filesManager = fileDialog.internal().fileManager;
    filesManager.dialogDirectoryMode = false;
    filesManager.setCurrentPath("base");
    selectEntry(filesManager, "a.txt", IGFD::FileType::ContentType::File);
    if (fileDialog.getFilePathName() != ("base" + separator + "a.txt")) return false;
    return true;
}

#pragma endregion

#pragma region File system

namespace {

// the entry of a scan, nullptr when missing
const IGFD::FileInfos* findScanned(const std::vector<IGFD::FileInfos>& aEntries, const std::string& aNameExt) {
    for (const auto& entry : aEntries) {
        if (entry.fileNameExt == aNameExt) {
            return &entry;
        }
    }
    return nullptr;
}

}  // namespace

// utf8 names beyond the code page : the directory exists, opens, and its scan gives the names back in utf8 with their types
bool Test_IGFD_FileManager_FileSystem_Unicode_0() {
    IGFD::TestFileManager mgr;
    auto* fsPtr               = mgr.fileSystem();
    const auto& separator     = IGFD::Utils::GetPathSeparator();
    const std::string base    = mgr.getCurrentDir() + separator + "igfd_fs_\xC3\xA9t\xC3\xA9_\xE6\x97\xA5\xE6\x9C\xAC";  // ete with accents, nihon
    const std::string subDir  = "sub_\xC3\xBC";
    const std::string file    = "fichier_\xC3\xBC.txt";
    fsPtr->createDirectoryIfNotExist(base);
    fsPtr->createDirectoryIfNotExist(base + separator + subDir);
    IGFD::TestFileManager::writeUtf8File(base + separator + file);
    if (!fsPtr->isDirectoryExist(base) || !fsPtr->isDirectoryCanBeOpened(base) || !fsPtr->isDirectory(base)) return false;
    if (!fsPtr->isFileExist(base + separator + file)) return false;
    const auto entries     = fsPtr->scanDirectory(base);
    const auto* subDirPtr  = findScanned(entries, subDir);
    const auto* filePtr    = findScanned(entries, file);
    if ((subDirPtr == nullptr) || !subDirPtr->fileType.isDir()) return false;
    if ((filePtr == nullptr) || !filePtr->fileType.isFile()) return false;
    return true;
}

// a file is not a directory, a directory is not a file, a missing path is neither ; a trailing separator is accepted
bool Test_IGFD_FileManager_FileSystem_Exist_0() {
    IGFD::TestFileManager mgr;
    auto* fsPtr            = mgr.fileSystem();
    const auto& separator  = IGFD::Utils::GetPathSeparator();
    const std::string dir  = mgr.getCurrentDir() + separator + "igfd_fs_exist";
    const std::string file = dir + separator + "file.txt";
    fsPtr->createDirectoryIfNotExist(dir);
    IGFD::TestFileManager::writeUtf8File(file);
    if (!fsPtr->isDirectoryExist(dir) || fsPtr->isFileExist(dir)) return false;
    if (!fsPtr->isFileExist(file) || fsPtr->isDirectoryExist(file)) return false;
    if (!fsPtr->isDirectoryExist(dir + separator)) return false;
    const std::string missing = dir + separator + "missing";
    if (fsPtr->isDirectoryExist(missing) || fsPtr->isFileExist(missing) || fsPtr->isDirectoryCanBeOpened(missing)) return false;
    return true;
}

// a directory name is never interpreted (spaces, $, parentheses), one level is created, never its missing parents
bool Test_IGFD_FileManager_FileSystem_CreateDirectory_0() {
    IGFD::TestFileManager mgr;
    auto* fsPtr               = mgr.fileSystem();
    const auto& separator     = IGFD::Utils::GetPathSeparator();
    const std::string special = mgr.getCurrentDir() + separator + "igfd fs $(echo x) [y]";
    fsPtr->createDirectoryIfNotExist(special);
    if (!fsPtr->isDirectoryExist(special)) return false;
    const std::string orphan = mgr.getCurrentDir() + separator + "igfd_fs_missing_parent" + separator + "child";
    if (fsPtr->createDirectoryIfNotExist(orphan)) return false;
    if (fsPtr->isDirectoryExist(orphan)) return false;
    return true;
}

#pragma endregion

#pragma region Entry Point

#define IfTestExist(testName) \
    if (aTest == std::string(#testName)) return testName()

bool Test_FileManager(const std::string& aTest) {
    IfTestExist(Test_IGFD_FileManager_Filtering_asterisk_0);
    IfTestExist(Test_IGFD_FileManager_Filtering_asterisk_1);
    IfTestExist(Test_IGFD_FileManager_Filtering_asterisk_2);
    IfTestExist(Test_IGFD_FileManager_Filtering_asterisk_3);
    IfTestExist(Test_IGFD_FileManager_Filtering_divers_0);
    IfTestExist(Test_IGFD_FileManager_Filtering_divers_1);
    IfTestExist(Test_IGFD_FileManager_Filtering_divers_2);
    IfTestExist(Test_IGFD_FileManager_Filtering_sensitive_case_0);
    IfTestExist(Test_IGFD_FileManager_Filtering_sensitive_case_1);
    IfTestExist(Test_IGFD_FileManager_Filtering_insensitive_case_0);
    IfTestExist(Test_IGFD_FileManager_Filtering_insensitive_case_1);
    IfTestExist(Test_IGFD_FileManager_FileInfos_SearchForExts_0);
    IfTestExist(Test_IGFD_FileManager_GetResultingFilePathName_issue_144);
    IfTestExist(Test_IGFD_FileManager_GetResultingFilePathName_issue_184);
    IfTestExist(Test_IGFD_FileManager_SortFields_ParentDirFirst_0);
    IfTestExist(Test_IGFD_FileManager_SortFields_ParentDirFirst_1);
    IfTestExist(Test_IGFD_FileManager_GetFileDateAndSize_Unicode_0);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_FilePathName_0);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_FilePathName_1);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_FilePathName_2);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_FilePathName_3);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_FilePathName_4);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_FilePathName_5);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_FilePathName_6);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_FilePathName_7);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_0);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_1);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_2);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_3);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_4);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_5);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_6);
    IfTestExist(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_7);
    IfTestExist(Test_IGFD_FileManager_Selection_Ctrl_0);
    IfTestExist(Test_IGFD_FileManager_Selection_Ctrl_1);
    IfTestExist(Test_IGFD_FileManager_Selection_Shift_0);
    IfTestExist(Test_IGFD_FileManager_Selection_Shift_1);
    IfTestExist(Test_IGFD_FileManager_Selection_Shift_2);
    IfTestExist(Test_IGFD_FileManager_Selection_Shift_3);
    IfTestExist(Test_IGFD_FileManager_Selection_All_0);
    IfTestExist(Test_IGFD_FileManager_ResultingPaths_File_0);
    IfTestExist(Test_IGFD_FileManager_ResultingPaths_Directory_0);
    IfTestExist(Test_IGFD_FileManager_ResultingPaths_Directory_1);
    IfTestExist(Test_IGFD_FileManager_FileSystem_Unicode_0);
    IfTestExist(Test_IGFD_FileManager_FileSystem_Exist_0);
    IfTestExist(Test_IGFD_FileManager_FileSystem_CreateDirectory_0);
    
    assert(0);

    return false;
}

#pragma endregion
