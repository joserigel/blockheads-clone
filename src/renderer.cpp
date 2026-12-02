#include "renderer.hpp"

#include "chunk_mesh.hpp"
#include "lighting.hpp"
#include "texture_atlas.hpp"

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <algorithm>
#include <array>
#include <cmath>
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
layout (location = 1) in vec4 a_color;
layout (location = 2) in vec2 a_uv;
layout (location = 3) in vec2 a_light;

uniform mat4 u_mvp;

out vec4 v_color;
out vec2 v_uv;
out vec2 v_light;

void main() {
    gl_Position = u_mvp * vec4(a_position, 1.0);
    v_color = a_color;
    v_uv = a_uv;
    v_light = a_light;
}
)";

constexpr const char* kWorldFragmentShaderSource = R"(
#version 330 core
in vec4 v_color;
in vec2 v_uv;
in vec2 v_light;

uniform sampler2D u_atlas;
uniform vec3 u_sky_light;
uniform vec3 u_block_light;

out vec4 frag_color;

void main() {
    vec4 texel = texture(u_atlas, v_uv);
    vec4 base = texel * v_color;
    if (base.a < 0.01) {
        discard;
    }
    vec3 lit = vec3(1.0);
    if (v_light.x >= 0.0) {
        lit = max(u_sky_light * v_light.x, u_block_light * v_light.y);
    }
    frag_color = vec4(base.rgb * lit, base.a);
}
)";

constexpr const char* kFullscreenVertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec2 a_pos;
layout (location = 1) in vec2 a_uv;

out vec2 v_uv;

void main() {
    gl_Position = vec4(a_pos, 0.0, 1.0);
    v_uv = a_uv;
}
)";

constexpr const char* kSkyFragmentShaderSource = R"(
#version 330 core
in vec2 v_uv;

uniform vec3 u_sky_top;
uniform vec3 u_sky_horizon;
uniform vec2 u_sun_pos;
uniform vec2 u_moon_pos;
uniform float u_star_vis;
uniform float u_aspect;
uniform float u_cam_x;
uniform float u_altitude_space;
uniform int u_moon_phase;

out vec4 frag_color;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

void main() {
    vec3 space_color = vec3(0.02, 0.04, 0.10);
    vec3 top = mix(u_sky_top, space_color, u_altitude_space);
    vec3 horizon = mix(u_sky_horizon, space_color * 1.4, u_altitude_space);
    vec3 col = mix(horizon, top, clamp(v_uv.y, 0.0, 1.0));

    vec2 p = v_uv * 2.0 - 1.0;
    vec2 p_aspect = vec2(p.x * u_aspect, p.y);

    // Subtle procedural pixel stars.
    float star_mix = max(u_star_vis, u_altitude_space);
    if (star_mix > 0.02) {
        vec2 cell = floor(vec2(p.x * 110.0 + u_cam_x * 0.08, p.y * 82.0));
        float h = hash21(cell);
        if (h > 0.992) {
            float twinkle = 0.65 + 0.35 * sin(h * 120.0 + u_cam_x * 0.05);
            col += vec3(0.85, 0.90, 1.0) * star_mix * twinkle * 0.85;
        }
    }

    // Parallax cloud bands when in atmosphere.
    if (u_altitude_space < 0.85 && v_uv.y > 0.35) {
        vec2 cgrid = floor(vec2((v_uv.x * 8.0 + u_cam_x * 0.0025), v_uv.y * 10.0));
        float ch = hash21(cgrid);
        if (ch > 0.78) {
            float cloud_bright = mix(0.14, 0.92, 1.0 - u_star_vis);
            col = mix(col, vec3(cloud_bright), (1.0 - u_altitude_space) * 0.22);
        }
    }

    // Sun disc + warm glow.
    vec2 sun_delta = p_aspect - vec2(u_sun_pos.x * u_aspect, u_sun_pos.y);
    float sun_dist = max(abs(sun_delta.x), abs(sun_delta.y));
    float sun_glow = exp(-length(sun_delta) * 5.0);
    if (u_sun_pos.y > -0.25) {
        col += vec3(0.95, 0.78, 0.36) * sun_glow * 0.32;
        if (sun_dist < 0.055) {
            col = vec3(1.0, 0.95, 0.72);
        }
    }

    // Stepped square-pixel Moon halo + 8-phase disc.
    vec2 moon_delta = p_aspect - vec2(u_moon_pos.x * u_aspect, u_moon_pos.y);
    vec2 snapped_moon = floor(moon_delta * 16.0 + 0.5) / 16.0;
    float moon_halo = exp(-length(snapped_moon) * 3.8);
    if (u_moon_pos.y > -0.25) {
        col += vec3(0.24, 0.38, 0.64) * moon_halo * 0.42;
        float box_dist = max(abs(moon_delta.x), abs(moon_delta.y));
        if (box_dist < 0.048) {
            float phase_x = moon_delta.x / 0.048;
            float phase_shift = (float(u_moon_phase) - 3.5) / 3.5;
            bool lit = (u_moon_phase == 0) ? (abs(phase_x) < 0.99)
                                           : (phase_x > phase_shift * 0.65 - 0.55);
            col = lit ? vec3(0.84, 0.90, 1.0) : vec3(0.18, 0.24, 0.36);
        }
    }

    frag_color = vec4(col, 1.0);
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

constexpr const char* kUiRectVertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec2 a_pos;
layout (location = 1) in vec2 a_local;
layout (location = 2) in vec2 a_half_size;
layout (location = 3) in vec4 a_params;
layout (location = 4) in vec4 a_top_color;
layout (location = 5) in vec4 a_bot_color;
layout (location = 6) in vec4 a_border_color;
layout (location = 7) in vec2 a_uv;

uniform mat4 u_mvp;

out vec2 v_local;
out vec2 v_half_size;
out vec4 v_params;
out vec4 v_top_color;
out vec4 v_bot_color;
out vec4 v_border_color;
out vec2 v_uv;

void main() {
    gl_Position = u_mvp * vec4(a_pos, 0.0, 1.0);
    v_local = a_local;
    v_half_size = a_half_size;
    v_params = a_params;
    v_top_color = a_top_color;
    v_bot_color = a_bot_color;
    v_border_color = a_border_color;
    v_uv = a_uv;
}
)";

constexpr const char* kUiRectFragmentShaderSource = R"(
#version 330 core
in vec2 v_local;
in vec2 v_half_size;
in vec4 v_params;
in vec4 v_top_color;
in vec4 v_bot_color;
in vec4 v_border_color;
in vec2 v_uv;

uniform sampler2D u_atlas;

out vec4 frag_color;

float SdRoundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + vec2(r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

void main() {
    float radius = v_params.x;
    float border_w = v_params.y;
    float feather = max(v_params.z, 0.75);
    float highlight = v_params.w;

    float dist = SdRoundedBox(v_local, v_half_size, radius);
    float grad_t = clamp((v_local.y / max(v_half_size.y, 1.0)) * 0.5 + 0.5, 0.0, 1.0);
    vec4 fill = mix(v_top_color, v_bot_color, grad_t);

    if (v_uv.x >= 0.0) {
        fill *= texture(u_atlas, v_uv);
    }

    if (feather > 1.5) {
        float shadow_a = (1.0 - smoothstep(-feather * 0.25, feather, dist)) * fill.a;
        if (shadow_a < 0.002) {
            discard;
        }
        frag_color = vec4(fill.rgb, shadow_a);
        return;
    }

    float outer_aa = 1.0 - smoothstep(-0.65, 0.65, dist);
    if (outer_aa < 0.002) {
        discard;
    }

    if (highlight > 0.001 && v_local.y < -v_half_size.y + border_w + 2.0) {
        float edge_t = clamp((-v_half_size.y + border_w + 2.0 - v_local.y) * 0.5, 0.0, 1.0);
        fill.rgb = mix(fill.rgb, vec3(1.0), highlight * edge_t);
    }

    vec4 out_col = fill;
    if (border_w > 0.01 && v_border_color.a > 0.001) {
        float border_mask = smoothstep(-border_w - 0.6, -border_w + 0.6, dist);
        float fill_weight = fill.a * (1.0 - border_mask * v_border_color.a);
        float brd_weight = border_mask * v_border_color.a;
        float sum_w = fill_weight + brd_weight;
        vec3 rgb = (sum_w > 0.001)
                       ? (fill.rgb * fill_weight + v_border_color.rgb * brd_weight) / sum_w
                       : fill.rgb;
        float a = max(fill.a, brd_weight);
        out_col = vec4(rgb, a);
    }

    out_col.a *= outer_aa;
    if (out_col.a < 0.002) {
        discard;
    }
    frag_color = out_col;
}
)";

constexpr const char* kUiTextVertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec2 a_pos;
layout (location = 1) in vec2 a_uv;
layout (location = 2) in vec4 a_color;

uniform mat4 u_mvp;

out vec2 v_uv;
out vec4 v_color;

void main() {
    gl_Position = u_mvp * vec4(a_pos, 0.0, 1.0);
    v_uv = a_uv;
    v_color = a_color;
}
)";

constexpr const char* kUiTextFragmentShaderSource = R"(
#version 330 core
in vec2 v_uv;
in vec4 v_color;

uniform sampler2D u_font;

out vec4 frag_color;

void main() {
    vec4 tex = texture(u_font, v_uv);
    float alpha = tex.a * v_color.a;
    if (alpha < 0.002) {
        discard;
    }
    frag_color = vec4(v_color.rgb, alpha);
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

float WrappedRenderX(float world_x, float camera_x, int world_width) noexcept {
    if (world_width <= 0) {
        return world_x;
    }
    const float w = static_cast<float>(world_width);
    float delta = std::fmod(world_x - camera_x, w);
    if (delta > w * 0.5F) {
        delta -= w;
    } else if (delta < -w * 0.5F) {
        delta += w;
    }
    return camera_x + delta;
}

void ConfigureBlockVertexAttributes() noexcept {
    constexpr GLsizei stride = static_cast<GLsizei>(sizeof(BlockVertex));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1,
        4,
        GL_FLOAT,
        GL_FALSE,
        stride,
        reinterpret_cast<const void*>(offsetof(BlockVertex, r)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(
        2,
        2,
        GL_FLOAT,
        GL_FALSE,
        stride,
        reinterpret_cast<const void*>(offsetof(BlockVertex, u)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(
        3,
        2,
        GL_FLOAT,
        GL_FALSE,
        stride,
        reinterpret_cast<const void*>(offsetof(BlockVertex, sky_light)));
}

void ConfigureUiRectVertexAttributes() noexcept {
    constexpr GLsizei stride = static_cast<GLsizei>(sizeof(UiRectVertex));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(UiRectVertex, x)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(UiRectVertex, lx)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(UiRectVertex, hw)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(UiRectVertex, radius)));
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(UiRectVertex, top_r)));
    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(UiRectVertex, bot_r)));
    glEnableVertexAttribArray(6);
    glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(UiRectVertex, brd_r)));
    glEnableVertexAttribArray(7);
    glVertexAttribPointer(7, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(UiRectVertex, u)));
}

void ConfigureUiTextVertexAttributes() noexcept {
    constexpr GLsizei stride = static_cast<GLsizei>(sizeof(UiTextVertex));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(UiTextVertex, x)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(UiTextVertex, u)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(UiTextVertex, r)));
}

void UploadVertexBuffer(unsigned int& vao,
                        unsigned int& vbo,
                        int& out_count,
                        const std::vector<BlockVertex>& vertices) noexcept {
    out_count = static_cast<int>(vertices.size());
    if (out_count <= 0) {
        return;
    }
    if (vao == 0) {
        glGenVertexArrays(1, &vao);
    }
    if (vbo == 0) {
        glGenBuffers(1, &vbo);
    }
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(BlockVertex)),
                 vertices.data(),
                 GL_STATIC_DRAW);
    ConfigureBlockVertexAttributes();
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void AppendFrontQuad(std::vector<BlockVertex>& out,
                     float x0,
                     float y0,
                     float x1,
                     float y1,
                     float z,
                     ColorRgb color,
                     float sky_light = -1.0F,
                     float block_light = 0.0F) {
    const UvRect uv = GetAtlasUv(AtlasTile::kWhite);
    const BlockVertex v0{x0, y0, z, color.r, color.g, color.b, 1.0F,
                         uv.u0, uv.v0, sky_light, block_light};
    const BlockVertex v1{x1, y0, z, color.r, color.g, color.b, 1.0F,
                         uv.u1, uv.v0, sky_light, block_light};
    const BlockVertex v2{x1, y1, z, color.r, color.g, color.b, 1.0F,
                         uv.u1, uv.v1, sky_light, block_light};
    const BlockVertex v3{x0, y1, z, color.r, color.g, color.b, 1.0F,
                         uv.u0, uv.v1, sky_light, block_light};
    out.push_back(v0);
    out.push_back(v1);
    out.push_back(v2);
    out.push_back(v0);
    out.push_back(v2);
    out.push_back(v3);
}

