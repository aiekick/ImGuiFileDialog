#pragma once

// the gpu provider of the demo, given to ImGuiFileDialog by CUSTOM_GPU_PROVIDER_INCLUDE (see CustomImGuiFileDialogConfig.h)

#include <cstdint>

#if defined(IMGUI_IMPL_OPENGL_LOADER_GL3W)
#include <GL/gl3w.h>  // Initialize with gl3wInit()
#elif defined(IMGUI_IMPL_OPENGL_LOADER_GLEW)
#include <GL/glew.h>  // Initialize with glewInit()
#elif defined(IMGUI_IMPL_OPENGL_LOADER_GLAD)
#include <glad/glad.h>  // Initialize with gladLoadGL()
#elif defined(IMGUI_IMPL_OPENGL_ES3)
#include <GLES3/gl3.h>  // Use GL ES 3
#endif

class OpenGLGpuProvider : public IGFD::IGpuProvider {
public:
    bool createTexture(const IGFD::GpuTextureDatas& aDatas, ImTextureID& aoTextureId) override {
        if ((aDatas.pixels == nullptr) || (aDatas.width <= 0) || (aDatas.height <= 0)) {
            return false;
        }
        GLuint textureId = 0;
        glGenTextures(1, &textureId);
        if (textureId == 0) {
            return false;
        }
        glBindTexture(GL_TEXTURE_2D, textureId);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, (GLsizei)aDatas.width, (GLsizei)aDatas.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, aDatas.pixels);
        glFinish();
        glBindTexture(GL_TEXTURE_2D, 0);
        aoTextureId = (ImTextureID)(uintptr_t)textureId;
        return true;
    }

    void destroyTexture(ImTextureID aTextureId) override {
        auto textureId = (GLuint)(uintptr_t)aTextureId;
        glDeleteTextures(1, &textureId);
        glFinish();
    }
};

#define GPU_PROVIDER_OVERRIDE OpenGLGpuProvider
