cmake_minimum_required(VERSION 3.20)
cmake_policy(SET CMP0079 NEW) # for line 67

set(PROJECT ImGuiFileDialog_DemoApp)
project(${PROJECT} CXX)
enable_language(C CXX)

option(USE_TESTS "Enable tests" ON)
option(USE_VISUAL_TESTS "Enable visual tests" ON)

option(USE_DIRENT_FILESYSTEM "Enable the default filesystem with dirent" ON)
option(USE_STD_FILESYSTEM "Enable std::filesystem use for path and ImGuiFileDialog" OFF)
option(USE_BOOST_FILESYSTEM "Enable the demo of custom filesystem here with boost" OFF)

option(USE_CXX_STANDARD_20 "Enable cxx standard 20 for test forward-compatibilty" OFF)

option(USE_DEMO_MCP "Enable the MCP server of the demo (ezMcp of ezlibs) : an MCP client sees and drives the demo" OFF)
option(USE_CODE_COVERAGE "Enable the LLVM code coverage of ImGuiFileDialog (clang only, ezlibs coverage module)" OFF)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set_property(GLOBAL PROPERTY PREDEFINED_TARGETS_FOLDER meta)

## some defines for debug mode (before 3rdparty.cmake)
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -D_DEBUG")

set(FINAL_BIN_DIR ${CMAKE_SOURCE_DIR}/bin)
set(CMAKE_PDB_OUTPUT_DIRECTORY "${FINAL_BIN_DIR}/debug")

set(CMAKE_INSTALL_PREFIX .)
set(CMAKE_INSTALL_BINDIR .)

if(NOT CMAKE_DEBUG_POSTFIX)
  set(CMAKE_DEBUG_POSTFIX _debug)
endif()

if (${CMAKE_SYSTEM_NAME} STREQUAL "Android")
	set(USE_STD_FILESYSTEM ON CACHE BOOL "" FORCE)
endif()

if (UNIX)
	option(USE_LEAK_SANITIZER "Enable the Leak Sanitizer" OFF)
endif()

if(USE_CXX_STANDARD_20)
	# we can keep the old const char* everywhere
	if (MSVC)
		add_compile_options(/Zc:char8_t-)
	else()
		add_compile_options(-fno-char8_t)
	endif()
endif()

include(cmake/3rdparty.cmake)

if (USE_BOOST_FILESYSTEM)
	add_definitions(-DCUSTOM_FILESYSTEM_INCLUDE="${CMAKE_CURRENT_SOURCE_DIR}/FileSystemBoost.hpp")
endif()

set(ORIGINAL_CMAKE_CXX_FLAGS ${CMAKE_CXX_FLAGS})

set(FILESYSTEM_TYPE)
if(USE_STD_FILESYSTEM)
	set(FILESYSTEM_TYPE "STD")
elseif(USE_BOOST_FILESYSTEM)
	set(FILESYSTEM_TYPE "BOOST")
else()
	set(USE_DIRENT_FILESYSTEM ON CACHE BOOL "" FORCE)
	set(FILESYSTEM_TYPE "DIRENT")
endif()