void AppendBox25D(std::vector<BlockVertex>& out,
                  float x0,
                  float y0,
                  float z0,
                  float x1,
                  float y1,
                  float z1,
                  ColorRgb color,
                  float sky_light,
                  float block_light) {
    const UvRect uv = GetAtlasUv(AtlasTile::kWhite);
    AppendFrontQuad(out, x0, y0, x1, y1, z1, color, sky_light, block_light);

    const ColorRgb top{std::min(1.0F, color.r * 1.12F),
                       std::min(1.0F, color.g * 1.12F),
                       std::min(1.0F, color.b * 1.12F)};
    out.push_back({x0, y1, z1, top.r, top.g, top.b, 1.0F, uv.u0, uv.v0, sky_light, block_light});
    out.push_back({x1, y1, z1, top.r, top.g, top.b, 1.0F, uv.u1, uv.v0, sky_light, block_light});
    out.push_back({x1, y1, z0, top.r, top.g, top.b, 1.0F, uv.u1, uv.v1, sky_light, block_light});
    out.push_back({x0, y1, z1, top.r, top.g, top.b, 1.0F, uv.u0, uv.v0, sky_light, block_light});
    out.push_back({x1, y1, z0, top.r, top.g, top.b, 1.0F, uv.u1, uv.v1, sky_light, block_light});
    out.push_back({x0, y1, z0, top.r, top.g, top.b, 1.0F, uv.u0, uv.v1, sky_light, block_light});

    const ColorRgb side{color.r * 0.78F, color.g * 0.78F, color.b * 0.78F};
    out.push_back({x1, y0, z1, side.r, side.g, side.b, 1.0F, uv.u0, uv.v0, sky_light, block_light});
    out.push_back({x1, y0, z0, side.r, side.g, side.b, 1.0F, uv.u1, uv.v0, sky_light, block_light});
    out.push_back({x1, y1, z0, side.r, side.g, side.b, 1.0F, uv.u1, uv.v1, sky_light, block_light});
    out.push_back({x1, y0, z1, side.r, side.g, side.b, 1.0F, uv.u0, uv.v0, sky_light, block_light});
    out.push_back({x1, y1, z0, side.r, side.g, side.b, 1.0F, uv.u1, uv.v1, sky_light, block_light});
    out.push_back({x1, y1, z1, side.r, side.g, side.b, 1.0F, uv.u0, uv.v1, sky_light, block_light});

    out.push_back({x0, y0, z0, side.r, side.g, side.b, 1.0F, uv.u0, uv.v0, sky_light, block_light});
    out.push_back({x0, y0, z1, side.r, side.g, side.b, 1.0F, uv.u1, uv.v0, sky_light, block_light});
    out.push_back({x0, y1, z1, side.r, side.g, side.b, 1.0F, uv.u1, uv.v1, sky_light, block_light});
    out.push_back({x0, y0, z0, side.r, side.g, side.b, 1.0F, uv.u0, uv.v0, sky_light, block_light});
    out.push_back({x0, y1, z1, side.r, side.g, side.b, 1.0F, uv.u1, uv.v1, sky_light, block_light});
    out.push_back({x0, y1, z0, side.r, side.g, side.b, 1.0F, uv.u0, uv.v1, sky_light, block_light});
}

void AppendTileOutline(std::vector<BlockVertex>& out,
                       float tx,
                       float ty,
                       float z,
                       float thickness,
                       ColorRgb color) {
    const float x0 = tx;
    const float x1 = tx + 1.0F;
    const float y0 = ty;
    const float y1 = ty + 1.0F;
    AppendFrontQuad(out, x0, y0, x1, y0 + thickness, z, color);
    AppendFrontQuad(out, x0, y1 - thickness, x1, y1, z, color);
    AppendFrontQuad(out, x0, y0 + thickness, x0 + thickness, y1 - thickness, z, color);
    AppendFrontQuad(out, x1 - thickness, y0 + thickness, x1, y1 - thickness, z, color);
}

ColorRgb ToolMatchColor(ToolMatch match) noexcept {
    switch (match) {
        case ToolMatch::kOptimal:
            return ColorRgb{0.20F, 0.92F, 0.32F};
        case ToolMatch::kNeutral:
            return ColorRgb{0.96F, 0.96F, 0.96F};
        case ToolMatch::kWrong:
            return ColorRgb{0.94F, 0.22F, 0.20F};
    }
    return ColorRgb{1.0F, 1.0F, 1.0F};
}

ColorRgb ActionQueueColor(ActionType type) noexcept {
    switch (type) {
        case ActionType::kMove:
            return ColorRgb{0.24F, 0.85F, 0.96F};
        case ActionType::kMineForeground:
        case ActionType::kMineBackwall:
            return ColorRgb{0.98F, 0.72F, 0.20F};
        case ActionType::kPlaceForeground:
        case ActionType::kPlaceMidground:
            return ColorRgb{0.42F, 0.95F, 0.45F};
        case ActionType::kCraft:
            return ColorRgb{0.82F, 0.56F, 0.98F};
        case ActionType::kSleep:
            return ColorRgb{0.44F, 0.72F, 0.98F};
    }
    return ColorRgb{1.0F, 1.0F, 1.0F};
}

ColorRgb HeldToolTint(ItemId item) noexcept {
    const ItemInfo& info = GetItemInfo(item);
    return ColorRgb{info.icon_r, info.icon_g, info.icon_b};
}

void AppendWorkerMesh(std::vector<BlockVertex>& out,
                      float center_x,
                      float feet_y,
                      const Worker& worker,
                      float sky_light,
                      float block_light) {
    const float swing =
        (worker.IsMoving() || worker.IsWorking())
            ? std::sin(worker.AnimTime() * 10.0F) * 0.14F
            : 0.0F;
    const float facing = static_cast<float>(worker.FacingDir());
    const float z0 = -0.64F;
    const float z1 = -0.18F;
    const WorkerAppearance& app = worker.Appearance();

    const ColorRgb pants{app.pants[0], app.pants[1], app.pants[2]};
    AppendBox25D(out, center_x - 0.20F + swing * 0.5F, feet_y, z0 + 0.06F,
                 center_x - 0.02F + swing * 0.5F, feet_y + 0.62F, z1 - 0.06F,
                 pants, sky_light, block_light);
    AppendBox25D(out, center_x + 0.02F - swing * 0.5F, feet_y, z0 + 0.06F,
                 center_x + 0.20F - swing * 0.5F, feet_y + 0.62F, z1 - 0.06F,
                 pants, sky_light, block_light);

    const ColorRgb tunic{app.tunic[0], app.tunic[1], app.tunic[2]};
    AppendBox25D(out, center_x - 0.24F, feet_y + 0.62F, z0,
                 center_x + 0.24F, feet_y + 1.35F, z1,
                 tunic, sky_light, block_light);

    if (worker.Items().Wearable(WearableSlot::kTorso).id == ItemId::kJetpack) {
        const float pack_x = center_x - facing * 0.26F;
        AppendBox25D(out, pack_x - 0.09F, feet_y + 0.68F, z0 + 0.06F,
                     pack_x + 0.09F, feet_y + 1.28F, z1 - 0.06F,
                     ColorRgb{0.84F, 0.34F, 0.18F}, sky_light, block_light);
    }

    const ColorRgb skin{app.skin[0], app.skin[1], app.skin[2]};
    const ColorRgb hair{app.hair[0], app.hair[1], app.hair[2]};
    AppendBox25D(out, center_x - 0.26F, feet_y + 1.35F, z0 - 0.02F,
                 center_x + 0.26F, feet_y + 1.80F, z1 + 0.02F,
                 skin, sky_light, block_light);
    AppendBox25D(out, center_x - 0.27F, feet_y + 1.76F, z0 - 0.03F,
                 center_x + 0.27F, feet_y + 1.94F, z1 + 0.03F,
                 hair, sky_light, block_light);

    const ItemStack head_gear = worker.Items().Wearable(WearableSlot::kHead);
    if (!head_gear.Empty()) {
        const ItemInfo& hinfo = GetItemInfo(head_gear.id);
        AppendBox25D(out, center_x - 0.29F, feet_y + 1.82F, z0 - 0.05F,
                     center_x + 0.29F, feet_y + 2.02F, z1 + 0.05F,
                     ColorRgb{hinfo.icon_r, hinfo.icon_g, hinfo.icon_b},
                     sky_light, block_light);
    }

    const float eye_x = center_x + facing * 0.10F;
    AppendFrontQuad(out, eye_x - 0.03F, feet_y + 1.56F,
                    eye_x + 0.03F, feet_y + 1.63F, z1 + 0.02F,
                    ColorRgb{0.10F, 0.10F, 0.12F}, sky_light, block_light);

    const float arm_y = feet_y + 0.80F + std::abs(swing) * 0.6F;
    const float arm_x = center_x + facing * 0.26F;
    AppendBox25D(out, arm_x - 0.08F, arm_y, z0 + 0.08F,
                 arm_x + 0.08F, arm_y + 0.45F, z1 + 0.04F,
                 skin, sky_light, block_light);
    const ItemId active_item = worker.Items().ActiveItemId();
    if (active_item != ItemId::kNone) {
        const ColorRgb tool_color = HeldToolTint(active_item);
        const float tool_blk =
            (active_item == ItemId::kTorch || active_item == ItemId::kOilLantern)
                ? 1.0F
                : block_light;
        AppendBox25D(out, arm_x + facing * 0.06F - 0.10F, arm_y - 0.05F, z0 + 0.12F,
                     arm_x + facing * 0.06F + 0.10F, arm_y + 0.22F, z1 + 0.08F,
                     tool_color, sky_light, tool_blk);
    }

    if (worker.ShowGearIndicator() || worker.IsWorking()) {
        const float gy = feet_y + 2.24F;
        const float angle = static_cast<float>(glfwGetTime()) * 6.0F;
        const float c = std::cos(angle) * 0.14F;
        const float s = std::sin(angle) * 0.14F;
        const ColorRgb gear{0.98F, 0.85F, 0.24F};
        AppendFrontQuad(out, center_x + c - 0.06F, gy + s - 0.06F,
                        center_x + c + 0.06F, gy + s + 0.06F, -0.10F, gear);
        AppendFrontQuad(out, center_x - c - 0.06F, gy - s - 0.06F,
                        center_x - c + 0.06F, gy - s + 0.06F, -0.10F, gear);
    }
}

