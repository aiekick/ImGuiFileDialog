#include "Test_FileStyle.h"

#include <cassert>
#include <cstdint>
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

#pragma region Priority

namespace {

// two other styles owned by these tests, distinct from the fixture one
const ImVec4 otherColor  = ImVec4(0.75f, 0.5f, 0.25f, 1.0f);
const ImVec4 thirdColor  = ImVec4(0.125f, 0.25f, 0.375f, 1.0f);

bool hasColor(const std::shared_ptr<IGFD::FileInfos>& apInfosPtr, const ImVec4& aColor) {
    return (apInfosPtr->fileStyle != nullptr) && isSameColor(apInfosPtr->fileStyle->color, aColor);
}

}  // namespace

// when several styles match a file, the first registered one wins, whatever their flags
bool Test_IGFD_FileStyle_Priority_0() {
    IGFD::FilterManager extensionFirst;
    extensionFirst.setFileStyle(IGFD_FileStyleByExtention, ".cpp", fixtureColor, "", nullptr);
    extensionFirst.setFileStyle(IGFD_FileStyleByFullName, "main.cpp", otherColor, "", nullptr);
    auto firstPtr = createFile("main.cpp");
    if (!extensionFirst.fillFileStyle(firstPtr) || !hasColor(firstPtr, fixtureColor)) return false;

    IGFD::FilterManager nameFirst;
    nameFirst.setFileStyle(IGFD_FileStyleByFullName, "main.cpp", otherColor, "", nullptr);
    nameFirst.setFileStyle(IGFD_FileStyleByExtention, ".cpp", fixtureColor, "", nullptr);
    auto secondPtr = createFile("main.cpp");
    if (!nameFirst.fillFileStyle(secondPtr) || !hasColor(secondPtr, otherColor)) return false;
    auto otherPtr = createFile("other.cpp");  // only the extension matches
    if (!nameFirst.fillFileStyle(otherPtr) || !hasColor(otherPtr, fixtureColor)) return false;
    return true;
}

// a style given again is updated and keeps its rank
bool Test_IGFD_FileStyle_Update_0() {
    IGFD::FilterManager mgr;
    mgr.setFileStyle(IGFD_FileStyleByExtention, ".cpp", fixtureColor, "", nullptr);
    mgr.setFileStyle(IGFD_FileStyleByFullName, "main.cpp", otherColor, "", nullptr);
    mgr.setFileStyle(IGFD_FileStyleByExtention, ".cpp", thirdColor, fixtureIcon, nullptr);
    auto entryPtr = createFile("main.cpp");
    if (!mgr.fillFileStyle(entryPtr) || !hasColor(entryPtr, thirdColor)) return false;
    ImVec4 color;
    std::string icon;
    if (!mgr.getFileStyle(IGFD_FileStyleByExtention, ".cpp", &color, &icon, nullptr)) return false;
    if (!isSameColor(color, thirdColor) || (icon != fixtureIcon)) return false;
    return true;
}

#pragma endregion

#pragma region Regex

// a broken regex criteria styles nothing and throws nowhere, the other styles still apply
bool Test_IGFD_FileStyle_Regex_0() {
    IGFD::FilterManager mgr;
    mgr.setFileStyle(IGFD_FileStyleByExtention, "(([a-))", otherColor, "", nullptr);
    mgr.setFileStyle(IGFD_FileStyleByFullName, "(([z-a]))", otherColor, "", nullptr);
    auto brokenPtr = createFile("a.cpp");
    if (mgr.fillFileStyle(brokenPtr)) return false;
    mgr.setFileStyle(IGFD_FileStyleByExtention, "((\\.cpp$))", fixtureColor, "", nullptr);
    auto entryPtr = createFile("a.cpp");
    if (!mgr.fillFileStyle(entryPtr) || !hasFixtureStyle(entryPtr)) return false;
    return true;
}

#pragma endregion

#pragma region Functor

// a functor is called once per file, even without any other style, and wins over the other styles
bool Test_IGFD_FileStyle_Functor_0() {
    IGFD::FilterManager mgr;
    int32_t callCount = 0;
    mgr.setFileStyle([&callCount](const IGFD::FileInfos& aFileInfos, IGFD::FileStyle& aoStyle) {
        ++callCount;
        if (aFileInfos.fileNameExt == "main.cpp") {
            aoStyle.color = otherColor;
            return true;
        }
        return false;
    });
    auto alonePtr = createFile("main.cpp");
    if (!mgr.fillFileStyle(alonePtr) || !hasColor(alonePtr, otherColor) || (callCount != 1)) return false;
    mgr.setFileStyle(IGFD_FileStyleByExtention, ".cpp", fixtureColor, "", nullptr);
    mgr.setFileStyle(IGFD_FileStyleByExtention, ".h", fixtureColor, "", nullptr);
    callCount = 0;
    auto winnerPtr = createFile("main.cpp");
    if (!mgr.fillFileStyle(winnerPtr) || !hasColor(winnerPtr, otherColor) || (callCount != 1)) return false;
    auto keptPtr = createFile("other.cpp");  // the functor answers false : the style stays
    if (!mgr.fillFileStyle(keptPtr) || !hasFixtureStyle(keptPtr) || (callCount != 2)) return false;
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
    else IfTestExist(Test_IGFD_FileStyle_Priority_0);
    else IfTestExist(Test_IGFD_FileStyle_Update_0);
    else IfTestExist(Test_IGFD_FileStyle_Regex_0);
    else IfTestExist(Test_IGFD_FileStyle_Functor_0);

    assert(0);

    return false;
}

#pragma endregion
