#include "renderer.hpp"

#include "chunk_mesh.hpp"

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

namespace blockheads {

namespace {

constexpr int kWindowWidth = 800;
constexpr int kWindowHeight = 600;
constexpr int kMaxMapTextureWidth = 4096;

constexpr const char* kWorldVertexShaderSource = R"(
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

constexpr const char* kWorldFragmentShaderSource = R"(
#version 330 core
in vec3 v_color;

out vec4 frag_color;

void main() {
    frag_color = vec4(v_color, 1.0);
}
)";

constexpr const char* kMapVertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec2 a_pos;
layout (location = 1) in vec2 a_uv;

out vec2 v_uv;

void main() {
    gl_Position = vec4(a_pos, 0.0, 1.0);
    v_uv = a_uv;
}
)";

constexpr const char* kMapFragmentShaderSource = R"(
#version 330 core
in vec2 v_uv;

uniform sampler2D u_map_tex;
uniform vec4 u_view_bounds;   // center_x, center_y, visible_width, visible_height
uniform vec4 u_world_bounds;  // world_width, world_height, sea_level, unused

out vec4 frag_color;

void main() {
    float world_x = u_view_bounds.x + (v_uv.x - 0.5) * u_view_bounds.z;
    float world_y = u_view_bounds.y + (v_uv.y - 0.5) * u_view_bounds.w;

    if (world_y < 0.0) {
        frag_color = vec4(0.14, 0.05, 0.03, 1.0);
        return;
    }
    if (world_y >= u_world_bounds.y) {
        frag_color = vec4(0.04, 0.07, 0.15, 1.0);
        return;
    }

    vec2 sample_uv = vec2(world_x / u_world_bounds.x,
                          world_y / u_world_bounds.y);
    frag_color = texture(u_map_tex, sample_uv);
}
)";

constexpr std::array<float, 24> kFullscreenQuadVertices = {{
    -1.0F, -1.0F, 0.0F, 0.0F,
     1.0F, -1.0F, 1.0F, 0.0F,
     1.0F,  1.0F, 1.0F, 1.0F,
    -1.0F, -1.0F, 0.0F, 0.0F,
     1.0F,  1.0F, 1.0F, 1.0F,
    -1.0F,  1.0F, 0.0F, 1.0F,
}};

