#ifndef BLOCKHEADS_SRC_UI_FONT_HPP_
#define BLOCKHEADS_SRC_UI_FONT_HPP_

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace blockheads {

enum class FontStyle : std::uint8_t {
    kSmall = 0,
    kBody = 1,
    kTitle = 2,
};

constexpr std::size_t kFontStyleCount = 3U;
constexpr std::size_t kFontGlyphCount = 98U;  // ASCII 32..126, plus U+00B7 ('·'), U+00B0 ('°'), and U+00D7 ('×').

struct GlyphMetrics {
    float u0 = 0.0F;
    float v0 = 0.0F;
    float u1 = 0.0F;
    float v1 = 0.0F;
    float width = 0.0F;
    float height = 0.0F;
    float x_offset = 0.0F;
    float y_offset = 0.0F;
    float advance = 0.0F;
};

struct DecodedGlyphIter {
    std::size_t index = 0U;
    std::size_t next_pos = 0U;
};

// CPU-baked RGBA8 anti-aliased UI font atlas with three Segoe UI weight/size presets.
class UiFontAtlas {
public:
    UiFontAtlas() = default;

    // Bakes kSmall (12px), kBody (15px), and kTitle (20px) into a 512x512 RGBA8 texture.
    bool Build() noexcept;

    [[nodiscard]] bool IsReady() const noexcept { return ready_; }
    [[nodiscard]] int AtlasWidth() const noexcept { return atlas_width_; }
    [[nodiscard]] int AtlasHeight() const noexcept { return atlas_height_; }
    [[nodiscard]] const std::vector<std::uint8_t>& RgbaData() const noexcept { return rgba_; }

    [[nodiscard]] const GlyphMetrics& GetGlyph(FontStyle style,
                                               std::size_t glyph_index) const noexcept;
    [[nodiscard]] float LineHeight(FontStyle style) const noexcept;
    [[nodiscard]] float MeasureText(FontStyle style, std::string_view text) const noexcept;

    // Advances across UTF-8 bytes and maps supported codepoints to atlas glyph indices.
    [[nodiscard]] static DecodedGlyphIter NextGlyph(std::string_view text,
                                                    std::size_t pos) noexcept;

private:
    bool BuildWin32Gdi() noexcept;
    void BuildFallback() noexcept;

    int atlas_width_ = 512;
    int atlas_height_ = 512;
    std::vector<std::uint8_t> rgba_;
    std::array<std::array<GlyphMetrics, kFontGlyphCount>, kFontStyleCount> glyphs_{};
    std::array<float, kFontStyleCount> line_heights_{{15.0F, 19.0F, 25.0F}};
    bool ready_ = false;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_UI_FONT_HPP_
