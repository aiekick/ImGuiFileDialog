#include "Test_FileStyle.h"

#include <cassert>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include <ImGuiFileDialog/ImGuiFileDialog.h>

////////////////////////////////////////////////////////////////////////////
//// ReplaceString /////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////

bool Test_IGFD_Utils_ReplaceString_0() {
    std::string code = "@FRAGMENT TOTO VA AU ZOO\nfloat f = 0.0;\n";
    if (IGFD::Utils::ReplaceString(code, "FRAG", "TOTO") == false) return false;
    if (code != "@TOTOMENT TOTO VA AU ZOO\nfloat f = 0.0;\n") return false;
    return true;
}

bool Test_IGFD_Utils_ReplaceString_1() {
    std::string code = "@FRAGMENT TOTO VA AU ZOO\nfloat f = 0.0;\n";
    if (IGFD::Utils::ReplaceString(code, "A", "TOTO") == false) return false;
    if (code != "@FRTOTOGMENT TOTO VTOTO TOTOU ZOO\nfloat f = 0.0;\n") return false;
    return true;
}

bool Test_IGFD_Utils_ReplaceString_2() {
    std::string code = "@FRAGMENT TOTO VA AU ZOO\nfloat f = 0.0;\n";
    if (IGFD::Utils::ReplaceString(code, "Y", "TOTO") == true) return false;
    if (code != "@FRAGMENT TOTO VA AU ZOO\nfloat f = 0.0;\n") return false;
    return true;
}

bool Test_IGFD_Utils_ReplaceString_3() {
    std::string code = "@FRAGMENT TOTO VA AU ZOO\nfloat f = 0.0;\n";
    if (IGFD::Utils::ReplaceString(code, "\n", "\n\n", 0) == false) return false;
    if (code != "@FRAGMENT TOTO VA AU ZOO\n\nfloat f = 0.0;\n\n") return false;
    return true;
}

bool Test_IGFD_Utils_ReplaceString_4() {
    std::string code = "@FRAGMENT TOTO VA AU ZOO\nfloat f = 0.0;\n";
    if (IGFD::Utils::ReplaceString(code, "\\", "\n\n") == true) return false;
    if (code != "@FRAGMENT TOTO VA AU ZOO\nfloat f = 0.0;\n") return false;
    return true;
}

// test presence of infinite loop
bool Test_IGFD_Utils_ReplaceString_5() {
    std::string code = "//////";
    if (IGFD::Utils::ReplaceString(code, "/", "/") == true) return false;
    return true;
}

// test recursion growing
bool Test_IGFD_Utils_ReplaceString_6() {
    std::string code = "\n\n\n";
    if (IGFD::Utils::ReplaceString(code, "\n", "\n\n", 0) == false) return false;
    if (code != "\n\n\n\n\n\n") return false;
    code = "\n\n\n";
    if (IGFD::Utils::ReplaceString(code, "\n", "\n\n", 1) == false) return false;
    if (code != "\n\n\n\n\n\n\n\n\n\n\n\n") return false;
    return true;
}

// test recursion reducing
bool Test_IGFD_Utils_ReplaceString_7() {
    std::string code = "//////";
    if (IGFD::Utils::ReplaceString(code, "//", "/", 0) == false) return false;
    if (code != "///") return false;
    code = "//////";
    if (IGFD::Utils::ReplaceString(code, "//", "/", 100) == false) return false;
    if (code != "/") return false;
    return true;
}

////////////////////////////////////////////////////////////////////////////
//// SplitStringToVector // Delimiter char /////////////////////////////////
////////////////////////////////////////////////////////////////////////////

bool Test_IGFD_Utils_SplitStringToVector_delimiter_char_0() {
    std::string code = "TOTO;VA;AU;ZOO";
    auto arr         = IGFD::Utils::SplitStringToVector(code, ';', false);
    if (arr.size() != 4U) return false;
    if (arr[0] != "TOTO") return false;
    if (arr[1] != "VA") return false;
    if (arr[2] != "AU") return false;
    if (arr[3] != "ZOO") return false;
    return true;
}

bool Test_IGFD_Utils_SplitStringToVector_delimiter_char_1() {
    std::string code = "TOTO;VA;AU;;ZOO";
    auto arr         = IGFD::Utils::SplitStringToVector(code, ';', false);
    if (arr.size() != 4U) return false;
    if (arr[0] != "TOTO") return false;
    if (arr[1] != "VA") return false;
    if (arr[2] != "AU") return false;
    if (arr[3] != "ZOO") return false;
    return true;
}