std::uint8_t ToByte(float value) noexcept {
    return static_cast<std::uint8_t>(std::clamp(value, 0.0F, 1.0F) * 255.0F);
}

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

    if (!InitializeWorldPipeline() || !InitializeMapPipeline()) {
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

void Renderer::DrawFrame(const World& world, const Camera& camera) noexcept {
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
    if (camera.IsMapView()) {
        RenderMapView(world, camera, aspect);
    } else {
        RenderWorldChunks(world, camera, aspect);
    }

    glfwSwapBuffers(window_);
}

GLFWwindow* Renderer::Window() const noexcept {
    return window_;
}

bool Renderer::InitializeWorldPipeline() noexcept {
    return world_shader_.Compile(kWorldVertexShaderSource,
                                 kWorldFragmentShaderSource);
}

bool Renderer::InitializeMapPipeline() noexcept {
    if (!map_shader_.Compile(kMapVertexShaderSource, kMapFragmentShaderSource)) {
        return false;
    }

    glGenVertexArrays(1, &map_vao_);
    glGenBuffers(1, &map_vbo_);
    glGenTextures(1, &map_texture_);
    if (map_vao_ == 0 || map_vbo_ == 0 || map_texture_ == 0) {
        std::cerr << "Failed to allocate OpenGL resources for Map View.\n";
        return false;
    }

    glBindVertexArray(map_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, map_vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(kFullscreenQuadVertices.size() * sizeof(float)),
                 kFullscreenQuadVertices.data(),
                 GL_STATIC_DRAW);

    constexpr GLsizei stride = static_cast<GLsizei>(4 * sizeof(float));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1,
                          2,
                          GL_FLOAT,
                          GL_FALSE,
                          stride,
                          reinterpret_cast<const void*>(2 * sizeof(float)));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glBindTexture(GL_TEXTURE_2D, map_texture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
    return true;
}

void Renderer::RenderWorldChunks(const World& world,
                                 const Camera& camera,
                                 float aspect_ratio) noexcept {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    const glm::mat4 vp =
        camera.ProjectionMatrix(aspect_ratio) * camera.ViewMatrix();
    const VisibleChunkRange visible = camera.ComputeVisibleChunks(aspect_ratio);

    world_shader_.Use();

    for (int cy = visible.min_cy; cy <= visible.max_cy; ++cy) {
        for (int cx = visible.min_cx; cx <= visible.max_cx; ++cx) {
            const int wrapped_cx = world.WrapChunkX(cx);
            const Chunk* chunk = world.FindChunk(wrapped_cx, cy);
            if (chunk == nullptr) {
                continue;
            }

            const std::uint64_t key = PackChunkKey(wrapped_cx, cy);
            GpuChunkMesh& gpu = chunk_meshes_[key];
            if (gpu.revision != chunk->revision) {
                const ChunkMeshData mesh = BuildChunkMesh(world, wrapped_cx, cy);
                gpu.vertex_count = static_cast<int>(mesh.vertices.size());
                gpu.revision = chunk->revision;

                if (gpu.vertex_count > 0) {
                    if (gpu.vao == 0) {
                        glGenVertexArrays(1, &gpu.vao);
                    }
                    if (gpu.vbo == 0) {
                        glGenBuffers(1, &gpu.vbo);
                    }
                    glBindVertexArray(gpu.vao);
                    glBindBuffer(GL_ARRAY_BUFFER, gpu.vbo);
                    glBufferData(
                        GL_ARRAY_BUFFER,
                        static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(BlockVertex)),
                        mesh.vertices.data(),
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
                }
            }

            if (gpu.vertex_count == 0 || gpu.vao == 0) {
                continue;
            }

            const float wrap_shift_x =
                static_cast<float>((cx - wrapped_cx) * kChunkSize);
            const glm::mat4 model = glm::translate(
                glm::mat4(1.0F), glm::vec3(wrap_shift_x, 0.0F, 0.0F));
            world_shader_.SetMat4("u_mvp", vp * model);

            glBindVertexArray(gpu.vao);
            glDrawArrays(GL_TRIANGLES, 0, gpu.vertex_count);
        }
    }

    glBindVertexArray(0);
}

void Renderer::RenderMapView(const World& world,
                             const Camera& camera,
                             float aspect_ratio) noexcept {
    EnsureMapTexture(world);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    const float visible_h = camera.VisibleHeight();
    const float visible_w = visible_h * std::max(0.1F, aspect_ratio);

    map_shader_.Use();
    map_shader_.SetInt("u_map_tex", 0);
    map_shader_.SetVec4(
        "u_view_bounds",
        glm::vec4(camera.CenterX(), camera.CenterY(), visible_w, visible_h));
    map_shader_.SetVec4("u_world_bounds",
                        glm::vec4(static_cast<float>(world.Width()),
                                  static_cast<float>(world.Height()),
                                  static_cast<float>(world.SeaLevel()),
                                  0.0F));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, map_texture_);
    glBindVertexArray(map_vao_);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Renderer::EnsureMapTexture(const World& world) noexcept {
    if (map_world_revision_ == world.Revision()) {
        return;
    }

    const int tex_width = std::min(world.Width(), kMaxMapTextureWidth);
    const int tex_height = world.Height();
    if (tex_width <= 0 || tex_height <= 0) {
        return;
    }

    std::vector<std::uint8_t> pixels(
        static_cast<std::size_t>(tex_width) * static_cast<std::size_t>(tex_height) * 3U);

    for (int ty = 0; ty < tex_height; ++ty) {
        const float altitude_t =
            std::clamp(static_cast<float>(ty - world.SeaLevel()) /
                           static_cast<float>(std::max(1, tex_height - world.SeaLevel())),
                       0.0F,
                       1.0F);
        const ColorRgb sky_color{
            0.45F * (1.0F - altitude_t) + 0.06F * altitude_t,
            0.68F * (1.0F - altitude_t) + 0.11F * altitude_t,
            0.88F * (1.0F - altitude_t) + 0.24F * altitude_t,
        };

        for (int tx = 0; tx < tex_width; ++tx) {
            const int wx = (tx * world.Width()) / tex_width;
            const Tile tile = world.GetTile(wx, ty);

            ColorRgb pixel = sky_color;
            if (IsSolidOpaque(tile.foreground) || IsFluid(tile.foreground)) {
                pixel = GetBlockMapColor(tile.foreground);
            } else if (tile.backwall != BlockType::kAir) {
                const ColorRgb wall = GetBlockMapColor(tile.backwall);
                pixel = ColorRgb{wall.r * 0.45F, wall.g * 0.45F, wall.b * 0.45F};
            }

            const std::size_t offset =
                (static_cast<std::size_t>(ty) * static_cast<std::size_t>(tex_width) +
                 static_cast<std::size_t>(tx)) *
                3U;
            pixels[offset + 0U] = ToByte(pixel.r);
            pixels[offset + 1U] = ToByte(pixel.g);
            pixels[offset + 2U] = ToByte(pixel.b);
        }
    }

    glBindTexture(GL_TEXTURE_2D, map_texture_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 GL_RGB8,
                 tex_width,
                 tex_height,
                 0,
                 GL_RGB,
                 GL_UNSIGNED_BYTE,
                 pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    map_world_revision_ = world.Revision();
}

void Renderer::CleanupGraphicsResources() noexcept {
    for (auto& [key, gpu] : chunk_meshes_) {
        if (gpu.vbo != 0) {
            glDeleteBuffers(1, &gpu.vbo);
        }
        if (gpu.vao != 0) {
            glDeleteVertexArrays(1, &gpu.vao);
        }
    }
    chunk_meshes_.clear();

    if (map_texture_ != 0) {
        glDeleteTextures(1, &map_texture_);
        map_texture_ = 0;
    }
    if (map_vbo_ != 0) {
        glDeleteBuffers(1, &map_vbo_);
        map_vbo_ = 0;
    }
    if (map_vao_ != 0) {
        glDeleteVertexArrays(1, &map_vao_);
        map_vao_ = 0;
    }
    world_shader_.Reset();
    map_shader_.Reset();
}

std::uint64_t Renderer::PackChunkKey(int wrapped_cx, int cy) noexcept {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(wrapped_cx)) << 32) |
           static_cast<std::uint64_t>(static_cast<std::uint32_t>(cy));
}

}  // namespace blockheads