void AppendFloraMesh(std::vector<BlockVertex>& out,
                     const World& world,
                     const Camera& camera,
                     const EcosystemManager& eco) {
    const float denom = static_cast<float>(kMaxLightLevel);
    for (const TreeInstance& t : eco.Trees()) {
        if (!t.alive) {
            continue;
        }
        const float rx = WrappedRenderX(static_cast<float>(t.x) + 0.5F,
                                        camera.CenterX(), world.Width());
        const float ry = static_cast<float>(t.y);
        const float sky_l = static_cast<float>(world.GetSkyLight(t.x, t.y)) / denom;
        const float blk_l =
            std::max(0.10F, static_cast<float>(world.GetBlockLight(t.x, t.y)) / denom);
        const TreeSpeciesInfo& info = GetTreeSpeciesInfo(t.species);
        const float scale = (0.35F + 0.65F * t.growth) * t.genetics.max_size;
        const float trunk_h = 2.6F * scale;
        const ColorRgb trunk_col{info.trunk_rgb[0], info.trunk_rgb[1], info.trunk_rgb[2]};
        const ColorRgb can_col{info.canopy_rgb[0], info.canopy_rgb[1], info.canopy_rgb[2]};
        AppendBox25D(out, rx - 0.14F, ry, -0.78F, rx + 0.14F, ry + trunk_h, -0.44F,
                     trunk_col, sky_l, blk_l);
        if (t.growth >= 0.45F) {
            const float cw = 1.05F * scale;
            const float ch = 1.25F * scale;
            AppendBox25D(out, rx - cw, ry + trunk_h - 0.3F, -0.84F,
                         rx + cw, ry + trunk_h + ch, -0.32F,
                         can_col, sky_l, blk_l);
            if (t.fruit_count > 0) {
                const ItemInfo& fi = GetItemInfo(info.fruit_item);
                const ColorRgb fcol{fi.icon_r, fi.icon_g, fi.icon_b};
                AppendFrontQuad(out, rx - 0.48F, ry + trunk_h + 0.15F,
                                rx - 0.28F, ry + trunk_h + 0.35F, -0.28F,
                                fcol, sky_l, blk_l);
                if (t.fruit_count >= 2) {
                    AppendFrontQuad(out, rx + 0.22F, ry + trunk_h + 0.35F,
                                    rx + 0.42F, ry + trunk_h + 0.55F, -0.28F,
                                    fcol, sky_l, blk_l);
                }
            }
        }
    }

    for (const CropInstance& c : eco.Crops()) {
        if (!c.alive) {
            continue;
        }
        const float rx = WrappedRenderX(static_cast<float>(c.x) + 0.5F,
                                        camera.CenterX(), world.Width());
        const float ry = static_cast<float>(c.y);
        const CropSpeciesInfo& info = GetCropSpeciesInfo(c.species);
        const float sky_l =
            info.emits_glow ? -1.0F
                            : static_cast<float>(world.GetSkyLight(c.x, c.y)) / denom;
        const float blk_l =
            info.emits_glow ? 1.0F
                            : std::max(0.10F,
                                       static_cast<float>(world.GetBlockLight(c.x, c.y)) / denom);
        const float h = 0.28F + 0.52F * c.growth * c.genetics.max_size;
        const ColorRgb stem{0.24F, 0.62F, 0.24F};
        const ColorRgb head{info.color_rgb[0], info.color_rgb[1], info.color_rgb[2]};
        AppendFrontQuad(out, rx - 0.08F, ry, rx + 0.08F, ry + h, -0.62F,
                        stem, sky_l, blk_l);
        if (c.growth >= 0.65F) {
            AppendFrontQuad(out, rx - 0.20F, ry + h * 0.68F,
                            rx + 0.20F, ry + h + 0.12F, -0.58F,
                            head, sky_l, blk_l);
        }
    }

    for (const TulipInstance& tl : eco.Tulips()) {
        if (!tl.alive) {
            continue;
        }
        const float rx = WrappedRenderX(static_cast<float>(tl.x) + 0.5F,
                                        camera.CenterX(), world.Width());
        const float ry = static_cast<float>(tl.y);
        const float sky_l = static_cast<float>(world.GetSkyLight(tl.x, tl.y)) / denom;
        const float blk_l =
            std::max(0.12F, static_cast<float>(world.GetBlockLight(tl.x, tl.y)) / denom);
        const auto c1 = TulipColorRgb(tl.genetics.primary);
        const auto c2 = TulipColorRgb(tl.genetics.secondary);
        AppendFrontQuad(out, rx - 0.05F, ry, rx + 0.05F, ry + 0.45F, -0.58F,
                        ColorRgb{0.20F, 0.68F, 0.24F}, sky_l, blk_l);
        AppendFrontQuad(out, rx - 0.16F, ry + 0.42F, rx + 0.02F, ry + 0.66F, -0.54F,
                        ColorRgb{c1[0], c1[1], c1[2]}, sky_l, blk_l);
        AppendFrontQuad(out, rx + 0.00F, ry + 0.42F, rx + 0.16F, ry + 0.66F, -0.54F,
                        ColorRgb{c2[0], c2[1], c2[2]}, sky_l, blk_l);
    }
}