bool Test_IGFD_Utils_SplitStringToVector_delimiter_char_2() {
    std::string code = "TOTO;VA;AU;;ZOO";
    auto arr         = IGFD::Utils::SplitStringToVector(code, ';', true);
    if (arr.size() != 5U) return false;
    if (arr[0] != "TOTO") return false;
    if (arr[1] != "VA") return false;
    if (arr[2] != "AU") return false;
    if (arr[3] != "") return false;
    if (arr[4] != "ZOO") return false;
    return true;
}

bool Test_IGFD_Utils_SplitStringToVector_delimiter_char_3() {
    std::string code = "TOTO:VA;AU;;ZOO";
    auto arr         = IGFD::Utils::SplitStringToVector(code, ';', false);
    if (arr.size() != 3U) return false;
    if (arr[0] != "TOTO:VA") return false;
    if (arr[1] != "AU") return false;
    if (arr[2] != "ZOO") return false;
    return true;
}

////////////////////////////////////////////////////////////////////////////
//// SplitStringToVector // Delimiter std::string //////////////////////////
////////////////////////////////////////////////////////////////////////////

bool Test_IGFD_Utils_SplitStringToVector_delimiter_std_string_0() {
    std::string code = "TOTO##VA##AU##ZOO";
    auto arr         = IGFD::Utils::SplitStringToVector(code, "##", false);
    if (arr.size() != 4U) return false;
    if (arr[0] != "TOTO") return false;
    if (arr[1] != "VA") return false;
    if (arr[2] != "AU") return false;
    if (arr[3] != "ZOO") return false;
    return true;
}

bool Test_IGFD_Utils_SplitStringToVector_delimiter_std_string_1() {
    std::string code = "TOTO##VA##AU####ZOO";
    auto arr         = IGFD::Utils::SplitStringToVector(code, "##", false);
    if (arr.size() != 4U) return false;
    if (arr[0] != "TOTO") return false;
    if (arr[1] != "VA") return false;
    if (arr[2] != "AU") return false;
    if (arr[3] != "ZOO") return false;
    return true;
}

bool Test_IGFD_Utils_SplitStringToVector_delimiter_std_string_2() {
    std::string code = "TOTO##VA##AU####ZOO";
    auto arr         = IGFD::Utils::SplitStringToVector(code, "##", true);
    if (arr.size() != 5U) return false;
    if (arr[0] != "TOTO") return false;
    if (arr[1] != "VA") return false;
    if (arr[2] != "AU") return false;
    if (arr[3] != "") return false;
    if (arr[4] != "ZOO") return false;
    return true;
}

bool Test_IGFD_Utils_SplitStringToVector_delimiter_std_string_3() {
    std::string code = "TOTO:VA##AU####ZOO";
    auto arr         = IGFD::Utils::SplitStringToVector(code, "##", false);
    if (arr.size() != 3U) return false;
    if (arr[0] != "TOTO:VA") return false;
    if (arr[1] != "AU") return false;
    if (arr[2] != "ZOO") return false;
    return true;
}

////////////////////////////////////////////////////////////////////////////
//// Natural Sorting related ///////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////

namespace IGFD {
class TestUtils {
public:
    static bool ExtractNumFromStringAtPos(const std::string& aStr, size_t& aoPos, std::string& aoDigits) {
        return Utils::m_extractNumFromStringAtPos(aStr, aoPos, aoDigits);
    }
};
}  // namespace IGFD

namespace {

// sorts aNames with the natural compare and checks the result is aExpected
bool isNaturallySortedAs(std::vector<std::string> aNames, const std::vector<std::string>& aExpected, bool aInsensitiveCase, bool aDescending) {
    std::sort(aNames.begin(), aNames.end(), [aInsensitiveCase, aDescending](const std::string& aLhs, const std::string& aRhs) -> bool {
        return IGFD::Utils::NaturalCompare(aLhs, aRhs, aInsensitiveCase, aDescending);
    });
    return (aNames == aExpected);
}

}  // namespace

