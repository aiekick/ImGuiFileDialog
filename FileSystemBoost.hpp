#pragma once

#include <ImGuiFileDialog/ImGuiFileDialog.h>
#include <boost/filesystem.hpp>
#include <boost/filesystem/fstream.hpp>
#include <iterator>
#include <iostream>

#if defined(__WIN32__) || defined(WIN32) || defined(_WIN32) || defined(__WIN64__) || defined(WIN64) || defined(_WIN64) || defined(_MSC_VER)
#define _IGFD_WIN_
#include <Windows.h>
#elif defined(__linux__) || defined(__FreeBSD__) || defined(__DragonFly__) || defined(__NetBSD__) || defined(__APPLE__) || defined(__EMSCRIPTEN__)
#define _IGFD_UNIX_
#endif

namespace fs = boost::filesystem;

class FileSystemBoost : public IGFD::IFileSystem {
public:
public:
    bool isDirectoryCanBeOpened(const std::string& aName) override {
        bool bExists = false;
        if (!aName.empty()) {
#ifdef _IGFD_WIN_
            std::wstring wname = IGFD::Utils::UTF8Decode(aName.c_str());
            fs::path pathName  = fs::path(wname);
#else   // _IGFD_WIN_
            fs::path pathName = fs::path(aName);
#endif  // _IGFD_WIN_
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
        if (!aName.empty()) {
#ifdef _IGFD_WIN_
            std::wstring wname = IGFD::Utils::UTF8Decode(aName.c_str());
            fs::path pathName  = fs::path(wname);
#else   // _IGFD_WIN_
            fs::path pathName = fs::path(aName);
#endif  // _IGFD_WIN_
            return fs::is_directory(pathName);
        }
        return false;  // this is not a directory!
    }
    bool isFileExist(const std::string& aName) override {
        return fs::is_regular_file(aName);
    }
    bool createDirectoryIfNotExist(const std::string& aName) override {
        bool res = false;
        if (!aName.empty()) {
            if (!isDirectoryExist(aName)) {
#ifdef _IGFD_WIN_
                std::wstring wname = IGFD::Utils::UTF8Decode(aName.c_str());
                fs::path pathName  = fs::path(wname);
                res                = fs::create_directory(pathName);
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
                    std::cout << "Error creating directory " << aName << std::endl;
                }
            }
        }
        return res;
    }

    std::vector<IGFD::PathDisplayedName> getDevicesList() override {
        std::vector<IGFD::PathDisplayedName> res;
#ifdef _IGFD_WIN_
        const DWORD mydrives = 2048;
        char lpBuffer[2048];
#define mini(lhs, rhs) (((lhs) < (rhs)) ? (lhs) : (rhs))
        const DWORD countChars = mini(GetLogicalDriveStringsA(mydrives, lpBuffer), 2047);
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
                if (GetVolumeInformationW(wpath.c_str(), szVolumeName, 2048, NULL, NULL, NULL, NULL, 0)) {
                    path_name.second = IGFD::Utils::UTF8Encode(szVolumeName);
                }
                res.push_back(path_name);
            }
        }
#endif  // _IGFD_WIN_
        return res;
    }

    IGFD::Utils::PathStruct parsePathFileName(const std::string& aPathFileName) override {
        IGFD::Utils::PathStruct res;
        if (aPathFileName.empty()) return res;
        auto fsPath = fs::path(aPathFileName);
        if (fs::is_directory(fsPath)) {
            res.name = "";
            res.path = fsPath.string();
            res.isOk = true;
        } else if (fs::is_regular_file(fsPath)) {
            res.name = fsPath.filename().string();
            res.path = fsPath.parent_path().string();
            res.isOk = true;
        }
        return res;
    }

    std::vector<IGFD::FileInfos> scanDirectory(const std::string& aPath) override {
        std::vector<IGFD::FileInfos> res;
        try {
            const fs::path fspath(aPath);
            IGFD::FileType fstype = IGFD::FileType(IGFD::FileType::ContentType::Directory, fs::is_symlink(fs::status(fspath)));
            {
                IGFD::FileInfos file_two_dot;
                file_two_dot.filePath    = aPath;
                file_two_dot.fileNameExt = "..";
                file_two_dot.fileType    = fstype;
                res.push_back(file_two_dot);
            }
            const auto& dir_iter = fs::directory_iterator(fspath);
            for (const auto& file : dir_iter) {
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
                    auto fileNameExt = file.path().filename().string();
                    {
                        IGFD::FileInfos _file;
                        _file.filePath    = aPath;
                        _file.fileNameExt = fileNameExt;
                        _file.fileType    = fileType;
                        res.push_back(_file);
                    }
                }
            }
        } catch (const std::exception& ex) {
            std::cout << ex.what() << std::endl;
        }
        return res;
    }
    bool isDirectory(const std::string& aFilePathName) override {
        return fs::is_directory(aFilePathName);
    }
    void getFileDateAndSize(const std::string& aFilePathName, const IGFD::FileType& aFileType, std::string& aoDate, size_t& aoSize) override {
        namespace fs = boost::filesystem;
		fs::path fpath(aFilePathName);
		// date
		size_t len{};
		std::time_t cftime = fs::last_write_time(fpath);
		static char timebuf[100];
		if (std::strftime(timebuf, sizeof(timebuf), DateTimeFormat, std::localtime(&cftime))) {
			aoDate.assign(timebuf);
		}
		// size
		if (!aFileType.isDir()) {
			try {
				aoSize = static_cast<size_t>(fs::file_size(fpath));
			}
			catch (const fs::filesystem_error&) {
				aoSize = 0; // fallback en cas d'erreur
			}
		}
    }

    bool readFileBytes(const std::string& aPathFileName, std::vector<uint8_t>& aoBytes) override {
        aoBytes.clear();
        try {
            boost::filesystem::ifstream stream(boost::filesystem::path(aPathFileName), std::ios::binary);
            if (!stream.is_open()) {
                return false;
            }
            aoBytes.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
            return true;
        } catch (const std::exception&) {
            aoBytes.clear();
        }
        return false;
    }
};

#define FILE_SYSTEM_OVERRIDE FileSystemBoost