void AppendCreatureMesh(std::vector<BlockVertex>& out,
                        const World& world,
                        const Camera& camera,
                        const CreatureInstance& c) {
    const float cx = WrappedRenderX(c.x, camera.CenterX(), world.Width());
    const float cy = c.y;
    const int wx = world.WrapX(static_cast<int>(std::floor(c.x)));
    const int wy = std::clamp(static_cast<int>(std::floor(cy)), 0, world.Height() - 1);
    const float denom = static_cast<float>(kMaxLightLevel);
    const float sky_l = static_cast<float>(world.GetSkyLight(wx, wy)) / denom;
    const float blk_l =
        std::max(0.12F, static_cast<float>(world.GetBlockLight(wx, wy)) / denom);

    ColorRgb body{0.76F, 0.64F, 0.48F};
    float w = 0.34F;
    float h = 0.68F;
    switch (c.type) {
        case CreatureType::kDodo: {
            const float tint =
                static_cast<float>(static_cast<int>(c.dodo_variant)) / 16.0F;
            body = ColorRgb{0.58F + 0.35F * tint, 0.48F + 0.22F * (1.0F - tint), 0.36F + 0.50F * tint};
            w = 0.28F;
            h = 0.60F;
            break;
        }
        case CreatureType::kDonkey:
        case CreatureType::kUnicorn: {
            const float cf = static_cast<float>(c.equine_color) / 11.0F;
            body = (c.type == CreatureType::kUnicorn)
                       ? ColorRgb{0.96F, 0.90F, 0.98F}
                       : ColorRgb{0.42F + 0.46F * cf, 0.32F + 0.44F * (1.0F - cf), 0.24F + 0.58F * cf};
            w = 0.46F;
            h = 0.95F;
            break;
        }
        case CreatureType::kYak:
            body = c.shaved ? ColorRgb{0.46F, 0.34F, 0.26F} : ColorRgb{0.82F, 0.78F, 0.70F};
            w = 0.54F;
            h = 1.05F;
            break;
        case CreatureType::kDropbear:
            body = ColorRgb{0.44F, 0.38F, 0.34F};
            w = 0.32F;
            h = 0.72F;
            break;
        case CreatureType::kScorpion:
            body = ColorRgb{0.32F, 0.20F, 0.14F};
            w = 0.40F;
            h = 0.42F;
            break;
        case CreatureType::kFish:
            body = ColorRgb{0.96F, 0.62F, 0.24F};
            w = 0.28F;
            h = 0.32F;
            break;
        case CreatureType::kShark:
            body = ColorRgb{0.46F, 0.54F, 0.64F};
            w = 0.62F;
            h = 0.58F;
            break;
        case CreatureType::kCaveTroll:
            body = ColorRgb{0.46F, 0.64F, 0.58F};
            w = 0.64F;
            h = 1.85F;
            break;
        default:
            break;
    }

    AppendBox25D(out, cx - w, cy + 0.14F, -0.58F, cx + w, cy + h, -0.22F,
                 body, sky_l, blk_l);
    // Legs or fins.
    AppendBox25D(out, cx - w * 0.75F, cy, -0.54F, cx - w * 0.40F, cy + 0.20F, -0.26F,
                 ColorRgb{body.r * 0.68F, body.g * 0.68F, body.b * 0.68F}, sky_l, blk_l);
    AppendBox25D(out, cx + w * 0.40F, cy, -0.54F, cx + w * 0.75F, cy + 0.20F, -0.26F,
                 ColorRgb{body.r * 0.68F, body.g * 0.68F, body.b * 0.68F}, sky_l, blk_l);

    if (c.type == CreatureType::kUnicorn) {
        // Shining Unicorn horn & sparkle.
        AppendFrontQuad(out, cx + c.facing * w - 0.04F, cy + h,
                        cx + c.facing * w + 0.08F, cy + h + 0.36F, -0.18F,
                        ColorRgb{0.98F, 0.90F, 0.36F}, -1.0F, 1.0F);
    }
    if (c.tamed) {
        AppendFrontQuad(out, cx - 0.08F, cy + h + 0.16F, cx + 0.08F, cy + h + 0.30F,
                        -0.14F, ColorRgb{0.96F, 0.28F, 0.46F}, -1.0F, 1.0F);
    }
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
    glGetError();

    if (!InitializeWorldPipeline() || !InitializeSkyPipeline() ||
        !InitializeMapPipeline() || !InitializeUiPipeline()) {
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

void Renderer::DrawFrame(const World& world,
                         const Camera& camera,
                         const Worker& worker,
                         const SkyState& sky,
                         const RenderOverlayState& overlay,
                         const Hud& hud,
                         const WorldClock& clock,
                         float time_scale,
                         const HudContextState& hud_ctx) noexcept {
    int framebuffer_width = 0;
    int framebuffer_height = 0;
    glfwGetFramebufferSize(window_, &framebuffer_width, &framebuffer_height);
    if (framebuffer_width <= 0 || framebuffer_height <= 0) {
        return;
    }

    glViewport(0, 0, framebuffer_width, framebuffer_height);
    glClearColor(0.03F, 0.06F, 0.14F, 1.0F);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const float aspect =
        static_cast<float>(framebuffer_width) / static_cast<float>(framebuffer_height);
    if (camera.IsMapView()) {
        RenderMapView(world, camera, worker, aspect, hud_ctx);
    } else {
        RenderSkyBackground(world, camera, sky, aspect);
        const VisibleChunkRange visible = camera.ComputeVisibleChunks(aspect);
        EnsureVisibleChunksUploaded(world, visible);
        RenderOpaqueWorldChunks(world, camera, sky, visible, aspect);
        RenderEntitiesAndOverlays(world, camera, worker, sky, overlay, aspect, hud_ctx);
        RenderTranslucentWorldChunks(world, camera, sky, visible, aspect);
    }

    if (!hud_ctx.camera_mode) {
        RenderHudOverlay(world, worker, hud, clock, time_scale, hud_ctx);
    }
    glfwSwapBuffers(window_);
}

void Renderer::SetWindowTitle(const char* title) noexcept {
    if (window_ != nullptr && title != nullptr) {
        glfwSetWindowTitle(window_, title);
    }
}

GLFWwindow* Renderer::Window() const noexcept {
    return window_;
}

bool Renderer::InitializeWorldPipeline() noexcept {
    if (!world_shader_.Compile(kWorldVertexShaderSource,
                               kWorldFragmentShaderSource)) {
        return false;
    }

    glGenTextures(1, &atlas_texture_);
    glGenVertexArrays(1, &overlay_vao_);
    glGenBuffers(1, &overlay_vbo_);
    if (atlas_texture_ == 0 || overlay_vao_ == 0 || overlay_vbo_ == 0) {
        std::cerr << "Failed to allocate OpenGL resources for world rendering.\n";
        return false;
    }

    const TextureAtlasData atlas = BuildProceduralTextureAtlas();
    glBindTexture(GL_TEXTURE_2D, atlas_texture_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 GL_RGBA8,
                 atlas.width,
                 atlas.height,
                 0,
                 GL_RGBA,
                 GL_UNSIGNED_BYTE,
                 atlas.rgba.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    glBindVertexArray(overlay_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, overlay_vbo_);
    ConfigureBlockVertexAttributes();
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    return true;
}

bool Renderer::InitializeSkyPipeline() noexcept {
    return sky_shader_.Compile(kFullscreenVertexShaderSource,
                               kSkyFragmentShaderSource);
}

bool Renderer::InitializeMapPipeline() noexcept {
    if (!map_shader_.Compile(kFullscreenVertexShaderSource,
                             kMapFragmentShaderSource)) {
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

bool Renderer::InitializeUiPipeline() noexcept {
    if (!ui_rect_shader_.Compile(kUiRectVertexShaderSource,
                                 kUiRectFragmentShaderSource) ||
        !ui_text_shader_.Compile(kUiTextVertexShaderSource,
                                 kUiTextFragmentShaderSource)) {
        return false;
    }

    if (!ui_font_.Build()) {
        std::cerr << "Failed to bake UI font atlas.\n";
        return false;
    }

    glGenTextures(1, &font_texture_);
    glGenVertexArrays(1, &ui_rect_vao_);
    glGenBuffers(1, &ui_rect_vbo_);
    glGenVertexArrays(1, &ui_text_vao_);
    glGenBuffers(1, &ui_text_vbo_);
    if (font_texture_ == 0 || ui_rect_vao_ == 0 || ui_rect_vbo_ == 0 ||
        ui_text_vao_ == 0 || ui_text_vbo_ == 0) {
        std::cerr << "Failed to allocate OpenGL resources for UI rendering.\n";
        return false;
    }

    glBindTexture(GL_TEXTURE_2D, font_texture_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 GL_RGBA8,
                 ui_font_.AtlasWidth(),
                 ui_font_.AtlasHeight(),
                 0,
                 GL_RGBA,
                 GL_UNSIGNED_BYTE,
                 ui_font_.RgbaData().data());
    glBindTexture(GL_TEXTURE_2D, 0);

    glBindVertexArray(ui_rect_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, ui_rect_vbo_);
    ConfigureUiRectVertexAttributes();
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glBindVertexArray(ui_text_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, ui_text_vbo_);
    ConfigureUiTextVertexAttributes();
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return true;
}

void Renderer::EnsureVisibleChunksUploaded(
    const World& world,
    const VisibleChunkRange& visible) noexcept {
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
                gpu.revision = chunk->revision;
                UploadVertexBuffer(gpu.opaque_vao,
                                   gpu.opaque_vbo,
                                   gpu.opaque_vertex_count,
                                   mesh.opaque_vertices);
                UploadVertexBuffer(gpu.translucent_vao,
                                   gpu.translucent_vbo,
                                   gpu.translucent_vertex_count,
                                   mesh.translucent_vertices);
            }
        }
    }
}

void Renderer::RenderSkyBackground(const World& world,
                                   const Camera& camera,
                                   const SkyState& sky,
                                   float aspect_ratio) noexcept {
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    const float space_fade = std::clamp(
        (camera.CenterY() - static_cast<float>(world.SeaLevel() + 180)) / 240.0F,
        0.0F,
        1.0F);

    sky_shader_.Use();
    sky_shader_.SetVec3("u_sky_top", sky.sky_top_color);
    sky_shader_.SetVec3("u_sky_horizon", sky.sky_horizon_color);
    sky_shader_.SetVec2("u_sun_pos", sky.sun_screen_offset);
    sky_shader_.SetVec2("u_moon_pos", sky.moon_screen_offset);
    sky_shader_.SetFloat("u_star_vis", sky.star_visibility);
    sky_shader_.SetFloat("u_aspect", std::max(0.1F, aspect_ratio));
    sky_shader_.SetFloat("u_cam_x", camera.CenterX());
    sky_shader_.SetFloat("u_altitude_space", space_fade);
    sky_shader_.SetInt("u_moon_phase", sky.moon_phase);

    glBindVertexArray(map_vao_);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
}

void Renderer::RenderOpaqueWorldChunks(const World& world,
                                       const Camera& camera,
                                       const SkyState& sky,
                                       const VisibleChunkRange& visible,
                                       float aspect_ratio) noexcept {
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    const glm::mat4 vp =
        camera.ProjectionMatrix(aspect_ratio) * camera.ViewMatrix();

    world_shader_.Use();
    world_shader_.SetInt("u_atlas", 0);
    world_shader_.SetVec3("u_sky_light", sky.sky_light_tint);
    world_shader_.SetVec3("u_block_light", glm::vec3(1.0F, 0.84F, 0.56F));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlas_texture_);

    for (int cy = visible.min_cy; cy <= visible.max_cy; ++cy) {
        for (int cx = visible.min_cx; cx <= visible.max_cx; ++cx) {
            const int wrapped_cx = world.WrapChunkX(cx);
            const auto it = chunk_meshes_.find(PackChunkKey(wrapped_cx, cy));
            if (it == chunk_meshes_.end() ||
                it->second.opaque_vertex_count == 0 ||
                it->second.opaque_vao == 0) {
                continue;
            }

            const float wrap_shift_x =
                static_cast<float>((cx - wrapped_cx) * kChunkSize);
            const glm::mat4 model = glm::translate(
                glm::mat4(1.0F), glm::vec3(wrap_shift_x, 0.0F, 0.0F));
            world_shader_.SetMat4("u_mvp", vp * model);

            glBindVertexArray(it->second.opaque_vao);
            glDrawArrays(GL_TRIANGLES, 0, it->second.opaque_vertex_count);
        }
    }

    glBindVertexArray(0);
}

void Renderer::RenderTranslucentWorldChunks(const World& world,
                                            const Camera& camera,
                                            const SkyState& sky,
                                            const VisibleChunkRange& visible,
                                            float aspect_ratio) noexcept {
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);

    const glm::mat4 vp =
        camera.ProjectionMatrix(aspect_ratio) * camera.ViewMatrix();

    world_shader_.Use();
    world_shader_.SetInt("u_atlas", 0);
    world_shader_.SetVec3("u_sky_light", sky.sky_light_tint);
    world_shader_.SetVec3("u_block_light", glm::vec3(1.0F, 0.84F, 0.56F));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlas_texture_);

    for (int cy = visible.min_cy; cy <= visible.max_cy; ++cy) {
        for (int cx = visible.min_cx; cx <= visible.max_cx; ++cx) {
            const int wrapped_cx = world.WrapChunkX(cx);
            const auto it = chunk_meshes_.find(PackChunkKey(wrapped_cx, cy));
            if (it == chunk_meshes_.end() ||
                it->second.translucent_vertex_count == 0 ||
                it->second.translucent_vao == 0) {
                continue;
            }

            const float wrap_shift_x =
                static_cast<float>((cx - wrapped_cx) * kChunkSize);
            const glm::mat4 model = glm::translate(
                glm::mat4(1.0F), glm::vec3(wrap_shift_x, 0.0F, 0.0F));
            world_shader_.SetMat4("u_mvp", vp * model);

            glBindVertexArray(it->second.translucent_vao);
            glDrawArrays(GL_TRIANGLES, 0, it->second.translucent_vertex_count);
        }
    }

    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Renderer::RenderEntitiesAndOverlays(const World& world,
                                         const Camera& camera,
                                         const Worker& worker,
                                         const SkyState& sky,
                                         const RenderOverlayState& overlay,
                                         float aspect_ratio,
                                         const HudContextState& hud_ctx) noexcept {
    std::vector<BlockVertex> vertices;
    vertices.reserve(512);
    const WeatherType weather = hud_ctx.weather;

    auto draw_one_worker = [&](const Worker& w) {
        if (!w.IsInitialized()) {
            return;
        }
        const float wx_ren =
            WrappedRenderX(w.PosX(), camera.CenterX(), world.Width());
        const int wx = world.WrapX(w.TileX());
        const int wy = std::clamp(w.TileY() + 1, 0, world.Height() - 1);
        const float denom = static_cast<float>(kMaxLightLevel);
        const float w_sky = static_cast<float>(world.GetSkyLight(wx, wy)) / denom;
        const float w_blk =
            std::max(0.12F, static_cast<float>(world.GetBlockLight(wx, wy)) / denom);
        AppendWorkerMesh(vertices, wx_ren, w.PosY(), w, w_sky, w_blk);
    };

    if (hud_ctx.ecosystem != nullptr) {
        AppendFloraMesh(vertices, world, camera, *hud_ctx.ecosystem);
        for (const CreatureInstance& c : hud_ctx.ecosystem->Creatures()) {
            if (c.alive && !c.caged) {
                AppendCreatureMesh(vertices, world, camera, c);
            }
        }
    }

    if (hud_ctx.workers != nullptr) {
        for (const Worker& w : hud_ctx.workers->All()) {
            draw_one_worker(w);
        }
    } else {
        draw_one_worker(worker);
    }

    if (!hud_ctx.camera_mode) {
        const auto& queue = worker.Queue();
        for (std::size_t i = 0; i < queue.size(); ++i) {
            const QueuedAction& action = queue[i];
            const float rx = WrappedRenderX(static_cast<float>(action.x) + 0.5F,
                                            camera.CenterX(),
                                            world.Width()) -
                             0.5F;
            const float ry = static_cast<float>(action.y);
            const float z =
                (action.type == ActionType::kMineBackwall) ? -0.97F : 0.02F;
            AppendTileOutline(
                vertices, rx, ry, z, 0.07F, ActionQueueColor(action.type));

            if (i == 0 && worker.ActionProgress() > 0.0F) {
                const float progress = worker.ActionProgress();
                AppendFrontQuad(vertices,
                                rx + 0.08F,
                                ry + 1.08F,
                                rx + 0.92F,
                                ry + 1.22F,
                                0.04F,
                                ColorRgb{0.12F, 0.12F, 0.14F});
                AppendFrontQuad(vertices,
                                rx + 0.10F,
                                ry + 1.10F,
                                rx + 0.10F + 0.80F * progress,
                                ry + 1.20F,
                                0.05F,
                                ColorRgb{0.98F, 0.82F, 0.22F});
            }
        }

        if (overlay.show_hover && overlay.hovered_tile.valid) {
            const float hx = static_cast<float>(overlay.hovered_tile.unwrapped_x);
            const float hy = static_cast<float>(overlay.hovered_tile.y);
            const float hz = overlay.hovered_tile.hit_foreground ? 0.03F : -0.96F;
            AppendTileOutline(
                vertices, hx, hy, hz, 0.08F, ToolMatchColor(overlay.hover_match));
        }
    }

    // Weather precipitation particles (Rain streaks / Snowflakes) above surface.
    if (weather == WeatherType::kRain || weather == WeatherType::kSnow) {
        const float vis_h = camera.VisibleHeight();
        const float vis_w = vis_h * std::max(0.1F, aspect_ratio);
        const float left_x = camera.CenterX() - vis_w * 0.55F;
        const float bot_y = camera.CenterY() - vis_h * 0.55F;
        const float t = static_cast<float>(glfwGetTime());
        const bool is_snow = (weather == WeatherType::kSnow);
        const float fall_speed = is_snow ? 3.2F : 16.0F;
        const int particle_count = is_snow ? 90 : 120;
        const ColorRgb col =
            is_snow ? ColorRgb{0.94F, 0.97F, 1.00F} : ColorRgb{0.48F, 0.74F, 0.98F};

        for (int i = 0; i < particle_count; ++i) {
            const float seed_x = static_cast<float>((i * 73 + 19) % 100) / 100.0F;
            const float seed_y = static_cast<float>((i * 41 + 7) % 100) / 100.0F;
            const float drift_x = is_snow ? std::sin(t * 2.0F + static_cast<float>(i)) * 0.6F
                                          : -t * 2.2F;
            const float px = left_x + std::fmod(seed_x * vis_w * 1.1F + drift_x + 1000.0F,
                                                vis_w * 1.1F);
            const float py = bot_y + std::fmod(seed_y * vis_h * 1.1F - t * fall_speed + 1000.0F,
                                               vis_h * 1.1F);
            const int wx = world.WrapX(static_cast<int>(std::floor(px)));
            const int wy = static_cast<int>(std::floor(py));
            if (world.IsValidY(wy) && wy > world.SurfaceHeightAt(wx) &&
                world.GetTile(wx, wy).foreground == BlockType::kAir) {
                const float w = is_snow ? 0.14F : 0.05F;
                const float h = is_snow ? 0.14F : 0.42F;
                AppendFrontQuad(vertices, px, py, px + w, py + h, 0.06F, col);
            }
        }
    }

    if (vertices.empty()) {
        return;
    }

    const glm::mat4 vp =
        camera.ProjectionMatrix(aspect_ratio) * camera.ViewMatrix();
    world_shader_.Use();
    world_shader_.SetInt("u_atlas", 0);
    world_shader_.SetVec3("u_sky_light", sky.sky_light_tint);
    world_shader_.SetVec3("u_block_light", glm::vec3(1.0F, 0.84F, 0.56F));
    world_shader_.SetMat4("u_mvp", vp);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlas_texture_);

    glBindVertexArray(overlay_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, overlay_vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(BlockVertex)),
                 vertices.data(),
                 GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Renderer::RenderMapView(const World& world,
                             const Camera& camera,
                             const Worker& worker,
                             float aspect_ratio,
                             const HudContextState& hud_ctx) noexcept {
    EnsureMapTexture(world);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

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

    if (worker.IsInitialized()) {
        const float half = std::max(3.0F, visible_h * 0.012F);
        std::vector<BlockVertex> marker_verts;
        if (hud_ctx.workers != nullptr) {
            for (int i = 0; i < hud_ctx.workers->Count(); ++i) {
                const Worker& w = hud_ctx.workers->At(i);
                const float mx = WrappedRenderX(w.PosX(), camera.CenterX(), world.Width());
                const float my = w.PosY() + 1.0F;
                const ColorRgb col =
                    (i == hud_ctx.workers->ActiveIndex())
                        ? ColorRgb{0.98F, 0.25F, 0.22F}
                        : ColorRgb{0.98F, 0.84F, 0.24F};
                AppendFrontQuad(marker_verts, mx - half, my - half,
                                mx + half, my + half, 0.0F, col);
            }
        } else {
            const float marker_x =
                WrappedRenderX(worker.PosX(), camera.CenterX(), world.Width());
            const float marker_y = worker.PosY() + 1.0F;
            AppendFrontQuad(marker_verts,
                            marker_x - half,
                            marker_y - half,
                            marker_x + half,
                            marker_y + half,
                            0.0F,
                            ColorRgb{0.98F, 0.25F, 0.22F});
        }
        const glm::mat4 ortho = glm::ortho(camera.CenterX() - visible_w * 0.5F,
                                           camera.CenterX() + visible_w * 0.5F,
                                           camera.CenterY() - visible_h * 0.5F,
                                           camera.CenterY() + visible_h * 0.5F,
                                           -1.0F,
                                           1.0F);
        world_shader_.Use();
        world_shader_.SetInt("u_atlas", 0);
        world_shader_.SetVec3("u_sky_light", glm::vec3(1.0F));
        world_shader_.SetVec3("u_block_light", glm::vec3(1.0F));
        world_shader_.SetMat4("u_mvp", ortho);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, atlas_texture_);

        glBindVertexArray(overlay_vao_);
        glBindBuffer(GL_ARRAY_BUFFER, overlay_vbo_);
        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(marker_verts.size() * sizeof(BlockVertex)),
            marker_verts.data(),
            GL_DYNAMIC_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(marker_verts.size()));
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);
    }
}

