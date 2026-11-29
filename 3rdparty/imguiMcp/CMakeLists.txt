cmake_minimum_required(VERSION 3.20)

project(imguiMcp CXX)

# imguiMcp : an MCP server inside a dear imgui app (see imguiMcp.h)
# the app gives :
#  - a target named imgui : it is built with IMGUI_ENABLE_TEST_ENGINE here, its hooks are implemented by imguiMcpRecorder.cpp
#  - optionally CUSTOM_IMGUI_MCP_GPU_PROVIDER_INCLUDE on the imguiMcp target, for the capture tool

add_library(imguiMcp STATIC
	imguiMcp.cpp
	imguiMcp.h
	imguiMcpCoutCapture.cpp
	imguiMcpCoutCapture.h
	imguiMcpGpuProvider.h
	imguiMcpInput.cpp
	imguiMcpInput.h
	imguiMcpRecorder.cpp
	imguiMcpRecorder.h
	contrib/ezMcp.hpp
)

target_include_directories(imguiMcp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(imguiMcp PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_compile_definitions(imguiMcp PUBLIC IMGUI_ENABLE_TEST_ENGINE)

if (TARGET imgui)
	# imgui calls the hooks of imguiMcpRecorder.cpp for every widget
	target_compile_definitions(imgui PRIVATE IMGUI_ENABLE_TEST_ENGINE)
	target_link_libraries(imguiMcp PUBLIC imgui)
else()
	message(FATAL_ERROR "imguiMcp needs a target named imgui")
endif()

if (WIN32)
	target_link_libraries(imguiMcp PUBLIC ws2_32)  # the sockets of ezMcp
endif()
