cmake_minimum_required(VERSION 3.20)

set(PROJECT ImGuiFileDialog_Test)
enable_language(CXX)
project(${PROJECT} CXX)

file(GLOB_RECURSE PROJECT_TEST_SRC_RECURSE 
	${CMAKE_CURRENT_SOURCE_DIR}/*.cpp 
	${CMAKE_CURRENT_SOURCE_DIR}/*.h 
)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${PROJECT_TEST_SRC_RECURSE})

add_executable(${PROJECT} 
	${PROJECT_TEST_SRC_RECURSE}
)

target_link_libraries(${PROJECT} PRIVATE
	ImGuiFileDialog
)

set_target_properties(${PROJECT} PROPERTIES FOLDER Tests/UnitTesting)

# the thumbnails engine is tested too, its textures go to a fake gpu
target_compile_definitions(${PROJECT} PRIVATE USE_THUMBNAILS)
target_compile_definitions(${PROJECT} PRIVATE -DCUSTOM_GPU_PROVIDER_INCLUDE="${CMAKE_CURRENT_SOURCE_DIR}/ImGuiFileDialog/FakeGpuProvider.hpp")
# the system icons cache too, with a fake provider (the windows provider is tested directly)
target_compile_definitions(${PROJECT} PRIVATE USE_SYSTEM_ICONS)
target_compile_definitions(${PROJECT} PRIVATE -DCUSTOM_SYSTEM_ICON_PROVIDER_INCLUDE="${CMAKE_CURRENT_SOURCE_DIR}/ImGuiFileDialog/FakeSystemIconProvider.hpp")

# the logic of the MCP server of the demo (src/mcp) : its recorder also gives imgui the hooks of IMGUI_ENABLE_TEST_ENGINE
if (USE_DEMO_MCP)
	target_sources(${PROJECT} PRIVATE
		${CMAKE_SOURCE_DIR}/src/mcp/DemoMcpRecorder.cpp
		${CMAKE_SOURCE_DIR}/src/mcp/DemoMcpInput.cpp)
	target_compile_definitions(${PROJECT} PRIVATE USE_DEMO_MCP IMGUI_ENABLE_TEST_ENGINE)
	target_include_directories(${PROJECT} PRIVATE ${CMAKE_SOURCE_DIR}/3rdparty/ezlibs/include)
	if (WIN32)
		target_link_libraries(${PROJECT} PRIVATE ws2_32)
	endif()
endif()

#############################################################
#############################################################
#############################################################

include_directories("../src")

function(SetTest arg)
  add_test("${arg}" "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT}" "${arg}")
endfunction()

## Test_IGFD_FilterManager -- Simple Filters
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_0)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_1)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_2)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_3)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_4)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_5)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_6)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_7)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_8)

## Test_IGFD_FilterManager -- Collection Filters
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_0)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_1)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_2)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_3)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_4)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_5)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_6)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_7)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_8)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_9)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_10)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_11)

## Test_IGFD_FilterManager -- Simple Regex Filters
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_Regex_0)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_Regex_1)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_Regex_2)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_Regex_3)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_Regex_4)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_Regex_5)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_Regex_6)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_Regex_7)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_Regex_8)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_Regex_9)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Simple_Regex_10)

## Test_IGFD_FilterManager -- Collection Regex Filters
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Regex_0)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Regex_1)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Regex_2)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Regex_3)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Regex_4)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Regex_5)

## Test_IGFD_FilterManager -- Divers Filters
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Divers_0)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Divers_1)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Divers_2)
SetTest(Test_IGFD_FilterManager_ParseFilters_Filters_Divers_3)

## Test_IGFD_FilterManager -- ReplaceExtentionWithCurrentFilter
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_0)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_1)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_2)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_3)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_4)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_5)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_6)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_7)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_8)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_9)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_10)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_11)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_12)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_13)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_14)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_15)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_16)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_17)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_18)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_19)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_20)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_21)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_22)
SetTest(Test_IGFD_FilterManager_ReplaceExtentionWithCurrentFilterIfNeeded_23)

## Test_IGFD_FilterManager -- FilterInfos -- transformAsteriskBasedFilterToRegex
SetTest(Test_IGFD_FilterManager_FilterInfos_transformAsteriskBasedFilterToRegex_0)

## Test_IGFD_FilterManager
SetTest(Test_IGFD_FilterManager_IsCoveredByFilters_0)
SetTest(Test_IGFD_FilterManager_IsCoveredByFilters_1)

## Test_IGFD_FileManager -- Filtering Asterisk
SetTest(Test_IGFD_FileManager_Filtering_asterisk_0)
SetTest(Test_IGFD_FileManager_Filtering_asterisk_1)
SetTest(Test_IGFD_FileManager_Filtering_asterisk_2)
SetTest(Test_IGFD_FileManager_Filtering_asterisk_3)

## Test_IGFD_FileManager -- Filtering Divers
SetTest(Test_IGFD_FileManager_Filtering_divers_0)
SetTest(Test_IGFD_FileManager_Filtering_divers_1)
SetTest(Test_IGFD_FileManager_Filtering_divers_2)

## Test_IGFD_FileManager -- Filtering Sensitive/Insenstive case
SetTest(Test_IGFD_FileManager_Filtering_sensitive_case_0)
SetTest(Test_IGFD_FileManager_Filtering_sensitive_case_1)
SetTest(Test_IGFD_FileManager_Filtering_insensitive_case_0)
SetTest(Test_IGFD_FileManager_Filtering_insensitive_case_1)

## Test_IGFD_FileManager -- FileInfos SearchForExts
SetTest(Test_IGFD_FileManager_FileInfos_SearchForExts_0)

## Test_IGFD_FileManager -- GetResultingFilePathName
SetTest(Test_IGFD_FileManager_GetResultingFilePathName_issue_144)
SetTest(Test_IGFD_FileManager_GetResultingFilePathName_issue_184)

## Test_IGFD_FileManager -- sortFields
SetTest(Test_IGFD_FileManager_SortFields_ParentDirFirst_0)
SetTest(Test_IGFD_FileManager_SortFields_ParentDirFirst_1)

## Test_IGFD_FileManager -- getFileDateAndSize
SetTest(Test_IGFD_FileManager_GetFileDateAndSize_Unicode_0)

## Test_IGFD_FileManager -- configureDialog
SetTest(Test_IGFD_FileManager_ConfigureDialog_FilePathName_0)
SetTest(Test_IGFD_FileManager_ConfigureDialog_FilePathName_1)
SetTest(Test_IGFD_FileManager_ConfigureDialog_FilePathName_2)
SetTest(Test_IGFD_FileManager_ConfigureDialog_FilePathName_3)
SetTest(Test_IGFD_FileManager_ConfigureDialog_FilePathName_4)
SetTest(Test_IGFD_FileManager_ConfigureDialog_FilePathName_5)
SetTest(Test_IGFD_FileManager_ConfigureDialog_FilePathName_6)
SetTest(Test_IGFD_FileManager_ConfigureDialog_FilePathName_7)

## Test_IGFD_FileManager -- configureDialog defaultFilterIdx (#234)
SetTest(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_0)
SetTest(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_1)
SetTest(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_2)
SetTest(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_3)
SetTest(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_4)
SetTest(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_5)
SetTest(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_6)
SetTest(Test_IGFD_FileManager_ConfigureDialog_DefaultFilterIdx_7)

## Test_IGFD_FileStyle
SetTest(Test_IGFD_FileStyle_ByExtention_0)
SetTest(Test_IGFD_FileStyle_ByExtention_1)
SetTest(Test_IGFD_FileStyle_ByExtention_2)
SetTest(Test_IGFD_FileStyle_ByExtention_3)
SetTest(Test_IGFD_FileStyle_ByExtention_4)
SetTest(Test_IGFD_FileStyle_ByExtention_5)

## Test_IGFD_Utils -- ReplaceString
SetTest(Test_IGFD_Utils_ReplaceString_0)
SetTest(Test_IGFD_Utils_ReplaceString_1)
SetTest(Test_IGFD_Utils_ReplaceString_2)
SetTest(Test_IGFD_Utils_ReplaceString_3)
SetTest(Test_IGFD_Utils_ReplaceString_4)
SetTest(Test_IGFD_Utils_ReplaceString_5)
SetTest(Test_IGFD_Utils_ReplaceString_6)
SetTest(Test_IGFD_Utils_ReplaceString_7)

## Test_IGFD_Utils -- SplitStringToVector delimiter char
SetTest(Test_IGFD_Utils_SplitStringToVector_delimiter_char_0)
SetTest(Test_IGFD_Utils_SplitStringToVector_delimiter_char_1)
SetTest(Test_IGFD_Utils_SplitStringToVector_delimiter_char_2)
SetTest(Test_IGFD_Utils_SplitStringToVector_delimiter_char_3)

## Test_IGFD_Utils -- SplitStringToVector delimiter std::string
SetTest(Test_IGFD_Utils_SplitStringToVector_delimiter_std_string_0)
SetTest(Test_IGFD_Utils_SplitStringToVector_delimiter_std_string_1)
SetTest(Test_IGFD_Utils_SplitStringToVector_delimiter_std_string_2)
SetTest(Test_IGFD_Utils_SplitStringToVector_delimiter_std_string_3)

## Test_IGFD_Utils -- Natural Sorting related : ExtractNumFromStringAtPos
SetTest(Test_IGFD_Utils_ExtractNumFromStringAtPos_0)
SetTest(Test_IGFD_Utils_ExtractNumFromStringAtPos_1)
SetTest(Test_IGFD_Utils_ExtractNumFromStringAtPos_2)

## Test_IGFD_Utils -- Natural Sorting related : NaturalCompare
SetTest(Test_IGFD_Utils_NaturalCompare_0)
SetTest(Test_IGFD_Utils_NaturalCompare_1)
SetTest(Test_IGFD_Utils_NaturalCompare_2)
SetTest(Test_IGFD_Utils_NaturalCompare_3)
SetTest(Test_IGFD_Utils_NaturalCompare_4)
SetTest(Test_IGFD_Utils_NaturalCompare_5)
SetTest(Test_IGFD_Utils_NaturalCompare_6)
SetTest(Test_IGFD_Utils_NaturalCompare_7)

## Test_IGFD_DisplayMode -- view modes and zoom ladder
SetTest(Test_IGFD_DisplayMode_Ladder_0)
SetTest(Test_IGFD_DisplayMode_Ladder_1)
SetTest(Test_IGFD_DisplayMode_Ladder_2)
SetTest(Test_IGFD_DisplayMode_Internal_0)
SetTest(Test_IGFD_DisplayMode_Internal_1)
SetTest(Test_IGFD_DisplayMode_Internal_2)

## Test_IGFD_Thumbnails -- read through the file system, decode, eviction
SetTest(Test_IGFD_Thumbnails_ReadFileBytes_0)
SetTest(Test_IGFD_Thumbnails_Decode_0)
SetTest(Test_IGFD_Thumbnails_Decode_1)
SetTest(Test_IGFD_Thumbnails_Decode_2)
SetTest(Test_IGFD_Thumbnails_Decode_3)
SetTest(Test_IGFD_Thumbnails_Evict_0)
SetTest(Test_IGFD_Thumbnails_Evict_1)
SetTest(Test_IGFD_Thumbnails_Gpu_0)
SetTest(Test_IGFD_Thumbnails_Gpu_1)
SetTest(Test_IGFD_Thumbnails_Gpu_2)
SetTest(Test_IGFD_SystemIcons_SizeBucket_0)
SetTest(Test_IGFD_SystemIcons_Cache_0)
SetTest(Test_IGFD_SystemIcons_Cache_1)
SetTest(Test_IGFD_SystemIcons_Cache_2)
SetTest(Test_IGFD_SystemIcons_Cache_3)
SetTest(Test_IGFD_SystemIcons_Cache_4)
SetTest(Test_IGFD_SystemIcons_TypeName_0)
if (WIN32)
	SetTest(Test_IGFD_SystemIcons_Win_0)
	SetTest(Test_IGFD_SystemIcons_Win_1)
endif()

## Test_DemoMcp -- the MCP server of the demo
if (USE_DEMO_MCP)
	SetTest(Test_DemoMcp_Recorder_LastFrame)
	SetTest(Test_DemoMcp_Recorder_ItemInfo)
	SetTest(Test_DemoMcp_Recorder_FindItem)
	SetTest(Test_DemoMcp_Recorder_VisibleFirst)
	SetTest(Test_DemoMcp_Recorder_ParseTarget)
	SetTest(Test_DemoMcp_Recorder_PartialLabel)
	SetTest(Test_DemoMcp_Input_Click)
	SetTest(Test_DemoMcp_Input_Drag)
	SetTest(Test_DemoMcp_Input_Wheel)
	SetTest(Test_DemoMcp_Input_Key)
	SetTest(Test_DemoMcp_Input_Button)
endif()