void Renderer::RenderHudOverlay(const World& world,
                                const Worker& worker,
                                const Hud& hud,
                                const WorldClock& clock,
                                float time_scale,
                                const HudContextState& hud_ctx) noexcept {
    int win_w = 0;
    int win_h = 0;
    glfwGetWindowSize(window_, &win_w, &win_h);
    if (win_w <= 0 || win_h <= 0) {
        return;
    }

    ui_draw_list_.Clear();
    hud.BuildDrawList(ui_draw_list_, ui_font_, win_w, win_h, world, worker,
                      clock, time_scale, hud_ctx);
    if (ui_draw_list_.batches.empty()) {
        return;
    }

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const glm::mat4 ortho = glm::ortho(0.0F,
                                       static_cast<float>(win_w),
                                       static_cast<float>(win_h),
                                       0.0F,
                                       -1.0F,
                                       1.0F);

    if (!ui_draw_list_.rect_vertices.empty()) {
        glBindBuffer(GL_ARRAY_BUFFER, ui_rect_vbo_);
        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(ui_draw_list_.rect_vertices.size() *
                                    sizeof(UiRectVertex)),
            ui_draw_list_.rect_vertices.data(),
            GL_STREAM_DRAW);
    }
    if (!ui_draw_list_.text_vertices.empty()) {
        glBindBuffer(GL_ARRAY_BUFFER, ui_text_vbo_);
        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(ui_draw_list_.text_vertices.size() *
                                    sizeof(UiTextVertex)),
            ui_draw_list_.text_vertices.data(),
            GL_STREAM_DRAW);
    }
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    bool active_set = false;
    UiBatchKind active_kind = UiBatchKind::kRects;
    for (const UiDrawBatch& batch : ui_draw_list_.batches) {
        if (batch.count == 0U) {
            continue;
        }
        if (!active_set || active_kind != batch.kind) {
            active_set = true;
            active_kind = batch.kind;
            if (batch.kind == UiBatchKind::kRects) {
                ui_rect_shader_.Use();
                ui_rect_shader_.SetInt("u_atlas", 0);
                ui_rect_shader_.SetMat4("u_mvp", ortho);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, atlas_texture_);
                glBindVertexArray(ui_rect_vao_);
            } else {
                ui_text_shader_.Use();
                ui_text_shader_.SetInt("u_font", 0);
                ui_text_shader_.SetMat4("u_mvp", ortho);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, font_texture_);
                glBindVertexArray(ui_text_vao_);
            }
        }
        glDrawArrays(GL_TRIANGLES,
                     static_cast<GLint>(batch.offset),
                     static_cast<GLsizei>(batch.count));
    }

    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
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
            ColorRgb pixel{0.0F, 0.0F, 0.0F};
            if (!world.FogOfWarEnabled() || world.IsExplored(wx, ty)) {
                const Tile tile = world.GetTile(wx, ty);
                pixel = sky_color;
                if (IsSolidOpaque(tile.foreground) || IsFluid(tile.foreground)) {
                    pixel = GetBlockMapColor(tile.foreground);
                } else if (tile.backwall != BlockType::kAir) {
                    const ColorRgb wall = GetBlockMapColor(tile.backwall);
                    pixel = ColorRgb{wall.r * 0.45F, wall.g * 0.45F, wall.b * 0.45F};
                }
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
        if (gpu.opaque_vbo != 0) {
            glDeleteBuffers(1, &gpu.opaque_vbo);
        }
        if (gpu.opaque_vao != 0) {
            glDeleteVertexArrays(1, &gpu.opaque_vao);
        }
        if (gpu.translucent_vbo != 0) {
            glDeleteBuffers(1, &gpu.translucent_vbo);
        }
        if (gpu.translucent_vao != 0) {
            glDeleteVertexArrays(1, &gpu.translucent_vao);
        }
    }
    chunk_meshes_.clear();

    if (atlas_texture_ != 0) {
        glDeleteTextures(1, &atlas_texture_);
        atlas_texture_ = 0;
    }
    if (overlay_vbo_ != 0) {
        glDeleteBuffers(1, &overlay_vbo_);
        overlay_vbo_ = 0;
    }
    if (overlay_vao_ != 0) {
        glDeleteVertexArrays(1, &overlay_vao_);
        overlay_vao_ = 0;
    }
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
    if (font_texture_ != 0) {
        glDeleteTextures(1, &font_texture_);
        font_texture_ = 0;
    }
    if (ui_rect_vbo_ != 0) {
        glDeleteBuffers(1, &ui_rect_vbo_);
        ui_rect_vbo_ = 0;
    }
    if (ui_rect_vao_ != 0) {
        glDeleteVertexArrays(1, &ui_rect_vao_);
        ui_rect_vao_ = 0;
    }
    if (ui_text_vbo_ != 0) {
        glDeleteBuffers(1, &ui_text_vbo_);
        ui_text_vbo_ = 0;
    }
    if (ui_text_vao_ != 0) {
        glDeleteVertexArrays(1, &ui_text_vao_);
        ui_text_vao_ = 0;
    }
    world_shader_.Reset();
    sky_shader_.Reset();
    map_shader_.Reset();
    ui_rect_shader_.Reset();
    ui_text_shader_.Reset();
}

std::uint64_t Renderer::PackChunkKey(int wrapped_cx, int cy) noexcept {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(wrapped_cx)) << 32) |
           static_cast<std::uint64_t>(static_cast<std::uint32_t>(cy));
}

}  // namespace blockheads
