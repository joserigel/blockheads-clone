#include "ui_font.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace blockheads {

namespace {

constexpr int kAtlasDim = 512;
constexpr std::size_t kMiddleDotSlot = 95U;  // U+00B7
constexpr std::size_t kDegreeSlot = 96U;     // U+00B0
constexpr std::size_t kTimesSlot = 97U;      // U+00D7

std::uint16_t GlyphCodepointForSlot(std::size_t slot) noexcept {
    if (slot < 95U) {
        return static_cast<std::uint16_t>(32U + slot);
    }
    if (slot == kMiddleDotSlot) {
        return 0x00B7U;
    }
    if (slot == kDegreeSlot) {
        return 0x00B0U;
    }
    return 0x00D7U;
}

std::size_t MapCodepointToSlot(std::uint32_t cp) noexcept {
    if (cp >= 32U && cp <= 126U) {
        return static_cast<std::size_t>(cp - 32U);
    }
    if (cp == 0x00B7U) {
        return kMiddleDotSlot;
    }
    if (cp == 0x00B0U) {
        return kDegreeSlot;
    }
    if (cp == 0x00D7U) {
        return kTimesSlot;
    }
    if (cp == '\t') {
        return 0U;  // Space.
    }
    return static_cast<std::size_t>('?' - 32);
}

#ifdef _WIN32
struct StyleSpec {
    int height_px;
    int weight;
};

constexpr std::array<StyleSpec, kFontStyleCount> kStyleSpecs{{
    {14, FW_NORMAL},    // kSmall (~11-12px cap/em, light & crisp)
    {16, FW_SEMIBOLD},  // kBody (~13-14px cap/em, strong legible UI weight)
    {23, FW_BOLD},      // kTitle (~19-20px cap/em, section/modal headers)
}};
#endif

}  // namespace

DecodedGlyphIter UiFontAtlas::NextGlyph(std::string_view text, std::size_t pos) noexcept {
    if (pos >= text.size()) {
        return DecodedGlyphIter{0U, text.size()};
    }
    const std::uint8_t b0 = static_cast<std::uint8_t>(text[pos]);
    if (b0 < 0x80U) {
        return DecodedGlyphIter{MapCodepointToSlot(b0), pos + 1U};
    }
    // 2-byte UTF-8 covers U+00B0 (degree) and U+00B7 (middle dot).
    if ((b0 & 0xE0U) == 0xC0U && pos + 1U < text.size()) {
        const std::uint8_t b1 = static_cast<std::uint8_t>(text[pos + 1U]);
        if ((b1 & 0xC0U) == 0x80U) {
            const std::uint32_t cp =
                (static_cast<std::uint32_t>(b0 & 0x1FU) << 6U) |
                static_cast<std::uint32_t>(b1 & 0x3FU);
            return DecodedGlyphIter{MapCodepointToSlot(cp), pos + 2U};
        }
    }
    // Skip unsupported multi-byte sequence gracefully.
    std::size_t next = pos + 1U;
    while (next < text.size() &&
           (static_cast<std::uint8_t>(text[next]) & 0xC0U) == 0x80U) {
        ++next;
    }
    return DecodedGlyphIter{MapCodepointToSlot('?'), next};
}

bool UiFontAtlas::Build() noexcept {
    atlas_width_ = kAtlasDim;
    atlas_height_ = kAtlasDim;
    rgba_.assign(static_cast<std::size_t>(kAtlasDim * kAtlasDim * 4), 0U);

    if (BuildWin32Gdi()) {
        ready_ = true;
        return true;
    }

    BuildFallback();
    ready_ = true;
    return true;
}

const GlyphMetrics& UiFontAtlas::GetGlyph(FontStyle style,
                                          std::size_t glyph_index) const noexcept {
    const std::size_t s = static_cast<std::size_t>(style) < kFontStyleCount
                              ? static_cast<std::size_t>(style)
                              : 0U;
    const std::size_t g = glyph_index < kFontGlyphCount ? glyph_index : 0U;
    return glyphs_[s][g];
}

float UiFontAtlas::LineHeight(FontStyle style) const noexcept {
    const std::size_t s = static_cast<std::size_t>(style) < kFontStyleCount
                              ? static_cast<std::size_t>(style)
                              : 0U;
    return line_heights_[s];
}

