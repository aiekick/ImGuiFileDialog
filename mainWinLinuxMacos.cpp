// dear imgui: standalone example application for GLFW + OpenGL 3, using programmable pipeline
// If you are new to dear imgui, see examples/README.txt and documentation at the top of imgui.cpp.
// (GLFW is a cross-platform general purpose library for handling windows, inputs, OpenGL/Vulkan graphics context creation, etc.)

#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif

#include "imgui.h"
#include "imgui_internal.h"

#include <src/gui/DemoDialog.h>
#ifdef USE_DEMO_MCP
#include <ezlibs/ezArgs.hpp>
#include <imguiMcp.h>
#include <imguiMcpCoutCapture.h>
#endif  // USE_DEMO_MCP

#include "3rdparty/imgui/backends/imgui_impl_opengl3.h"
#include "3rdparty/imgui/backends/imgui_impl_glfw.h"
#include <cstdio>
#include <sstream>
#include <fstream>
#include <clocale>
#include <string>
#include <iostream>

// About Desktop OpenGL function loaders:
//  Modern desktop OpenGL doesn't have a standard portable header file to load OpenGL function pointers.
//  Helper libraries are often used for this purpose! Here we are supporting a few common ones (gl3w, glew, glad).
//  You may use another loader/header of your choice (glext, glLoadGen, etc.), or chose to manually implement your own.
#if defined(IMGUI_IMPL_OPENGL_LOADER_GL3W)
#include <GL/gl3w.h>  // Initialize with gl3wInit()
#elif defined(IMGUI_IMPL_OPENGL_LOADER_GLEW)
#include <GL/glew.h>  // Initialize with glewInit()
#elif defined(IMGUI_IMPL_OPENGL_LOADER_GLAD)
#include <glad/glad.h>  // Initialize with gladLoadGL()
#else
#include IMGUI_IMPL_OPENGL_LOADER_CUSTOM
#endif

// Include glfw3.h after our OpenGL definitions
#include <GLFW/glfw3.h>

// [Win32] Our example includes a copy of glfw3.lib pre-compiled with VS2010 to maximize ease of testing and compatibility with old VS compilers.
// To link with VS2010-era libraries, VS2015+ requires linking with legacy_stdio_definitions.lib, which we do using this pragma.
// Your own project should not be affected, as you are likely to link with a newer binary of GLFW that is adequate for your version of Visual Studio.
#if defined(_MSC_VER) && (_MSC_VER >= 1900) && !defined(IMGUI_DISABLE_WIN32_FUNCTIONS)
#pragma comment(lib, "legacy_stdio_definitions")
#endif

