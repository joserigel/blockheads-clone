#include "hud.hpp"

#include "paint.hpp"
#include "texture_atlas.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace blockheads {

namespace {

struct Rect {
    float x = 0.0F;
    float y = 0.0F;
    float w = 0.0F;
    float h = 0.0F;

    bool Contains(float px, float py) const noexcept {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

struct ColorRgba {
    float r = 1.0F;
    float g = 1.0F;
    float b = 1.0F;
    float a = 1.0F;
};

struct Glyph5x7 {
    char ch;
    std::array<std::uint8_t, 7> rows;
};

// Crisp 5x7 pixel bitmap font for zero-dependency OpenGL HUD rendering.
constexpr std::array<Glyph5x7, 63> kFont = {{
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'D', {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
    {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'N', {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}},
    {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'3', {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
    {':', {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}},
    {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'+', {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}},
    {'/', {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}},
    {'!', {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}},
    {'(', {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02}},
    {')', {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}},
    {'%', {0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03}},
    {'[', {0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E}},
    {']', {0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E}},
    {'?', {0x0E, 0x11, 0x02, 0x04, 0x04, 0x00, 0x04}},
    {'|', {0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {',', {0x00, 0x00, 0x00, 0x00, 0x04, 0x04, 0x08}},
    {'<', {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02}},
    {'>', {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08}},
    {'&', {0x0C, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0D}},
    {'#', {0x0A, 0x1F, 0x0A, 0x0A, 0x1F, 0x0A, 0x00}},
    {'*', {0x00, 0x15, 0x0E, 0x1F, 0x0E, 0x15, 0x00}},
    {'\'', {0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00}},
    {'"', {0x0A, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00}},
    {'$', {0x04, 0x0F, 0x14, 0x0E, 0x05, 0x1E, 0x04}},
    {'=', {0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00}},
    {'_', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F}},
    {';', {0x00, 0x04, 0x00, 0x04, 0x04, 0x08, 0x00}},
    {'@', {0x0E, 0x11, 0x17, 0x15, 0x17, 0x10, 0x0E}},
}};

const std::array<std::uint8_t, 7>* FindGlyph(char raw) noexcept {
    const char ch =
        static_cast<char>(std::toupper(static_cast<unsigned char>(raw)));
    for (const Glyph5x7& g : kFont) {
        if (g.ch == ch) {
            return &g.rows;
        }
    }
    return nullptr;
}

float SnapPx(float v) noexcept {
    return std::floor(v);
}

int MeasureTextWidth(const char* text, int scale = 1) noexcept {
    if (text == nullptr || *text == '\0') {
        return 0;
    }
    const int len = static_cast<int>(std::strlen(text));
    const int s = std::max(1, scale);
    return len * 6 * s - s;
}

void AppendRect(std::vector<BlockVertex>& out,
                Rect r,
                ColorRgba color,
                UvRect uv = GetAtlasUv(AtlasTile::kWhite)) {
    const BlockVertex v0{r.x, r.y, 0.0F, color.r, color.g, color.b, color.a, uv.u0, uv.v1, -1.0F, 0.0F};
    const BlockVertex v1{r.x, r.y + r.h, 0.0F, color.r, color.g, color.b, color.a, uv.u0, uv.v0, -1.0F, 0.0F};
    const BlockVertex v2{r.x + r.w, r.y + r.h, 0.0F, color.r, color.g, color.b, color.a, uv.u1, uv.v0, -1.0F, 0.0F};
    const BlockVertex v3{r.x + r.w, r.y, 0.0F, color.r, color.g, color.b, color.a, uv.u1, uv.v1, -1.0F, 0.0F};
    out.push_back(v0);
    out.push_back(v1);
    out.push_back(v2);
    out.push_back(v0);
    out.push_back(v2);
    out.push_back(v3);
}

void AppendPanel(std::vector<BlockVertex>& out,
                 Rect raw,
                 ColorRgba bg,
                 ColorRgba border,
                 float bw = 2.0F) {
    const Rect r{SnapPx(raw.x), SnapPx(raw.y), SnapPx(raw.w), SnapPx(raw.h)};
    AppendRect(out, r, bg);
    AppendRect(out, Rect{r.x, r.y, r.w, bw}, border);
    AppendRect(out, Rect{r.x, r.y + r.h - bw, r.w, bw}, border);
    AppendRect(out, Rect{r.x, r.y, bw, r.h}, border);
    AppendRect(out, Rect{r.x + r.w - bw, r.y, bw, r.h}, border);
}

void AppendGlyphRuns(std::vector<BlockVertex>& out,
                     float x,
                     float y,
                     int scale,
                     const char* text,
                     ColorRgba color) {
    float cursor_x = SnapPx(x);
    const float base_y = SnapPx(y);
    const float s = static_cast<float>(std::max(1, scale));
    for (const char* p = text; *p != '\0'; ++p) {
        const auto* rows = FindGlyph(*p);
        if (rows != nullptr) {
            for (int ry = 0; ry < 7; ++ry) {
                const std::uint8_t bits = (*rows)[static_cast<std::size_t>(ry)];
                for (int rx = 0; rx < 5; ++rx) {
                    if ((bits & (1U << (4 - rx))) != 0U) {
                        AppendRect(
                            out,
                            Rect{cursor_x + static_cast<float>(rx) * s,
                                 base_y + static_cast<float>(ry) * s,
                                 s,
                                 s},
                            color);
                    }
                }
            }
        }
        cursor_x += 6.0F * s;
    }
}

void AppendTextShadowed(std::vector<BlockVertex>& out,
                        float x,
                        float y,
                        int scale,
                        const char* text,
                        ColorRgba color,
                        bool shadow = true) {
    if (text == nullptr || *text == '\0') {
        return;
    }
    const int s = std::max(1, scale);
    if (shadow) {
        AppendGlyphRuns(out, x + 1.0F, y + 1.0F, s, text,
                        ColorRgba{0.02F, 0.03F, 0.06F, color.a * 0.90F});
    }
    AppendGlyphRuns(out, x, y, s, text, color);
}

void AppendTextCentered(std::vector<BlockVertex>& out,
                        Rect box,
                        float y,
                        int scale,
                        const char* text,
                        ColorRgba color,
                        bool shadow = true) {
    const int tw = MeasureTextWidth(text, scale);
    const float tx = SnapPx(box.x + (box.w - static_cast<float>(tw)) * 0.5F);
    AppendTextShadowed(out, tx, y, scale, text, color, shadow);
}

void AppendTextRightAligned(std::vector<BlockVertex>& out,
                            float right_x,
                            float y,
                            int scale,
                            const char* text,
                            ColorRgba color,
                            bool shadow = true) {
    const int tw = MeasureTextWidth(text, scale);
    AppendTextShadowed(out, SnapPx(right_x - static_cast<float>(tw)), y, scale,
                       text, color, shadow);
}

void AppendProgressBar(std::vector<BlockVertex>& out,
                       Rect r,
                       float value_0_to_100,
                       ColorRgba fill_color,
                       ColorRgba bg_color = ColorRgba{0.08F, 0.10F, 0.15F, 0.92F}) {
    AppendPanel(out, r, bg_color, ColorRgba{0.28F, 0.36F, 0.48F, 1.0F}, 1.0F);
    const float pct = std::clamp(value_0_to_100 / 100.0F, 0.0F, 1.0F);
    if (pct > 0.0F) {
        AppendRect(
            out,
            Rect{SnapPx(r.x + 1.0F), SnapPx(r.y + 1.0F),
                 SnapPx((r.w - 2.0F) * pct), SnapPx(r.h - 2.0F)},
            fill_color);
    }
}

Rect PortraitRectFor(int index) noexcept {
    return Rect{10.0F, 10.0F + static_cast<float>(index) * 56.0F, 162.0F, 52.0F};
}

Rect MenuTopBtnRect(int win_w) noexcept {
    return Rect{static_cast<float>(win_w) - 310.0F, 10.0F, 64.0F, 26.0F};
}

Rect HelpTopBtnRect(int win_w) noexcept {
    return Rect{static_cast<float>(win_w) - 242.0F, 10.0F, 26.0F, 26.0F};
}

Rect QuickBagBtnRect(int win_h) noexcept {
    return Rect{10.0F, static_cast<float>(win_h) - 56.0F, 82.0F, 22.0F};
}

Rect QuickProfileBtnRect(int win_h) noexcept {
    return Rect{96.0F, static_cast<float>(win_h) - 56.0F, 86.0F, 22.0F};
}

Rect QuickHelpBtnRect(int win_h) noexcept {
    return Rect{10.0F, static_cast<float>(win_h) - 30.0F, 82.0F, 22.0F};
}

Rect QuickFollowBtnRect(int win_h) noexcept {
    return Rect{96.0F, static_cast<float>(win_h) - 30.0F, 86.0F, 22.0F};
}

Rect HotbarSlotRect(int win_w, int win_h, int index) noexcept {
    constexpr float kSlot = 54.0F;
    constexpr float kGap = 6.0F;
    const float total_w = kPrimarySlotCount * kSlot + (kPrimarySlotCount - 1) * kGap;
    const float start_x =
        SnapPx(std::max(194.0F, (static_cast<float>(win_w) - total_w) * 0.5F));
    const float y = static_cast<float>(win_h) - kSlot - 10.0F;
    return Rect{start_x + static_cast<float>(index) * (kSlot + kGap),
                y,
                kSlot,
                kSlot};
}

Rect BasketSubSlotRect(int win_w, int win_h, int primary_idx, int sub_idx) noexcept {
    const Rect parent = HotbarSlotRect(win_w, win_h, primary_idx);
    constexpr float kSub = 46.0F;
    constexpr float kGap = 5.0F;
    const float total_w = kBasketSubSlotCount * kSub + (kBasketSubSlotCount - 1) * kGap;
    const float start_x = SnapPx(
        std::clamp(parent.x + (parent.w - total_w) * 0.5F,
                   10.0F,
                   std::max(10.0F, static_cast<float>(win_w) - total_w - 10.0F)));
    return Rect{start_x + static_cast<float>(sub_idx) * (kSub + kGap),
                parent.y - kSub - 8.0F,
                kSub,
                kSub};
}

struct InventoryLayout {
    Rect panel{};
    Rect close_btn{};

    Rect EquipRect(int idx) const noexcept {
        return Rect{panel.x + 14.0F, panel.y + 44.0F + static_cast<float>(idx) * 56.0F, 48.0F, 48.0F};
    }

    Rect InvPrimaryRect(int idx) const noexcept {
        return Rect{panel.x + 132.0F + static_cast<float>(idx) * 52.0F, panel.y + 44.0F, 48.0F, 48.0F};
    }

    Rect InvBasketSubRect(int row, int sub) const noexcept {
        return Rect{panel.x + 166.0F + static_cast<float>(sub) * 50.0F,
                    panel.y + 114.0F + static_cast<float>(row) * 52.0F,
                    46.0F,
                    46.0F};
    }
};

InventoryLayout ComputeInventoryLayout(int win_w, int win_h) noexcept {
    InventoryLayout l;
    const float pw = 510.0F;
    const float ph = 310.0F;
    l.panel = Rect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                   SnapPx(std::max(64.0F, (static_cast<float>(win_h) - ph) * 0.34F)),
                   pw,
                   ph};
    l.close_btn = Rect{l.panel.x + pw - 28.0F, l.panel.y + 8.0F, 20.0F, 20.0F};
    return l;
}

struct HelpLayout {
    Rect panel{};
    Rect close_btn{};
};

HelpLayout ComputeHelpLayout(int win_w, int win_h) noexcept {
    HelpLayout h;
    const float pw = 510.0F;
    const float ph = 326.0F;
    h.panel = Rect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                   SnapPx(std::max(64.0F, (static_cast<float>(win_h) - ph) * 0.32F)),
                   pw,
                   ph};
    h.close_btn = Rect{h.panel.x + pw - 28.0F, h.panel.y + 8.0F, 20.0F, 20.0F};
    return h;
}

struct ProfileLayout {
    Rect panel{10.0F, 72.0F, 250.0F, 248.0F};
    Rect eat_btn{20.0F, 218.0F, 68.0F, 24.0F};
    Rect sleep_btn{96.0F, 218.0F, 72.0F, 24.0F};
    Rect med_btn{176.0F, 218.0F, 74.0F, 24.0F};
    Rect style_btn{20.0F, 250.0F, 108.0F, 24.0F};
    Rect wake_btn{136.0F, 250.0F, 114.0F, 24.0F};
};

ProfileLayout ComputeProfileLayout(int worker_count) noexcept {
    ProfileLayout p;
    const float top_y = 14.0F + static_cast<float>(std::max(1, worker_count)) * 56.0F;
    const float dy = top_y - p.panel.y;
    p.panel.y += dy;
    p.eat_btn.y += dy;
    p.sleep_btn.y += dy;
    p.med_btn.y += dy;
    p.style_btn.y += dy;
    p.wake_btn.y += dy;
    return p;
}

struct ContainerLayout {
    Rect panel{};
    Rect close_btn{};

    Rect SlotRect(int idx) const noexcept {
        const int col = idx % 4;
        const int row = idx / 4;
        return Rect{panel.x + 18.0F + static_cast<float>(col) * 54.0F,
                    panel.y + 42.0F + static_cast<float>(row) * 54.0F,
                    48.0F,
                    48.0F};
    }
};

ContainerLayout ComputeContainerLayout(int win_w, int win_h) noexcept {
    ContainerLayout c;
    const float pw = 248.0F;
    const float ph = 286.0F;
    c.panel = Rect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                   SnapPx(std::max(64.0F, (static_cast<float>(win_h) - ph) * 0.34F)),
                   pw,
                   ph};
    c.close_btn = Rect{c.panel.x + pw - 28.0F, c.panel.y + 8.0F, 20.0F, 20.0F};
    return c;
}

struct StationLayout {
    Rect panel{};
    Rect close_btn{};
    Rect prev_page_btn{};
    Rect next_page_btn{};
    Rect recruit_btn{};
    Rect minus_btn{};
    Rect plus_btn{};
    Rect craft_btn{};
};

StationLayout ComputeStationLayout(int win_w, int win_h) noexcept {
    StationLayout s;
    const float pw = 440.0F;
    const float ph = 352.0F;
    s.panel = Rect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                   SnapPx(std::max(64.0F, (static_cast<float>(win_h) - ph) * 0.34F)),
                   pw,
                   ph};
    s.close_btn = Rect{s.panel.x + pw - 28.0F, s.panel.y + 8.0F, 20.0F, 20.0F};
    s.prev_page_btn = Rect{s.panel.x + 14.0F, s.panel.y + ph - 94.0F, 68.0F, 22.0F};
    s.next_page_btn = Rect{s.panel.x + pw - 82.0F, s.panel.y + ph - 94.0F, 68.0F, 22.0F};
    s.recruit_btn = Rect{s.panel.x + 14.0F, s.panel.y + ph - 66.0F, pw - 28.0F, 22.0F};
    s.minus_btn = Rect{s.panel.x + 14.0F, s.panel.y + ph - 36.0F, 30.0F, 24.0F};
    s.plus_btn = Rect{s.panel.x + 106.0F, s.panel.y + ph - 36.0F, 30.0F, 24.0F};
    s.craft_btn = Rect{s.panel.x + 146.0F, s.panel.y + ph - 36.0F, pw - 160.0F, 24.0F};
    return s;
}

Rect StationRecipeRowRect(const StationLayout& s, int row) noexcept {
    return Rect{s.panel.x + 12.0F,
                s.panel.y + 38.0F + static_cast<float>(row) * 36.0F,
                s.panel.w - 24.0F,
                32.0F};
}

struct TradeLayout {
    Rect panel{};
    Rect close_btn{};
    Rect tab_buy{};
    Rect tab_sell{};
    Rect tab_jobs{};
    Rect prev_page{};
    Rect next_page{};
    Rect upgrade_btn{};
};

TradeLayout ComputeTradeLayout(int win_w, int win_h) noexcept {
    TradeLayout t;
    const float pw = 450.0F;
    const float ph = 356.0F;
    t.panel = Rect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                   SnapPx(std::max(64.0F, (static_cast<float>(win_h) - ph) * 0.34F)),
                   pw,
                   ph};
    t.close_btn = Rect{t.panel.x + pw - 28.0F, t.panel.y + 8.0F, 20.0F, 20.0F};
    t.tab_buy = Rect{t.panel.x + 14.0F, t.panel.y + 34.0F, 88.0F, 22.0F};
    t.tab_sell = Rect{t.panel.x + 108.0F, t.panel.y + 34.0F, 88.0F, 22.0F};
    t.tab_jobs = Rect{t.panel.x + 202.0F, t.panel.y + 34.0F, 88.0F, 22.0F};
    t.prev_page = Rect{t.panel.x + 14.0F, t.panel.y + ph - 34.0F, 72.0F, 22.0F};
    t.next_page = Rect{t.panel.x + 92.0F, t.panel.y + ph - 34.0F, 72.0F, 22.0F};
    t.upgrade_btn = Rect{t.panel.x + 260.0F, t.panel.y + ph - 34.0F, 176.0F, 22.0F};
    return t;
}

Rect TradeRowRect(const TradeLayout& t, int row) noexcept {
    return Rect{t.panel.x + 12.0F,
                t.panel.y + 64.0F + static_cast<float>(row) * 40.0F,
                t.panel.w - 24.0F,
                36.0F};
}

struct PauseLayout {
    Rect panel{};
    Rect close_btn{};
    Rect ButtonRect(int idx) const noexcept {
        return Rect{panel.x + 18.0F,
                    panel.y + 42.0F + static_cast<float>(idx) * 32.0F,
                    panel.w - 36.0F,
                    26.0F};
    }
};

PauseLayout ComputePauseLayout(int win_w, int win_h) noexcept {
    PauseLayout p;
    const float pw = 320.0F;
    const float ph = 382.0F;
    p.panel = Rect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                   SnapPx(std::max(54.0F, (static_cast<float>(win_h) - ph) * 0.30F)),
                   pw,
                   ph};
    p.close_btn = Rect{p.panel.x + pw - 28.0F, p.panel.y + 8.0F, 20.0F, 20.0F};
    return p;
}

struct LanLayout {
    Rect panel{};
    Rect close_btn{};
    Rect host_btn{};
    Rect scan_btn{};
    Rect ip_box{};
    Rect join_ip_btn{};
    Rect disconnect_btn{};