float UiFontAtlas::MeasureText(FontStyle style, std::string_view text) const noexcept {
    float width = 0.0F;
    std::size_t pos = 0U;
    while (pos < text.size()) {
        const DecodedGlyphIter step = NextGlyph(text, pos);
        width += GetGlyph(style, step.index).advance;
        pos = step.next_pos;
    }
    return width;
}

bool UiFontAtlas::BuildWin32Gdi() noexcept {
#ifdef _WIN32
    constexpr int kCellW = 64;
    constexpr int kCellH = 48;

    HDC screen_dc = GetDC(nullptr);
    HDC mem_dc = CreateCompatibleDC(screen_dc);
    if (mem_dc == nullptr) {
        if (screen_dc != nullptr) {
            ReleaseDC(nullptr, screen_dc);
        }
        return false;
    }

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = kCellW;
    bmi.bmiHeader.biHeight = -kCellH;  // Top-down DIB.
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* dib_bits = nullptr;
    HBITMAP dib = CreateDIBSection(mem_dc, &bmi, DIB_RGB_COLORS, &dib_bits, nullptr, 0);
    if (dib == nullptr || dib_bits == nullptr) {
        if (dib != nullptr) {
            DeleteObject(dib);
        }
        DeleteDC(mem_dc);
        if (screen_dc != nullptr) {
            ReleaseDC(nullptr, screen_dc);
        }
        return false;
    }

    HGDIOBJ old_bmp = SelectObject(mem_dc, dib);
    SetBkMode(mem_dc, TRANSPARENT);
    SetTextColor(mem_dc, RGB(255, 255, 255));
    SetTextAlign(mem_dc, TA_TOP | TA_LEFT);

    int pen_x = 2;
    int pen_y = 2;
    int row_h = 0;

    for (std::size_t style_idx = 0U; style_idx < kFontStyleCount; ++style_idx) {
        const StyleSpec spec = kStyleSpecs[style_idx];
        HFONT font = CreateFontW(
            -spec.height_px,
            0,
            0,
            0,
            spec.weight,
            FALSE,
            FALSE,
            FALSE,
            DEFAULT_CHARSET,
            OUT_TT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY,
            DEFAULT_PITCH | FF_SWISS,
            L"Segoe UI");
        if (font == nullptr) {
            SelectObject(mem_dc, old_bmp);
            DeleteObject(dib);
            DeleteDC(mem_dc);
            if (screen_dc != nullptr) {
                ReleaseDC(nullptr, screen_dc);
            }
            return false;
        }

        HGDIOBJ old_font = SelectObject(mem_dc, font);
        TEXTMETRICW tm{};
        GetTextMetricsW(mem_dc, &tm);
        line_heights_[style_idx] = static_cast<float>(tm.tmHeight);
        const int glyph_h = std::clamp(static_cast<int>(tm.tmHeight) + 2, 1, kCellH - 2);

        for (std::size_t slot = 0U; slot < kFontGlyphCount; ++slot) {
            const wchar_t ch = static_cast<wchar_t>(GlyphCodepointForSlot(slot));
            SIZE text_sz{};
            GetTextExtentPoint32W(mem_dc, &ch, 1, &text_sz);
            const int advance_px = std::max(1, static_cast<int>(text_sz.cx));

            if (slot == 0U) {
                GlyphMetrics gm{};
                gm.advance = static_cast<float>(advance_px);
                glyphs_[style_idx][slot] = gm;
                continue;
            }

            std::memset(dib_bits, 0, static_cast<std::size_t>(kCellW * kCellH * 4));
            const int origin_x = 2;
            const int origin_y = 1;
            TextOutW(mem_dc, origin_x, origin_y, &ch, 1);
            GdiFlush();

            const int box_w = std::clamp(advance_px + 4, 2, kCellW - 2);
            const int box_h = glyph_h;

            if (pen_x + box_w + 2 > kAtlasDim) {
                pen_x = 2;
                pen_y += row_h + 2;
                row_h = 0;
            }
            if (pen_y + box_h + 2 > kAtlasDim) {
                break;
            }

            const auto* src = static_cast<const std::uint8_t*>(dib_bits);
            for (int y = 0; y < box_h; ++y) {
                for (int x = 0; x < box_w; ++x) {
                    const std::size_t soff =
                        (static_cast<std::size_t>(y) * static_cast<std::size_t>(kCellW) +
                         static_cast<std::size_t>(x)) *
                        4U;
                    const int sum = static_cast<int>(src[soff + 0U]) +
                                    static_cast<int>(src[soff + 1U]) +
                                    static_cast<int>(src[soff + 2U]);
                    const float linear = std::clamp(static_cast<float>(sum) / (3.0F * 255.0F),
                                                    0.0F, 1.0F);
                    // Mild gamma boost keeps 14px-16px white glyphs crisp on dark cards without bloating.
                    const std::uint8_t alpha = static_cast<std::uint8_t>(
                        std::clamp(std::pow(linear, 0.90F) * 255.0F + 0.5F, 0.0F, 255.0F));

                    const std::size_t doff =
                        (static_cast<std::size_t>(pen_y + y) *
                             static_cast<std::size_t>(kAtlasDim) +
                         static_cast<std::size_t>(pen_x + x)) *
                        4U;
                    rgba_[doff + 0U] = 255U;
                    rgba_[doff + 1U] = 255U;
                    rgba_[doff + 2U] = 255U;
                    rgba_[doff + 3U] = alpha;
                }
            }

            GlyphMetrics gm{};
            gm.u0 = static_cast<float>(pen_x) / static_cast<float>(kAtlasDim);
            gm.v0 = static_cast<float>(pen_y) / static_cast<float>(kAtlasDim);
            gm.u1 = static_cast<float>(pen_x + box_w) / static_cast<float>(kAtlasDim);
            gm.v1 = static_cast<float>(pen_y + box_h) / static_cast<float>(kAtlasDim);
            gm.width = static_cast<float>(box_w);
            gm.height = static_cast<float>(box_h);
            gm.x_offset = -static_cast<float>(origin_x);
            gm.y_offset = -static_cast<float>(origin_y);
            gm.advance = static_cast<float>(advance_px);
            glyphs_[style_idx][slot] = gm;

            pen_x += box_w + 2;
            row_h = std::max(row_h, box_h);
        }

        SelectObject(mem_dc, old_font);
        DeleteObject(font);
    }

    SelectObject(mem_dc, old_bmp);
    DeleteObject(dib);
    DeleteDC(mem_dc);
    if (screen_dc != nullptr) {
        ReleaseDC(nullptr, screen_dc);
    }
    return true;
#else
    return false;
#endif
}

