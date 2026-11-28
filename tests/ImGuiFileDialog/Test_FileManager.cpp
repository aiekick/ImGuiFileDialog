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
    
    assert(0);

    return false;
}

#pragma endregion
