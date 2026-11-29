#pragma once

#include <cstdint>
#include <vector>

namespace ImGui {
namespace Mcp {

// a part of the framebuffer of the main window, from its top left corner, in pixels
struct FramebufferArea {
    int32_t x{};
    int32_t y{};
    int32_t width{};
    int32_t height{};
    int32_t framebufferWidth{};   // the size of the whole framebuffer
    int32_t framebufferHeight{};
};

// the gpu side of the MCP server, implemented by the app for its backend (opengl, vulkan, directx, metal...)
// chosen at compile time : CUSTOM_IMGUI_MCP_GPU_PROVIDER_INCLUDE gives the file defining it and IMGUI_MCP_GPU_PROVIDER_OVERRIDE
// called from Server::endFrame, after the render of the main window and before its swap
class ImGuiMcpGpuProvider {
public:
    virtual ~ImGuiMcpGpuProvider() = default;
    // the pixels of aArea : rgba8, rows from top to bottom, width * height * 4 bytes ; false when they cannot be read
    virtual bool readFramebuffer(const FramebufferArea& aArea, std::vector<uint8_t>& aoRgba) = 0;
};

}  // namespace Mcp
}  // namespace ImGui