    Rect ServerRowRect(int idx) const noexcept {
        return Rect{panel.x + 16.0F,
                    panel.y + 124.0F + static_cast<float>(idx) * 34.0F,
                    panel.w - 32.0F,
                    28.0F};
    }
};

LanLayout ComputeLanLayout(int win_w, int win_h) noexcept {
    LanLayout l;
    const float pw = 430.0F;
    const float ph = 352.0F;
    l.panel = Rect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                   SnapPx(std::max(54.0F, (static_cast<float>(win_h) - ph) * 0.30F)),
                   pw,
                   ph};
    l.close_btn = Rect{l.panel.x + pw - 28.0F, l.panel.y + 8.0F, 20.0F, 20.0F};
    l.host_btn = Rect{l.panel.x + 16.0F, l.panel.y + 62.0F, 192.0F, 28.0F};
    l.scan_btn = Rect{l.panel.x + 220.0F, l.panel.y + 62.0F, 194.0F, 28.0F};
    l.ip_box = Rect{l.panel.x + 16.0F, l.panel.y + 270.0F, 276.0F, 28.0F};
    l.join_ip_btn = Rect{l.panel.x + 300.0F, l.panel.y + 270.0F, 114.0F, 28.0F};
    l.disconnect_btn = Rect{l.panel.x + 16.0F, l.panel.y + 308.0F, pw - 32.0F, 28.0F};
    return l;
}

Rect PaintPrevBtnRect(int win_w, int win_h) noexcept {
    return Rect{static_cast<float>(win_w) - 180.0F,
                static_cast<float>(win_h) - 56.0F, 24.0F, 24.0F};
}

Rect PaintNextBtnRect(int win_w, int win_h) noexcept {
    return Rect{static_cast<float>(win_w) - 34.0F,
                static_cast<float>(win_h) - 56.0F, 24.0F, 24.0F};
}

AtlasTile SolidAtlasTileForBlock(BlockType type) noexcept {
    switch (type) {
        case BlockType::kGrass:
            return AtlasTile::kGrassSide;
        case BlockType::kDirt:
        case BlockType::kCompost:
            return AtlasTile::kDirt;
        case BlockType::kStone:
            return AtlasTile::kStone;
        case BlockType::kLimestone:
            return AtlasTile::kLimestone;
        case BlockType::kMarble:
            return AtlasTile::kMarble;
        case BlockType::kSand:
            return AtlasTile::kSand;
        case BlockType::kSnow:
            return AtlasTile::kSnow;
        case BlockType::kIce:
            return AtlasTile::kIce;
        case BlockType::kGlass:
            return AtlasTile::kGlass;
        case BlockType::kReinforcedPlatform:
            return AtlasTile::kReinforcedPlatform;
        case BlockType::kSandstone:
            return AtlasTile::kSandstone;
        case BlockType::kRedMarble:
            return AtlasTile::kRedMarble;
        case BlockType::kGranite:
            return AtlasTile::kGranite;
        case BlockType::kBlackSand:
            return AtlasTile::kBlackSand;
        case BlockType::kLapisLazuli:
            return AtlasTile::kLapisLazuli;
        case BlockType::kBasalt:
            return AtlasTile::kBasalt;
        default:
            return AtlasTile::kWhite;
    }
}

void DrawItemIcon(std::vector<BlockVertex>& out, Rect box, ItemId id) {
    const ItemInfo& info = GetItemInfo(id);
    const ColorRgba col{info.icon_r, info.icon_g, info.icon_b, 1.0F};
    const float cx = SnapPx(box.x + box.w * 0.5F);
    const float cy = SnapPx(box.y + box.h * 0.5F);

    if (info.place_block != BlockType::kAir) {
        const AtlasTile at = SolidAtlasTileForBlock(info.place_block);
        const ColorRgba block_tint =
            (info.place_block == BlockType::kCompost)
                ? ColorRgba{0.48F, 0.36F, 0.24F, 1.0F}
                : ColorRgba{1.0F, 1.0F, 1.0F, 1.0F};
        if (at != AtlasTile::kWhite) {
            AppendRect(out, box, block_tint, GetAtlasUv(at));
        } else {
            AppendRect(out, box, col);
        }
        AppendRect(out, Rect{box.x, box.y, box.w, 2.0F},
                   ColorRgba{1.0F, 1.0F, 1.0F, 0.30F});
        return;
    }
    if (id == ItemId::kBasket) {
        AppendRect(out, Rect{box.x + 3.0F, cy - 1.0F, box.w - 6.0F, box.h * 0.45F}, col);
        AppendRect(out, Rect{box.x + 5.0F, box.y + 3.0F, box.w - 10.0F, 3.0F},
                   ColorRgba{0.88F, 0.72F, 0.44F, 1.0F});
        return;
    }
    if (id == ItemId::kCopperCoin || id == ItemId::kGoldCoin ||
        id == ItemId::kPlatinumCoin) {
        AppendRect(out, Rect{box.x + 5.0F, box.y + 3.0F, box.w - 10.0F, box.h - 6.0F},
                   ColorRgba{col.r * 0.72F, col.g * 0.72F, col.b * 0.72F, 1.0F});
        AppendRect(out, Rect{box.x + 6.0F, box.y + 4.0F, box.w - 12.0F, box.h - 8.0F}, col);
        AppendRect(out, Rect{cx - 1.0F, box.y + 6.0F, 2.0F, box.h - 12.0F},
                   ColorRgba{1.0F, 1.0F, 0.90F, 0.85F});
        return;
    }
    if (id == ItemId::kDodoEgg) {
        AppendRect(out, Rect{box.x + 6.0F, box.y + 4.0F, box.w - 12.0F, box.h - 7.0F}, col);
        AppendRect(out, Rect{box.x + 8.0F, box.y + 2.0F, box.w - 16.0F, 4.0F}, col);
        return;
    }
    if (id == ItemId::kTulipBulb || id == ItemId::kTulipSeed) {
        AppendRect(out, Rect{cx - 2.0F, cy, 4.0F, box.h * 0.44F},
                   ColorRgba{0.24F, 0.72F, 0.28F, 1.0F});
        AppendRect(out, Rect{box.x + 5.0F, box.y + 3.0F, box.w - 10.0F, box.h * 0.45F}, col);
        return;
    }
    if (info.is_wearable) {
        if (info.wearable_slot == WearableSlot::kHead) {
            AppendRect(out, Rect{box.x + 4.0F, box.y + 3.0F, box.w - 8.0F, box.h * 0.56F}, col);
            AppendRect(out, Rect{box.x + 2.0F, cy + 2.0F, box.w - 4.0F, 4.0F}, col);
        } else if (info.wearable_slot == WearableSlot::kTorso) {
            AppendRect(out, Rect{box.x + 5.0F, box.y + 3.0F, box.w - 10.0F, box.h - 6.0F}, col);
            AppendRect(out, Rect{box.x + 2.0F, box.y + 3.0F, box.w - 4.0F, 6.0F}, col);
        } else if (info.wearable_slot == WearableSlot::kLegs) {
            AppendRect(out, Rect{box.x + 5.0F, box.y + 3.0F, box.w - 10.0F, 6.0F}, col);
            AppendRect(out, Rect{box.x + 5.0F, box.y + 8.0F, 6.0F, box.h - 11.0F}, col);
            AppendRect(out, Rect{box.x + box.w - 11.0F, box.y + 8.0F, 6.0F, box.h - 11.0F}, col);
        } else {
            AppendRect(out, Rect{box.x + 5.0F, box.y + 3.0F, 7.0F, box.h - 8.0F}, col);
            AppendRect(out, Rect{box.x + 5.0F, box.y + box.h - 7.0F, box.w - 8.0F, 5.0F}, col);
        }
        return;
    }
    if (info.is_food) {
        AppendRect(out, Rect{box.x + 4.0F, box.y + 5.0F, box.w - 8.0F, box.h - 8.0F}, col);
        AppendRect(out, Rect{cx - 1.0F, box.y + 2.0F, 3.0F, 4.0F},
                   ColorRgba{0.34F, 0.80F, 0.28F, 1.0F});
        return;
    }
    if (id == ItemId::kBronzeSword || id == ItemId::kIronSword ||
        id == ItemId::kTitaniumSword || id == ItemId::kRazor) {
        AppendRect(out, Rect{cx - 2.0F, box.y + 2.0F, 4.0F, box.h - 9.0F}, col);
        AppendRect(out, Rect{cx - 5.0F, box.y + box.h - 9.0F, 10.0F, 3.0F},
                   ColorRgba{0.62F, 0.42F, 0.22F, 1.0F});
        AppendRect(out, Rect{cx - 1.0F, box.y + box.h - 6.0F, 2.0F, 4.0F},
                   ColorRgba{0.48F, 0.30F, 0.16F, 1.0F});
        return;
    }
    if (IsPickaxeTool(id) || id == ItemId::kFlintSpade || id == ItemId::kStoneSpade ||
        id == ItemId::kTinSpade || id == ItemId::kFlintMachete || id == ItemId::kFlintAxe) {
        AppendRect(out, Rect{cx - 1.0F, box.y + 5.0F, 3.0F, box.h - 6.0F},
                   ColorRgba{0.62F, 0.42F, 0.22F, 1.0F});
        AppendRect(out, Rect{box.x + 3.0F, box.y + 3.0F, box.w - 6.0F, 6.0F}, col);
        return;
    }
    if (id == ItemId::kTorch || id == ItemId::kOilLantern || id == ItemId::kSteelLantern) {
        AppendRect(out, Rect{cx - 2.0F, box.y + 8.0F, 4.0F, box.h - 9.0F},
                   ColorRgba{0.58F, 0.40F, 0.24F, 1.0F});
        AppendRect(out, Rect{cx - 4.0F, box.y + 2.0F, 8.0F, 7.0F}, col);
        return;
    }
    AppendRect(out, box, col);
    AppendRect(out, Rect{box.x, box.y, box.w, 2.0F},
               ColorRgba{std::min(1.0F, col.r + 0.18F), std::min(1.0F, col.g + 0.18F),
                         std::min(1.0F, col.b + 0.18F), 1.0F});
}

void DrawItemSlot(std::vector<BlockVertex>& out,
                  Rect r,
                  const ItemStack& stack,
                  bool selected,
                  int badge_number = -1,
                  bool hovered = false,
                  bool moving = false,
                  int basket_used = -1) {
    const ColorRgba bg =
        moving ? ColorRgba{0.14F, 0.28F, 0.36F, 0.96F}
               : (hovered ? ColorRgba{0.15F, 0.22F, 0.34F, 0.96F}
                          : ColorRgba{0.09F, 0.12F, 0.19F, 0.92F});
    ColorRgba border = ColorRgba{0.34F, 0.44F, 0.60F, 1.0F};
    float bw = 1.5F;
    if (moving) {
        border = ColorRgba{0.32F, 0.92F, 1.00F, 1.0F};
        bw = 2.5F;
    } else if (selected) {
        border = ColorRgba{0.98F, 0.84F, 0.24F, 1.0F};
        bw = 2.5F;
    } else if (hovered) {
        border = ColorRgba{0.76F, 0.90F, 1.00F, 1.0F};
        bw = 2.0F;
    }
    AppendPanel(out, r, bg, border, bw);

    if (badge_number >= 1) {
        char num[2] = {static_cast<char>('0' + badge_number), '\0'};
        AppendTextShadowed(out, r.x + 4.0F, r.y + 4.0F, 1, num,
                           ColorRgba{0.68F, 0.78F, 0.94F, 0.95F});
    }

    if (!stack.Empty()) {
        const ItemInfo& info = GetItemInfo(stack.id);
        constexpr float kStripH = 13.0F;
        const Rect icon_box{
            SnapPx(r.x + 12.0F),
            SnapPx(r.y + 9.0F),
            std::max(12.0F, SnapPx(r.w - 24.0F)),
            std::max(12.0F, SnapPx(r.h - kStripH - 12.0F))};
        DrawItemIcon(out, icon_box, stack.id);

        // Dedicated high-contrast bottom nameplate strip so labels are always razor sharp.
        const Rect label_strip{
            SnapPx(r.x + 2.0F),
            SnapPx(r.y + r.h - kStripH - 1.0F),
            SnapPx(r.w - 4.0F),
            kStripH};
        AppendRect(out, label_strip, ColorRgba{0.03F, 0.05F, 0.09F, 0.95F});
        AppendRect(out, Rect{label_strip.x, label_strip.y, label_strip.w, 1.0F},
                   ColorRgba{0.24F, 0.32F, 0.46F, 0.85F});
        AppendTextCentered(out, label_strip, label_strip.y + 3.0F, 1,
                           info.short_name,
                           ColorRgba{0.98F, 0.99F, 1.0F, 1.0F}, true);

        // Dynamic top-right count / basket capacity pill.
        if (stack.id == ItemId::kBasket && basket_used >= 0) {
            char b_buf[10];
            std::snprintf(b_buf, sizeof(b_buf), "%d/4", basket_used);
            const int tw = MeasureTextWidth(b_buf, 1);
            const Rect pill{SnapPx(r.x + r.w - static_cast<float>(tw) - 8.0F),
                            SnapPx(r.y + 3.0F),
                            static_cast<float>(tw + 5), 11.0F};
            AppendRect(out, pill, ColorRgba{0.03F, 0.05F, 0.09F, 0.92F});
            AppendTextShadowed(out, pill.x + 3.0F, pill.y + 2.0F, 1, b_buf,
                               ColorRgba{0.68F, 0.94F, 1.0F, 1.0F});
        } else if (stack.count > 1) {
            char count_buf[12];
            std::snprintf(count_buf, sizeof(count_buf), "%d", stack.count);
            const int tw = MeasureTextWidth(count_buf, 1);
            const Rect pill{SnapPx(r.x + r.w - static_cast<float>(tw) - 8.0F),
                            SnapPx(r.y + 3.0F),
                            static_cast<float>(tw + 5), 11.0F};
            AppendRect(out, pill, ColorRgba{0.03F, 0.05F, 0.09F, 0.92F});
            AppendTextShadowed(out, pill.x + 3.0F, pill.y + 2.0F, 1, count_buf,
                               ColorRgba{1.0F, 0.92F, 0.46F, 1.0F});
        }
    }
}