#ifdef USE_DEMO_MCP
// the tool of the demo : the state of its file dialogs, one JSON object per line
static void addDemoMcpTools(ImGui::Mcp::Server& aoServer, DemoDialog& aoDemoDialog) {
    ez::mcp::Tool dialogStateTool;
    dialogStateTool.name        = "dialog_state";
    dialogStateTool.description = "The state of the file dialogs of the demo : opened, key, current path, file name, filter, selection, display mode and zoom.";
    dialogStateTool.functor     = [&aoDemoDialog](const ez::mcp::JsonValue& aArguments, ez::mcp::ToolResult& aoResult) {
        (void)aArguments;
        static const char* const s_modeNames[] = {"ExtraLargeIcons", "LargeIcons", "MediumIcons", "SmallIcons", "List", "Tiles", "Content", "Thumbnails", "Details"};
        std::string text;
        for (const auto& namedDialog : aoDemoDialog.getDialogs()) {
            auto* dialogPtr = namedDialog.second;
            if (dialogPtr == nullptr) {
                continue;
            }
            ez::mcp::JsonValue line = ez::mcp::JsonValue::makeObject();
            line.set("dialog", ez::mcp::JsonValue::makeString(namedDialog.first));
            line.set("opened", ez::mcp::JsonValue::makeBool(dialogPtr->isOpened()));
            if (dialogPtr->isOpened()) {
                ez::mcp::JsonValue selection = ez::mcp::JsonValue::makeArray();
                for (const auto& selected : dialogPtr->getSelection()) {
                    selection.push(ez::mcp::JsonValue::makeString(selected.second));
                }
                const auto mode = dialogPtr->getDisplayMode();
                line.set("key", ez::mcp::JsonValue::makeString(dialogPtr->getOpenedKey()));
                line.set("path", ez::mcp::JsonValue::makeString(dialogPtr->getCurrentPath()));
                line.set("fileName", ez::mcp::JsonValue::makeString(dialogPtr->getCurrentFileName()));
                line.set("filter", ez::mcp::JsonValue::makeString(dialogPtr->getCurrentFilter()));
                line.set("selection", selection);
                line.set("displayMode", ez::mcp::JsonValue::makeString(((mode >= 0) && (mode < IGFD_DisplayMode_Count)) ? s_modeNames[mode] : "?"));
                line.set("displayZoom", ez::mcp::JsonValue::makeInteger(static_cast<int64_t>(dialogPtr->getDisplayZoom())));
            }
            text += line.dump() + "\n";
        }
        aoResult.addText(text);
    };
    aoServer.addTool(dialogStateTool);
}
#endif  // USE_DEMO_MCP

static void glfwErrorCallback(int aError, const char* aDescription) {
    fprintf(stderr, "Glfw Error %d: %s\n", aError, aDescription);
}

int main(int argc, char** argv) {
#ifdef USE_DEMO_MCP
    // the MCP server, started by the command line : --mcp <port> [--mcp-token <token|auto>]
    ez::Args args("ImGuiFileDialog_DemoApp");
    args.addOptional("--mcp").delimiter(' ').help("starts the MCP server on this port of 127.0.0.1", "port");
    args.addOptional("--mcp-token").delimiter(' ').help("the bearer token of the MCP server (auto : a fresh one)", "token");
    args.parse(static_cast<int32_t>(argc), argv);
#else
    (void)argc;
    (void)argv;
#endif  // USE_DEMO_MCP

#ifdef _MSC_VER
    // active memory leak detector
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

    auto loc = std::setlocale(LC_ALL, ".UTF8");
    if (!loc) {
        printf("setlocale fail to apply with this compiler. it seems the unicode will be NOK\n");
    }

    // Setup window
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) return 1;

        // Decide GL+GLSL versions
#ifdef __APPLE__
    // GL 3.2 + GLSL 150
    const char* glsl_version = "#version 150";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);  // 3.2+ only
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);            // Required on Mac
#else
    // GL 3.0 + GLSL 130
    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    // glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);  // 3.2+ only
    // glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);            // 3.0+ only
#endif

    // Create window with graphics context
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Dear ImGui GLFW+OpenGL3 example", nullptr, nullptr);
    if (window == nullptr) return 1;
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);  // Enable vsync

    // Initialize OpenGL loader
#if defined(IMGUI_IMPL_OPENGL_LOADER_GL3W)
    bool err = gl3wInit() != 0;
#elif defined(IMGUI_IMPL_OPENGL_LOADER_GLEW)
    bool err = glewInit() != GLEW_OK;
#elif defined(IMGUI_IMPL_OPENGL_LOADER_GLAD)
    bool err = gladLoadGL() == 0;
#else
    bool err = false;  // If you use IMGUI_IMPL_OPENGL_LOADER_CUSTOM, your loader is likely to requires some form of initialization.
#endif
    if (err) {
        fprintf(stderr, "Failed to initialize OpenGL loader!\n");
        return 1;
    }

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    // io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    // io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;    // Enable Docking
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;  // Enable Multi-Viewport / Platform Windows
    io.ConfigViewportsNoDecoration = false;              // no decoration, for avoid a resuize bug
    io.FontAllowUserScaling        = true;               // zoom wiht ctrl + mouse wheel

    // Setup Platform/Renderer bindings
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    DemoDialog demoDialog;
    demoDialog.init(15.0f);