// a number starts on a digit only : no sign, no decimal point, no exponent ; a failed extraction does not move the position
bool Test_IGFD_Utils_ExtractNumFromStringAtPos_0() {
    std::string digits;
    size_t pos = 0;
    for (const auto& text : {"abc", "+2", "-2", ".5", ",5", "e5", "x14", ""}) {
        pos = 0;
        if (IGFD::TestUtils::ExtractNumFromStringAtPos(text, pos, digits)) return false;
        if (pos != 0U) return false;
    }
    return true;
}

// the complete run of digits is extracted, and the position goes right after it
bool Test_IGFD_Utils_ExtractNumFromStringAtPos_1() {
    std::string digits;
    size_t pos = 3;
    if (!IGFD::TestUtils::ExtractNumFromStringAtPos("abc123def", pos, digits)) return false;
    if ((digits != "123") || (pos != 6U)) return false;
    pos = 0;  // "1.10" is the number 1, a char '.', then the number 10
    if (!IGFD::TestUtils::ExtractNumFromStringAtPos("1.10", pos, digits)) return false;
    if ((digits != "1") || (pos != 1U)) return false;
    pos = 2;
    if (!IGFD::TestUtils::ExtractNumFromStringAtPos("1.10", pos, digits)) return false;
    if ((digits != "10") || (pos != 4U)) return false;
    return true;
}

// the leading zeros do not count in the value
bool Test_IGFD_Utils_ExtractNumFromStringAtPos_2() {
    std::string digits;
    size_t pos = 0;
    if (!IGFD::TestUtils::ExtractNumFromStringAtPos("007", pos, digits)) return false;
    if ((digits != "7") || (pos != 3U)) return false;
    pos = 0;
    if (!IGFD::TestUtils::ExtractNumFromStringAtPos("000", pos, digits)) return false;
    if ((digits != "0") || (pos != 3U)) return false;
    return true;
}

// the complete numbers are compared, not their chars (insensitive case, ascending)
bool Test_IGFD_Utils_NaturalCompare_0() {
    const std::vector<std::string> names = {"file10.txt", "file9.txt", "FILE2.txt", "file1.txt", "file100.txt"};
    const std::vector<std::string> expected = {"file1.txt", "FILE2.txt", "file9.txt", "file10.txt", "file100.txt"};
    return isNaturallySortedAs(names, expected, true, false);
}

// descending is the exact reverse of ascending
bool Test_IGFD_Utils_NaturalCompare_1() {
    const std::vector<std::string> names = {"file10.txt", "file9.txt", "FILE2.txt", "file1.txt", "file100.txt"};
    const std::vector<std::string> expected = {"file100.txt", "file10.txt", "file9.txt", "FILE2.txt", "file1.txt"};
    return isNaturallySortedAs(names, expected, true, true);
}

// case sensitive : the upper case letters come first, the numbers stay complete
bool Test_IGFD_Utils_NaturalCompare_2() {
    const std::vector<std::string> names = {"file2", "File10", "file10", "File2"};
    const std::vector<std::string> expected = {"File2", "File10", "file2", "file10"};
    return isNaturallySortedAs(names, expected, false, false);
}

// '.', ',', '+' and '-' are plain chars between the numbers : versions and series sort as expected
bool Test_IGFD_Utils_NaturalCompare_3() {
    if (!isNaturallySortedAs({"v1.10", "v2.0", "v1.9", "v1.2.10", "v1.2.9"}, {"v1.2.9", "v1.2.10", "v1.9", "v1.10", "v2.0"}, true, false)) return false;
    if (!isNaturallySortedAs({"img-10", "img-9", "img-100"}, {"img-9", "img-10", "img-100"}, true, false)) return false;
    if (!isNaturallySortedAs({"v2,10", "v2,5"}, {"v2,5", "v2,10"}, true, false)) return false;
    // no sign : '+' (0x2B) is before '-' (0x2D) as any char
    if (!isNaturallySortedAs({"abc-1", "abc+2"}, {"abc+2", "abc-1"}, true, false)) return false;
    return true;
}

// a name that is the start of another one comes first
bool Test_IGFD_Utils_NaturalCompare_4() {
    const std::vector<std::string> names = {"filed", "file", "filedialog_1", "filedialog", "filedialog_2"};
    const std::vector<std::string> expected = {"file", "filed", "filedialog", "filedialog_1", "filedialog_2"};
    return isNaturallySortedAs(names, expected, true, false);
}

