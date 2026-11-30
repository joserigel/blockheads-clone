#include "renderer.hpp"

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <array>
#include <cstddef>
#include <iostream>

namespace blockheads {

namespace {

constexpr int kWindowWidth = 800;
constexpr int kWindowHeight = 600;
constexpr int kCubeVertexCount = 36;

constexpr const char* kBlockVertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 a_position;
layout (location = 1) in vec3 a_color;

uniform mat4 u_mvp;

out vec3 v_color;

void main() {
    gl_Position = u_mvp * vec4(a_position, 1.0);
    v_color = a_color;
}
)";

constexpr const char* kBlockFragmentShaderSource = R"(
#version 330 core
in vec3 v_color;

out vec4 frag_color;

void main() {
    frag_color = vec4(v_color, 1.0);
}
)";

struct BlockVertex {
    float x;
    float y;
    float z;
    float r;
    float g;
    float b;
};

constexpr std::array<BlockVertex, kCubeVertexCount> kBlockVertices = {{
    // Front face (+Z)
    {-0.5F, -0.5F, 0.5F, 0.58F, 0.40F, 0.25F},
    {0.5F, -0.5F, 0.5F, 0.58F, 0.40F, 0.25F},
    {0.5F, 0.5F, 0.5F, 0.58F, 0.40F, 0.25F},
    {-0.5F, -0.5F, 0.5F, 0.58F, 0.40F, 0.25F},
    {0.5F, 0.5F, 0.5F, 0.58F, 0.40F, 0.25F},
    {-0.5F, 0.5F, 0.5F, 0.58F, 0.40F, 0.25F},
    // Back face (-Z)
    {0.5F, -0.5F, -0.5F, 0.42F, 0.29F, 0.18F},
    {-0.5F, -0.5F, -0.5F, 0.42F, 0.29F, 0.18F},
    {-0.5F, 0.5F, -0.5F, 0.42F, 0.29F, 0.18F},
    {0.5F, -0.5F, -0.5F, 0.42F, 0.29F, 0.18F},
    {-0.5F, 0.5F, -0.5F, 0.42F, 0.29F, 0.18F},
    {0.5F, 0.5F, -0.5F, 0.42F, 0.29F, 0.18F},
    // Right face (+X)
    {0.5F, -0.5F, 0.5F, 0.48F, 0.33F, 0.20F},
    {0.5F, -0.5F, -0.5F, 0.48F, 0.33F, 0.20F},
    {0.5F, 0.5F, -0.5F, 0.48F, 0.33F, 0.20F},
    {0.5F, -0.5F, 0.5F, 0.48F, 0.33F, 0.20F},
    {0.5F, 0.5F, -0.5F, 0.48F, 0.33F, 0.20F},
    {0.5F, 0.5F, 0.5F, 0.48F, 0.33F, 0.20F},
    // Left face (-X)
    {-0.5F, -0.5F, -0.5F, 0.52F, 0.36F, 0.22F},
    {-0.5F, -0.5F, 0.5F, 0.52F, 0.36F, 0.22F},
    {-0.5F, 0.5F, 0.5F, 0.52F, 0.36F, 0.22F},
    {-0.5F, -0.5F, -0.5F, 0.52F, 0.36F, 0.22F},
    {-0.5F, 0.5F, 0.5F, 0.52F, 0.36F, 0.22F},
    {-0.5F, 0.5F, -0.5F, 0.52F, 0.36F, 0.22F},
    // Top face (+Y)
    {-0.5F, 0.5F, 0.5F, 0.36F, 0.68F, 0.28F},
    {0.5F, 0.5F, 0.5F, 0.36F, 0.68F, 0.28F},
    {0.5F, 0.5F, -0.5F, 0.36F, 0.68F, 0.28F},
    {-0.5F, 0.5F, 0.5F, 0.36F, 0.68F, 0.28F},
    {0.5F, 0.5F, -0.5F, 0.36F, 0.68F, 0.28F},
    {-0.5F, 0.5F, -0.5F, 0.36F, 0.68F, 0.28F},
    // Bottom face (-Y)
    {-0.5F, -0.5F, -0.5F, 0.30F, 0.21F, 0.13F},
    {0.5F, -0.5F, -0.5F, 0.30F, 0.21F, 0.13F},
    {0.5F, -0.5F, 0.5F, 0.30F, 0.21F, 0.13F},
    {-0.5F, -0.5F, -0.5F, 0.30F, 0.21F, 0.13F},
    {0.5F, -0.5F, 0.5F, 0.30F, 0.21F, 0.13F},
    {-0.5F, -0.5F, 0.5F, 0.30F, 0.21F, 0.13F},
}};

}  // namespace

