#ifndef BLOCKHEADS_SRC_UI_DRAW_HPP_
#define BLOCKHEADS_SRC_UI_DRAW_HPP_

#include "texture_atlas.hpp"
#include "ui_font.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <vector>

namespace blockheads {

struct UiColor {
    float r = 1.0F;
    float g = 1.0F;
    float b = 1.0F;
    float a = 1.0F;

    [[nodiscard]] constexpr UiColor WithAlpha(float alpha) const noexcept {
        return UiColor{r, g, b, alpha};
    }

    [[nodiscard]] constexpr UiColor ScaledAlpha(float mul) const noexcept {
        return UiColor{r, g, b, a * mul};
    }
};

struct UiRect {
    float x = 0.0F;
    float y = 0.0F;
    float w = 0.0F;
    float h = 0.0F;

    [[nodiscard]] constexpr bool Contains(float px, float py) const noexcept {
        return px >= x && px <= (x + w) && py >= y && py <= (y + h);
    }

    [[nodiscard]] constexpr UiRect Inset(float pad) const noexcept {
        return UiRect{x + pad, y + pad, std::max(0.0F, w - pad * 2.0F),
                      std::max(0.0F, h - pad * 2.0F)};
    }
};

// Vertex consumed by the OpenGL rounded-rectangle SDF & icon shader.
struct UiRectVertex {
    float x = 0.0F;
    float y = 0.0F;
    float lx = 0.0F;
    float ly = 0.0F;
    float hw = 0.0F;
    float hh = 0.0F;
    float radius = 0.0F;
    float border_w = 0.0F;
    float feather = 1.0F;
    float highlight = 0.0F;
    float top_r = 1.0F;
    float top_g = 1.0F;
    float top_b = 1.0F;
    float top_a = 1.0F;
    float bot_r = 1.0F;
    float bot_g = 1.0F;
    float bot_b = 1.0F;
    float bot_a = 1.0F;
    float brd_r = 1.0F;
    float brd_g = 1.0F;
    float brd_b = 1.0F;
    float brd_a = 0.0F;
    float u = -1.0F;
    float v = -1.0F;
};

struct UiTextVertex {
    float x = 0.0F;
    float y = 0.0F;
    float u = 0.0F;
    float v = 0.0F;
    float r = 1.0F;
    float g = 1.0F;
    float b = 1.0F;
    float a = 1.0F;
};

enum class UiBatchKind : std::uint8_t {
    kRects = 0,
    kText = 1,
};

struct UiDrawBatch {
    UiBatchKind kind = UiBatchKind::kRects;
    std::uint32_t offset = 0U;
    std::uint32_t count = 0U;
};

struct UiRectStyle {
    UiColor top_color{0.10F, 0.14F, 0.21F, 0.90F};
    UiColor bottom_color{0.07F, 0.10F, 0.16F, 0.92F};
    UiColor border_color{0.35F, 0.45F, 0.62F, 0.55F};
    float radius = 10.0F;
    float border_width = 1.0F;
    float top_highlight = 0.05F;
};

// Painter's-order UI draw list accumulating SDF rounded rects, atlas icons, and smooth text.
struct UiDrawList {
    std::vector<UiRectVertex> rect_vertices;
    std::vector<UiTextVertex> text_vertices;
    std::vector<UiDrawBatch> batches;

    void Clear() noexcept {
        rect_vertices.clear();
        text_vertices.clear();
        batches.clear();
    }

    void PushBatch(UiBatchKind kind, std::uint32_t vert_offset, std::uint32_t vert_count) {
        if (!batches.empty() && batches.back().kind == kind) {
            batches.back().count += vert_count;
            return;
        }
        batches.push_back(UiDrawBatch{kind, vert_offset, vert_count});
    }

    void AddRect(const UiRect& rect, const UiRectStyle& style) {
        if (rect.w <= 0.0F || rect.h <= 0.0F) {
            return;
        }
        const float hw = rect.w * 0.5F;
        const float hh = rect.h * 0.5F;
        const float clamped_r = std::min(style.radius, std::min(hw, hh));
        const float pad = 1.5F;
        const float cx = rect.x + hw;
        const float cy = rect.y + hh;
        const float x0 = rect.x - pad;
        const float y0 = rect.y - pad;
        const float x1 = rect.x + rect.w + pad;
        const float y1 = rect.y + rect.h + pad;

        auto make_vert = [&](float px, float py) {
            return UiRectVertex{
                px, py,
                px - cx, py - cy,
                hw, hh,
                clamped_r, style.border_width, 1.0F, style.top_highlight,
                style.top_color.r, style.top_color.g, style.top_color.b, style.top_color.a,
                style.bottom_color.r, style.bottom_color.g, style.bottom_color.b,
                style.bottom_color.a,
                style.border_color.r, style.border_color.g, style.border_color.b,
                style.border_color.a,
                -1.0F, -1.0F};
        };

        const std::uint32_t offset = static_cast<std::uint32_t>(rect_vertices.size());
        const UiRectVertex v0 = make_vert(x0, y0);
        const UiRectVertex v1 = make_vert(x0, y1);
        const UiRectVertex v2 = make_vert(x1, y1);
        const UiRectVertex v3 = make_vert(x1, y0);
        rect_vertices.push_back(v0);
        rect_vertices.push_back(v1);
        rect_vertices.push_back(v2);
        rect_vertices.push_back(v0);
        rect_vertices.push_back(v2);
        rect_vertices.push_back(v3);
        PushBatch(UiBatchKind::kRects, offset, 6U);
    }

