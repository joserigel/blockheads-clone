#ifndef BLOCKHEADS_SRC_RENDERER_HPP_
#define BLOCKHEADS_SRC_RENDERER_HPP_

#include "camera.hpp"
#include "climate.hpp"
#include "hud.hpp"
#include "shader.hpp"
#include "ui_draw.hpp"
#include "ui_font.hpp"
#include "worker.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <cstdint>
#include <unordered_map>

struct GLFWwindow;

namespace blockheads {

struct RenderOverlayState {
    PickResult hovered_tile{};
    ToolMatch hover_match = ToolMatch::kNeutral;
    bool show_hover = false;
};

class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool Initialize() noexcept;
    bool ShouldClose() const noexcept;
    void PollEvents() const noexcept;
    void DrawFrame(const World& world,
                   const Camera& camera,
                   const Worker& worker,
                   const SkyState& sky,
                   const RenderOverlayState& overlay,
                   const Hud& hud,
                   const WorldClock& clock,
                   float time_scale,
                   const HudContextState& hud_ctx = {}) noexcept;
    void SetWindowTitle(const char* title) noexcept;
    GLFWwindow* Window() const noexcept;

private:
    struct GpuChunkMesh {
        unsigned int opaque_vao = 0;
        unsigned int opaque_vbo = 0;
        int opaque_vertex_count = 0;
        unsigned int translucent_vao = 0;
        unsigned int translucent_vbo = 0;
        int translucent_vertex_count = 0;
        std::uint64_t revision = 0;
    };

    bool InitializeWorldPipeline() noexcept;
    bool InitializeSkyPipeline() noexcept;
    bool InitializeMapPipeline() noexcept;
    bool InitializeUiPipeline() noexcept;
    void EnsureVisibleChunksUploaded(const World& world,
                                     const VisibleChunkRange& visible) noexcept;
    void RenderSkyBackground(const World& world,
                             const Camera& camera,
                             const SkyState& sky,
                             float aspect_ratio) noexcept;
    void RenderOpaqueWorldChunks(const World& world,
                                 const Camera& camera,
                                 const SkyState& sky,
                                 const VisibleChunkRange& visible,
                                 float aspect_ratio) noexcept;
    void RenderTranslucentWorldChunks(const World& world,
                                      const Camera& camera,
                                      const SkyState& sky,
                                      const VisibleChunkRange& visible,
                                      float aspect_ratio) noexcept;
    void RenderEntitiesAndOverlays(const World& world,
                                   const Camera& camera,
                                   const Worker& worker,
                                   const SkyState& sky,
                                   const RenderOverlayState& overlay,
                                   float aspect_ratio,
                                   const HudContextState& hud_ctx) noexcept;
    void RenderMapView(const World& world,
                       const Camera& camera,
                       const Worker& worker,
                       float aspect_ratio,
                       const HudContextState& hud_ctx) noexcept;
    void RenderHudOverlay(const World& world,
                          const Worker& worker,
                          const Hud& hud,
                          const WorldClock& clock,
                          float time_scale,
                          const HudContextState& hud_ctx) noexcept;
    void EnsureMapTexture(const World& world) noexcept;
    void CleanupGraphicsResources() noexcept;

    static std::uint64_t PackChunkKey(int wrapped_cx, int cy) noexcept;

    GLFWwindow* window_ = nullptr;
    bool glfw_initialized_ = false;
    Shader world_shader_;
    Shader sky_shader_;
    Shader map_shader_;
    Shader ui_rect_shader_;
    Shader ui_text_shader_;
    UiFontAtlas ui_font_;
    UiDrawList ui_draw_list_;
    unsigned int atlas_texture_ = 0;
    unsigned int font_texture_ = 0;
    unsigned int overlay_vao_ = 0;
    unsigned int overlay_vbo_ = 0;
    unsigned int ui_rect_vao_ = 0;
    unsigned int ui_rect_vbo_ = 0;
    unsigned int ui_text_vao_ = 0;
    unsigned int ui_text_vbo_ = 0;
    unsigned int map_vao_ = 0;
    unsigned int map_vbo_ = 0;
    unsigned int map_texture_ = 0;
    std::uint64_t map_world_revision_ = 0;
    std::unordered_map<std::uint64_t, GpuChunkMesh> chunk_meshes_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_RENDERER_HPP_