if (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    add_definitions(-DMSVC)
	if(USE_CXX_STANDARD_20)
		set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /std:c++20")
	elseif(USE_STD_FILESYSTEM)
		set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /std:c++17")
	else()
		set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /std:c++11")
	endif()
else()
	if(USE_CXX_STANDARD_20)
		set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++20")
	elseif(USE_STD_FILESYSTEM)
		set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++17")
	else()
		set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11")
	endif()
endif()

add_definitions(${GLFW_DEFINITIONS})
add_definitions(-DIMGUI_DISABLE_OBSOLETE_FUNCTIONS)
add_definitions(-DCUSTOM_IMWIDGETS_CONFIG="${CMAKE_CURRENT_SOURCE_DIR}/src/headers/CustomImWidgetsConfig.h")
add_definitions(-D_CRT_SECURE_NO_WARNINGS)

if (USE_BOOST_FILESYSTEM)
	file(GLOB BOOST_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/FileSystemBoost.hpp)
	source_group(src\\Boost FILES ${BOOST_SOURCES})
elseif (USE_STD_FILESYSTEM)
	add_definitions(-DUSE_STD_FILESYSTEM)
endif()

file(GLOB_RECURSE PROJECT_SRC_FILES ${CMAKE_SOURCE_DIR}/src/*.*)
source_group(TREE ${CMAKE_SOURCE_DIR}/src PREFIX src FILES ${PROJECT_SRC_FILES})

file(GLOB_RECURSE CMAKE_SOURCES ${CMAKE_SOURCE_DIR}/cmake/*.*)
source_group(cmake FILES ${CMAKE_SOURCES})
		
if (${CMAKE_SYSTEM_NAME} STREQUAL "Android") 
	file(GLOB MAIN_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/mainAndroid.cpp)
	file(GLOB IMGUIIMPL_SOURCES 
		${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/imgui/backends/imgui_impl_android.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/imgui/backends/imgui_impl_android.h
		${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/imgui/backends/imgui_impl_opengl3.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/imgui/backends/imgui_impl_opengl3.h
		${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c)
else()
	file(GLOB MAIN_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/mainWinLinuxMacos.cpp)
	file(GLOB IMGUIIMPL_SOURCES 
		${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/imgui/backends/imgui_impl_glfw.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/imgui/backends/imgui_impl_glfw.h
		${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/imgui/backends/imgui_impl_opengl3.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/imgui/backends/imgui_impl_opengl3.h)
endif()

source_group(src FILES ${MAIN_SOURCES})
source_group(src\\ImGuiImpl FILES ${IMGUIIMPL_SOURCES})

include_directories(
	${GLM_INCLUDE_DIR}
	${PLOG_INCLUDE_DIR}
	${GLFW_INCLUDE_DIR}
	${GLAD_INCLUDE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}
	${IMGUI_INCLUDE_DIR}
	${IMWIDGETS_INCLUDE_DIR}
	${OPENGL_INCLUDE_DIR}
	${BOOST_FILESYSTEM_INCLUDE_DIRS}
)

if (USE_TESTS)
	add_definitions(-DNEED_TO_BE_PUBLIC_FOR_TESTS)
endif()

if (USE_LEAK_SANITIZER)
	add_compile_options(-fexceptions -pthread -ldl -lGL -Wall -g -fsanitize=undefined -fno-sanitize-recover -fsanitize=float-cast-overflow -fsanitize=leak -fsanitize=address -fsanitize-address-use-after-scope -fstack-protector -fstack-protector-all)
	add_link_options(-fexceptions -pthread -ldl -lGL -Wall -g -fsanitize=undefined -fno-sanitize-recover -fsanitize=float-cast-overflow -fsanitize=leak -fsanitize=address -fsanitize-address-use-after-scope -fstack-protector -fstack-protector-all)
endif()

# the coverage lane of ezlibs : the lib, the demo and the tests are instrumented (3rdparty is not),
# cov_ImGuiFileDialog writes build/Tests/ImGuiFileDialog/lcov.info, restricted to the lib folder
if (USE_CODE_COVERAGE)
	include(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/ezlibs/tests/coverage/EzCoverage.cmake)
	ezCoverage_enableFlags()
	add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/ezlibs/tests/coverage) # the forceCover tool
	ezCoverage_addSubsystem(ImGuiFileDialog ${CMAKE_CURRENT_SOURCE_DIR}/ImGuiFileDialog)
endif()

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ImGuiFileDialog)

target_link_libraries(ImGuiFileDialog PRIVATE
	${IMGUI_LIBRARIES}
	${IMWIDGETS_LIBRARIES}
	${BOOST_FILESYSTEM_LIBRARIES}
	${GLAD_LIBRARIES} # the gpu provider of the demo (OpenGLGpuProvider.hpp) is compiled in the lib
)

set(SOURCES 
	${RES_SOURCES}
	${RES_WIDGETS}
	${MAIN_SOURCES}
	${BOOST_SOURCES}
	${CMAKE_SOURCES}
	${PROJECT_SRC_FILES}
	${IMGUIIMPL_SOURCES})

if (${CMAKE_SYSTEM_NAME} STREQUAL "Android") 
	add_library(${PROJECT} SHARED ${SOURCES})
else()
	add_executable(${PROJECT} ${SOURCES})
endif()

if (LINUX)
	target_link_libraries(${PROJECT} PRIVATE X11)
endif()

target_compile_definitions(ImGuiFileDialog PRIVATE -DCUSTOM_IMGUIFILEDIALOG_CONFIG="${CMAKE_CURRENT_SOURCE_DIR}/src/headers/CustomImGuiFileDialogConfig.h")
target_compile_definitions(${PROJECT} PRIVATE -DCUSTOM_IMGUIFILEDIALOG_CONFIG="${CMAKE_CURRENT_SOURCE_DIR}/src/headers/CustomImGuiFileDialogConfig.h")

if (USE_DEMO_MCP)
	# the MCP server of the demo : the imguiMcp component, its capture reads the opengl framebuffer (OpenGLMcpGpuProvider.hpp)
	add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/ImGuiMcp)
	target_compile_definitions(imguiMcp PRIVATE -DCUSTOM_IMGUI_MCP_GPU_PROVIDER_INCLUDE="${CMAKE_CURRENT_SOURCE_DIR}/OpenGLMcpGpuProvider.hpp")
	target_link_libraries(imguiMcp PRIVATE ${GLAD_LIBRARIES})
	# the own widgets of the lib (its file list selectable) give their label to the hooks only when it is built with the define too
	target_compile_definitions(ImGuiFileDialog PRIVATE IMGUI_ENABLE_TEST_ENGINE)
	target_compile_definitions(${PROJECT} PRIVATE USE_DEMO_MCP)
	target_include_directories(${PROJECT} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/ezlibs/include)  # ezArgs, for --mcp
	target_link_libraries(${PROJECT} PRIVATE imguiMcp)
endif()

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_INSTALL_PREFIX "${CMAKE_SOURCE_DIR}")
install(TARGETS ${PROJECT} DESTINATION ${CMAKE_INSTALL_PREFIX})

if(UNIX)
    target_compile_options(${PROJECT} PUBLIC -Wno-unknown-pragmas)
endif()

set_target_properties(${PROJECT} PROPERTIES OUTPUT_NAME "${PROJECT}_${CMAKE_SYSTEM_NAME}_${FILESYSTEM_TYPE}_FS")

if (USE_STD_FILESYSTEM)
	set(CMAKE_CXX_STANDARD 17)
	set_target_properties(${PROJECT} PROPERTIES CXX_STANDARD 17)
	set_target_properties(ImGuiFileDialog PROPERTIES CXX_STANDARD 17)
	set_target_properties(imgui PROPERTIES CXX_STANDARD 17)
	message("USE C++17 and std::filesystem")
else()
	set(CMAKE_CXX_STANDARD 11)
	set_target_properties(${PROJECT} PROPERTIES CXX_STANDARD 11)
	set_target_properties(ImGuiFileDialog PROPERTIES CXX_STANDARD 11)
	set_target_properties(imgui PROPERTIES CXX_STANDARD 11)
	if (USE_BOOST_FILESYSTEM)
		message("USE C++11 and BOOST as demo custom filesystem")
	else()
		message("USE C++11 and DIRENT")
	endif()
endif()

if(USE_CXX_STANDARD_20)
	set(CMAKE_CXX_STANDARD 20)
	set_target_properties(${PROJECT} PROPERTIES CXX_STANDARD 20)
	set_target_properties(ImGuiFileDialog PROPERTIES CXX_STANDARD 20)
	set_target_properties(imgui PROPERTIES CXX_STANDARD 20)
endif()

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}")
install(TARGETS ${PROJECT} DESTINATION ${CMAKE_INSTALL_PREFIX})

if(${CMAKE_SYSTEM_NAME} STREQUAL "Android")
target_link_libraries(${PROJECT} PRIVATE
	${IMGUI_LIBRARIES}
	${IMWIDGETS_LIBRARIES}
	${BOOST_FILESYSTEM_LIBRARIES}
	ImGuiFileDialog
	android
	EGL
	GLESv3
	log)
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../..
  ${ANDROID_NDK}/sources/android/native_app_glue)
else()
target_link_libraries(${PROJECT} PRIVATE
	${OPENGL_LIBRARIES}
	${GLFW_LIBRARIES}
	${GLAD_LIBRARIES}
	${IMGUI_LIBRARIES}
	${IMWIDGETS_LIBRARIES}
	ImGuiFileDialog)
endif()

target_include_directories(ImGuiFileDialog PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}
)

if (USE_TESTS)
	enable_testing()
	add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/tests)
	if (USE_DEMO_MCP)
		add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/ImGuiMcp/tests)  # the logic tests of the imguiMcp component
	endif()
endif()

set_target_properties(${PROJECT} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${FINAL_BIN_DIR}")
set_target_properties(${PROJECT} PROPERTIES RUNTIME_OUTPUT_DIRECTORY_DEBUG "${FINAL_BIN_DIR}")
set_target_properties(${PROJECT} PROPERTIES RUNTIME_OUTPUT_DIRECTORY_RELEASE "${FINAL_BIN_DIR}")

if (USE_VISUAL_TESTS)
	if(${CMAKE_SYSTEM_NAME} STREQUAL "Android")
		# need to test it on android
	else()
		add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/visualTests)
	endif()
endif()