int CountBasketUsed(const PrimarySlot& slot) noexcept {
    int used = 0;
    for (const ItemStack& s : slot.basket_slots) {
        if (!s.Empty()) {
            ++used;
        }
    }
    return used;
}

bool FindHoveredSlot(float mouse_x,
                     float mouse_y,
                     int win_w,
                     int win_h,
                     bool inventory_open,
                     const Worker& worker,
                     SlotRef& out_ref) noexcept {
    if (inventory_open) {
        const InventoryLayout inv = ComputeInventoryLayout(win_w, win_h);
        constexpr std::array<WearableSlot, 4> kWSlots = {{
            WearableSlot::kHead,
            WearableSlot::kTorso,
            WearableSlot::kLegs,
            WearableSlot::kFeet,
        }};
        for (int w = 0; w < 4; ++w) {
            if (inv.EquipRect(w).Contains(mouse_x, mouse_y)) {
                out_ref = SlotRef{SlotRef::Kind::kWearable, 0, -1, kWSlots[w]};
                return true;
            }
        }
        for (int i = 0; i < kPrimarySlotCount; ++i) {
            if (inv.InvPrimaryRect(i).Contains(mouse_x, mouse_y)) {
                out_ref = SlotRef{SlotRef::Kind::kPrimary, i, -1, WearableSlot::kHead};
                return true;
            }
        }
        int row = 0;
        for (int i = 0; i < kPrimarySlotCount && row < 3; ++i) {
            if (worker.Items().Slot(i).item.id == ItemId::kBasket) {
                for (int s = 0; s < kBasketSubSlotCount; ++s) {
                    if (inv.InvBasketSubRect(row, s).Contains(mouse_x, mouse_y)) {
                        out_ref = SlotRef{SlotRef::Kind::kBasketSub, i, s, WearableSlot::kHead};
                        return true;
                    }
                }
                ++row;
            }
        }
    }

    for (int i = 0; i < kPrimarySlotCount; ++i) {
        if (HotbarSlotRect(win_w, win_h, i).Contains(mouse_x, mouse_y)) {
            out_ref = SlotRef{SlotRef::Kind::kPrimary, i, -1, WearableSlot::kHead};
            return true;
        }
    }
    const int active_p = worker.Items().ActivePrimary();
    if (worker.Items().Slot(active_p).item.id == ItemId::kBasket) {
        for (int s = 0; s < kBasketSubSlotCount; ++s) {
            if (BasketSubSlotRect(win_w, win_h, active_p, s).Contains(mouse_x, mouse_y)) {
                out_ref = SlotRef{SlotRef::Kind::kBasketSub, active_p, s, WearableSlot::kHead};
                return true;
            }
        }
    }
    return false;
}

const char* DescribeItemCategory(const ItemInfo& info, ItemId id) noexcept {
    if (id == ItemId::kNone) {
        return "BARE HAND - CLICK BENCH TO CRAFT OR GROUND TO MOVE";
    }
    if (id == ItemId::kBasket) {
        return "BASKET - HOLDS 4 EXTRA STACKS (Q TO CYCLE)";
    }
    if (id == ItemId::kPaintBucket) {
        return "PAINT BUCKET - LMB BLOCK/WALL  |  [/] CYCLE COLOR";
    }
    if (id == ItemId::kCopperCoin || id == ItemId::kGoldCoin ||
        id == ItemId::kPlatinumCoin) {
        return "COIN - OPEN TRADE PORTAL TO BUY, SELL OR FUND JOBS";
    }
    if (info.is_wearable) {
        return "GEAR / ARMOR - RIGHT-CLICK TO EQUIP IMMEDIATELY";
    }
    if (info.is_food) {
        return "FOOD / CROP - RMB OR E TO EAT  |  RMB SOIL TO PLANT/TAME";
    }
    if (info.place_block != BlockType::kAir) {
        return "BUILDING BLOCK - LEFT-CLICK EMPTY SPACE TO PLACE";
    }
    if (info.place_midground != MidgroundType::kNone) {
        return "FIXTURE / STATION - LEFT-CLICK NEAR FLOOR OR WALL";
    }
    if (IsPickaxeTool(id)) {
        const int mult = GetGemPickaxeMultiplier(id);
        if (mult > 1) {
            return "GEM PICKAXE - BONUS ORE/GEM DROP MULTIPLIER!";
        }
        return "PICKAXE - FAST ROCK/ORE MINING WITH BONUS YIELD";
    }
    return "TOOL / RESOURCE - USE FOR CRAFTING OR TRADING";
}

void DrawCloseBtn(std::vector<BlockVertex>& out, Rect r) {
    AppendPanel(out, r, ColorRgba{0.48F, 0.16F, 0.16F, 0.96F},
                ColorRgba{0.94F, 0.40F, 0.40F, 1.0F}, 1.5F);
    AppendTextCentered(out, r, r.y + 6.0F, 1, "X",
                       ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});
}

}  // namespace

void Hud::Update(float dt) noexcept {
    if (toast_timer_ > 0.0F && dt > 0.0F) {
        toast_timer_ = std::max(0.0F, toast_timer_ - dt);
        if (toast_timer_ <= 0.0F) {
            toast_message_.clear();
        }
    }
}

void Hud::ShowToast(const std::string& message, float seconds) {
    toast_message_ = message;
    toast_timer_ = std::max(0.5F, seconds);
}

void Hud::ToggleProfile() noexcept {
    profile_open_ = !profile_open_;
}

bool Hud::IsProfileOpen() const noexcept {
    return profile_open_;
}

void Hud::ToggleInventory() noexcept {
    inventory_open_ = !inventory_open_;
    if (!inventory_open_) {
        has_moving_slot_ = false;
    }
}

bool Hud::IsInventoryOpen() const noexcept {
    return inventory_open_;
}

void Hud::ToggleHelp() noexcept {
    help_open_ = !help_open_;
}

bool Hud::IsHelpOpen() const noexcept {
    return help_open_;
}

void Hud::TogglePauseMenu() noexcept {
    pause_menu_open_ = !pause_menu_open_;
}

bool Hud::IsPauseMenuOpen() const noexcept {
    return pause_menu_open_;
}

void Hud::OpenLanMenu() noexcept {
    lan_menu_open_ = true;
    pause_menu_open_ = false;
}

void Hud::CloseLanMenu() noexcept {
    lan_menu_open_ = false;
    lan_ip_editing_ = false;
}

bool Hud::IsLanMenuOpen() const noexcept {
    return lan_menu_open_;
}

bool Hud::IsLanIpEditing() const noexcept {
    return lan_menu_open_ && lan_ip_editing_;
}

void Hud::SetLanIpEditing(bool editing) noexcept {
    lan_ip_editing_ = editing;
}

void Hud::OpenStation(int x, int y, MidgroundType type) noexcept {
    station_open_ = true;
    station_x_ = x;
    station_y_ = y;
    station_type_ = type;
    station_page_ = 0;
    selected_recipe_index_ = 0;
    craft_quantity_ = 1;
    trade_open_ = false;
    container_open_ = false;
}

void Hud::CloseStation() noexcept {
    station_open_ = false;
}

bool Hud::IsStationOpen() const noexcept {
    return station_open_;
}

void Hud::OpenContainer(int x, int y, MidgroundType type) noexcept {
    container_open_ = true;
    container_x_ = x;
    container_y_ = y;
    container_type_ = type;
    station_open_ = false;
    trade_open_ = false;
}

void Hud::CloseContainer() noexcept {
    container_open_ = false;
}

bool Hud::IsContainerOpen() const noexcept {
    return container_open_;
}

void Hud::OpenTradePortal(int x, int y) noexcept {
    trade_open_ = true;
    trade_x_ = x;
    trade_y_ = y;
    trade_page_ = 0;
    station_open_ = false;
    container_open_ = false;
}

void Hud::CloseTradePortal() noexcept {
    trade_open_ = false;
}

bool Hud::IsTradePortalOpen() const noexcept {
    return trade_open_;
}

bool Hud::CloseTopPanel() noexcept {
    if (has_moving_slot_) {
        has_moving_slot_ = false;
        return true;
    }
    if (pause_menu_open_) {
        pause_menu_open_ = false;
        return true;
    }
    if (lan_menu_open_) {
        CloseLanMenu();
        return true;
    }
    if (help_open_) {
        help_open_ = false;
        return true;
    }
    if (trade_open_) {
        trade_open_ = false;
        return true;
    }
    if (container_open_) {
        container_open_ = false;
        return true;
    }
    if (station_open_) {
        station_open_ = false;
        return true;
    }
    if (inventory_open_) {
        inventory_open_ = false;
        return true;
    }
    if (profile_open_) {
        profile_open_ = false;
        return true;
    }
    return false;
}

std::vector<int> CollectOwnedWorkerIndices(const WorkerManager* workers,
                                         std::uint32_t local_player_id) {
    if (workers == nullptr) {
        return {};
    }
    std::vector<int> out;
    for (int i = 0; i < workers->Count(); ++i) {
        if (local_player_id == 0U ||
            workers->At(i).OwnerPlayerId() == local_player_id) {
            out.push_back(i);
        }
    }
    return out;
}

bool Hud::IsPointOverHud(float mouse_x,
                         float mouse_y,
                         int win_width,
                         int win_height,
                         const Worker& worker,
                         const WorkerManager* workers,
                         bool camera_mode,
                         std::uint32_t local_player_id) const noexcept {
    if (camera_mode) {
        return false;
    }
    const std::vector<int> owned = CollectOwnedWorkerIndices(workers, local_player_id);
    const int portrait_count =
        (workers != nullptr) ? static_cast<int>(owned.size()) : 1;
    for (int i = 0; i < portrait_count; ++i) {
        if (PortraitRectFor(i).Contains(mouse_x, mouse_y)) {
            return true;
        }
    }
    if (MenuTopBtnRect(win_width).Contains(mouse_x, mouse_y) ||
        HelpTopBtnRect(win_width).Contains(mouse_x, mouse_y) ||
        QuickBagBtnRect(win_height).Contains(mouse_x, mouse_y) ||
        QuickProfileBtnRect(win_height).Contains(mouse_x, mouse_y) ||
        QuickHelpBtnRect(win_height).Contains(mouse_x, mouse_y) ||
        QuickFollowBtnRect(win_height).Contains(mouse_x, mouse_y)) {
        return true;
    }
    if (worker.Items().ActiveItemId() == ItemId::kPaintBucket &&
        (PaintPrevBtnRect(win_width, win_height).Contains(mouse_x, mouse_y) ||
         PaintNextBtnRect(win_width, win_height).Contains(mouse_x, mouse_y))) {
        return true;
    }
    const Rect time_box{static_cast<float>(win_width) - 210.0F, 10.0F, 200.0F, 56.0F};
    if (time_box.Contains(mouse_x, mouse_y)) {
        return true;
    }
    for (int i = 0; i < kPrimarySlotCount; ++i) {
        if (HotbarSlotRect(win_width, win_height, i).Contains(mouse_x, mouse_y)) {
            return true;
        }
    }
    const int active_p = worker.Items().ActivePrimary();
    if (worker.Items().Slot(active_p).item.id == ItemId::kBasket) {
        for (int s = 0; s < kBasketSubSlotCount; ++s) {
            if (BasketSubSlotRect(win_width, win_height, active_p, s).Contains(mouse_x, mouse_y)) {
                return true;
            }
        }
    }
    if (profile_open_ && ComputeProfileLayout(portrait_count).panel.Contains(mouse_x, mouse_y)) {
        return true;
    }
    if (pause_menu_open_ && ComputePauseLayout(win_width, win_height).panel.Contains(mouse_x, mouse_y)) {
        return true;
    }
    if (lan_menu_open_ && ComputeLanLayout(win_width, win_height).panel.Contains(mouse_x, mouse_y)) {
        return true;
    }
    if (trade_open_ && ComputeTradeLayout(win_width, win_height).panel.Contains(mouse_x, mouse_y)) {
        return true;
    }
    if (station_open_ && ComputeStationLayout(win_width, win_height).panel.Contains(mouse_x, mouse_y)) {
        return true;
    }
    if (container_open_ && ComputeContainerLayout(win_width, win_height).panel.Contains(mouse_x, mouse_y)) {
        return true;
    }
    if (inventory_open_ && ComputeInventoryLayout(win_width, win_height).panel.Contains(mouse_x, mouse_y)) {
        return true;
    }
    if (help_open_ && ComputeHelpLayout(win_width, win_height).panel.Contains(mouse_x, mouse_y)) {
        return true;
    }
    return false;
}