void UiFontAtlas::BuildFallback() noexcept {
    // Portable minimal fallback metrics so non-Windows environments still render readable quads.
    constexpr std::array<float, kFontStyleCount> kSizes{{12.0F, 15.0F, 20.0F}};
    int pen_x = 2;
    int pen_y = 2;
    for (std::size_t s = 0U; s < kFontStyleCount; ++s) {
        const float px = kSizes[s];
        line_heights_[s] = px + 3.0F;
        const int gw = std::max(4, static_cast<int>(px * 0.56F));
        const int gh = std::max(6, static_cast<int>(px * 0.85F));
        for (std::size_t g = 0U; g < kFontGlyphCount; ++g) {
            GlyphMetrics gm{};
            gm.advance = static_cast<float>(gw + 1);
            if (g == 0U) {
                glyphs_[s][g] = gm;
                continue;
            }
            if (pen_x + gw + 2 > kAtlasDim) {
                pen_x = 2;
                pen_y += gh + 2;
            }
            for (int y = 0; y < gh; ++y) {
                for (int x = 0; x < gw; ++x) {
                    const bool border = (x == 0 || x == gw - 1 || y == 0 || y == gh - 1);
                    const std::uint8_t a = border ? 210U : 90U;
                    const std::size_t off =
                        (static_cast<std::size_t>(pen_y + y) *
                             static_cast<std::size_t>(kAtlasDim) +
                         static_cast<std::size_t>(pen_x + x)) *
                        4U;
                    rgba_[off + 0U] = 255U;
                    rgba_[off + 1U] = 255U;
                    rgba_[off + 2U] = 255U;
                    rgba_[off + 3U] = a;
                }
            }
            gm.u0 = static_cast<float>(pen_x) / static_cast<float>(kAtlasDim);
            gm.v0 = static_cast<float>(pen_y) / static_cast<float>(kAtlasDim);
            gm.u1 = static_cast<float>(pen_x + gw) / static_cast<float>(kAtlasDim);
            gm.v1 = static_cast<float>(pen_y + gh) / static_cast<float>(kAtlasDim);
            gm.width = static_cast<float>(gw);
            gm.height = static_cast<float>(gh);
            glyphs_[s][g] = gm;
            pen_x += gw + 2;
        }
        pen_x = 2;
        pen_y += gh + 4;
    }
}

}  // namespace blockheads
