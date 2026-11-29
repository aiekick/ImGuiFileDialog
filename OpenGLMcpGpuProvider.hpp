#pragma once

// the gpu provider of the imguiMcp component in the demo, given by CUSTOM_IMGUI_MCP_GPU_PROVIDER_INCLUDE (see CMakeLists.txt) :
// the capture tool reads the back buffer of the main window, after its render and before its swap

#include <cstdint>
#include <cstring>
#include <vector>

#if defined(IMGUI_IMPL_OPENGL_LOADER_GL3W)
#include <GL/gl3w.h>  // Initialize with gl3wInit()
#elif defined(IMGUI_IMPL_OPENGL_LOADER_GLEW)
#include <GL/glew.h>  // Initialize with glewInit()
#elif defined(IMGUI_IMPL_OPENGL_LOADER_GLAD)
#include <glad/glad.h>  // Initialize with gladLoadGL()
#elif defined(IMGUI_IMPL_OPENGL_ES3)
#include <GLES3/gl3.h>  // Use GL ES 3
#endif

class OpenGLMcpGpuProvider : public ImGui::Mcp::ImGuiMcpGpuProvider {
public:
    bool readFramebuffer(const ImGui::Mcp::FramebufferArea& aArea, std::vector<uint8_t>& aoRgba) override {
        if ((aArea.width <= 0) || (aArea.height <= 0)) {
            return false;
        }
        // opengl rows go from the bottom : the area is read from its bottom, then its rows are flipped
        std::vector<uint8_t> pixels(static_cast<size_t>(aArea.width) * static_cast<size_t>(aArea.height) * 4U);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadBuffer(GL_BACK);
        glReadPixels(aArea.x, aArea.framebufferHeight - (aArea.y + aArea.height), aArea.width, aArea.height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        const size_t rowSize = static_cast<size_t>(aArea.width) * 4U;
        aoRgba.resize(pixels.size());
        for (int32_t row = 0; row < aArea.height; ++row) {
            std::memcpy(&aoRgba[static_cast<size_t>(row) * rowSize], &pixels[static_cast<size_t>(aArea.height - 1 - row) * rowSize], rowSize);
        }
        return true;
    }
};

#define IMGUI_MCP_GPU_PROVIDER_OVERRIDE OpenGLMcpGpuProvider