bool Hud::HandleClick(float mouse_x,
                      float mouse_y,
                      int win_width,
                      int win_height,
                      const World& world,
                      Worker& worker,
                      bool* out_toggle_follow,
                      WorkerManager* workers,
                      StorageManager* storage,
                      EconomyManager* economy,
                      GameRules* rules,
                      HudActionResult* out_action,
                      std::uint32_t local_player_id,
                      std::vector<PlayerCommand>* out_commands) {
    const std::vector<int> owned =
        CollectOwnedWorkerIndices(workers, local_player_id);
    const int portrait_count =
        (workers != nullptr) ? static_cast<int>(owned.size()) : 1;
    const int active_idx = (workers != nullptr) ? workers->ActiveIndex() : 0;
    auto push_cmd = [&](const PlayerCommand& cmd) {
        if (out_commands != nullptr) {
            out_commands->push_back(cmd);
        }
    };
    const bool remote_mode = (out_commands != nullptr);

    for (int i = 0; i < portrait_count; ++i) {
        if (PortraitRectFor(i).Contains(mouse_x, mouse_y)) {
            const int target_idx = (workers != nullptr) ? owned[static_cast<std::size_t>(i)] : 0;
            if (workers != nullptr && target_idx != workers->ActiveIndex()) {
                workers->SelectWorker(target_idx);
            } else {
                ToggleProfile();
            }
            return true;
        }
    }
    if (MenuTopBtnRect(win_width).Contains(mouse_x, mouse_y)) {
        TogglePauseMenu();
        return true;
    }
    if (QuickProfileBtnRect(win_height).Contains(mouse_x, mouse_y)) {
        ToggleProfile();
        return true;
    }
    if (HelpTopBtnRect(win_width).Contains(mouse_x, mouse_y) ||
        QuickHelpBtnRect(win_height).Contains(mouse_x, mouse_y)) {
        ToggleHelp();
        return true;
    }
    if (QuickBagBtnRect(win_height).Contains(mouse_x, mouse_y)) {
        ToggleInventory();
        return true;
    }
    if (QuickFollowBtnRect(win_height).Contains(mouse_x, mouse_y)) {
        if (out_toggle_follow != nullptr) {
            *out_toggle_follow = true;
        }
        return true;
    }

    if (pause_menu_open_) {
        const PauseLayout p = ComputePauseLayout(win_width, win_height);
        if (p.close_btn.Contains(mouse_x, mouse_y)) {
            pause_menu_open_ = false;
            return true;
        }
        if (out_action != nullptr) {
            if (p.ButtonRect(0).Contains(mouse_x, mouse_y)) {
                OpenLanMenu();
                out_action->lan_scan = true;
                return true;
            }
            if (p.ButtonRect(1).Contains(mouse_x, mouse_y)) {
                out_action->request_save = true;
                return true;
            }
            if (p.ButtonRect(2).Contains(mouse_x, mouse_y)) {
                out_action->request_load = true;
                return true;
            }
            if (p.ButtonRect(3).Contains(mouse_x, mouse_y)) {
                out_action->toggle_audio_mute = true;
                return true;
            }
            if (p.ButtonRect(4).Contains(mouse_x, mouse_y)) {
                out_action->toggle_camera_mode = true;
                pause_menu_open_ = false;
                return true;
            }
            if (p.ButtonRect(5).Contains(mouse_x, mouse_y) && rules != nullptr) {
                if (rules->mode == GameMode::kNormal) {
                    out_action->apply_preset_expert = true;
                } else if (rules->mode == GameMode::kExpert) {
                    out_action->apply_preset_free_trade = true;
                } else {
                    out_action->apply_preset_normal = true;
                }
                return true;
            }
            if (p.ButtonRect(6).Contains(mouse_x, mouse_y)) {
                out_action->toggle_inf_health = true;
                return true;
            }
            if (p.ButtonRect(7).Contains(mouse_x, mouse_y)) {
                help_open_ = true;
                pause_menu_open_ = false;
                return true;
            }
            if (p.ButtonRect(8).Contains(mouse_x, mouse_y)) {
                out_action->request_exit = true;
                return true;
            }
        }
        if (p.panel.Contains(mouse_x, mouse_y)) {
            return true;
        }
    }

    if (lan_menu_open_) {
        const LanLayout l = ComputeLanLayout(win_width, win_height);
        if (l.close_btn.Contains(mouse_x, mouse_y)) {
            CloseLanMenu();
            return true;
        }
        if (l.ip_box.Contains(mouse_x, mouse_y)) {
            lan_ip_editing_ = true;
            return true;
        }
        lan_ip_editing_ = false;
        if (out_action != nullptr) {
            if (l.host_btn.Contains(mouse_x, mouse_y)) {
                out_action->lan_host_toggle = true;
                return true;
            }
            if (l.scan_btn.Contains(mouse_x, mouse_y)) {
                out_action->lan_scan = true;
                return true;
            }
            if (l.join_ip_btn.Contains(mouse_x, mouse_y)) {
                out_action->lan_connect_direct = true;
                return true;
            }
            if (l.disconnect_btn.Contains(mouse_x, mouse_y)) {
                out_action->lan_disconnect = true;
                return true;
            }
            for (int r = 0; r < 4; ++r) {
                if (l.ServerRowRect(r).Contains(mouse_x, mouse_y)) {
                    out_action->lan_join_server_index = r;
                    return true;
                }
            }
        }
        if (l.panel.Contains(mouse_x, mouse_y)) {
            return true;
        }
    }

    if (help_open_) {
        const HelpLayout h = ComputeHelpLayout(win_width, win_height);
        if (h.close_btn.Contains(mouse_x, mouse_y)) {
            help_open_ = false;
            return true;
        }
        if (h.panel.Contains(mouse_x, mouse_y)) {
            return true;
        }
    }

    if (inventory_open_) {
        const InventoryLayout inv = ComputeInventoryLayout(win_width, win_height);
        if (inv.close_btn.Contains(mouse_x, mouse_y)) {
            ToggleInventory();
            return true;
        }
        SlotRef clicked_slot{};
        if (FindHoveredSlot(mouse_x, mouse_y, win_width, win_height, true, worker, clicked_slot)) {
            if (!has_moving_slot_) {
                if (!worker.Items().GetSlotStack(clicked_slot).Empty()) {
                    has_moving_slot_ = true;
                    moving_slot_ = clicked_slot;
                } else if (clicked_slot.kind == SlotRef::Kind::kPrimary) {
                    worker.Items().SelectPrimary(clicked_slot.primary);
                }
            } else {
                if (clicked_slot == moving_slot_) {
                    has_moving_slot_ = false;
                } else {
                    if (remote_mode) {
                        PlayerCommand cmd;
                        cmd.type = PlayerCommandType::kSwapSlots;
                        cmd.worker_index = active_idx;
                        cmd.slot_a = moving_slot_;
                        cmd.slot_b = clicked_slot;
                        push_cmd(cmd);
                    } else {
                        worker.Items().SwapOrMergeSlots(moving_slot_, clicked_slot);
                    }
                    has_moving_slot_ = false;
                }
            }
            return true;
        }
        if (inv.panel.Contains(mouse_x, mouse_y)) {
            return true;
        }
    }

    for (int i = 0; i < kPrimarySlotCount; ++i) {
        if (HotbarSlotRect(win_width, win_height, i).Contains(mouse_x, mouse_y)) {
            if (remote_mode) {
                PlayerCommand cmd;
                cmd.type = PlayerCommandType::kSelectSlot;
                cmd.worker_index = active_idx;
                cmd.arg0 = i;
                cmd.arg1 = -1;
                push_cmd(cmd);
            } else {
                worker.Items().SelectPrimary(i);
            }
            return true;
        }
    }

    const int active_p = worker.Items().ActivePrimary();
    if (worker.Items().Slot(active_p).item.id == ItemId::kBasket) {
        for (int s = 0; s < kBasketSubSlotCount; ++s) {
            if (BasketSubSlotRect(win_width, win_height, active_p, s)
                    .Contains(mouse_x, mouse_y)) {
                if (remote_mode) {
                    PlayerCommand cmd;
                    cmd.type = PlayerCommandType::kSelectSlot;
                    cmd.worker_index = active_idx;
                    cmd.arg0 = active_p;
                    cmd.arg1 = s;
                    push_cmd(cmd);
                } else {
                    worker.Items().SelectBasketSubSlot(active_p, s);
                }
                return true;
            }
        }
    }

    if (worker.Items().ActiveItemId() == ItemId::kPaintBucket) {
        if (PaintPrevBtnRect(win_width, win_height).Contains(mouse_x, mouse_y)) {
            if (remote_mode) {
                PlayerCommand cmd;
                cmd.type = PlayerCommandType::kCyclePaint;
                cmd.worker_index = active_idx;
                cmd.arg0 = -1;
                push_cmd(cmd);
            } else {
                worker.CyclePaintColor(-1);
            }
            return true;
        }
        if (PaintNextBtnRect(win_width, win_height).Contains(mouse_x, mouse_y)) {
            if (remote_mode) {
                PlayerCommand cmd;
                cmd.type = PlayerCommandType::kCyclePaint;
                cmd.worker_index = active_idx;
                cmd.arg0 = 1;
                push_cmd(cmd);
            } else {
                worker.CyclePaintColor(1);
            }
            return true;
        }
    }

    if (trade_open_ && economy != nullptr && rules != nullptr) {
        const TradeLayout tl = ComputeTradeLayout(win_width, win_height);
        if (tl.close_btn.Contains(mouse_x, mouse_y)) {
            CloseTradePortal();
            return true;
        }
        if (tl.tab_buy.Contains(mouse_x, mouse_y)) {
            trade_tab_ = 0;
            trade_page_ = 0;
            return true;
        }
        if (tl.tab_sell.Contains(mouse_x, mouse_y)) {
            trade_tab_ = 1;
            trade_page_ = 0;
            return true;
        }
        if (tl.tab_jobs.Contains(mouse_x, mouse_y)) {
            trade_tab_ = 2;
            trade_page_ = 0;
            return true;
        }
        const int rows_per_page = 6;
        const int item_count = (trade_tab_ == 2)
                                   ? static_cast<int>(economy->Jobs().size())
                                   : static_cast<int>(economy->CatalogItems().size());
        const int max_trade_page = std::max(0, (item_count - 1) / rows_per_page);
        if (tl.prev_page.Contains(mouse_x, mouse_y)) {
            trade_page_ = std::max(0, trade_page_ - 1);
            return true;
        }
        if (tl.next_page.Contains(mouse_x, mouse_y)) {
            trade_page_ = std::min(max_trade_page, trade_page_ + 1);
            return true;
        }
        if (tl.upgrade_btn.Contains(mouse_x, mouse_y)) {
            if (remote_mode) {
                PlayerCommand cmd;
                cmd.type = PlayerCommandType::kTradeUpgrade;
                cmd.worker_index = active_idx;
                push_cmd(cmd);
            } else if (economy->UpgradeTradePortal(worker.Items())) {
                ShowToast("TRADE PORTAL UPGRADED!");
            } else {
                ShowToast("NEED MORE COINS OR GOLD INGOTS");
            }
            return true;
        }

        if (trade_tab_ == 2) {
            const auto& jobs = economy->Jobs();
            const int start = trade_page_ * rows_per_page;
            for (int r = 0; r < rows_per_page && start + r < static_cast<int>(jobs.size()); ++r) {
                if (TradeRowRect(tl, r).Contains(mouse_x, mouse_y)) {
                    const TradeJob& j = jobs[static_cast<std::size_t>(start + r)];
                    if (remote_mode) {
                        PlayerCommand cmd;
                        cmd.type = PlayerCommandType::kTradeJob;
                        cmd.worker_index = active_idx;
                        cmd.arg0 = j.id;
                        push_cmd(cmd);
                    } else if (economy->CompleteJob(j.id, worker.Items())) {
                        ShowToast("JOB COMPLETED! COINS ADDED");
                    } else {
                        ShowToast("MISSING REQUIRED ITEMS FOR JOB");
                    }
                    return true;
                }
            }
        } else {
            const auto& catalog = economy->CatalogItems();
            const int start = trade_page_ * rows_per_page;
            for (int r = 0; r < rows_per_page && start + r < static_cast<int>(catalog.size()); ++r) {
                if (TradeRowRect(tl, r).Contains(mouse_x, mouse_y)) {
                    const ItemId item = catalog[static_cast<std::size_t>(start + r)];
                    if (remote_mode) {
                        PlayerCommand cmd;
                        cmd.type = (trade_tab_ == 0) ? PlayerCommandType::kTradeBuy
                                                     : PlayerCommandType::kTradeSell;
                        cmd.worker_index = active_idx;
                        cmd.arg0 = static_cast<std::int32_t>(item);
                        cmd.arg1 = 1;
                        push_cmd(cmd);
                    } else if (trade_tab_ == 0) {
                        if (economy->BuyItem(item, 1, worker.Items(), *rules)) {
                            ShowToast(std::string("BOUGHT ") + GetItemInfo(item).name);
                        } else {
                            ShowToast("CANNOT BUY (UNDISCOVERED OR LOW COINS)");
                        }
                    } else {
                        if (economy->SellItem(item, 1, worker.Items(), *rules)) {
                            ShowToast(std::string("SOLD ") + GetItemInfo(item).name);
                        } else {
                            ShowToast("NONE IN INVENTORY TO SELL");
                        }
                    }
                    return true;
                }
            }
        }
        if (tl.panel.Contains(mouse_x, mouse_y)) {
            return true;
        }
    }

    if (container_open_) {
        const Tile cur = world.GetTile(container_x_, container_y_);
        if (cur.midground != container_type_ || storage == nullptr) {
            container_open_ = false;
            return false;
        }
        const ContainerLayout cl = ComputeContainerLayout(win_width, win_height);
        if (cl.close_btn.Contains(mouse_x, mouse_y)) {
            CloseContainer();
            return true;
        }
        const int actor_id = (workers != nullptr) ? (workers->ActiveIndex() + 1) : 1;
        ContainerInventory* ci =
            storage->OpenContainer(world, container_x_, container_y_, actor_id);
        if (ci != nullptr || remote_mode) {
            for (int idx = 0; idx < kContainerSlotCount; ++idx) {
                if (cl.SlotRect(idx).Contains(mouse_x, mouse_y)) {
                    if (remote_mode) {
                        PlayerCommand cmd;
                        cmd.type = PlayerCommandType::kContainerClick;
                        cmd.worker_index = active_idx;
                        cmd.x = container_x_;
                        cmd.y = container_y_;
                        cmd.arg0 = idx;
                        push_cmd(cmd);
                        return true;
                    }
                    const ItemStack cs = ci->Slot(idx);
                    if (!cs.Empty()) {
                        if (worker.Items().AddItem(cs.id, cs.count)) {
                            ci->SetSlot(idx, ItemId::kNone, 0);
                        }
                    } else {
                        const ItemStack held = worker.Items().ActiveStack();
                        if (!held.Empty() && held.id != ItemId::kBasket) {
                            ci->SetSlot(idx, held.id, held.count);
                            worker.Items().ConsumeActiveItem(held.count);
                        }
                    }
                    return true;
                }
            }
        }
        if (cl.panel.Contains(mouse_x, mouse_y)) {
            return true;
        }
    }

    if (profile_open_) {
        const ProfileLayout p = ComputeProfileLayout(portrait_count);
        if (p.eat_btn.Contains(mouse_x, mouse_y)) {
            if (remote_mode) {
                PlayerCommand cmd;
                cmd.type = PlayerCommandType::kEatFood;
                cmd.worker_index = active_idx;
                push_cmd(cmd);
            } else {
                worker.EatFirstAvailableFood();
            }
            return true;
        }
        if (p.sleep_btn.Contains(mouse_x, mouse_y)) {
            if (remote_mode) {
                PlayerCommand cmd;
                cmd.type = PlayerCommandType::kSleepToggle;
                cmd.worker_index = active_idx;
                push_cmd(cmd);
            } else {
                worker.StartSleepOnFloor();
            }
            return true;
        }
        if (p.med_btn.Contains(mouse_x, mouse_y)) {
            if (rules != nullptr && !rules->allow_meditation) {
                ShowToast("MEDITATION DISABLED IN EXPERT MODE");
            } else if (remote_mode) {
                PlayerCommand cmd;
                cmd.type = PlayerCommandType::kMeditate;
                cmd.worker_index = active_idx;
                push_cmd(cmd);
            } else {
                worker.StartMeditate(rules);
            }
            return true;
        }
        if (p.style_btn.Contains(mouse_x, mouse_y)) {
            if (remote_mode) {
                PlayerCommand cmd;
                cmd.type = PlayerCommandType::kCycleStyle;
                cmd.worker_index = active_idx;
                push_cmd(cmd);
            } else {
                worker.CycleAppearance();
            }
            return true;
        }
        if (worker.IsRestingOrMeditating() &&
            p.wake_btn.Contains(mouse_x, mouse_y)) {
            if (remote_mode) {
                PlayerCommand cmd;
                cmd.type = PlayerCommandType::kSleepToggle;
                cmd.worker_index = active_idx;
                push_cmd(cmd);
            } else {
                worker.WakeUp();
            }
            return true;
        }
        if (p.panel.Contains(mouse_x, mouse_y)) {
            return true;
        }
    }

    if (station_open_) {
        const Tile cur = world.GetTile(station_x_, station_y_);
        if (cur.midground != station_type_) {
            station_open_ = false;
            return false;
        }

        const StationLayout s = ComputeStationLayout(win_width, win_height);
        if (s.close_btn.Contains(mouse_x, mouse_y)) {
            CloseStation();
            return true;
        }

        const int level = world.GetStationLevel(station_x_, station_y_);
        const std::vector<Recipe> recipes =
            GetRecipesForStation(station_type_, level);
        constexpr int kRowsPerPage = 6;
        const int max_page = std::max(
            0, (static_cast<int>(recipes.size()) - 1) / kRowsPerPage);
        station_page_ = std::clamp(station_page_, 0, max_page);

        if (s.prev_page_btn.Contains(mouse_x, mouse_y)) {
            station_page_ = std::max(0, station_page_ - 1);
            return true;
        }
        if (s.next_page_btn.Contains(mouse_x, mouse_y)) {
            station_page_ = std::min(max_page, station_page_ + 1);
            return true;
        }
        if (station_type_ == MidgroundType::kPortal && workers != nullptr &&
            s.recruit_btn.Contains(mouse_x, mouse_y)) {
            if (remote_mode) {
                PlayerCommand cmd;
                cmd.type = PlayerCommandType::kRecruitWorker;
                cmd.worker_index = active_idx;
                cmd.x = station_x_;
                cmd.y = station_y_;
                push_cmd(cmd);
            } else if (workers->RecruitAtPortal(world, SpawnLocation{station_x_, station_y_}, rules)) {
                ShowToast("RECRUITED NEW BLOCKHEAD!");
            } else {
                ShowToast("NEED REQUIRED TIME CRYSTALS & FRUIT");
            }
            return true;
        }
        if (s.minus_btn.Contains(mouse_x, mouse_y)) {
            craft_quantity_ = std::max(1, craft_quantity_ - 1);
            return true;
        }
        if (s.plus_btn.Contains(mouse_x, mouse_y)) {
            craft_quantity_ = std::min(10, craft_quantity_ + 1);
            return true;
        }

        const int start_idx = station_page_ * kRowsPerPage;
        const int page_count = std::min(
            kRowsPerPage, std::max(0, static_cast<int>(recipes.size()) - start_idx));
        for (int r = 0; r < page_count; ++r) {
            if (StationRecipeRowRect(s, r).Contains(mouse_x, mouse_y)) {
                selected_recipe_index_ = start_idx + r;
                return true;
            }
        }
        if (s.craft_btn.Contains(mouse_x, mouse_y) && !recipes.empty()) {
            const int idx = std::clamp(
                selected_recipe_index_, 0, static_cast<int>(recipes.size()) - 1);
            const Recipe& chosen = recipes[static_cast<std::size_t>(idx)];
            const int qty = chosen.is_upgrade ? 1 : craft_quantity_;
            if (remote_mode) {
                PlayerCommand cmd;
                cmd.type = PlayerCommandType::kCraft;
                cmd.worker_index = active_idx;
                cmd.x = station_x_;
                cmd.y = station_y_;
                cmd.arg0 = static_cast<std::int32_t>(station_type_);
                cmd.arg1 = idx;
                cmd.arg2 = qty;
                push_cmd(cmd);
                CloseStation();
            } else if (worker.QueueCraft(world, station_x_, station_y_, chosen, qty)) {
                CloseStation();
            } else {
                ShowToast("CANNOT CRAFT (CHECK ITEMS/POWER)");
            }
            return true;
        }
        if (s.panel.Contains(mouse_x, mouse_y)) {
            return true;
        }
    }

    return false;
}