Renderer::~Renderer() {
    CleanupGraphicsResources();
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

    glewExperimental = GL_TRUE;
    const GLenum glew_status = glewInit();
    if (glew_status != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW: "
                  << reinterpret_cast<const char*>(glewGetErrorString(glew_status))
                  << '\n';
        CleanupGraphicsResources();
        glfwDestroyWindow(window_);
        window_ = nullptr;
        glfwTerminate();
        glfw_initialized_ = false;
        return false;
    }
    // Clear any benign GL_INVALID_ENUM emitted by GLEW on core profile contexts.
    glGetError();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    if (!InitializeBlockPipeline()) {
        CleanupGraphicsResources();
        glfwDestroyWindow(window_);
        window_ = nullptr;
        glfwTerminate();
        glfw_initialized_ = false;
        return false;
    }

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
    if (framebuffer_width <= 0 || framebuffer_height <= 0) {
        return;
    }

    glViewport(0, 0, framebuffer_width, framebuffer_height);
    glClearColor(0.45F, 0.68F, 0.88F, 1.0F);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const float aspect =
        static_cast<float>(framebuffer_width) / static_cast<float>(framebuffer_height);
    const glm::mat4 projection =
        glm::perspective(glm::radians(45.0F), aspect, 0.1F, 100.0F);
    const glm::mat4 view = glm::lookAt(
        glm::vec3(1.8F, 1.5F, 2.4F),
        glm::vec3(0.0F, 0.0F, 0.0F),
        glm::vec3(0.0F, 1.0F, 0.0F));
    const glm::mat4 model = glm::rotate(
        glm::mat4(1.0F),
        static_cast<float>(glfwGetTime()) * 0.6F,
        glm::vec3(0.0F, 1.0F, 0.0F));
    const glm::mat4 mvp = projection * view * model;

    block_shader_.Use();
    block_shader_.SetMat4("u_mvp", mvp);

    glBindVertexArray(block_vao_);
    glDrawArrays(GL_TRIANGLES, 0, kCubeVertexCount);
    glBindVertexArray(0);

    glfwSwapBuffers(window_);
}

bool Renderer::InitializeBlockPipeline() noexcept {
    if (!block_shader_.Compile(kBlockVertexShaderSource,
                               kBlockFragmentShaderSource)) {
        return false;
    }

    glGenVertexArrays(1, &block_vao_);
    glGenBuffers(1, &block_vbo_);
    if (block_vao_ == 0 || block_vbo_ == 0) {
        std::cerr << "Failed to allocate OpenGL buffers for block rendering.\n";
        return false;
    }

    glBindVertexArray(block_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, block_vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(kBlockVertices.size() * sizeof(BlockVertex)),
                 kBlockVertices.data(),
                 GL_STATIC_DRAW);

    constexpr GLsizei stride = static_cast<GLsizei>(sizeof(BlockVertex));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        stride,
        reinterpret_cast<const void*>(offsetof(BlockVertex, r)));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    return true;
}

void Renderer::CleanupGraphicsResources() noexcept {
    if (block_vbo_ != 0) {
        glDeleteBuffers(1, &block_vbo_);
        block_vbo_ = 0;
    }
    if (block_vao_ != 0) {
        glDeleteVertexArrays(1, &block_vao_);
        block_vao_ = 0;
    }
    block_shader_.Reset();
}

}  // namespace blockheads
