#include "Test_FileStyle.h"

#include <cassert>
#include <memory>
#include <string>

#include "ImGuiFileDialog/ImGuiFileDialog.h"

#pragma region Helper

namespace {

// the fixture owns its style, no value is borrowed from the demo app
const ImVec4 fixtureColor = ImVec4(0.25f, 0.5f, 0.75f, 1.0f);
const std::string fixtureIcon = "[ICON]";

// build a file entry the same way the file manager does : set name and type, then parse the extention levels
std::shared_ptr<IGFD::FileInfos> createEntry(const std::string& aFileNameExt, const IGFD::FileType::ContentType& aContentType, const size_t& aMaxDotToExtract) {
    auto infosPtr = IGFD::FileInfos::Create();
    infosPtr->fileNameExt = aFileNameExt;
    infosPtr->fileType = IGFD::FileType(aContentType, false);
    infosPtr->finalizeFileTypeParsing(aMaxDotToExtract);
    return infosPtr;
}

std::shared_ptr<IGFD::FileInfos> createFile(const std::string& aFileNameExt) {
    return createEntry(aFileNameExt, IGFD::FileType::ContentType::File, 1U);
}

bool isSameColor(const ImVec4& aColorA, const ImVec4& aColorB) {
    return (aColorA.x == aColorB.x) && (aColorA.y == aColorB.y) && (aColorA.z == aColorB.z) && (aColorA.w == aColorB.w);
}

// the entry received the fixture style
bool hasFixtureStyle(const std::shared_ptr<IGFD::FileInfos>& apInfosPtr) {
    return (apInfosPtr->fileStyle != nullptr) && isSameColor(apInfosPtr->fileStyle->color, fixtureColor);
}

}  // namespace

#pragma endregion

#pragma region By Extention

// a file whose extention matches the criteria receives the style
bool Test_IGFD_FileStyle_ByExtention_0() {
    IGFD::FilterManager mgr;
    mgr.setFileStyle(IGFD_FileStyleByExtention, ".cpp", fixtureColor, "", nullptr);

    auto filePtr = createFile("toto.cpp");
    if (!mgr.fillFileStyle(filePtr)) {
        return false;
    }
    if (!hasFixtureStyle(filePtr)) {
        return false;
    }

    return true;
}

// a file whose extention does not match the criteria stays unstyled
bool Test_IGFD_FileStyle_ByExtention_1() {
    IGFD::FilterManager mgr;
    mgr.setFileStyle(IGFD_FileStyleByExtention, ".cpp", fixtureColor, "", nullptr);

    auto filePtr = createFile("toto.h");
    if (mgr.fillFileStyle(filePtr)) {
        return false;
    }
    if (filePtr->fileStyle != nullptr) {
        return false;
    }

    return true;
}

// the icon given with the style is carried to the file entry
bool Test_IGFD_FileStyle_ByExtention_2() {
    IGFD::FilterManager mgr;
    mgr.setFileStyle(IGFD_FileStyleByExtention, ".png", fixtureColor, fixtureIcon, nullptr);

    auto filePtr = createFile("picture.png");
    if (!mgr.fillFileStyle(filePtr)) {
        return false;
    }
    if (!hasFixtureStyle(filePtr)) {
        return false;
    }
    if (filePtr->fileStyle->icon != fixtureIcon) {
        return false;
    }

    return true;
}

// a criteria between (( )) is a regex applied on the extention
bool Test_IGFD_FileStyle_ByExtention_3() {
    IGFD::FilterManager mgr;
    mgr.setFileStyle(IGFD_FileStyleByExtention, "((\\.(cpp|c)$))", fixtureColor, "", nullptr);

    auto cppPtr = createFile("toto.cpp");
    auto cPtr = createFile("toto.c");
    auto hPtr = createFile("toto.h");
    auto cxxPtr = createFile("toto.cxx");
    mgr.fillFileStyle(cppPtr);
    mgr.fillFileStyle(cPtr);
    mgr.fillFileStyle(hPtr);
    mgr.fillFileStyle(cxxPtr);

    if (!hasFixtureStyle(cppPtr)) {
        return false;
    }
    if (!hasFixtureStyle(cPtr)) {
        return false;
    }
    if (hPtr->fileStyle != nullptr) {
        return false;
    }
    if (cxxPtr->fileStyle != nullptr) {
        return false;
    }

    return true;
}

// a directory is never styled by extention, even if its name ends like the criteria
bool Test_IGFD_FileStyle_ByExtention_4() {
    IGFD::FilterManager mgr;
    mgr.setFileStyle(IGFD_FileStyleByExtention, ".cpp", fixtureColor, "", nullptr);

    auto dirPtr = createEntry("sources.cpp", IGFD::FileType::ContentType::Directory, 1U);
    if (mgr.fillFileStyle(dirPtr)) {
        return false;
    }
    if (dirPtr->fileStyle != nullptr) {
        return false;
    }

    return true;
}

// a multi level extention criteria applies when the parsing extracts as many levels
bool Test_IGFD_FileStyle_ByExtention_5() {
    IGFD::FilterManager mgr;
    mgr.setFileStyle(IGFD_FileStyleByExtention, ".a.b", fixtureColor, "", nullptr);

    auto twoLevelsPtr = createEntry("toto.a.b", IGFD::FileType::ContentType::File, 2U);
    if (!mgr.fillFileStyle(twoLevelsPtr)) {
        return false;
    }
    if (!hasFixtureStyle(twoLevelsPtr)) {
        return false;
    }

    // with one level extracted, the extention is ".b" only, so ".a.b" cannot match
    auto oneLevelPtr = createEntry("toto.a.b", IGFD::FileType::ContentType::File, 1U);
    if (mgr.fillFileStyle(oneLevelPtr)) {
        return false;
    }

    return true;
}

#pragma endregion

#pragma region Entry Point

#define IfTestExist(testName) \
    if (aTest == std::string(#testName)) return testName()

bool Test_FileStyle(const std::string& aTest) {
    IfTestExist(Test_IGFD_FileStyle_ByExtention_0);
    else IfTestExist(Test_IGFD_FileStyle_ByExtention_1);
    else IfTestExist(Test_IGFD_FileStyle_ByExtention_2);
    else IfTestExist(Test_IGFD_FileStyle_ByExtention_3);
    else IfTestExist(Test_IGFD_FileStyle_ByExtention_4);
    else IfTestExist(Test_IGFD_FileStyle_ByExtention_5);

    assert(0);

    return false;
}

#pragma endregion