#ifdef USE_DEMO_MCP
    ImGui::Mcp::Server mcpServer;
    mcpServer.init("ImGuiFileDialogDemo");
    addDemoMcpTools(mcpServer, demoDialog);
    ImGui::Mcp::ImGuiMcpCoutCapture coutCapture;  // std::cout / std::cerr of the demo and IGFD_COUT of the lib reach the logs tool
    coutCapture.start(mcpServer);
    if (args.isPresent("--mcp")) {
        const auto port = std::atoi(args.getValue<std::string>("--mcp").c_str());
        if ((port > 0) && (port <= 65535)) {
            if (mcpServer.start(static_cast<uint16_t>(port), args.isPresent("--mcp-token") ? args.getValue<std::string>("--mcp-token") : std::string("auto"))) {
                std::cout << "MCP : listening on 127.0.0.1:" << mcpServer.getPort() << std::endl;
            } else {
                std::cout << "MCP : the server did not start : " << mcpServer.getLastError() << std::endl;
            }
        } else {
            std::cout << "MCP : the port must be in [1, 65535]" << std::endl;
        }
    }
#endif  // USE_DEMO_MCP
   

    ImVec4 viewportRect;

    // Main loop
    int32_t display_w = 0;
    int32_t display_h = 0;
    while (!glfwWindowShouldClose(window)) {
        // Poll and handle events (inputs, window resize, etc.)
        // You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
        // - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application.
        // - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application.
        // Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two flags.
        glfwPollEvents();

        glfwGetFramebufferSize(window, &display_w, &display_h);

        // Start the Dear ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
#ifdef USE_DEMO_MCP
        mcpServer.beginFrame();  // the calls of the clients run here, on the app thread ; its inputs come after the ones of the backend
#endif  // USE_DEMO_MCP
        ImGui::NewFrame();

#ifdef IMGUI_HAS_VIEWPORT
        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
            const auto viewport = ImGui::GetMainViewport();
            if (viewport) {
                const auto pos  = viewport->WorkPos;
                const auto size = viewport->WorkSize;
                viewportRect.x  = pos.x;
                viewportRect.y  = pos.y;
                viewportRect.z  = size.x;
                viewportRect.w  = size.y;
            }
        } else {
            viewportRect.x = 0;
            viewportRect.y = 0;
        }
#endif

        try {
            demoDialog.display(viewportRect);
        } catch (std::exception& ex) {
            std::cout << "exception catched with message : " << ex.what() << std::endl;
            assert(0);
        }

        // Cpu Zone : prepare
        ImGui::Render();

        // GPU Zone : Rendering
        glfwMakeContextCurrent(window);
        
		// manage thumbnails
        demoDialog.manageGPU();

        glViewport(0, 0, display_w, display_h);
        glClearColor(demoDialog.clearColor.x, demoDialog.clearColor.y, demoDialog.clearColor.z, demoDialog.clearColor.w);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

#ifdef USE_DEMO_MCP
        mcpServer.endFrame(display_w, display_h);  // the main window is rendered and not swapped yet : the captures read it
#endif  // USE_DEMO_MCP

#ifdef IMGUI_HAS_VIEWPORT
        // Update and Render additional Platform Windows
        // (Platform functions may change the current OpenGL context, so we save/restore it to make it easier to paste this code elsewhere.
        //  For this specific demo app we could also call glfwMakeContextCurrent(window) directly)
        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
            GLFWwindow* backup_current_context = glfwGetCurrentContext();
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
            glfwMakeContextCurrent(backup_current_context);
        }
#endif
        glfwSwapBuffers(window);
    }

#ifdef USE_DEMO_MCP
    coutCapture.stop();
    mcpServer.unit();
#endif  // USE_DEMO_MCP

    demoDialog.unit();

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
