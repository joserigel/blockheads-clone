#include "input.hpp"

#include <GLFW/glfw3.h>

#include <cmath>

namespace blockheads {

namespace {

bool IsAnyKeyPressed(GLFWwindow* window, int primary, int secondary) noexcept {
    return glfwGetKey(window, primary) == GLFW_PRESS ||
           glfwGetKey(window, secondary) == GLFW_PRESS;
}

}  // namespace

void Input::Attach(GLFWwindow* window) noexcept {
    window_ = window;
    if (window_ != nullptr) {
        glfwSetWindowUserPointer(window_, this);
        glfwSetScrollCallback(window_, &Input::ScrollCallback);
    }
}

void Input::UpdateCamera(Camera& camera, float dt) noexcept {
    if (window_ == nullptr) {
        return;
    }

    if (glfwGetKey(window_, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window_, GLFW_TRUE);
    }

    const bool recenter_down =
        IsAnyKeyPressed(window_, GLFW_KEY_C, GLFW_KEY_HOME);
    if (recenter_down && !recenter_key_was_down_) {
        recenter_requested_ = true;
    }
    recenter_key_was_down_ = recenter_down;

    float pan_dir_x = 0.0F;
    float pan_dir_y = 0.0F;
    if (IsAnyKeyPressed(window_, GLFW_KEY_A, GLFW_KEY_LEFT)) {
        pan_dir_x -= 1.0F;
    }
    if (IsAnyKeyPressed(window_, GLFW_KEY_D, GLFW_KEY_RIGHT)) {
        pan_dir_x += 1.0F;
    }
    if (IsAnyKeyPressed(window_, GLFW_KEY_S, GLFW_KEY_DOWN)) {
        pan_dir_y -= 1.0F;
    }
    if (IsAnyKeyPressed(window_, GLFW_KEY_W, GLFW_KEY_UP)) {
        pan_dir_y += 1.0F;
    }

    if (pan_dir_x != 0.0F || pan_dir_y != 0.0F) {
        const float pan_speed = camera.VisibleHeight() * 0.90F * dt;
        camera.Pan(pan_dir_x * pan_speed, pan_dir_y * pan_speed);
    }

    const bool mouse_drag_held =
        glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS ||
        glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS ||
        glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;

    double cursor_x = 0.0;
    double cursor_y = 0.0;
    glfwGetCursorPos(window_, &cursor_x, &cursor_y);

    if (mouse_drag_held) {
        if (dragging_) {
            int window_width = 0;
            int window_height = 0;
            glfwGetWindowSize(window_, &window_width, &window_height);
            if (window_height > 0) {
                const float units_per_pixel =
                    camera.VisibleHeight() / static_cast<float>(window_height);
                const float delta_x =
                    static_cast<float>(cursor_x - last_cursor_x_);
                const float delta_y =
                    static_cast<float>(cursor_y - last_cursor_y_);
                camera.Pan(-delta_x * units_per_pixel,
                           delta_y * units_per_pixel);
            }
        }
        dragging_ = true;
    } else {
        dragging_ = false;
    }
    last_cursor_x_ = cursor_x;
    last_cursor_y_ = cursor_y;

    if (pending_scroll_y_ != 0.0) {
        const float zoom_factor =
            std::pow(0.86F, static_cast<float>(pending_scroll_y_));
        camera.ZoomByFactor(zoom_factor);
        pending_scroll_y_ = 0.0;
    }

    if (IsAnyKeyPressed(window_, GLFW_KEY_EQUAL, GLFW_KEY_KP_ADD)) {
        camera.ZoomByFactor(std::pow(0.45F, dt));
    }
    if (IsAnyKeyPressed(window_, GLFW_KEY_MINUS, GLFW_KEY_KP_SUBTRACT)) {
        camera.ZoomByFactor(std::pow(2.20F, dt));
    }
}

bool Input::ConsumeRecenterRequest() noexcept {
    const bool requested = recenter_requested_;
    recenter_requested_ = false;
    return requested;
}

void Input::ScrollCallback(GLFWwindow* window,
                           double,
                           double y_offset) noexcept {
    auto* input = static_cast<Input*>(glfwGetWindowUserPointer(window));
    if (input != nullptr) {
        input->pending_scroll_y_ += y_offset;
    }
}

}  // namespace blockheads
