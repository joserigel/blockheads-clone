#ifndef BLOCKHEADS_SRC_RENDERER_HPP_
#define BLOCKHEADS_SRC_RENDERER_HPP_

#include "shader.hpp"

struct GLFWwindow;

namespace blockheads {

class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool Initialize() noexcept;
    bool ShouldClose() const noexcept;
    void PollEvents() const noexcept;
    void DrawFrame() const noexcept;

private:
    bool InitializeBlockPipeline() noexcept;
    void CleanupGraphicsResources() noexcept;

    GLFWwindow* window_ = nullptr;
    bool glfw_initialized_ = false;
    Shader block_shader_;
    unsigned int block_vao_ = 0;
    unsigned int block_vbo_ = 0;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_RENDERER_HPP_