bool Hud::HandleRightClick(float mouse_x,
                           float mouse_y,
                           int win_width,
                           int win_height,
                           Worker& worker,
                           const World* world,
                           StorageManager* storage,
                           WorkerManager* workers,
                           std::vector<PlayerCommand>* out_commands) {
    if (has_moving_slot_) {
        has_moving_slot_ = false;
        return true;
    }
    const bool remote_mode = (out_commands != nullptr);
    const int active_idx = (workers != nullptr) ? workers->ActiveIndex() : 0;
    SlotRef hovered{};
    if (FindHoveredSlot(mouse_x, mouse_y, win_width, win_height, inventory_open_, worker, hovered)) {
        if (container_open_ && world != nullptr && storage != nullptr &&
            hovered.kind != SlotRef::Kind::kWearable) {
            const ItemStack st = worker.Items().GetSlotStack(hovered);
            if (!st.Empty() && st.id != ItemId::kBasket) {
                if (remote_mode) {
                    PlayerCommand cmd;
                    cmd.type = PlayerCommandType::kContainerStoreSlot;
                    cmd.worker_index = active_idx;
                    cmd.x = container_x_;
                    cmd.y = container_y_;
                    cmd.slot_a = hovered;
                    out_commands->push_back(cmd);
                    return true;
                }
                if (ContainerInventory* ci =
                        storage->OpenContainer(*world, container_x_, container_y_)) {
                    if (ci->AddItem(st.id, st.count)) {
                        worker.Items().ConsumeFromSlot(hovered, st.count);
                        return true;
                    }
                }
            }
        }
        if (remote_mode) {
            PlayerCommand cmd;
            cmd.type = PlayerCommandType::kQuickUseSlot;
            cmd.worker_index = active_idx;
            cmd.slot_a = hovered;
            out_commands->push_back(cmd);
        } else {
            worker.QuickUseSlot(hovered);
        }
        return true;
    }
    return IsPointOverHud(mouse_x, mouse_y, win_width, win_height, worker, workers);
}

