#ifndef BLOCKHEADS_SRC_RENDERER_HPP_
#define BLOCKHEADS_SRC_RENDERER_HPP_

struct GLFWwindow;

namespace blockheads {

class Renderer {
public:
    ~Renderer();

    bool Initialize() noexcept;
    bool ShouldClose() const noexcept;
    void PollEvents() const noexcept;
    void DrawFrame() const noexcept;

private:
    GLFWwindow* window_ = nullptr;
    bool glfw_initialized_ = false;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_RENDERER_HPP_
