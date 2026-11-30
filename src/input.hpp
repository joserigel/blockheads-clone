#ifndef BLOCKHEADS_SRC_INPUT_HPP_
#define BLOCKHEADS_SRC_INPUT_HPP_

#include "camera.hpp"

struct GLFWwindow;

namespace blockheads {

class Input {
public:
    void Attach(GLFWwindow* window) noexcept;
    void UpdateCamera(Camera& camera, float dt) noexcept;
    bool ConsumeRecenterRequest() noexcept;

private:
    static void ScrollCallback(GLFWwindow* window,
                               double x_offset,
                               double y_offset) noexcept;

    GLFWwindow* window_ = nullptr;
    double pending_scroll_y_ = 0.0;
    bool dragging_ = false;
    double last_cursor_x_ = 0.0;
    double last_cursor_y_ = 0.0;
    bool recenter_key_was_down_ = false;
    bool recenter_requested_ = false;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_INPUT_HPP_