std::vector<BlockVertex> Hud::BuildVertices(int win_width,
                                            int win_height,
                                            const World& world,
                                            const Worker& worker,
                                            const WorldClock& clock,
                                            float time_scale,
                                            const HudContextState& ctx) const {
    std::vector<BlockVertex> out;
    out.reserve(4096);
    if (ctx.camera_mode) {
        return out;
    }

    const SurvivalStats& stats = worker.Survival();

    // 1. Top-left Blockhead Portraits (owned by local player) + HP / Happiness / Energy / Air bars.
    const std::vector<int> owned =
        CollectOwnedWorkerIndices(ctx.workers, ctx.local_player_id);
    const int portrait_count =
        (ctx.workers != nullptr) ? static_cast<int>(owned.size()) : 1;
    const int active_idx = (ctx.workers != nullptr) ? ctx.workers->ActiveIndex() : 0;
    for (int i = 0; i < portrait_count; ++i) {
        const int widx = (ctx.workers != nullptr) ? owned[static_cast<std::size_t>(i)] : 0;
        const Worker& pw = (ctx.workers != nullptr) ? ctx.workers->At(widx) : worker;
        const SurvivalStats& pstats = pw.Survival();
        const WorkerAppearance& app = pw.Appearance();
        const Rect portrait = PortraitRectFor(i);
        const bool is_act = (widx == active_idx);
        AppendPanel(out, portrait,
                    is_act ? ColorRgba{0.09F, 0.13F, 0.22F, 0.94F}
                           : ColorRgba{0.06F, 0.08F, 0.14F, 0.86F},
                    is_act ? ColorRgba{0.98F, 0.84F, 0.26F, 1.0F}
                           : ColorRgba{0.34F, 0.44F, 0.60F, 1.0F},
                    is_act ? 2.5F : 1.5F);
        AppendRect(out, Rect{portrait.x + 8.0F, portrait.y + 10.0F, 28.0F, 28.0F},
                   ColorRgba{app.skin[0], app.skin[1], app.skin[2], 1.0F});
        AppendRect(out, Rect{portrait.x + 8.0F, portrait.y + 7.0F, 28.0F, 7.0F},
                   ColorRgba{app.hair[0], app.hair[1], app.hair[2], 1.0F});
        AppendRect(out, Rect{portrait.x + 26.0F, portrait.y + 18.0F, 4.0F, 4.0F},
                   ColorRgba{0.10F, 0.10F, 0.12F, 1.0F});

        AppendTextShadowed(out, portrait.x + 42.0F, portrait.y + 6.0F, 1,
                           app.name.c_str(),
                           is_act ? ColorRgba{0.98F, 0.96F, 0.80F, 1.0F}
                                  : ColorRgba{0.84F, 0.88F, 0.96F, 1.0F});
        AppendProgressBar(out, Rect{portrait.x + 42.0F, portrait.y + 17.0F, 108.0F, 8.0F},
                          pstats.health, ColorRgba{0.88F, 0.22F, 0.20F, 1.0F});
        AppendProgressBar(out, Rect{portrait.x + 42.0F, portrait.y + 28.0F, 108.0F, 8.0F},
                          pstats.happiness, ColorRgba{0.24F, 0.82F, 0.34F, 1.0F});
        const ColorRgba pe_col =
            (pstats.golden_energy > 1.0F) ? ColorRgba{0.98F, 0.84F, 0.22F, 1.0F}
                                          : ColorRgba{0.26F, 0.76F, 0.96F, 1.0F};
        AppendProgressBar(out, Rect{portrait.x + 42.0F, portrait.y + 39.0F, 108.0F, 6.0F},
                          pstats.energy, pe_col);
    }

    const ColorRgba energy_col =
        (stats.golden_energy > 1.0F) ? ColorRgba{0.98F, 0.84F, 0.22F, 1.0F}
                                     : ColorRgba{0.26F, 0.76F, 0.96F, 1.0F};

    if (stats.air < 99.5F) {
        AppendTextShadowed(out, 180.0F, 16.0F, 1, "AIR", ColorRgba{0.62F, 0.92F, 1.0F, 1.0F});
        AppendProgressBar(out, Rect{180.0F, 27.0F, 92.0F, 8.0F}, stats.air,
                          ColorRgba{0.42F, 0.84F, 1.0F, 1.0F});
    }

    // Top-right Menu button, Help button, Time, Climate & Coin Balance card.
    const Rect menu_btn = MenuTopBtnRect(win_width);
    AppendPanel(out, menu_btn,
                pause_menu_open_ ? ColorRgba{0.20F, 0.34F, 0.50F, 0.95F}
                                 : ColorRgba{0.08F, 0.11F, 0.18F, 0.88F},
                pause_menu_open_ ? ColorRgba{0.98F, 0.84F, 0.24F, 1.0F}
                                 : ColorRgba{0.38F, 0.50F, 0.68F, 1.0F});
    AppendTextCentered(out, menu_btn, menu_btn.y + 9.0F, 1, "MENU",
                       ColorRgba{0.96F, 0.98F, 1.0F, 1.0F});

    const Rect help_btn = HelpTopBtnRect(win_width);
    const bool help_hov = help_btn.Contains(ctx.mouse_x, ctx.mouse_y);
    AppendPanel(out, help_btn,
                help_open_ ? ColorRgba{0.20F, 0.34F, 0.50F, 0.95F}
                           : (help_hov ? ColorRgba{0.16F, 0.24F, 0.36F, 0.92F}
                                       : ColorRgba{0.08F, 0.11F, 0.18F, 0.88F}),
                help_open_ ? ColorRgba{0.98F, 0.84F, 0.24F, 1.0F}
                           : ColorRgba{0.38F, 0.50F, 0.68F, 1.0F});
    AppendTextCentered(out, help_btn, help_btn.y + 9.0F, 1, "?",
                       ColorRgba{0.96F, 0.98F, 1.0F, 1.0F});

    const int total_min =
        static_cast<int>(clock.TimeOfDay() * 24.0F * 60.0F) % (24 * 60);
    char time_buf[40];
    std::snprintf(time_buf, sizeof(time_buf), "DAY %d  %02d:%02d",
                  clock.DayNumber(), total_min / 60, total_min % 60);
    const Rect time_box{static_cast<float>(win_width) - 210.0F, 10.0F, 200.0F, 58.0F};
    AppendPanel(out, time_box, ColorRgba{0.07F, 0.10F, 0.17F, 0.90F},
                ColorRgba{0.34F, 0.44F, 0.60F, 1.0F});
    AppendTextShadowed(out, time_box.x + 10.0F, time_box.y + 7.0F, 1, time_buf,
                       ColorRgba{0.98F, 0.96F, 0.88F, 1.0F});

    char cli_buf[48];
    std::snprintf(cli_buf, sizeof(cli_buf), "%s  %dC  %s",
                  SeasonName(clock.CurrentSeason()),
                  static_cast<int>(std::round(ctx.ambient_temp_c)),
                  WeatherName(ctx.weather));
    AppendTextShadowed(out, time_box.x + 10.0F, time_box.y + 21.0F, 1, cli_buf,
                       ColorRgba{0.76F, 0.88F, 0.98F, 1.0F});

    if (ctx.economy != nullptr) {
        char coin_buf[48];
        if (ctx.rules != nullptr && ctx.rules->free_trade_portal) {
            std::snprintf(coin_buf, sizeof(coin_buf), "MODE: FREE TRADE");
        } else {
            int cc = 0;
            int gg = 0;
            int pp = 0;
            SplitCopperToCoins(ctx.economy->WalletCopper(), cc, gg, pp);
            std::snprintf(coin_buf, sizeof(coin_buf), "COINS: %dP %dG %dC", pp, gg, cc);
        }
        AppendTextShadowed(out, time_box.x + 10.0F, time_box.y + 37.0F, 1, coin_buf,
                           ColorRgba{0.98F, 0.86F, 0.36F, 1.0F});
    }

    if (time_scale > 1.5F) {
        char speed_buf[24];
        std::snprintf(speed_buf, sizeof(speed_buf), "%dX FAST", static_cast<int>(time_scale));
        const Rect badge{time_box.x, time_box.y + 64.0F, 92.0F, 20.0F};
        AppendPanel(out, badge, ColorRgba{0.20F, 0.16F, 0.06F, 0.94F},
                    ColorRgba{0.98F, 0.82F, 0.24F, 1.0F});
        AppendTextCentered(out, badge, badge.y + 6.0F, 1, speed_buf,
                           ColorRgba{0.98F, 0.86F, 0.30F, 1.0F});
    }

    if (ctx.lan_hosting || ctx.lan_connected || ctx.lan_connecting) {
        char lan_buf[40];
        if (ctx.lan_hosting) {
            std::snprintf(lan_buf, sizeof(lan_buf), "UDP HOST :%u (%dP)",
                          static_cast<unsigned>(ctx.lan_port),
                          ctx.lan_player_count);
        } else if (ctx.lan_connected) {
            std::snprintf(lan_buf, sizeof(lan_buf), "LAN %dMS (%dP)",
                          ctx.lan_rtt_ms,
                          ctx.lan_player_count);
        } else {
            std::snprintf(lan_buf, sizeof(lan_buf), "LAN CONNECTING...");
        }
        const float badge_y = (time_scale > 1.5F) ? (time_box.y + 88.0F) : (time_box.y + 64.0F);
        const Rect lbadge{time_box.x, badge_y, 200.0F, 20.0F};
        AppendPanel(out, lbadge, ColorRgba{0.08F, 0.20F, 0.16F, 0.94F},
                    ColorRgba{0.36F, 0.88F, 0.62F, 1.0F});
        AppendTextCentered(out, lbadge, lbadge.y + 6.0F, 1, lan_buf,
                           ColorRgba{0.76F, 0.98F, 0.84F, 1.0F});
    }

    // Toast Notification Banner at top-center.
    if (toast_timer_ > 0.0F && !toast_message_.empty()) {
        const int tw = MeasureTextWidth(toast_message_.c_str(), 1);
        const float bw = std::max(180.0F, static_cast<float>(tw + 28));
        const Rect tb{SnapPx((static_cast<float>(win_width) - bw) * 0.5F),
                      12.0F, bw, 24.0F};
        AppendPanel(out, tb, ColorRgba{0.08F, 0.16F, 0.26F, 0.95F},
                    ColorRgba{0.98F, 0.84F, 0.28F, 1.0F}, 1.5F);
        AppendTextCentered(out, tb, tb.y + 8.0F, 1, toast_message_.c_str(),
                           ColorRgba{1.0F, 0.98F, 0.86F, 1.0F});
    }

    // 2. Profile Panel (5 core stats + Meditate/Sleep/Eat/Style buttons).
    if (profile_open_) {
        const ProfileLayout p = ComputeProfileLayout(portrait_count);
        AppendPanel(out, p.panel, ColorRgba{0.07F, 0.09F, 0.16F, 0.95F},
                    ColorRgba{0.42F, 0.54F, 0.74F, 1.0F});
        AppendTextShadowed(out, p.panel.x + 10.0F, p.panel.y + 10.0F, 1,
                           StatusText(stats), ColorRgba{0.98F, 0.92F, 0.62F, 1.0F});

        auto draw_stat = [&](int row, const char* label, float val, ColorRgba col) {
            const float y = p.panel.y + 30.0F + static_cast<float>(row) * 20.0F;
            AppendTextShadowed(out, p.panel.x + 10.0F, y + 3.0F, 1, label,
                               ColorRgba{0.88F, 0.92F, 0.98F, 1.0F});
            AppendProgressBar(out, Rect{p.panel.x + 86.0F, y, 150.0F, 12.0F}, val, col);
        };
        draw_stat(0, "HEALTH", stats.health, ColorRgba{0.88F, 0.22F, 0.20F, 1.0F});
        draw_stat(1, "HAPPY", stats.happiness, ColorRgba{0.24F, 0.82F, 0.34F, 1.0F});
        draw_stat(2, "HUNGER", stats.hunger, ColorRgba{0.92F, 0.56F, 0.18F, 1.0F});
        draw_stat(3, "ENERGY", stats.energy, energy_col);
        draw_stat(4, "ENVIRON", stats.environment, ColorRgba{0.46F, 0.78F, 0.92F, 1.0F});

        char gear_line[48];
        std::snprintf(gear_line, sizeof(gear_line), "WARMTH: %d%%   TC: %d",
                      static_cast<int>(worker.Items().TotalWarmth() * 100.0F),
                      worker.Items().CountItem(ItemId::kTimeCrystal));
        AppendTextShadowed(out, p.panel.x + 10.0F, p.panel.y + 132.0F, 1, gear_line,
                           ColorRgba{0.78F, 0.88F, 0.98F, 1.0F});

        auto draw_pbtn = [&](Rect r, const char* txt, ColorRgba bg, ColorRgba brd) {
            AppendPanel(out, r, bg, brd, 1.5F);
            AppendTextCentered(out, r, r.y + 8.0F, 1, txt, ColorRgba{1, 1, 1, 1});
        };
        draw_pbtn(p.eat_btn, "EAT", {0.20F, 0.38F, 0.22F, 0.95F}, {0.46F, 0.84F, 0.48F, 1.0F});
        draw_pbtn(p.sleep_btn, "SLEEP", {0.18F, 0.26F, 0.44F, 0.95F}, {0.46F, 0.66F, 0.96F, 1.0F});
        draw_pbtn(p.med_btn, "MEDITATE", {0.30F, 0.18F, 0.44F, 0.95F}, {0.72F, 0.50F, 0.96F, 1.0F});
        draw_pbtn(p.style_btn, "STYLE", {0.22F, 0.26F, 0.36F, 0.95F}, {0.56F, 0.70F, 0.90F, 1.0F});
        if (worker.IsRestingOrMeditating()) {
            draw_pbtn(p.wake_btn, "WAKE UP", {0.48F, 0.28F, 0.14F, 0.95F}, {0.96F, 0.72F, 0.32F, 1.0F});
        }
    }

    // 3. Paginated Crafting Station Popup.
    if (station_open_) {
        const StationLayout s = ComputeStationLayout(win_width, win_height);
        const int level = world.GetStationLevel(station_x_, station_y_);
        const std::vector<Recipe> recipes =
            GetRecipesForStation(station_type_, level);

        AppendPanel(out, s.panel, ColorRgba{0.07F, 0.09F, 0.16F, 0.96F},
                    ColorRgba{0.46F, 0.62F, 0.84F, 1.0F});

        char header[48];
        std::snprintf(header, sizeof(header), "%s LV.%d",
                      MidgroundName(station_type_), level);
        AppendTextShadowed(out, s.panel.x + 14.0F, s.panel.y + 10.0F, 2, header,
                           ColorRgba{0.98F, 0.92F, 0.58F, 1.0F});
        DrawCloseBtn(out, s.close_btn);

        constexpr int kRowsPerPage = 6;
        const int max_page = std::max(
            0, (static_cast<int>(recipes.size()) - 1) / kRowsPerPage);
        const int page = std::clamp(station_page_, 0, max_page);
        const int start_idx = page * kRowsPerPage;
        const int page_count = std::min(
            kRowsPerPage, std::max(0, static_cast<int>(recipes.size()) - start_idx));
        const int clamped_sel =
            recipes.empty()
                ? 0
                : std::clamp(selected_recipe_index_, 0, static_cast<int>(recipes.size()) - 1);

        for (int r = 0; r < page_count; ++r) {
            const int rec_idx = start_idx + r;
            const Recipe& rec = recipes[static_cast<std::size_t>(rec_idx)];
            const bool sel = (rec_idx == clamped_sel);
            const int qty = rec.is_upgrade ? 1 : craft_quantity_;
            const bool has_pwr =
                !rec.requires_power ||
                (ctx.power != nullptr &&
                 ctx.power->IsTilePowered(world, station_x_, station_y_));
            const bool craftable =
                has_pwr && CanCraftRecipe(worker.Items(), rec, qty);
            const Rect row_rect = StationRecipeRowRect(s, r);
            AppendPanel(out, row_rect,
                        sel ? ColorRgba{0.18F, 0.28F, 0.42F, 0.96F}
                            : ColorRgba{0.10F, 0.13F, 0.21F, 0.92F},
                        sel ? ColorRgba{0.98F, 0.84F, 0.26F, 1.0F}
                            : ColorRgba{0.28F, 0.36F, 0.48F, 1.0F},
                        sel ? 2.0F : 1.0F);

            if (rec.output != ItemId::kNone) {
                DrawItemIcon(out, Rect{row_rect.x + 6.0F, row_rect.y + 4.0F, 24.0F, 24.0F},
                             rec.output);
            }
            const ColorRgba name_col =
                craftable ? ColorRgba{0.66F, 0.98F, 0.66F, 1.0F}
                          : ColorRgba{0.78F, 0.82F, 0.90F, 1.0F};
            AppendTextShadowed(out, row_rect.x + 36.0F, row_rect.y + 12.0F, 1, rec.name,
                               name_col);

            std::string req;
            if (rec.requires_power) {
                req += has_pwr ? "[PWR] " : "[NO PWR] ";
            }
            for (int i = 0; i < rec.ingredient_count; ++i) {
                const Ingredient& ing = rec.ingredients[static_cast<std::size_t>(i)];
                char buf[28];
                std::snprintf(buf, sizeof(buf), "%d %s  ", ing.count * qty,
                              GetItemInfo(ing.id).short_name);
                req += buf;
            }
            AppendTextRightAligned(out, row_rect.x + row_rect.w - 8.0F,
                                   row_rect.y + 12.0F, 1, req.c_str(),
                                   ColorRgba{0.84F, 0.90F, 0.98F, 1.0F});
        }

        // Pagination strip.
        AppendPanel(out, s.prev_page_btn, {0.14F, 0.18F, 0.28F, 0.95F}, {0.42F, 0.56F, 0.74F, 1.0F}, 1.5F);
        AppendTextCentered(out, s.prev_page_btn, s.prev_page_btn.y + 7.0F, 1, "< PREV", {1, 1, 1, 1});
        char page_buf[24];
        std::snprintf(page_buf, sizeof(page_buf), "PAGE %d / %d", page + 1, max_page + 1);
        AppendTextCentered(out, Rect{s.panel.x, s.prev_page_btn.y, s.panel.w, s.prev_page_btn.h},
                           s.prev_page_btn.y + 7.0F, 1, page_buf, {0.82F, 0.90F, 0.98F, 1.0F});
        AppendPanel(out, s.next_page_btn, {0.14F, 0.18F, 0.28F, 0.95F}, {0.42F, 0.56F, 0.74F, 1.0F}, 1.5F);
        AppendTextCentered(out, s.next_page_btn, s.next_page_btn.y + 7.0F, 1, "NEXT >", {1, 1, 1, 1});

        if (station_type_ == MidgroundType::kPortal && ctx.workers != nullptr) {
            int tc_cost = 0;
            ItemId fruit = ItemId::kNone;
            char rec_buf[56];
            if (ctx.workers->RecruitCostForNext(tc_cost, fruit)) {
                const bool can_rec = ctx.workers->CanRecruitNext();
                std::snprintf(rec_buf, sizeof(rec_buf), "RECRUIT BLOCKHEAD (%d TC + %s)",
                              tc_cost, GetItemInfo(fruit).short_name);
                AppendPanel(out, s.recruit_btn,
                            can_rec ? ColorRgba{0.18F, 0.36F, 0.56F, 0.95F}
                                    : ColorRgba{0.18F, 0.20F, 0.24F, 0.90F},
                            can_rec ? ColorRgba{0.46F, 0.80F, 1.00F, 1.0F}
                                    : ColorRgba{0.34F, 0.38F, 0.44F, 1.0F});
                AppendTextCentered(out, s.recruit_btn, s.recruit_btn.y + 7.0F, 1, rec_buf,
                                   ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});
            } else {
                AppendPanel(out, s.recruit_btn, ColorRgba{0.18F, 0.20F, 0.24F, 0.90F},
                            ColorRgba{0.34F, 0.38F, 0.44F, 1.0F});
                AppendTextCentered(out, s.recruit_btn, s.recruit_btn.y + 7.0F, 1,
                                   "MAX 5 BLOCKHEADS REACHED",
                                   ColorRgba{0.86F, 0.88F, 0.94F, 1.0F});
            }
        }

        AppendPanel(out, s.minus_btn, {0.16F, 0.20F, 0.30F, 0.95F}, {0.44F, 0.56F, 0.74F, 1.0F});
        AppendTextCentered(out, s.minus_btn, s.minus_btn.y + 8.0F, 1, "-", {1, 1, 1, 1});
        char qty_buf[16];
        std::snprintf(qty_buf, sizeof(qty_buf), "QTY: %d", craft_quantity_);
        AppendTextCentered(out, Rect{s.minus_btn.x + s.minus_btn.w, s.minus_btn.y,
                                     s.plus_btn.x - (s.minus_btn.x + s.minus_btn.w), s.minus_btn.h},
                           s.minus_btn.y + 8.0F, 1, qty_buf, {0.98F, 0.96F, 0.88F, 1.0F});
        AppendPanel(out, s.plus_btn, {0.16F, 0.20F, 0.30F, 0.95F}, {0.44F, 0.56F, 0.74F, 1.0F});
        AppendTextCentered(out, s.plus_btn, s.plus_btn.y + 8.0F, 1, "+", {1, 1, 1, 1});

        const bool can_craft_sel =
            !recipes.empty() &&
            CanCraftRecipe(worker.Items(),
                           recipes[static_cast<std::size_t>(clamped_sel)],
                           recipes[static_cast<std::size_t>(clamped_sel)].is_upgrade
                               ? 1
                               : craft_quantity_);
        AppendPanel(out, s.craft_btn,
                    can_craft_sel ? ColorRgba{0.18F, 0.44F, 0.24F, 0.96F}
                                  : ColorRgba{0.18F, 0.20F, 0.24F, 0.90F},
                    can_craft_sel ? ColorRgba{0.46F, 0.92F, 0.54F, 1.0F}
                                  : ColorRgba{0.34F, 0.38F, 0.44F, 1.0F});
        AppendTextCentered(out, s.craft_btn, s.craft_btn.y + 8.0F, 1, "QUEUE CRAFT",
                           ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});
    }

    // 3a. Trade Portal Modal.
    if (trade_open_ && ctx.economy != nullptr && ctx.rules != nullptr) {
        const TradeLayout tl = ComputeTradeLayout(win_width, win_height);
        AppendPanel(out, tl.panel, {0.07F, 0.09F, 0.16F, 0.96F}, {0.38F, 0.78F, 0.94F, 1.0F});
        char tp_title[48];
        std::snprintf(tp_title, sizeof(tp_title), "TRADE PORTAL LV.%d",
                      ctx.economy->TradePortalLevel());
        AppendTextShadowed(out, tl.panel.x + 14.0F, tl.panel.y + 10.0F, 1, tp_title,
                           {0.98F, 0.92F, 0.58F, 1.0F});
        DrawCloseBtn(out, tl.close_btn);

        auto draw_tab = [&](Rect r, const char* lbl, bool act) {
            AppendPanel(out, r,
                        act ? ColorRgba{0.18F, 0.36F, 0.52F, 0.96F}
                            : ColorRgba{0.11F, 0.14F, 0.22F, 0.92F},
                        act ? ColorRgba{0.98F, 0.84F, 0.26F, 1.0F}
                            : ColorRgba{0.34F, 0.42F, 0.56F, 1.0F}, 1.5F);
            AppendTextCentered(out, r, r.y + 7.0F, 1, lbl, {1, 1, 1, 1});
        };
        draw_tab(tl.tab_buy, "BUY", trade_tab_ == 0);
        draw_tab(tl.tab_sell, "SELL", trade_tab_ == 1);
        draw_tab(tl.tab_jobs, "JOBS", trade_tab_ == 2);

        constexpr int kRows = 6;
        if (trade_tab_ == 2) {
            const auto& jobs = ctx.economy->Jobs();
            const int start = trade_page_ * kRows;
            for (int r = 0; r < kRows && start + r < static_cast<int>(jobs.size()); ++r) {
                const TradeJob& j = jobs[static_cast<std::size_t>(start + r)];
                const Rect rr = TradeRowRect(tl, r);
                AppendPanel(out, rr, {0.10F, 0.14F, 0.22F, 0.92F},
                            j.completed ? ColorRgba{0.34F, 0.72F, 0.38F, 1.0F}
                                        : ColorRgba{0.32F, 0.44F, 0.62F, 1.0F}, 1.5F);
                DrawItemIcon(out, {rr.x + 6.0F, rr.y + 6.0F, 24.0F, 24.0F}, j.required_item);
                char jl[48];
                std::snprintf(jl, sizeof(jl), "%s (%d %s)", j.title,
                              j.required_count, GetItemInfo(j.required_item).short_name);
                AppendTextShadowed(out, rr.x + 38.0F, rr.y + 14.0F, 1, jl,
                                   j.completed ? ColorRgba{0.58F, 0.90F, 0.58F, 1.0F}
                                               : ColorRgba{0.94F, 0.96F, 1.0F, 1.0F});
                char jr[24];
                std::snprintf(jr, sizeof(jr), j.completed ? "DONE" : "+%lldC",
                              static_cast<long long>(j.reward_copper));
                AppendTextRightAligned(out, rr.x + rr.w - 8.0F, rr.y + 14.0F, 1, jr,
                                       {0.98F, 0.86F, 0.32F, 1.0F});
            }
        } else {
            const auto& catalog = ctx.economy->CatalogItems();
            const int start = trade_page_ * kRows;
            for (int r = 0; r < kRows && start + r < static_cast<int>(catalog.size()); ++r) {
                const ItemId item = catalog[static_cast<std::size_t>(start + r)];
                const bool disc = ctx.economy->IsDiscovered(item, *ctx.rules);
                const Rect rr = TradeRowRect(tl, r);
                AppendPanel(out, rr, {0.10F, 0.14F, 0.22F, 0.92F},
                            disc ? ColorRgba{0.34F, 0.46F, 0.66F, 1.0F}
                                 : ColorRgba{0.24F, 0.26F, 0.32F, 0.85F}, 1.5F);
                DrawItemIcon(out, {rr.x + 6.0F, rr.y + 6.0F, 24.0F, 24.0F}, item);
                AppendTextShadowed(out, rr.x + 38.0F, rr.y + 14.0F, 1,
                                   GetItemInfo(item).name,
                                   disc ? ColorRgba{0.94F, 0.97F, 1.0F, 1.0F}
                                        : ColorRgba{0.56F, 0.60F, 0.68F, 1.0F});
                char pr[32];
                if (trade_tab_ == 0) {
                    if (!disc) {
                        std::snprintf(pr, sizeof(pr), "UNDISCOVERED");
                    } else if (ctx.rules->free_trade_portal) {
                        std::snprintf(pr, sizeof(pr), "BUY: FREE");
                    } else {
                        std::snprintf(pr, sizeof(pr), "BUY: %lldC",
                                      static_cast<long long>(
                                          ctx.economy->BuyPriceCopper(item, *ctx.rules)));
                    }
                } else {
                    std::snprintf(pr, sizeof(pr), "SELL: %lldC (%d OWNED)",
                                  static_cast<long long>(
                                      ctx.economy->SellPriceCopper(item, *ctx.rules)),
                                  worker.Items().CountItem(item));
                }
                AppendTextRightAligned(out, rr.x + rr.w - 8.0F, rr.y + 14.0F, 1, pr,
                                       {0.98F, 0.86F, 0.36F, 1.0F});
            }
        }

        AppendPanel(out, tl.prev_page, {0.14F, 0.18F, 0.28F, 0.95F}, {0.42F, 0.56F, 0.74F, 1.0F}, 1.5F);
        AppendTextCentered(out, tl.prev_page, tl.prev_page.y + 7.0F, 1, "< PREV", {1, 1, 1, 1});
        AppendPanel(out, tl.next_page, {0.14F, 0.18F, 0.28F, 0.95F}, {0.42F, 0.56F, 0.74F, 1.0F}, 1.5F);
        AppendTextCentered(out, tl.next_page, tl.next_page.y + 7.0F, 1, "NEXT >", {1, 1, 1, 1});
        AppendPanel(out, tl.upgrade_btn, {0.18F, 0.36F, 0.52F, 0.95F}, {0.48F, 0.82F, 1.00F, 1.0F}, 1.5F);
        AppendTextCentered(out, tl.upgrade_btn, tl.upgrade_btn.y + 7.0F, 1, "UPGRADE TRADE LV", {1, 1, 1, 1});
    }

    // 3b. Pause / Settings Menu Modal.
    if (pause_menu_open_) {
        const PauseLayout p = ComputePauseLayout(win_width, win_height);
        AppendPanel(out, p.panel, {0.06F, 0.08F, 0.15F, 0.96F}, {0.50F, 0.68F, 0.92F, 1.0F});
        AppendTextShadowed(out, p.panel.x + 16.0F, p.panel.y + 10.0F, 2, "SETTINGS",
                           {0.98F, 0.92F, 0.60F, 1.0F});
        DrawCloseBtn(out, p.close_btn);

        char m_lbl[40];
        std::snprintf(m_lbl, sizeof(m_lbl), "MODE: %s",
                      (ctx.rules != nullptr) ? GameModeName(ctx.rules->mode) : "NORMAL");
        char ih_lbl[40];
        std::snprintf(ih_lbl, sizeof(ih_lbl), "INFINITE HEALTH: %s",
                      (ctx.rules != nullptr && ctx.rules->infinite_health) ? "ON" : "OFF");
        const std::array<const char*, 9> labels = {{
            "LAN MULTIPLAYER (UDP)",
            "SAVE WORLD [F5]",
            "LOAD WORLD [F9]",
            ctx.audio_muted ? "AUDIO: MUTED" : "AUDIO: ON",
            "HUD-LESS CAMERA MODE [F2]",
            m_lbl,
            ih_lbl,
            "CONTROLS & GUIDE [H]",
            "EXIT GAME",
        }};
        for (int i = 0; i < 9; ++i) {
            const Rect br = p.ButtonRect(i);
            const bool is_exit = (i == 8);
            const bool is_lan = (i == 0);
            AppendPanel(out, br,
                        is_exit ? ColorRgba{0.40F, 0.14F, 0.16F, 0.95F}
                                : (is_lan ? ColorRgba{0.12F, 0.28F, 0.24F, 0.95F}
                                          : ColorRgba{0.13F, 0.18F, 0.28F, 0.95F}),
                        is_exit ? ColorRgba{0.92F, 0.38F, 0.38F, 1.0F}
                                : (is_lan ? ColorRgba{0.38F, 0.86F, 0.64F, 1.0F}
                                          : ColorRgba{0.42F, 0.56F, 0.78F, 1.0F}), 1.5F);
            AppendTextCentered(out, br, br.y + 9.0F, 1, labels[static_cast<std::size_t>(i)],
                               {0.98F, 0.98F, 1.0F, 1.0F});
        }
    }

    // 3b-2. LAN Multiplayer (UDP) Modal.
    if (lan_menu_open_) {
        const LanLayout l = ComputeLanLayout(win_width, win_height);
        AppendPanel(out, l.panel, {0.06F, 0.08F, 0.15F, 0.96F}, {0.38F, 0.84F, 0.66F, 1.0F});
        AppendTextShadowed(out, l.panel.x + 16.0F, l.panel.y + 10.0F, 2, "LAN MULTIPLAYER",
                           {0.76F, 0.98F, 0.86F, 1.0F});
        DrawCloseBtn(out, l.close_btn);

        char status_buf[64];
        if (ctx.lan_hosting) {
            std::snprintf(status_buf, sizeof(status_buf),
                          "STATUS: HOSTING UDP :%u (%d PLAYERS)",
                          static_cast<unsigned>(ctx.lan_port), ctx.lan_player_count);
        } else if (ctx.lan_connected) {
            std::snprintf(status_buf, sizeof(status_buf),
                          "STATUS: CONNECTED (%dMS, %d PLAYERS)",
                          ctx.lan_rtt_ms, ctx.lan_player_count);
        } else if (ctx.lan_connecting) {
            std::snprintf(status_buf, sizeof(status_buf), "STATUS: CONNECTING TO SERVER...");
        } else {
            std::snprintf(status_buf, sizeof(status_buf), "STATUS: OFFLINE / SINGLEPLAYER");
        }
        AppendTextShadowed(out, l.panel.x + 16.0F, l.panel.y + 40.0F, 1, status_buf,
                           {0.90F, 0.94F, 1.0F, 1.0F});

        const char* host_lbl = ctx.lan_hosting ? "STOP HOSTING" : "HOST LAN GAME";
        AppendPanel(out, l.host_btn,
                    ctx.lan_hosting ? ColorRgba{0.38F, 0.18F, 0.14F, 0.95F}
                                    : ColorRgba{0.14F, 0.34F, 0.24F, 0.95F},
                    ctx.lan_hosting ? ColorRgba{0.94F, 0.46F, 0.36F, 1.0F}
                                    : ColorRgba{0.42F, 0.88F, 0.62F, 1.0F}, 1.5F);
        AppendTextCentered(out, l.host_btn, l.host_btn.y + 10.0F, 1, host_lbl, {1, 1, 1, 1});

        AppendPanel(out, l.scan_btn, {0.14F, 0.22F, 0.36F, 0.95F}, {0.46F, 0.72F, 0.98F, 1.0F}, 1.5F);
        AppendTextCentered(out, l.scan_btn, l.scan_btn.y + 10.0F, 1, "SCAN LAN SERVERS", {1, 1, 1, 1});

        AppendTextShadowed(out, l.panel.x + 16.0F, l.panel.y + 104.0F, 1,
                           "DISCOVERED LAN GAMES (CLICK TO JOIN):",
                           {0.76F, 0.88F, 0.98F, 1.0F});

        const int srv_count = (ctx.lan_servers != nullptr)
                                  ? static_cast<int>(std::min<std::size_t>(4U, ctx.lan_servers->size()))
                                  : 0;
        for (int i = 0; i < 4; ++i) {
            const Rect sr = l.ServerRowRect(i);
            if (i < srv_count) {
                const LanServerInfo& s = (*ctx.lan_servers)[static_cast<std::size_t>(i)];
                const bool hov = sr.Contains(ctx.mouse_x, ctx.mouse_y);
                AppendPanel(out, sr,
                            hov ? ColorRgba{0.18F, 0.30F, 0.42F, 0.95F}
                                : ColorRgba{0.11F, 0.15F, 0.24F, 0.94F},
                            {0.44F, 0.74F, 0.92F, 1.0F}, 1.5F);
                char row_txt[96];
                std::snprintf(row_txt, sizeof(row_txt), "%s | %s | %uP | %s",
                              s.server_name.c_str(), s.mode_name.c_str(),
                              static_cast<unsigned>(s.player_count),
                              s.address.ToString().c_str());
                AppendTextShadowed(out, sr.x + 8.0F, sr.y + 10.0F, 1, row_txt, {1, 1, 1, 1});
            } else {
                AppendPanel(out, sr, {0.08F, 0.10F, 0.16F, 0.75F}, {0.22F, 0.28F, 0.40F, 0.8F}, 1.0F);
                if (i == 0 && srv_count == 0) {
                    AppendTextShadowed(out, sr.x + 8.0F, sr.y + 10.0F, 1,
                                       "NO LAN SERVERS FOUND YET...",
                                       {0.58F, 0.66F, 0.78F, 1.0F});
                }
            }
        }

        AppendPanel(out, l.ip_box,
                    lan_ip_editing_ ? ColorRgba{0.14F, 0.20F, 0.32F, 0.98F}
                                    : ColorRgba{0.09F, 0.12F, 0.20F, 0.95F},
                    lan_ip_editing_ ? ColorRgba{0.98F, 0.84F, 0.28F, 1.0F}
                                    : ColorRgba{0.42F, 0.56F, 0.78F, 1.0F}, 1.5F);
        std::string ip_disp = "IP: " + ctx.lan_direct_ip + (lan_ip_editing_ ? "_" : "");
        AppendTextShadowed(out, l.ip_box.x + 8.0F, l.ip_box.y + 10.0F, 1,
                           ip_disp.c_str(), {0.98F, 0.98F, 1.0F, 1.0F});

        AppendPanel(out, l.join_ip_btn, {0.16F, 0.34F, 0.26F, 0.95F}, {0.42F, 0.86F, 0.64F, 1.0F}, 1.5F);
        AppendTextCentered(out, l.join_ip_btn, l.join_ip_btn.y + 10.0F, 1, "JOIN IP", {1, 1, 1, 1});

        AppendPanel(out, l.disconnect_btn,
                    (ctx.lan_connected || ctx.lan_connecting)
                        ? ColorRgba{0.40F, 0.16F, 0.16F, 0.95F}
                        : ColorRgba{0.14F, 0.16F, 0.22F, 0.85F},
                    (ctx.lan_connected || ctx.lan_connecting)
                        ? ColorRgba{0.92F, 0.40F, 0.40F, 1.0F}
                        : ColorRgba{0.30F, 0.36F, 0.48F, 0.85F}, 1.5F);
        AppendTextCentered(out, l.disconnect_btn, l.disconnect_btn.y + 10.0F, 1,
                           "DISCONNECT TO SINGLEPLAYER", {0.96F, 0.96F, 0.98F, 1.0F});
    }

    SlotRef hovered_slot{};
    const bool has_hovered_slot = FindHoveredSlot(
        ctx.mouse_x, ctx.mouse_y, win_width, win_height, inventory_open_, worker, hovered_slot);

    // 3c. 16-Slot Container Storage Modal.
    if (container_open_ && ctx.storage != nullptr) {
        const ContainerLayout cl = ComputeContainerLayout(win_width, win_height);
        AppendPanel(out, cl.panel, ColorRgba{0.07F, 0.09F, 0.16F, 0.96F},
                    ColorRgba{0.46F, 0.62F, 0.84F, 1.0F});
        AppendTextShadowed(out, cl.panel.x + 14.0F, cl.panel.y + 12.0F, 1,
                           MidgroundName(container_type_), ColorRgba{0.98F, 0.92F, 0.60F, 1.0F});
        DrawCloseBtn(out, cl.close_btn);

        const ContainerInventory* ci =
            ctx.storage->PeekContainer(world, container_x_, container_y_);
        for (int idx = 0; idx < kContainerSlotCount; ++idx) {
            const Rect r = cl.SlotRect(idx);
            const ItemStack st = (ci != nullptr) ? ci->Slot(idx) : ItemStack{};
            const bool hov = r.Contains(ctx.mouse_x, ctx.mouse_y);
            DrawItemSlot(out, r, st, false, -1, hov, false);
        }
        AppendTextCentered(out, Rect{cl.panel.x, cl.panel.y + cl.panel.h - 20.0F, cl.panel.w, 16.0F},
                           cl.panel.y + cl.panel.h - 16.0F, 1,
                           "LMB: TAKE/PUT   RMB HOTBAR: STORE",
                           ColorRgba{0.78F, 0.88F, 0.98F, 1.0F});
    }

    // 3d. Inventory, Baskets & Equipment Modal (I / Tab / BAG button).
    if (inventory_open_) {
        const InventoryLayout inv = ComputeInventoryLayout(win_width, win_height);
        AppendPanel(out, inv.panel, ColorRgba{0.07F, 0.09F, 0.15F, 0.96F},
                    ColorRgba{0.44F, 0.60F, 0.84F, 1.0F});
        AppendTextShadowed(out, inv.panel.x + 14.0F, inv.panel.y + 12.0F, 1,
                           "INVENTORY & EQUIPMENT", ColorRgba{0.98F, 0.92F, 0.60F, 1.0F});
        DrawCloseBtn(out, inv.close_btn);

        AppendTextShadowed(out, inv.panel.x + 14.0F, inv.panel.y + 30.0F, 1,
                           "WEARABLES", ColorRgba{0.76F, 0.86F, 0.98F, 1.0F});
        AppendTextShadowed(out, inv.panel.x + 132.0F, inv.panel.y + 30.0F, 1,
                           "HOTBAR SLOTS (1-7)", ColorRgba{0.76F, 0.86F, 0.98F, 1.0F});

        constexpr std::array<WearableSlot, 4> kWSlots = {{
            WearableSlot::kHead,
            WearableSlot::kTorso,
            WearableSlot::kLegs,
            WearableSlot::kFeet,
        }};
        constexpr std::array<const char*, 4> kWNames = {{"HEAD", "BODY", "LEGS", "FEET"}};
        for (int w = 0; w < 4; ++w) {
            const SlotRef ref{SlotRef::Kind::kWearable, 0, -1, kWSlots[w]};
            const Rect r = inv.EquipRect(w);
            const bool hov = (has_hovered_slot && hovered_slot == ref);
            const bool mov = (has_moving_slot_ && moving_slot_ == ref);
            DrawItemSlot(out, r, worker.Items().Wearable(kWSlots[w]), false, -1, hov, mov);
            AppendTextShadowed(out, r.x + 54.0F, r.y + 10.0F, 1, kWNames[w],
                               ColorRgba{0.82F, 0.90F, 0.98F, 1.0F});
            const ItemStack ws = worker.Items().Wearable(kWSlots[w]);
            if (!ws.Empty()) {
                AppendTextShadowed(out, r.x + 54.0F, r.y + 24.0F, 1,
                                   GetItemInfo(ws.id).short_name,
                                   ColorRgba{0.62F, 0.96F, 0.68F, 1.0F});
            }
        }

        for (int i = 0; i < kPrimarySlotCount; ++i) {
            const SlotRef ref{SlotRef::Kind::kPrimary, i, -1, WearableSlot::kHead};
            const PrimarySlot& ps = worker.Items().Slot(i);
            const bool sel = (i == worker.Items().ActivePrimary() &&
                              worker.Items().ActiveSubSlot() < 0);
            const bool hov = (has_hovered_slot && hovered_slot == ref);
            const bool mov = (has_moving_slot_ && moving_slot_ == ref);
            const int b_used =
                (ps.item.id == ItemId::kBasket) ? CountBasketUsed(ps) : -1;
            DrawItemSlot(out, inv.InvPrimaryRect(i), ps.item, sel, i + 1, hov, mov, b_used);
        }

        AppendTextShadowed(out, inv.panel.x + 132.0F, inv.panel.y + 100.0F, 1,
                           "BASKET STORAGE", ColorRgba{0.76F, 0.86F, 0.98F, 1.0F});
        int row = 0;
        for (int i = 0; i < kPrimarySlotCount && row < 3; ++i) {
            const PrimarySlot& ps = worker.Items().Slot(i);
            if (ps.item.id != ItemId::kBasket) {
                continue;
            }
            char b_lbl[12];
            std::snprintf(b_lbl, sizeof(b_lbl), "B%d", i + 1);
            AppendTextShadowed(out, inv.panel.x + 134.0F,
                               inv.panel.y + 130.0F + static_cast<float>(row) * 52.0F,
                               1, b_lbl, ColorRgba{0.92F, 0.78F, 0.44F, 1.0F});
            for (int s = 0; s < kBasketSubSlotCount; ++s) {
                const SlotRef ref{SlotRef::Kind::kBasketSub, i, s, WearableSlot::kHead};
                const bool sel = (i == worker.Items().ActivePrimary() &&
                                  s == worker.Items().ActiveSubSlot());
                const bool hov = (has_hovered_slot && hovered_slot == ref);
                const bool mov = (has_moving_slot_ && moving_slot_ == ref);
                DrawItemSlot(out, inv.InvBasketSubRect(row, s), ps.basket_slots[s], sel,
                             -1, hov, mov);
            }
            ++row;
        }
        if (row == 0) {
            AppendTextShadowed(out, inv.panel.x + 134.0F, inv.panel.y + 124.0F, 1,
                               "NO BASKETS IN HOTBAR", ColorRgba{0.64F, 0.72F, 0.82F, 1.0F});
        }

        char inv_footer[80];
        if (has_moving_slot_) {
            const ItemStack ms = worker.Items().GetSlotStack(moving_slot_);
            std::snprintf(inv_footer, sizeof(inv_footer),
                          "MOVING %s - CLICK TARGET SLOT TO SWAP/STACK",
                          GetItemInfo(ms.id).name);
            AppendTextShadowed(out, inv.panel.x + 14.0F, inv.panel.y + inv.panel.h - 18.0F,
                               1, inv_footer, ColorRgba{0.98F, 0.86F, 0.28F, 1.0F});
        } else {
            AppendTextShadowed(out, inv.panel.x + 14.0F, inv.panel.y + inv.panel.h - 18.0F,
                               1, "LMB: PICK/SWAP/STACK   RMB: EQUIP OR EAT   ESC: CLOSE",
                               ColorRgba{0.78F, 0.88F, 0.98F, 1.0F});
        }
    }

    // 3e. Collapsible Controls & Quick Guide (H / ? button).
    if (help_open_) {
        const HelpLayout h = ComputeHelpLayout(win_width, win_height);
        AppendPanel(out, h.panel, ColorRgba{0.07F, 0.09F, 0.15F, 0.96F},
                    ColorRgba{0.46F, 0.68F, 0.92F, 1.0F});
        AppendTextShadowed(out, h.panel.x + 14.0F, h.panel.y + 12.0F, 1,
                           "CONTROLS & QUICK GUIDE", ColorRgba{0.98F, 0.92F, 0.60F, 1.0F});
        DrawCloseBtn(out, h.close_btn);

        constexpr std::array<const char*, 13> kHelpLines = {{
            "MOUSE ACTIONS:",
            " LMB TILE       MOVE, MINE, PLACE, HARVEST, OR ATTACK MOB",
            " LMB/RMB DRAG   PAN CAMERA AROUND WORLD",
            " RMB TILE       OPEN BENCH/TRADE, TAME/SHAVE MOB, SLEEP BED",
            " SCROLL WHEEL   ZOOM SMOOTHLY TO MAP VIEW",
            "INVENTORY & GEAR:",
            " I OR TAB       OPEN BAG TO SWAP SLOTS & WEAR GEAR",
            " 1-7 / Q        PICK HOTBAR SLOT / CYCLE BASKET SUB-SLOT",
            " [/]            CYCLE 148 PAINT COLORS (WITH PAINT BUCKET)",
            "SURVIVAL, MODES & PERSISTENCE:",
            " P STATS  E EAT  Z SLEEP  M MEDITATE  X CLEAR  G NEXT WORKER",
            " F FOLLOW  C RECENTER  T FAST-FORWARD  F2 CAMERA MODE",
            " F5 SAVE WORLD   F9 LOAD WORLD   ESC MENU / CLOSE PANEL",
        }};
        for (int i = 0; i < static_cast<int>(kHelpLines.size()); ++i) {
            const bool heading = (i == 0 || i == 5 || i == 9);
            AppendTextShadowed(out, h.panel.x + 16.0F,
                               h.panel.y + 38.0F + static_cast<float>(i) * 20.0F,
                               1, kHelpLines[static_cast<std::size_t>(i)],
                               heading ? ColorRgba{0.98F, 0.84F, 0.32F, 1.0F}
                                       : ColorRgba{0.88F, 0.94F, 1.0F, 1.0F});
        }
    }

    // 4. Bottom-left Quick-Action Shortcut Pills + 7-Slot Hotbar + Basket Drawer.
    auto draw_pill = [&](Rect r, const char* txt, bool active) {
        const bool hov = r.Contains(ctx.mouse_x, ctx.mouse_y);
        AppendPanel(out, r,
                    active ? ColorRgba{0.18F, 0.32F, 0.46F, 0.94F}
                           : (hov ? ColorRgba{0.15F, 0.22F, 0.32F, 0.94F}
                                  : ColorRgba{0.07F, 0.10F, 0.17F, 0.88F}),
                    active ? ColorRgba{0.98F, 0.84F, 0.24F, 1.0F}
                           : (hov ? ColorRgba{0.70F, 0.86F, 1.00F, 1.0F}
                                  : ColorRgba{0.34F, 0.44F, 0.58F, 1.0F}),
                    1.5F);
        AppendTextCentered(out, r, r.y + 8.0F, 1, txt,
                           ColorRgba{0.96F, 0.98F, 1.0F, 1.0F});
    };
    draw_pill(QuickBagBtnRect(win_height), "[I] BAG", inventory_open_);
    draw_pill(QuickProfileBtnRect(win_height), "[P] STATS", profile_open_);
    draw_pill(QuickHelpBtnRect(win_height), "[H] HELP", help_open_);
    draw_pill(QuickFollowBtnRect(win_height),
              ctx.follow_worker ? "[F] CAM:ON" : "[F] CAM:OFF", ctx.follow_worker);

    const int active_p = worker.Items().ActivePrimary();
    const int active_s = worker.Items().ActiveSubSlot();
    for (int i = 0; i < kPrimarySlotCount; ++i) {
        const SlotRef ref{SlotRef::Kind::kPrimary, i, -1, WearableSlot::kHead};
        const PrimarySlot& ps = worker.Items().Slot(i);
        const bool selected = (i == active_p && active_s < 0);
        const bool hov = (has_hovered_slot && hovered_slot == ref);
        const bool mov = (has_moving_slot_ && moving_slot_ == ref);
        const int b_used =
            (ps.item.id == ItemId::kBasket) ? CountBasketUsed(ps) : -1;
        DrawItemSlot(out, HotbarSlotRect(win_width, win_height, i), ps.item,
                     selected, i + 1, hov, mov, b_used);
    }

    const bool basket_open =
        (worker.Items().Slot(active_p).item.id == ItemId::kBasket);
    if (basket_open) {
        for (int s = 0; s < kBasketSubSlotCount; ++s) {
            const SlotRef ref{SlotRef::Kind::kBasketSub, active_p, s, WearableSlot::kHead};
            const bool hov = (has_hovered_slot && hovered_slot == ref);
            const bool mov = (has_moving_slot_ && moving_slot_ == ref);
            DrawItemSlot(out, BasketSubSlotRect(win_width, win_height, active_p, s),
                         worker.Items().Slot(active_p).basket_slots[static_cast<std::size_t>(s)],
                         active_s == s, -1, hov, mov);
        }
    }

    // Paint Color Selector bar when Paint Bucket is held.
    if (worker.Items().ActiveItemId() == ItemId::kPaintBucket) {
        const Rect pprev = PaintPrevBtnRect(win_width, win_height);
        const Rect pnext = PaintNextBtnRect(win_width, win_height);
        const Rect pbox{pprev.x + 26.0F, pprev.y, pnext.x - pprev.x - 28.0F, 24.0F};
        const std::uint8_t pid = worker.SelectedPaintColor();
        const PaintRgb pc = PaintColorRgb(pid);
        AppendPanel(out, pprev, {0.14F, 0.18F, 0.26F, 0.94F}, {0.44F, 0.56F, 0.74F, 1.0F}, 1.5F);
        AppendTextCentered(out, pprev, pprev.y + 8.0F, 1, "<", {1, 1, 1, 1});
        AppendPanel(out, pbox, {0.08F, 0.11F, 0.18F, 0.92F}, {0.44F, 0.56F, 0.74F, 1.0F}, 1.5F);
        AppendRect(out, Rect{pbox.x + 5.0F, pbox.y + 4.0F, 16.0F, 16.0F},
                   ColorRgba{pc.r, pc.g, pc.b, 1.0F});
        char pbuf[24];
        std::snprintf(pbuf, sizeof(pbuf), "#%d (%d)", static_cast<int>(pid),
                      worker.PaintBucketUses());
        AppendTextShadowed(out, pbox.x + 26.0F, pbox.y + 8.0F, 1, pbuf,
                           ColorRgba{0.98F, 0.98F, 1.0F, 1.0F});
        AppendPanel(out, pnext, {0.14F, 0.18F, 0.26F, 0.94F}, {0.44F, 0.56F, 0.74F, 1.0F}, 1.5F);
        AppendTextCentered(out, pnext, pnext.y + 8.0F, 1, ">", {1, 1, 1, 1});
    }

    // 5. Large, Crisp Contextual Hover Tooltip / Active Item Card above hotbar.
    const float base_label_y =
        basket_open ? BasketSubSlotRect(win_width, win_height, active_p, 0).y
                    : HotbarSlotRect(win_width, win_height, 0).y;
    std::string line1;
    std::string line2;
    if (has_hovered_slot) {
        const ItemStack hs = worker.Items().GetSlotStack(hovered_slot);
        if (hs.Empty()) {
            line1 = "EMPTY SLOT";
            line2 = inventory_open_ ? "LMB: PLACE HELD ITEM HERE"
                                    : "LMB: SELECT BARE HAND";
        } else {
            const ItemInfo& info = GetItemInfo(hs.id);
            char title_buf[64];
            if (hs.count > 1) {
                std::snprintf(title_buf, sizeof(title_buf), "%s  X%d", info.name, hs.count);
            } else {
                std::snprintf(title_buf, sizeof(title_buf), "%s", info.name);
            }
            line1 = title_buf;
            line2 = inventory_open_ ? "LMB: MOVE/SWAP  |  RMB: EQUIP OR EAT"
                                    : DescribeItemCategory(info, hs.id);
        }
    } else if (!ctx.hovered_entity_title.empty()) {
        line1 = ctx.hovered_entity_title;
        line2 = ctx.hovered_entity_hint;
    } else if (ctx.has_world_hover && !ctx.world_hover_title.empty()) {
        line1 = ctx.world_hover_title;
        line2 = ctx.world_hover_hint;
    } else {
        const ItemStack as = worker.Items().ActiveStack();
        const ItemInfo& active_info = GetItemInfo(as.id);
        char active_buf[64];
        if (!as.Empty() && as.count > 1) {
            std::snprintf(active_buf, sizeof(active_buf), "HELD: %s  X%d",
                          active_info.name, as.count);
        } else {
            std::snprintf(active_buf, sizeof(active_buf), "HELD: %s", active_info.name);
        }
        line1 = active_buf;
        line2 = basket_open ? "BASKET OPEN - CLICK SUB-SLOT OR PRESS Q TO CYCLE"
                            : DescribeItemCategory(active_info, as.id);
    }

    const int title_scale =
        (MeasureTextWidth(line1.c_str(), 2) <= win_width - 80) ? 2 : 1;
    const int title_w = MeasureTextWidth(line1.c_str(), title_scale);
    const int hint_w = MeasureTextWidth(line2.c_str(), 1);
    const float tip_w = std::clamp(
        static_cast<float>(std::max(title_w, hint_w)) + 28.0F,
        220.0F,
        static_cast<float>(win_width) - 24.0F);
    const float title_h = (title_scale == 2) ? 16.0F : 9.0F;
    const float tip_h =
        line2.empty() ? (title_h + 14.0F) : (title_h + 28.0F);
    const Rect tip_rect{
        SnapPx((static_cast<float>(win_width) - tip_w) * 0.5F),
        SnapPx(base_label_y - tip_h - 6.0F),
        SnapPx(tip_w),
        SnapPx(tip_h)};
    AppendPanel(out, tip_rect, ColorRgba{0.05F, 0.07F, 0.13F, 0.93F},
                ColorRgba{0.40F, 0.54F, 0.76F, 0.98F}, 1.5F);
    AppendTextCentered(out, tip_rect, tip_rect.y + 7.0F, title_scale,
                       line1.c_str(), ColorRgba{1.0F, 0.95F, 0.72F, 1.0F});
    if (!line2.empty()) {
        AppendTextCentered(out, tip_rect, tip_rect.y + title_h + 14.0F, 1,
                           line2.c_str(), ColorRgba{0.78F, 0.90F, 1.0F, 1.0F});
    }

    return out;
}

}  // namespace blockheads