// the same numbers in both directions
bool Test_IGFD_Utils_NaturalCompare_5() {
    const std::vector<std::string> names = {"test2.txt", "test1.txt", "test11.txt"};
    if (!isNaturallySortedAs(names, {"test1.txt", "test2.txt", "test11.txt"}, true, false)) return false;
    if (!isNaturallySortedAs(names, {"test11.txt", "test2.txt", "test1.txt"}, true, true)) return false;
    return true;
}

// equal values with other leading zeros are told apart by the raw names : the order is total and stable
bool Test_IGFD_Utils_NaturalCompare_6() {
    if (!isNaturallySortedAs({"1.5", "1.50", "1.25", "1.05"}, {"1.05", "1.5", "1.25", "1.50"}, true, false)) return false;
    if (!isNaturallySortedAs({"img1", "img001", "img01"}, {"img001", "img01", "img1"}, true, false)) return false;
    if (IGFD::Utils::NaturalCompare("img01", "img01", true, false)) return false;  // a name is never before itself
    return true;
}

// when only one side holds a digit, the chars are compared one by one, both sides stay aligned
bool Test_IGFD_Utils_NaturalCompare_7() {
    // '.' (0x2E) is before '1' (0x31)
    if (!IGFD::Utils::NaturalCompare("a.txt", "a1.txt", true, false)) return false;
    if (IGFD::Utils::NaturalCompare("a1.txt", "a.txt", true, false)) return false;
    // the parent dir ".." is compared as plain chars, it never reads a number
    if (!IGFD::Utils::NaturalCompare("..", "1", true, false)) return false;
    if (IGFD::Utils::NaturalCompare("1", "..", true, false)) return false;
    if (!isNaturallySortedAs({"file2.txt", "file.txt", "file10.txt"}, {"file.txt", "file2.txt", "file10.txt"}, true, false)) return false;
    return true;
}

////////////////////////////////////////////////////////////////////////////
//// ENTRY POINT ///////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////

#define IfTestExist(testName) \
    if (aTest == std::string(#testName)) return testName()

bool Test_Utils(const std::string& aTest) {
    IfTestExist(Test_IGFD_Utils_ReplaceString_0);
    else IfTestExist(Test_IGFD_Utils_ReplaceString_1);
    else IfTestExist(Test_IGFD_Utils_ReplaceString_2);
    else IfTestExist(Test_IGFD_Utils_ReplaceString_3);
    else IfTestExist(Test_IGFD_Utils_ReplaceString_4);
    else IfTestExist(Test_IGFD_Utils_ReplaceString_5);
    else IfTestExist(Test_IGFD_Utils_ReplaceString_6);
    else IfTestExist(Test_IGFD_Utils_ReplaceString_7);

    IfTestExist(Test_IGFD_Utils_SplitStringToVector_delimiter_char_0);
    else IfTestExist(Test_IGFD_Utils_SplitStringToVector_delimiter_char_1);
    else IfTestExist(Test_IGFD_Utils_SplitStringToVector_delimiter_char_2);
    else IfTestExist(Test_IGFD_Utils_SplitStringToVector_delimiter_char_3);

    IfTestExist(Test_IGFD_Utils_SplitStringToVector_delimiter_std_string_0);
    else IfTestExist(Test_IGFD_Utils_SplitStringToVector_delimiter_std_string_1);
    else IfTestExist(Test_IGFD_Utils_SplitStringToVector_delimiter_std_string_2);
    else IfTestExist(Test_IGFD_Utils_SplitStringToVector_delimiter_std_string_3);

    IfTestExist(Test_IGFD_Utils_ExtractNumFromStringAtPos_0);
    else IfTestExist(Test_IGFD_Utils_ExtractNumFromStringAtPos_1);
    else IfTestExist(Test_IGFD_Utils_ExtractNumFromStringAtPos_2);
    else IfTestExist(Test_IGFD_Utils_NaturalCompare_0);
    else IfTestExist(Test_IGFD_Utils_NaturalCompare_1);
    else IfTestExist(Test_IGFD_Utils_NaturalCompare_2);
    else IfTestExist(Test_IGFD_Utils_NaturalCompare_3);
    else IfTestExist(Test_IGFD_Utils_NaturalCompare_4);
    else IfTestExist(Test_IGFD_Utils_NaturalCompare_5);
    else IfTestExist(Test_IGFD_Utils_NaturalCompare_6);
    else IfTestExist(Test_IGFD_Utils_NaturalCompare_7);

    assert(0);

    return false;
}

#pragma endregion
