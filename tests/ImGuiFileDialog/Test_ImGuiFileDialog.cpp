#include "Test_ImGuiFileDialog.h"
#include "Test_FilterManager.h"
#include "Test_FileManager.h"
#include "Test_FileStyle.h"
#include "Test_Utils.h"
#include "Test_DisplayMode.h"
#include "Test_Thumbnails.h"
#include "Test_SystemIcons.h"
#include "Test_Places.h"

bool Test_ImGuiFileDialog(const std::string& aTest) {
    if (aTest.find("IGFD_FilterManager") != std::string::npos) {
        return Test_FilterManager(aTest);
    } else if (aTest.find("IGFD_FileManager") != std::string::npos) {
        return Test_FileManager(aTest);
    } else if (aTest.find("IGFD_FileStyle") != std::string::npos) {
        return Test_FileStyle(aTest);
    } else if (aTest.find("IGFD_Utils") != std::string::npos) {
        return Test_Utils(aTest);
    } else if (aTest.find("IGFD_DisplayMode") != std::string::npos) {
        return Test_DisplayMode(aTest);
    } else if (aTest.find("IGFD_Thumbnails") != std::string::npos) {
        return Test_Thumbnails(aTest);
    } else if (aTest.find("IGFD_SystemIcons") != std::string::npos) {
        return Test_SystemIcons(aTest);
    } else if (aTest.find("IGFD_Places") != std::string::npos) {
        return Test_Places(aTest);
    }
    return false;
}