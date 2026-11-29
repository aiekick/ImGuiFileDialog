cmake_minimum_required(VERSION 3.20)

# the logic tests of imguiMcp : one executable, one ctest by test
project(imguiMcp_Tests CXX)

add_executable(imguiMcp_Tests imguiMcpTests.cpp)
target_link_libraries(imguiMcp_Tests PRIVATE imguiMcp)
set_target_properties(imguiMcp_Tests PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF FOLDER Tests/imguiMcp)

add_test(Test_ImGuiMcp_Recorder_LastFrame "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Recorder_LastFrame")
add_test(Test_ImGuiMcp_Recorder_ItemInfo "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Recorder_ItemInfo")
add_test(Test_ImGuiMcp_Recorder_FindItem "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Recorder_FindItem")
add_test(Test_ImGuiMcp_Recorder_VisibleFirst "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Recorder_VisibleFirst")
add_test(Test_ImGuiMcp_Recorder_ParseTarget "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Recorder_ParseTarget")
add_test(Test_ImGuiMcp_Recorder_PartialLabel "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Recorder_PartialLabel")
add_test(Test_ImGuiMcp_Input_Click "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Input_Click")
add_test(Test_ImGuiMcp_Input_Drag "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Input_Drag")
add_test(Test_ImGuiMcp_Input_Wheel "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Input_Wheel")
add_test(Test_ImGuiMcp_Input_Key "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Input_Key")
add_test(Test_ImGuiMcp_Input_Button "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Input_Button")
add_test(Test_ImGuiMcp_Logs_Order "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Logs_Order")
add_test(Test_ImGuiMcp_Logs_Filter "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Logs_Filter")
add_test(Test_ImGuiMcp_Logs_Bounded "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Logs_Bounded")
add_test(Test_ImGuiMcp_Logs_CoutCapture "${CMAKE_CURRENT_BINARY_DIR}/imguiMcp_Tests" "Test_ImGuiMcp_Logs_CoutCapture")
