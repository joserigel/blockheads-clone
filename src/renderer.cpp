#include "renderer.hpp"

#include <GLFW/glfw3.h>

#include <iostream>

namespace blockheads {

namespace {

constexpr int kWindowWidth = 800;
constexpr int kWindowHeight = 600;

}  // namespace

Renderer::~Renderer() {
    if (window_ != nullptr) {
        glfwDestroyWindow(window_);
    }
    if (glfw_initialized_) {
        glfwTerminate();
    }
}

bool Renderer::Initialize() noexcept {
    glfwSetErrorCallback([](int, const char* description) {
        std::cerr << "GLFW error: " << description << '\n';
    });

    if (glfwInit() != GLFW_TRUE) {
        std::cerr << "Failed to initialize GLFW.\n";
        return false;
    }
    glfw_initialized_ = true;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    window_ = glfwCreateWindow(
        kWindowWidth, kWindowHeight, "Blockheads", nullptr, nullptr);
    if (window_ == nullptr) {
        std::cerr << "Failed to create the Blockheads window.\n";
        glfwTerminate();
        glfw_initialized_ = false;
        return false;
    }

    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);
    return true;
}

bool Renderer::ShouldClose() const noexcept {
    return window_ == nullptr || glfwWindowShouldClose(window_) == GLFW_TRUE;
}

void Renderer::PollEvents() const noexcept {
    glfwPollEvents();
}

void Renderer::DrawFrame() const noexcept {
    int framebuffer_width = 0;
    int framebuffer_height = 0;
    glfwGetFramebufferSize(window_, &framebuffer_width, &framebuffer_height);
    glViewport(0, 0, framebuffer_width, framebuffer_height);
    glClearColor(0.45F, 0.68F, 0.88F, 1.0F);
    glClear(GL_COLOR_BUFFER_BIT);
    glfwSwapBuffers(window_);
}

}  // namespace blockheads
