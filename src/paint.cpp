#include "paint.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace blockheads {

namespace {

struct PaletteEntry {
    const char* name;
    PaintRgb rgb;
};

// Generates 148 distinct named pigments, pastels, earth tones, and deep shades.
std::array<PaletteEntry, kPaintColorCount + 1> BuildPaintPalette() noexcept {
    std::array<PaletteEntry, kPaintColorCount + 1> pal{};
    pal[0] = {"Unpainted", PaintRgb{1.0F, 1.0F, 1.0F}};

    // Indices 1..16: Core base colors & grays
    constexpr std::array<PaletteEntry, 16> kBase = {{
        {"Indian Yellow", {0.96F, 0.78F, 0.14F}},
        {"Red Ochre", {0.86F, 0.22F, 0.16F}},
        {"Ultramarine Blue", {0.16F, 0.36F, 0.88F}},
        {"Emerald Green", {0.16F, 0.76F, 0.34F}},
        {"Tyrian Purple", {0.62F, 0.22F, 0.78F}},
        {"Copper Orange", {0.94F, 0.48F, 0.14F}},
        {"Marble White", {0.95F, 0.96F, 0.98F}},
        {"Charcoal Black", {0.16F, 0.17F, 0.20F}},
        {"Turquoise", {0.16F, 0.80F, 0.78F}},
        {"Rose Pink", {0.96F, 0.48F, 0.68F}},
        {"Lime Green", {0.62F, 0.88F, 0.22F}},
        {"Sky Blue", {0.42F, 0.76F, 0.96F}},
        {"Umber Brown", {0.48F, 0.30F, 0.18F}},
        {"Lavender", {0.72F, 0.62F, 0.96F}},
        {"Gold Leaf", {0.98F, 0.84F, 0.32F}},
        {"Slate Gray", {0.52F, 0.56F, 0.62F}},
    }};
    for (int i = 0; i < 16; ++i) {
        pal[static_cast<std::size_t>(1 + i)] = kBase[static_cast<std::size_t>(i)];
    }

    // Indices 17..148 (132 hues = 22 hue families x 6 brightness/saturation variants).
    constexpr std::array<const char*, 6> kVariants = {{
        "Tint", "Pastel", "Bright", "Rich", "Deep", "Dark",
    }};
    for (int idx = 17; idx <= kPaintColorCount; ++idx) {
        const int offset = idx - 17;
        const int hue_idx = offset / 6;
        const int var_idx = offset % 6;
        const float hue = (static_cast<float>(hue_idx) / 22.0F) * 6.0F;
        float sat = 0.82F;
        float val = 0.90F;
        if (var_idx == 0) {
            sat = 0.30F;
            val = 0.96F;
        } else if (var_idx == 1) {
            sat = 0.50F;
            val = 0.94F;
        } else if (var_idx == 2) {
            sat = 0.88F;
            val = 0.96F;
        } else if (var_idx == 3) {
            sat = 0.92F;
            val = 0.76F;
        } else if (var_idx == 4) {
            sat = 0.84F;
            val = 0.54F;
        } else {
            sat = 0.65F;
            val = 0.34F;
        }

        const int sector = static_cast<int>(std::floor(hue)) % 6;
        const float f = hue - std::floor(hue);
        const float p = val * (1.0F - sat);
        const float q = val * (1.0F - f * sat);
        const float t = val * (1.0F - (1.0F - f) * sat);

        PaintRgb rgb{val, val, val};
        switch (sector) {
            case 0:
                rgb = {val, t, p};
                break;
            case 1:
                rgb = {q, val, p};
                break;
            case 2:
                rgb = {p, val, t};
                break;
            case 3:
                rgb = {p, q, val};
                break;
            case 4:
                rgb = {t, p, val};
                break;
            default:
                rgb = {val, p, q};
                break;
        }
        pal[static_cast<std::size_t>(idx)] = PaletteEntry{kVariants[var_idx], rgb};
    }

    return pal;
}

const std::array<PaletteEntry, kPaintColorCount + 1>& GetPalette() noexcept {
    static const std::array<PaletteEntry, kPaintColorCount + 1> kPalette =
        BuildPaintPalette();
    return kPalette;
}

}  // namespace

PaintRgb PaintColorRgb(std::uint8_t paint_id) noexcept {
    if (paint_id > kPaintColorCount) {
        return PaintRgb{1.0F, 1.0F, 1.0F};
    }
    return GetPalette()[paint_id].rgb;
}

const char* PaintColorName(std::uint8_t paint_id) noexcept {
    if (paint_id > kPaintColorCount) {
        return "Unpainted";
    }
    return GetPalette()[paint_id].name;
}

std::uint8_t MixPigmentColor(int red_parts,
                             int yellow_parts,
                             int blue_parts,
                             int white_parts,
                             int black_parts) noexcept {
    const int r = std::max(0, red_parts);
    const int y = std::max(0, yellow_parts);
    const int b = std::max(0, blue_parts);
    const int w = std::max(0, white_parts);
    const int k = std::max(0, black_parts);

    if (r + y + b + w + k == 0) {
        return 1;
    }
    if (y == 0 && b == 0 && w == 0 && k == 0) {
        return 2;  // Red Ochre
    }
    if (r == 0 && b == 0 && w == 0 && k == 0) {
        return 1;  // Indian Yellow
    }
    if (r == 0 && y == 0 && w == 0 && k == 0) {
        return 3;  // Ultramarine Blue
    }
    if (r == 0 && y > 0 && b > 0 && w == 0 && k == 0) {
        return 4;  // Emerald Green
    }
    if (r > 0 && y == 0 && b > 0 && w == 0 && k == 0) {
        return 5;  // Tyrian Purple
    }
    if (r > 0 && y > 0 && b == 0 && w == 0 && k == 0) {
        return 6;  // Copper Orange
    }

    // Approximate target RGB and find nearest of 1..148 palette entries.
    const float tr = std::clamp(
        (r * 0.90F + y * 0.95F + b * 0.15F + w * 0.96F + k * 0.10F) /
            static_cast<float>(r + y + b + w + k),
        0.0F,
        1.0F);
    const float tg = std::clamp(
        (r * 0.20F + y * 0.82F + b * 0.35F + w * 0.96F + k * 0.10F) /
            static_cast<float>(r + y + b + w + k),
        0.0F,
        1.0F);
    const float tb = std::clamp(
        (r * 0.16F + y * 0.14F + b * 0.90F + w * 0.98F + k * 0.12F) /
            static_cast<float>(r + y + b + w + k),
        0.0F,
        1.0F);

    const auto& pal = GetPalette();
    std::uint8_t best_id = 1;
    float best_dist = 999.0F;
    for (int i = 1; i <= kPaintColorCount; ++i) {
        const PaintRgb c = pal[static_cast<std::size_t>(i)].rgb;
        const float d = (c.r - tr) * (c.r - tr) + (c.g - tg) * (c.g - tg) +
                        (c.b - tb) * (c.b - tb);
        if (d < best_dist) {
            best_dist = d;
            best_id = static_cast<std::uint8_t>(i);
        }
    }
    return best_id;
}

}  // namespace blockheads
