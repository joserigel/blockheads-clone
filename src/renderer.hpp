#ifndef BLOCKHEADS_SRC_RENDERER_HPP_
#define BLOCKHEADS_SRC_RENDERER_HPP_

#include "camera.hpp"
#include "shader.hpp"
#include "world.hpp"

#include <cstdint>
#include <unordered_map>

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
    void DrawFrame(const World& world, const Camera& camera) noexcept;
    GLFWwindow* Window() const noexcept;

private:
    struct GpuChunkMesh {
        unsigned int vao = 0;
        unsigned int vbo = 0;
        int vertex_count = 0;
        std::uint64_t revision = 0;
    };

    bool InitializeWorldPipeline() noexcept;
    bool InitializeMapPipeline() noexcept;
    void RenderWorldChunks(const World& world,
                           const Camera& camera,
                           float aspect_ratio) noexcept;
    void RenderMapView(const World& world,
                       const Camera& camera,
                       float aspect_ratio) noexcept;
    void EnsureMapTexture(const World& world) noexcept;
    void CleanupGraphicsResources() noexcept;

    static std::uint64_t PackChunkKey(int wrapped_cx, int cy) noexcept;

    GLFWwindow* window_ = nullptr;
    bool glfw_initialized_ = false;
    Shader world_shader_;
    Shader map_shader_;
    unsigned int map_vao_ = 0;
    unsigned int map_vbo_ = 0;
    unsigned int map_texture_ = 0;
    std::uint64_t map_world_revision_ = 0;
    std::unordered_map<std::uint64_t, GpuChunkMesh> chunk_meshes_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_RENDERER_HPP_