    void AddFlatRect(const UiRect& rect,
                     UiColor color,
                     float radius = 0.0F,
                     UiColor border = UiColor{0.0F, 0.0F, 0.0F, 0.0F},
                     float border_width = 0.0F) {
        UiRectStyle style;
        style.top_color = color;
        style.bottom_color = color;
        style.border_color = border;
        style.radius = radius;
        style.border_width = border_width;
        style.top_highlight = 0.0F;
        AddRect(rect, style);
    }

    void AddShadow(const UiRect& rect,
                   float radius,
                   float blur = 12.0F,
                   float offset_y = 4.0F,
                   float alpha = 0.36F) {
        if (rect.w <= 0.0F || rect.h <= 0.0F || alpha <= 0.001F) {
            return;
        }
        const float hw = rect.w * 0.5F;
        const float hh = rect.h * 0.5F;
        const float clamped_r = std::min(radius, std::min(hw, hh));
        const float cx = rect.x + hw;
        const float cy = rect.y + offset_y + hh;
        const float x0 = rect.x - blur;
        const float y0 = rect.y + offset_y - blur;
        const float x1 = rect.x + rect.w + blur;
        const float y1 = rect.y + offset_y + rect.h + blur;

        auto make_vert = [&](float px, float py) {
            return UiRectVertex{
                px, py,
                px - cx, py - cy,
                hw, hh,
                clamped_r, 0.0F, blur, 0.0F,
                0.01F, 0.02F, 0.04F, alpha,
                0.01F, 0.02F, 0.04F, alpha,
                0.0F, 0.0F, 0.0F, 0.0F,
                -1.0F, -1.0F};
        };

        const std::uint32_t offset = static_cast<std::uint32_t>(rect_vertices.size());
        const UiRectVertex v0 = make_vert(x0, y0);
        const UiRectVertex v1 = make_vert(x0, y1);
        const UiRectVertex v2 = make_vert(x1, y1);
        const UiRectVertex v3 = make_vert(x1, y0);
        rect_vertices.push_back(v0);
        rect_vertices.push_back(v1);
        rect_vertices.push_back(v2);
        rect_vertices.push_back(v0);
        rect_vertices.push_back(v2);
        rect_vertices.push_back(v3);
        PushBatch(UiBatchKind::kRects, offset, 6U);
    }

    void AddShadowedPanel(const UiRect& rect,
                          const UiRectStyle& style,
                          float shadow_blur = 14.0F,
                          float shadow_alpha = 0.34F) {
        AddShadow(rect, style.radius, shadow_blur, 4.0F, shadow_alpha);
        AddRect(rect, style);
    }

    void AddPillBar(const UiRect& track,
                    float fraction,
                    UiColor fill_top,
                    UiColor fill_bot,
                    UiColor track_bg = UiColor{0.05F, 0.07F, 0.12F, 0.90F},
                    float corner_radius = 2.5F) {
        const float radius = std::min(corner_radius, track.h * 0.42F);
        AddFlatRect(track, track_bg, radius, UiColor{0.30F, 0.38F, 0.52F, 0.35F}, 1.0F);
        const float frac = std::clamp(fraction, 0.0F, 1.0F);
        if (frac > 0.01F) {
            const UiRect inner = track.Inset(1.0F);
            const float fill_w = std::max(4.0F, inner.w * frac);
            UiRectStyle fill_style;
            fill_style.top_color = fill_top;
            fill_style.bottom_color = fill_bot;
            fill_style.border_color = UiColor{0.0F, 0.0F, 0.0F, 0.0F};
            fill_style.border_width = 0.0F;
            fill_style.radius = std::min(std::max(1.5F, corner_radius - 0.5F), inner.h * 0.42F);
            fill_style.top_highlight = 0.10F;
            AddRect(UiRect{inner.x, inner.y, std::min(inner.w, fill_w), inner.h},
                    fill_style);
        }
    }

    void AddAtlasIcon(const UiRect& rect,
                      AtlasTile tile,
                      float radius = 4.0F,
                      UiColor tint = UiColor{1.0F, 1.0F, 1.0F, 1.0F}) {
        if (rect.w <= 0.0F || rect.h <= 0.0F) {
            return;
        }
        const UvRect uv = GetAtlasUv(tile);
        const float hw = rect.w * 0.5F;
        const float hh = rect.h * 0.5F;
        const float clamped_r = std::min(radius, std::min(hw, hh));
        const float cx = rect.x + hw;
        const float cy = rect.y + hh;

        auto make_vert = [&](float px, float py, float u, float v) {
            return UiRectVertex{
                px, py,
                px - cx, py - cy,
                hw, hh,
                clamped_r, 0.0F, 1.0F, 0.0F,
                tint.r, tint.g, tint.b, tint.a,
                tint.r, tint.g, tint.b, tint.a,
                0.0F, 0.0F, 0.0F, 0.0F,
                u, v};
        };

        const std::uint32_t offset = static_cast<std::uint32_t>(rect_vertices.size());
        const UiRectVertex v0 = make_vert(rect.x, rect.y, uv.u0, uv.v1);
        const UiRectVertex v1 = make_vert(rect.x, rect.y + rect.h, uv.u0, uv.v0);
        const UiRectVertex v2 =
            make_vert(rect.x + rect.w, rect.y + rect.h, uv.u1, uv.v0);
        const UiRectVertex v3 = make_vert(rect.x + rect.w, rect.y, uv.u1, uv.v1);
        rect_vertices.push_back(v0);
        rect_vertices.push_back(v1);
        rect_vertices.push_back(v2);
        rect_vertices.push_back(v0);
        rect_vertices.push_back(v2);
        rect_vertices.push_back(v3);
        PushBatch(UiBatchKind::kRects, offset, 6U);
    }

    void AddText(const UiFontAtlas& font,
                 FontStyle style,
                 float x,
                 float y,
                 std::string_view text,
                 UiColor color) {
        if (!font.IsReady() || text.empty() || color.a <= 0.001F) {
            return;
        }
        const std::uint32_t offset = static_cast<std::uint32_t>(text_vertices.size());
        std::uint32_t added = 0U;
        float pen_x = std::floor(x + 0.5F);
        const float pen_y = std::floor(y + 0.5F);
        std::size_t pos = 0U;
        while (pos < text.size()) {
            const DecodedGlyphIter step = UiFontAtlas::NextGlyph(text, pos);
            pos = step.next_pos;
            const GlyphMetrics& gm = font.GetGlyph(style, step.index);
            if (gm.width > 0.0F && gm.height > 0.0F) {
                const float gx0 = pen_x + gm.x_offset;
                const float gy0 = pen_y + gm.y_offset;
                const float gx1 = gx0 + gm.width;
                const float gy1 = gy0 + gm.height;
                const UiTextVertex v0{gx0, gy0, gm.u0, gm.v0, color.r, color.g, color.b,
                                      color.a};
                const UiTextVertex v1{gx0, gy1, gm.u0, gm.v1, color.r, color.g, color.b,
                                      color.a};
                const UiTextVertex v2{gx1, gy1, gm.u1, gm.v1, color.r, color.g, color.b,
                                      color.a};
                const UiTextVertex v3{gx1, gy0, gm.u1, gm.v0, color.r, color.g, color.b,
                                      color.a};
                text_vertices.push_back(v0);
                text_vertices.push_back(v1);
                text_vertices.push_back(v2);
                text_vertices.push_back(v0);
                text_vertices.push_back(v2);
                text_vertices.push_back(v3);
                added += 6U;
            }
            pen_x += gm.advance;
        }
        if (added > 0U) {
            PushBatch(UiBatchKind::kText, offset, added);
        }
    }

    void AddTextCentered(const UiFontAtlas& font,
                         FontStyle style,
                         const UiRect& rect,
                         std::string_view text,
                         UiColor color) {
        const float text_w = font.MeasureText(style, text);
        const float text_h = font.LineHeight(style);
        const float tx = rect.x + (rect.w - text_w) * 0.5F;
        const float ty = rect.y + (rect.h - text_h) * 0.5F;
        AddText(font, style, tx, ty, text, color);
    }

    void AddTextRight(const UiFontAtlas& font,
                      FontStyle style,
                      float right_x,
                      float y,
                      std::string_view text,
                      UiColor color) {
        const float text_w = font.MeasureText(style, text);
        AddText(font, style, right_x - text_w, y, text, color);
    }
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_UI_DRAW_HPP_
