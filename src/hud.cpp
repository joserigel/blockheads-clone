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

// Minimal 5x7 uppercase/digit/symbol bitmap font for zero-dependency OpenGL HUD text.
constexpr std::array<Glyph5x7, 54> kFont = {{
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
}};

const std::array<std::uint8_t, 7>* FindGlyph(char raw) noexcept {
    const char ch = static_cast<char>(std::toupper(static_cast<unsigned char>(raw)));
    for (const Glyph5x7& g : kFont) {
        if (g.ch == ch) {
            return &g.rows;
        }
    }
    return nullptr;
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
                 Rect r,
                 ColorRgba bg,
                 ColorRgba border,
                 float bw = 2.0F) {
    AppendRect(out, r, bg);
    AppendRect(out, Rect{r.x, r.y, r.w, bw}, border);
    AppendRect(out, Rect{r.x, r.y + r.h - bw, r.w, bw}, border);
    AppendRect(out, Rect{r.x, r.y, bw, r.h}, border);
    AppendRect(out, Rect{r.x + r.w - bw, r.y, bw, r.h}, border);
}

void AppendText(std::vector<BlockVertex>& out,
                float x,
                float y,
                float scale,
                const char* text,
                ColorRgba color) {
    if (text == nullptr) {
        return;
    }
    float cursor_x = x;
    for (const char* p = text; *p != '\0'; ++p) {
        const auto* rows = FindGlyph(*p);
        if (rows != nullptr) {
            for (int ry = 0; ry < 7; ++ry) {
                const std::uint8_t bits = (*rows)[static_cast<std::size_t>(ry)];
                for (int rx = 0; rx < 5; ++rx) {
                    if ((bits & (1U << (4 - rx))) != 0U) {
                        AppendRect(
                            out,
                            Rect{cursor_x + static_cast<float>(rx) * scale,
                                 y + static_cast<float>(ry) * scale,
                                 scale,
                                 scale},
                            color);
                    }
                }
            }
        }
        cursor_x += 6.0F * scale;
    }
}

void AppendProgressBar(std::vector<BlockVertex>& out,
                       Rect r,
                       float value_0_to_100,
                       ColorRgba fill_color,
                       ColorRgba bg_color = ColorRgba{0.10F, 0.12F, 0.16F, 0.90F}) {
    AppendPanel(out, r, bg_color, ColorRgba{0.28F, 0.34F, 0.44F, 1.0F}, 1.0F);
    const float pct = std::clamp(value_0_to_100 / 100.0F, 0.0F, 1.0F);
    if (pct > 0.0F) {
        AppendRect(
            out,
            Rect{r.x + 1.0F, r.y + 1.0F, (r.w - 2.0F) * pct, r.h - 2.0F},
            fill_color);
    }
}

Rect PortraitRectFor(int index) noexcept {
    return Rect{12.0F, 12.0F + static_cast<float>(index) * 56.0F, 154.0F, 52.0F};
}

Rect PortraitRect() noexcept {
    return PortraitRectFor(0);
}

Rect HelpTopBtnRect(int win_w) noexcept {
    return Rect{static_cast<float>(win_w) - 242.0F, 12.0F, 26.0F, 26.0F};
}

Rect QuickBagBtnRect(int win_h) noexcept {
    return Rect{12.0F, static_cast<float>(win_h) - 58.0F, 82.0F, 22.0F};
}

Rect QuickProfileBtnRect(int win_h) noexcept {
    return Rect{100.0F, static_cast<float>(win_h) - 58.0F, 98.0F, 22.0F};
}

Rect QuickHelpBtnRect(int win_h) noexcept {
    return Rect{12.0F, static_cast<float>(win_h) - 32.0F, 82.0F, 22.0F};
}

Rect QuickFollowBtnRect(int win_h) noexcept {
    return Rect{100.0F, static_cast<float>(win_h) - 32.0F, 98.0F, 22.0F};
}

Rect HotbarSlotRect(int win_w, int win_h, int index) noexcept {
    constexpr float kSlot = 46.0F;
    constexpr float kGap = 6.0F;
    const float total_w = kPrimarySlotCount * kSlot + (kPrimarySlotCount - 1) * kGap;
    const float start_x = std::max(210.0F, (static_cast<float>(win_w) - total_w) * 0.5F);
    const float y = static_cast<float>(win_h) - kSlot - 12.0F;
    return Rect{start_x + static_cast<float>(index) * (kSlot + kGap),
                y,
                kSlot,
                kSlot};
}

Rect BasketSubSlotRect(int win_w, int win_h, int primary_idx, int sub_idx) noexcept {
    const Rect parent = HotbarSlotRect(win_w, win_h, primary_idx);
    constexpr float kSub = 38.0F;
    constexpr float kGap = 4.0F;
    const float total_w = kBasketSubSlotCount * kSub + (kBasketSubSlotCount - 1) * kGap;
    const float start_x =
        std::clamp(parent.x + (parent.w - total_w) * 0.5F,
                   10.0F,
                   std::max(10.0F, static_cast<float>(win_w) - total_w - 10.0F));
    return Rect{start_x + static_cast<float>(sub_idx) * (kSub + kGap),
                parent.y - kSub - 10.0F,
                kSub,
                kSub};
}

struct InventoryLayout {
    Rect panel{};
    Rect close_btn{};

    Rect EquipRect(int idx) const noexcept {
        return Rect{panel.x + 14.0F, panel.y + 42.0F + static_cast<float>(idx) * 52.0F, 44.0F, 44.0F};
    }

    Rect InvPrimaryRect(int idx) const noexcept {
        return Rect{panel.x + 128.0F + static_cast<float>(idx) * 44.0F, panel.y + 42.0F, 40.0F, 40.0F};
    }

    Rect InvBasketSubRect(int row, int sub) const noexcept {
        return Rect{panel.x + 168.0F + static_cast<float>(sub) * 42.0F,
                    panel.y + 102.0F + static_cast<float>(row) * 46.0F,
                    38.0F,
                    38.0F};
    }
};

InventoryLayout ComputeInventoryLayout(int win_w, int win_h) noexcept {
    InventoryLayout l;
    const float pw = 450.0F;
    const float ph = 296.0F;
    l.panel = Rect{(static_cast<float>(win_w) - pw) * 0.5F,
                   std::max(68.0F, (static_cast<float>(win_h) - ph) * 0.34F),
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
    const float pw = 480.0F;
    const float ph = 304.0F;
    h.panel = Rect{(static_cast<float>(win_w) - pw) * 0.5F,
                   std::max(68.0F, (static_cast<float>(win_h) - ph) * 0.34F),
                   pw,
                   ph};
    h.close_btn = Rect{h.panel.x + pw - 28.0F, h.panel.y + 8.0F, 20.0F, 20.0F};
    return h;
}

struct ProfileLayout {
    Rect panel{12.0F, 72.0F, 240.0F, 248.0F};
    Rect eat_btn{22.0F, 220.0F, 66.0F, 24.0F};
    Rect sleep_btn{96.0F, 220.0F, 68.0F, 24.0F};
    Rect med_btn{172.0F, 220.0F, 70.0F, 24.0F};
    Rect style_btn{22.0F, 252.0F, 102.0F, 24.0F};
    Rect wake_btn{132.0F, 252.0F, 110.0F, 24.0F};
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
        return Rect{panel.x + 18.0F + static_cast<float>(col) * 48.0F,
                    panel.y + 42.0F + static_cast<float>(row) * 48.0F,
                    42.0F,
                    42.0F};
    }
};

ContainerLayout ComputeContainerLayout(int win_w, int win_h) noexcept {
    ContainerLayout c;
    const float pw = 224.0F;
    const float ph = 258.0F;
    c.panel = Rect{(static_cast<float>(win_w) - pw) * 0.5F,
                   std::max(68.0F, (static_cast<float>(win_h) - ph) * 0.36F),
                   pw,
                   ph};
    c.close_btn = Rect{c.panel.x + pw - 28.0F, c.panel.y + 8.0F, 20.0F, 20.0F};
    return c;
}

Rect PortalRecruitBtnRect(int win_w, int win_h) noexcept {
    const float pw = 320.0F;
    const float ph = 290.0F;
    const float px = (static_cast<float>(win_w) - pw) * 0.5F;
    const float py = std::max(70.0F, (static_cast<float>(win_h) - ph) * 0.42F);
    return Rect{px + 14.0F, py + ph - 66.0F, pw - 28.0F, 22.0F};
}

Rect PaintPrevBtnRect(int win_w, int win_h) noexcept {
    return Rect{static_cast<float>(win_w) - 186.0F,
                static_cast<float>(win_h) - 58.0F, 24.0F, 24.0F};
}

Rect PaintNextBtnRect(int win_w, int win_h) noexcept {
    return Rect{static_cast<float>(win_w) - 36.0F,
                static_cast<float>(win_h) - 58.0F, 24.0F, 24.0F};
}

struct StationLayout {
    Rect panel{};
    Rect close_btn{};
    Rect minus_btn{};
    Rect plus_btn{};
    Rect craft_btn{};
};

StationLayout ComputeStationLayout(int win_w, int win_h) noexcept {
    StationLayout s;
    const float pw = 320.0F;
    const float ph = 290.0F;
    s.panel = Rect{(static_cast<float>(win_w) - pw) * 0.5F,
                   std::max(70.0F, (static_cast<float>(win_h) - ph) * 0.42F),
                   pw,
                   ph};
    s.close_btn = Rect{s.panel.x + pw - 28.0F, s.panel.y + 8.0F, 20.0F, 20.0F};
    s.minus_btn = Rect{s.panel.x + 14.0F, s.panel.y + ph - 36.0F, 28.0F, 24.0F};
    s.plus_btn = Rect{s.panel.x + 92.0F, s.panel.y + ph - 36.0F, 28.0F, 24.0F};
    s.craft_btn = Rect{s.panel.x + 132.0F, s.panel.y + ph - 36.0F, 174.0F, 24.0F};
    return s;
}

Rect StationRecipeRowRect(const StationLayout& s, int row) noexcept {
    return Rect{s.panel.x + 12.0F,
                s.panel.y + 38.0F + static_cast<float>(row) * 32.0F,
                s.panel.w - 24.0F,
                28.0F};
}

void DrawItemIcon(std::vector<BlockVertex>& out, Rect box, ItemId id) {
    const ItemInfo& info = GetItemInfo(id);
    const ColorRgba col{info.icon_r, info.icon_g, info.icon_b, 1.0F};
    const float cx = box.x + box.w * 0.5F;
    const float cy = box.y + box.h * 0.5F;

    if (id == ItemId::kBasket) {
        AppendRect(out, Rect{box.x + 4.0F, cy, box.w - 8.0F, box.h * 0.42F}, col);
        AppendRect(out, Rect{box.x + 6.0F, box.y + 3.0F, box.w - 12.0F, 3.0F},
                   ColorRgba{0.86F, 0.70F, 0.42F, 1.0F});
        return;
    }
    if (info.is_wearable) {
        if (info.wearable_slot == WearableSlot::kHead) {
            AppendRect(out, Rect{box.x + 4.0F, box.y + 4.0F, box.w - 8.0F, box.h * 0.55F}, col);
            AppendRect(out, Rect{box.x + 2.0F, cy + 2.0F, box.w - 4.0F, 4.0F}, col);
        } else if (info.wearable_slot == WearableSlot::kTorso) {
            AppendRect(out, Rect{box.x + 6.0F, box.y + 4.0F, box.w - 12.0F, box.h - 8.0F}, col);
            AppendRect(out, Rect{box.x + 2.0F, box.y + 4.0F, box.w - 4.0F, 6.0F}, col);
        } else if (info.wearable_slot == WearableSlot::kLegs) {
            AppendRect(out, Rect{box.x + 5.0F, box.y + 4.0F, box.w - 10.0F, 6.0F}, col);
            AppendRect(out, Rect{box.x + 5.0F, box.y + 9.0F, 6.0F, box.h - 13.0F}, col);
            AppendRect(out, Rect{box.x + box.w - 11.0F, box.y + 9.0F, 6.0F, box.h - 13.0F}, col);
        } else {
            AppendRect(out, Rect{box.x + 5.0F, box.y + 4.0F, 7.0F, box.h - 10.0F}, col);
            AppendRect(out, Rect{box.x + 5.0F, box.y + box.h - 9.0F, box.w - 8.0F, 5.0F}, col);
        }
        return;
    }
    if (info.is_food) {
        AppendRect(out, Rect{box.x + 5.0F, box.y + 6.0F, box.w - 10.0F, box.h - 10.0F}, col);
        AppendRect(out, Rect{cx - 1.0F, box.y + 2.0F, 4.0F, 4.0F},
                   ColorRgba{0.34F, 0.78F, 0.28F, 1.0F});
        return;
    }
    if (id == ItemId::kFlintPickaxe || id == ItemId::kStonePickaxe ||
        id == ItemId::kBronzePickaxe || id == ItemId::kFlintSpade ||
        id == ItemId::kStoneSpade || id == ItemId::kTinSpade ||
        id == ItemId::kFlintMachete || id == ItemId::kFlintAxe) {
        AppendRect(out, Rect{cx - 2.0F, box.y + 5.0F, 3.0F, box.h - 7.0F},
                   ColorRgba{0.62F, 0.42F, 0.22F, 1.0F});
        AppendRect(out, Rect{box.x + 3.0F, box.y + 3.0F, box.w - 6.0F, 6.0F}, col);
        return;
    }
    if (id == ItemId::kTorch || id == ItemId::kOilLantern || id == ItemId::kSteelLantern) {
        AppendRect(out, Rect{cx - 2.0F, box.y + 8.0F, 4.0F, box.h - 10.0F},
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
        moving ? ColorRgba{0.14F, 0.28F, 0.36F, 0.94F}
               : (hovered ? ColorRgba{0.16F, 0.22F, 0.32F, 0.94F}
                          : ColorRgba{0.10F, 0.13F, 0.20F, 0.88F});
    ColorRgba border = ColorRgba{0.34F, 0.42F, 0.56F, 1.0F};
    float bw = 1.5F;
    if (moving) {
        border = ColorRgba{0.32F, 0.90F, 1.00F, 1.0F};
        bw = 2.5F;
    } else if (selected) {
        border = ColorRgba{0.98F, 0.84F, 0.24F, 1.0F};
        bw = 2.5F;
    } else if (hovered) {
        border = ColorRgba{0.72F, 0.88F, 1.00F, 1.0F};
        bw = 2.0F;
    }
    AppendPanel(out, r, bg, border, bw);

    if (badge_number >= 1) {
        char num[2] = {static_cast<char>('0' + badge_number), '\0'};
        AppendText(out, r.x + 4.0F, r.y + 4.0F, 1.25F, num,
                   ColorRgba{0.62F, 0.70F, 0.84F, 0.9F});
    }

    if (!stack.Empty()) {
        const ItemInfo& info = GetItemInfo(stack.id);
        const Rect icon_box{r.x + 9.0F, r.y + 9.0F, r.w - 18.0F, r.h - 22.0F};
        DrawItemIcon(out, icon_box, stack.id);
        AppendText(out, r.x + 4.0F, r.y + r.h - 11.0F, 1.15F, info.short_name,
                   ColorRgba{0.96F, 0.98F, 1.0F, 1.0F});
        if (stack.id == ItemId::kBasket && basket_used >= 0) {
            char b_buf[8];
            std::snprintf(b_buf, sizeof(b_buf), "%d/4", basket_used);
            AppendText(out, r.x + r.w - 20.0F, r.y + 4.0F, 1.1F, b_buf,
                       ColorRgba{0.68F, 0.94F, 1.0F, 1.0F});
        } else if (stack.count > 1) {
            char count_buf[8];
            std::snprintf(count_buf, sizeof(count_buf), "%d", stack.count);
            AppendText(out, r.x + r.w - 16.0F, r.y + 4.0F, 1.3F, count_buf,
                       ColorRgba{1.0F, 0.94F, 0.60F, 1.0F});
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
        return "BARE HAND - CLICK STATION TO CRAFT";
    }
    if (id == ItemId::kBasket) {
        return "BASKET - HOLDS 4 STACKS";
    }
    if (info.is_wearable) {
        return "WEARABLE - RMB TO EQUIP";
    }
    if (info.is_food) {
        return "FOOD - RMB OR E TO EAT";
    }
    if (info.place_block != BlockType::kAir) {
        return "BLOCK - LMB EMPTY TILE TO PLACE";
    }
    if (info.place_midground != MidgroundType::kNone) {
        return "PLACEABLE - LMB NEAR FLOOR/WALL";
    }
    return "TOOL / MATERIAL";
}

}  // namespace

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

void Hud::OpenStation(int x, int y, MidgroundType type) noexcept {
    station_open_ = true;
    station_x_ = x;
    station_y_ = y;
    station_type_ = type;
    selected_recipe_index_ = 0;
    craft_quantity_ = 1;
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
}

void Hud::CloseContainer() noexcept {
    container_open_ = false;
}

bool Hud::IsContainerOpen() const noexcept {
    return container_open_;
}

bool Hud::CloseTopPanel() noexcept {
    if (has_moving_slot_) {
        has_moving_slot_ = false;
        return true;
    }
    if (help_open_) {
        help_open_ = false;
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

bool Hud::IsPointOverHud(float mouse_x,
                         float mouse_y,
                         int win_width,
                         int win_height,
                         const Worker& worker,
                         const WorkerManager* workers) const noexcept {
    const int worker_count = (workers != nullptr) ? workers->Count() : 1;
    for (int i = 0; i < worker_count; ++i) {
        if (PortraitRectFor(i).Contains(mouse_x, mouse_y)) {
            return true;
        }
    }
    if (HelpTopBtnRect(win_width).Contains(mouse_x, mouse_y) ||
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
    const Rect time_box{static_cast<float>(win_width) - 210.0F, 12.0F, 198.0F, 44.0F};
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
    if (profile_open_ && ComputeProfileLayout(worker_count).panel.Contains(mouse_x, mouse_y)) {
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
                      StorageManager* storage) {
    const int worker_count = (workers != nullptr) ? workers->Count() : 1;
    for (int i = 0; i < worker_count; ++i) {
        if (PortraitRectFor(i).Contains(mouse_x, mouse_y)) {
            if (workers != nullptr && i != workers->ActiveIndex()) {
                workers->SelectWorker(i);
            } else {
                ToggleProfile();
            }
            return true;
        }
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
                    worker.Items().SwapOrMergeSlots(moving_slot_, clicked_slot);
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
            worker.Items().SelectPrimary(i);
            return true;
        }
    }

    const int active_p = worker.Items().ActivePrimary();
    if (worker.Items().Slot(active_p).item.id == ItemId::kBasket) {
        for (int s = 0; s < kBasketSubSlotCount; ++s) {
            if (BasketSubSlotRect(win_width, win_height, active_p, s)
                    .Contains(mouse_x, mouse_y)) {
                worker.Items().SelectBasketSubSlot(active_p, s);
                return true;
            }
        }
    }

    if (worker.Items().ActiveItemId() == ItemId::kPaintBucket) {
        if (PaintPrevBtnRect(win_width, win_height).Contains(mouse_x, mouse_y)) {
            worker.CyclePaintColor(-1);
            return true;
        }
        if (PaintNextBtnRect(win_width, win_height).Contains(mouse_x, mouse_y)) {
            worker.CyclePaintColor(1);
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
        if (ci != nullptr) {
            for (int idx = 0; idx < kContainerSlotCount; ++idx) {
                if (cl.SlotRect(idx).Contains(mouse_x, mouse_y)) {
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
        const ProfileLayout p = ComputeProfileLayout(worker_count);
        if (p.eat_btn.Contains(mouse_x, mouse_y)) {
            worker.EatFirstAvailableFood();
            return true;
        }
        if (p.sleep_btn.Contains(mouse_x, mouse_y)) {
            worker.StartSleepOnFloor();
            return true;
        }
        if (p.med_btn.Contains(mouse_x, mouse_y)) {
            worker.StartMeditate();
            return true;
        }
        if (p.style_btn.Contains(mouse_x, mouse_y)) {
            worker.CycleAppearance();
            return true;
        }
        if (worker.IsRestingOrMeditating() &&
            p.wake_btn.Contains(mouse_x, mouse_y)) {
            worker.WakeUp();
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
        if (station_type_ == MidgroundType::kPortal && workers != nullptr &&
            PortalRecruitBtnRect(win_width, win_height).Contains(mouse_x, mouse_y)) {
            workers->RecruitAtPortal(world, SpawnLocation{station_x_, station_y_});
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

        const int level = world.GetStationLevel(station_x_, station_y_);
        const std::vector<Recipe> recipes =
            GetRecipesForStation(station_type_, level);
        const int visible_rows = std::min(5, static_cast<int>(recipes.size()));
        for (int r = 0; r < visible_rows; ++r) {
            if (StationRecipeRowRect(s, r).Contains(mouse_x, mouse_y)) {
                selected_recipe_index_ = r;
                return true;
            }
        }
        if (s.craft_btn.Contains(mouse_x, mouse_y) && !recipes.empty()) {
            const int idx = std::clamp(
                selected_recipe_index_, 0, static_cast<int>(recipes.size()) - 1);
            const Recipe& chosen = recipes[static_cast<std::size_t>(idx)];
            const int qty = chosen.is_upgrade ? 1 : craft_quantity_;
            if (worker.QueueCraft(world, station_x_, station_y_, chosen, qty)) {
                CloseStation();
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
                           StorageManager* storage) {
    if (has_moving_slot_) {
        has_moving_slot_ = false;
        return true;
    }
    SlotRef hovered{};
    if (FindHoveredSlot(mouse_x, mouse_y, win_width, win_height, inventory_open_, worker, hovered)) {
        if (container_open_ && world != nullptr && storage != nullptr &&
            hovered.kind != SlotRef::Kind::kWearable) {
            const ItemStack st = worker.Items().GetSlotStack(hovered);
            if (!st.Empty() && st.id != ItemId::kBasket) {
                if (ContainerInventory* ci =
                        storage->OpenContainer(*world, container_x_, container_y_)) {
                    if (ci->AddItem(st.id, st.count)) {
                        worker.Items().ConsumeFromSlot(hovered, st.count);
                        return true;
                    }
                }
            }
        }
        worker.QuickUseSlot(hovered);
        return true;
    }
    return IsPointOverHud(mouse_x, mouse_y, win_width, win_height, worker);
}

std::vector<BlockVertex> Hud::BuildVertices(int win_width,
                                            int win_height,
                                            const World& world,
                                            const Worker& worker,
                                            const WorldClock& clock,
                                            float time_scale,
                                            const HudContextState& ctx) const {
    std::vector<BlockVertex> out;
    out.reserve(2048);

    const SurvivalStats& stats = worker.Survival();

    // 1. Top-left Blockhead Portraits (1..5) + HP / Happiness / Energy / Air bars.
    const int worker_count = (ctx.workers != nullptr) ? ctx.workers->Count() : 1;
    const int active_idx = (ctx.workers != nullptr) ? ctx.workers->ActiveIndex() : 0;
    for (int i = 0; i < worker_count; ++i) {
        const Worker& pw = (ctx.workers != nullptr) ? ctx.workers->At(i) : worker;
        const SurvivalStats& pstats = pw.Survival();
        const WorkerAppearance& app = pw.Appearance();
        const Rect portrait = PortraitRectFor(i);
        const bool is_act = (i == active_idx);
        AppendPanel(out, portrait,
                    is_act ? ColorRgba{0.10F, 0.14F, 0.24F, 0.92F}
                           : ColorRgba{0.07F, 0.09F, 0.15F, 0.82F},
                    is_act ? ColorRgba{0.98F, 0.84F, 0.26F, 1.0F}
                           : ColorRgba{0.34F, 0.44F, 0.60F, 1.0F},
                    is_act ? 2.5F : 1.5F);
        AppendRect(out, Rect{portrait.x + 8.0F, portrait.y + 10.0F, 28.0F, 28.0F},
                   ColorRgba{app.skin[0], app.skin[1], app.skin[2], 1.0F});
        AppendRect(out, Rect{portrait.x + 8.0F, portrait.y + 7.0F, 28.0F, 7.0F},
                   ColorRgba{app.hair[0], app.hair[1], app.hair[2], 1.0F});
        AppendRect(out, Rect{portrait.x + 26.0F, portrait.y + 18.0F, 4.0F, 4.0F},
                   ColorRgba{0.10F, 0.10F, 0.12F, 1.0F});

        AppendText(out, portrait.x + 44.0F, portrait.y + 5.0F, 1.3F, app.name.c_str(),
                   is_act ? ColorRgba{0.98F, 0.96F, 0.80F, 1.0F}
                          : ColorRgba{0.82F, 0.86F, 0.94F, 1.0F});
        AppendProgressBar(out, Rect{portrait.x + 44.0F, portrait.y + 17.0F, 98.0F, 8.0F},
                          pstats.health, ColorRgba{0.88F, 0.22F, 0.20F, 1.0F});
        AppendProgressBar(out, Rect{portrait.x + 44.0F, portrait.y + 28.0F, 98.0F, 8.0F},
                          pstats.happiness, ColorRgba{0.24F, 0.82F, 0.34F, 1.0F});
        const ColorRgba pe_col =
            (pstats.golden_energy > 1.0F) ? ColorRgba{0.98F, 0.84F, 0.22F, 1.0F}
                                          : ColorRgba{0.26F, 0.76F, 0.96F, 1.0F};
        AppendProgressBar(out, Rect{portrait.x + 44.0F, portrait.y + 39.0F, 98.0F, 6.0F},
                          pstats.energy, pe_col);
    }

    const ColorRgba energy_col =
        (stats.golden_energy > 1.0F) ? ColorRgba{0.98F, 0.84F, 0.22F, 1.0F}
                                     : ColorRgba{0.26F, 0.76F, 0.96F, 1.0F};

    if (stats.air < 99.5F) {
        AppendText(out, 176.0F, 18.0F, 1.3F, "AIR", ColorRgba{0.62F, 0.90F, 1.0F, 1.0F});
        AppendProgressBar(out, Rect{176.0F, 29.0F, 86.0F, 8.0F}, stats.air,
                          ColorRgba{0.42F, 0.84F, 1.0F, 1.0F});
    }

    // Top-right Help button, Time & 20x Fast-Forward badge.
    const Rect help_btn = HelpTopBtnRect(win_width);
    const bool help_hov = help_btn.Contains(ctx.mouse_x, ctx.mouse_y);
    AppendPanel(out, help_btn,
                help_open_ ? ColorRgba{0.20F, 0.34F, 0.50F, 0.94F}
                           : (help_hov ? ColorRgba{0.16F, 0.24F, 0.36F, 0.92F}
                                       : ColorRgba{0.08F, 0.11F, 0.18F, 0.85F}),
                help_open_ ? ColorRgba{0.98F, 0.84F, 0.24F, 1.0F}
                           : ColorRgba{0.38F, 0.50F, 0.68F, 1.0F});
    AppendText(out, help_btn.x + 9.0F, help_btn.y + 7.0F, 1.6F, "?",
               ColorRgba{0.96F, 0.98F, 1.0F, 1.0F});

    const int total_min =
        static_cast<int>(clock.TimeOfDay() * 24.0F * 60.0F) % (24 * 60);
    char time_buf[36];
    std::snprintf(time_buf, sizeof(time_buf), "DAY %d %02d:%02d",
                  clock.DayNumber(), total_min / 60, total_min % 60);
    const Rect time_box{static_cast<float>(win_width) - 210.0F, 12.0F, 198.0F, 44.0F};
    AppendPanel(out, time_box, ColorRgba{0.08F, 0.11F, 0.18F, 0.85F},
                ColorRgba{0.34F, 0.44F, 0.60F, 1.0F});
    AppendText(out, time_box.x + 10.0F, time_box.y + 7.0F, 1.35F, time_buf,
               ColorRgba{0.94F, 0.96F, 1.0F, 1.0F});

    char cli_buf[48];
    std::snprintf(cli_buf, sizeof(cli_buf), "%s  %dC  %s",
                  SeasonName(clock.CurrentSeason()),
                  static_cast<int>(std::round(ctx.ambient_temp_c)),
                  WeatherName(ctx.weather));
    AppendText(out, time_box.x + 10.0F, time_box.y + 25.0F, 1.15F, cli_buf,
               ColorRgba{0.76F, 0.88F, 0.98F, 1.0F});
    if (time_scale > 1.5F) {
        char speed_buf[24];
        std::snprintf(speed_buf, sizeof(speed_buf), "%dX FAST", static_cast<int>(time_scale));
        const Rect badge{time_box.x, time_box.y + 50.0F, 108.0F, 22.0F};
        AppendPanel(out, badge, ColorRgba{0.20F, 0.16F, 0.06F, 0.90F},
                    ColorRgba{0.98F, 0.82F, 0.24F, 1.0F});
        AppendText(out, badge.x + 10.0F, badge.y + 6.0F, 1.4F, speed_buf,
                   ColorRgba{0.98F, 0.86F, 0.30F, 1.0F});
    }

    // 2. Profile Panel (5 core stats + Meditate/Sleep/Eat/Style buttons).
    if (profile_open_) {
        const ProfileLayout p = ComputeProfileLayout(worker_count);
        AppendPanel(out, p.panel, ColorRgba{0.08F, 0.10F, 0.16F, 0.94F},
                    ColorRgba{0.40F, 0.52F, 0.72F, 1.0F});
        AppendText(out, p.panel.x + 10.0F, p.panel.y + 10.0F, 1.45F,
                   StatusText(stats), ColorRgba{0.98F, 0.92F, 0.62F, 1.0F});

        auto draw_stat = [&](int row, const char* label, float val, ColorRgba col) {
            const float y = p.panel.y + 32.0F + static_cast<float>(row) * 20.0F;
            AppendText(out, p.panel.x + 10.0F, y + 2.0F, 1.25F, label,
                       ColorRgba{0.85F, 0.90F, 0.96F, 1.0F});
            AppendProgressBar(out, Rect{p.panel.x + 90.0F, y, 138.0F, 12.0F}, val, col);
        };
        draw_stat(0, "HEALTH", stats.health, ColorRgba{0.88F, 0.22F, 0.20F, 1.0F});
        draw_stat(1, "HAPPY", stats.happiness, ColorRgba{0.24F, 0.82F, 0.34F, 1.0F});
        draw_stat(2, "HUNGER", stats.hunger, ColorRgba{0.92F, 0.56F, 0.18F, 1.0F});
        draw_stat(3, "ENERGY", stats.energy, energy_col);
        draw_stat(4, "ENVIRON", stats.environment, ColorRgba{0.46F, 0.78F, 0.92F, 1.0F});

        char gear_line[48];
        std::snprintf(gear_line, sizeof(gear_line), "WARMTH: %d%%  TC: %d",
                      static_cast<int>(worker.Items().TotalWarmth() * 100.0F),
                      worker.Items().CountItem(ItemId::kTimeCrystal));
        AppendText(out, p.panel.x + 10.0F, p.panel.y + 134.0F, 1.25F, gear_line,
                   ColorRgba{0.76F, 0.84F, 0.96F, 1.0F});

        AppendPanel(out, p.eat_btn, ColorRgba{0.20F, 0.38F, 0.22F, 0.95F},
                    ColorRgba{0.46F, 0.84F, 0.48F, 1.0F});
        AppendText(out, p.eat_btn.x + 16.0F, p.eat_btn.y + 7.0F, 1.35F, "EAT",
                   ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});

        AppendPanel(out, p.sleep_btn, ColorRgba{0.18F, 0.26F, 0.44F, 0.95F},
                    ColorRgba{0.46F, 0.66F, 0.96F, 1.0F});
        AppendText(out, p.sleep_btn.x + 12.0F, p.sleep_btn.y + 7.0F, 1.35F, "SLEEP",
                   ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});

        AppendPanel(out, p.med_btn, ColorRgba{0.30F, 0.18F, 0.44F, 0.95F},
                    ColorRgba{0.72F, 0.50F, 0.96F, 1.0F});
        AppendText(out, p.med_btn.x + 6.0F, p.med_btn.y + 7.0F, 1.25F, "MEDITATE",
                   ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});

        AppendPanel(out, p.style_btn, ColorRgba{0.22F, 0.26F, 0.36F, 0.95F},
                    ColorRgba{0.56F, 0.70F, 0.90F, 1.0F});
        AppendText(out, p.style_btn.x + 16.0F, p.style_btn.y + 7.0F, 1.25F, "STYLE",
                   ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});

        if (worker.IsRestingOrMeditating()) {
            AppendPanel(out, p.wake_btn, ColorRgba{0.48F, 0.28F, 0.14F, 0.95F},
                        ColorRgba{0.96F, 0.72F, 0.32F, 1.0F});
            AppendText(out, p.wake_btn.x + 16.0F, p.wake_btn.y + 7.0F, 1.25F, "WAKE UP",
                       ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});
        }
    }

    // 3. Crafting Station Popup.
    if (station_open_) {
        const StationLayout s = ComputeStationLayout(win_width, win_height);
        const int level = world.GetStationLevel(station_x_, station_y_);
        const std::vector<Recipe> recipes =
            GetRecipesForStation(station_type_, level);

        AppendPanel(out, s.panel, ColorRgba{0.08F, 0.10F, 0.16F, 0.95F},
                    ColorRgba{0.46F, 0.60F, 0.82F, 1.0F});

        char header[48];
        std::snprintf(header, sizeof(header), "%s LV.%d",
                      MidgroundName(station_type_), level);
        AppendText(out, s.panel.x + 12.0F, s.panel.y + 12.0F, 1.5F, header,
                   ColorRgba{0.98F, 0.92F, 0.62F, 1.0F});

        AppendPanel(out, s.close_btn, ColorRgba{0.46F, 0.16F, 0.16F, 0.95F},
                    ColorRgba{0.92F, 0.38F, 0.38F, 1.0F});
        AppendText(out, s.close_btn.x + 6.0F, s.close_btn.y + 5.0F, 1.4F, "X",
                   ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});

        const int visible_rows = std::min(5, static_cast<int>(recipes.size()));
        const int clamped_sel =
            recipes.empty()
                ? 0
                : std::clamp(selected_recipe_index_, 0, static_cast<int>(recipes.size()) - 1);

        for (int r = 0; r < visible_rows; ++r) {
            const Recipe& rec = recipes[static_cast<std::size_t>(r)];
            const bool sel = (r == clamped_sel);
            const int qty = rec.is_upgrade ? 1 : craft_quantity_;
            const bool has_pwr =
                !rec.requires_power ||
                (ctx.power != nullptr &&
                 ctx.power->IsTilePowered(world, station_x_, station_y_));
            const bool craftable =
                has_pwr && CanCraftRecipe(worker.Items(), rec, qty);
            const Rect row_rect = StationRecipeRowRect(s, r);
            AppendPanel(out, row_rect,
                        sel ? ColorRgba{0.18F, 0.26F, 0.38F, 0.95F}
                            : ColorRgba{0.11F, 0.14F, 0.21F, 0.90F},
                        sel ? ColorRgba{0.98F, 0.84F, 0.26F, 1.0F}
                            : ColorRgba{0.28F, 0.34F, 0.46F, 1.0F},
                        sel ? 2.0F : 1.0F);

            const ColorRgba name_col =
                craftable ? ColorRgba{0.68F, 0.98F, 0.68F, 1.0F}
                          : ColorRgba{0.62F, 0.66F, 0.74F, 1.0F};
            AppendText(out, row_rect.x + 8.0F, row_rect.y + 5.0F, 1.20F, rec.name,
                       name_col);

            std::string req;
            if (rec.requires_power) {
                req += has_pwr ? "[PWR] " : "[NO PWR] ";
            }
            for (int i = 0; i < rec.ingredient_count; ++i) {
                const Ingredient& ing = rec.ingredients[static_cast<std::size_t>(i)];
                char buf[24];
                std::snprintf(buf, sizeof(buf), "%d%s ", ing.count * qty,
                              GetItemInfo(ing.id).short_name);
                req += buf;
            }
            AppendText(out, row_rect.x + 150.0F, row_rect.y + 7.0F, 1.10F,
                       req.c_str(), ColorRgba{0.82F, 0.86F, 0.94F, 1.0F});
        }

        if (station_type_ == MidgroundType::kPortal && ctx.workers != nullptr) {
            const Rect rbtn = PortalRecruitBtnRect(win_width, win_height);
            int tc_cost = 0;
            ItemId fruit = ItemId::kNone;
            char rec_buf[48];
            if (ctx.workers->RecruitCostForNext(tc_cost, fruit)) {
                const bool can_rec = ctx.workers->CanRecruitNext();
                std::snprintf(rec_buf, sizeof(rec_buf), "RECRUIT BLOCKHEAD (%dTC + %s)",
                              tc_cost, GetItemInfo(fruit).short_name);
                AppendPanel(out, rbtn,
                            can_rec ? ColorRgba{0.18F, 0.36F, 0.56F, 0.95F}
                                    : ColorRgba{0.18F, 0.20F, 0.24F, 0.90F},
                            can_rec ? ColorRgba{0.46F, 0.80F, 1.00F, 1.0F}
                                    : ColorRgba{0.34F, 0.38F, 0.44F, 1.0F});
                AppendText(out, rbtn.x + 14.0F, rbtn.y + 6.0F, 1.15F, rec_buf,
                           ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});
            } else {
                AppendPanel(out, rbtn, ColorRgba{0.18F, 0.20F, 0.24F, 0.90F},
                            ColorRgba{0.34F, 0.38F, 0.44F, 1.0F});
                AppendText(out, rbtn.x + 68.0F, rbtn.y + 6.0F, 1.15F, "MAX 5 BLOCKHEADS",
                           ColorRgba{0.86F, 0.88F, 0.94F, 1.0F});
            }
        }

        AppendPanel(out, s.minus_btn, ColorRgba{0.16F, 0.20F, 0.30F, 0.95F},
                    ColorRgba{0.44F, 0.56F, 0.74F, 1.0F});
        AppendText(out, s.minus_btn.x + 10.0F, s.minus_btn.y + 7.0F, 1.4F, "-",
                   ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});

        char qty_buf[16];
        std::snprintf(qty_buf, sizeof(qty_buf), "QTY:%d", craft_quantity_);
        AppendText(out, s.minus_btn.x + 34.0F, s.minus_btn.y + 7.0F, 1.25F,
                   qty_buf, ColorRgba{0.96F, 0.96F, 1.0F, 1.0F});

        AppendPanel(out, s.plus_btn, ColorRgba{0.16F, 0.20F, 0.30F, 0.95F},
                    ColorRgba{0.44F, 0.56F, 0.74F, 1.0F});
        AppendText(out, s.plus_btn.x + 10.0F, s.plus_btn.y + 7.0F, 1.4F, "+",
                   ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});

        const bool can_craft_sel =
            !recipes.empty() &&
            CanCraftRecipe(worker.Items(),
                           recipes[static_cast<std::size_t>(clamped_sel)],
                           recipes[static_cast<std::size_t>(clamped_sel)].is_upgrade
                               ? 1
                               : craft_quantity_);
        AppendPanel(out, s.craft_btn,
                    can_craft_sel ? ColorRgba{0.18F, 0.44F, 0.24F, 0.95F}
                                  : ColorRgba{0.18F, 0.20F, 0.24F, 0.90F},
                    can_craft_sel ? ColorRgba{0.46F, 0.92F, 0.54F, 1.0F}
                                  : ColorRgba{0.34F, 0.38F, 0.44F, 1.0F});
        AppendText(out, s.craft_btn.x + 56.0F, s.craft_btn.y + 7.0F, 1.45F,
                   "CRAFT", ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});
    }

    SlotRef hovered_slot{};
    const bool has_hovered_slot = FindHoveredSlot(
        ctx.mouse_x, ctx.mouse_y, win_width, win_height, inventory_open_, worker, hovered_slot);

    // 3a. 16-Slot Container Storage Modal.
    if (container_open_ && ctx.storage != nullptr) {
        const ContainerLayout cl = ComputeContainerLayout(win_width, win_height);
        AppendPanel(out, cl.panel, ColorRgba{0.08F, 0.10F, 0.16F, 0.95F},
                    ColorRgba{0.46F, 0.60F, 0.82F, 1.0F});
        AppendText(out, cl.panel.x + 14.0F, cl.panel.y + 12.0F, 1.35F,
                   MidgroundName(container_type_), ColorRgba{0.98F, 0.92F, 0.62F, 1.0F});
        AppendPanel(out, cl.close_btn, ColorRgba{0.46F, 0.16F, 0.16F, 0.95F},
                    ColorRgba{0.92F, 0.38F, 0.38F, 1.0F});
        AppendText(out, cl.close_btn.x + 6.0F, cl.close_btn.y + 5.0F, 1.4F, "X",
                   ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});
        const ContainerInventory* ci =
            ctx.storage->PeekContainer(world, container_x_, container_y_);
        for (int idx = 0; idx < kContainerSlotCount; ++idx) {
            const Rect r = cl.SlotRect(idx);
            const ItemStack st = (ci != nullptr) ? ci->Slot(idx) : ItemStack{};
            const bool hov = r.Contains(ctx.mouse_x, ctx.mouse_y);
            DrawItemSlot(out, r, st, false, -1, hov, false);
        }
        AppendText(out, cl.panel.x + 14.0F, cl.panel.y + cl.panel.h - 20.0F, 1.0F,
                   "LMB: TAKE/PUT   RMB HOTBAR: STORE",
                   ColorRgba{0.76F, 0.86F, 0.96F, 1.0F});
    }

    // 3b. Inventory, Baskets & Equipment Modal (I / Tab / BAG button).
    if (inventory_open_) {
        const InventoryLayout inv = ComputeInventoryLayout(win_width, win_height);
        AppendPanel(out, inv.panel, ColorRgba{0.07F, 0.09F, 0.15F, 0.95F},
                    ColorRgba{0.44F, 0.60F, 0.84F, 1.0F});
        AppendText(out, inv.panel.x + 14.0F, inv.panel.y + 12.0F, 1.45F,
                   "INVENTORY & EQUIPMENT", ColorRgba{0.98F, 0.92F, 0.62F, 1.0F});

        AppendPanel(out, inv.close_btn, ColorRgba{0.46F, 0.16F, 0.16F, 0.95F},
                    ColorRgba{0.92F, 0.38F, 0.38F, 1.0F});
        AppendText(out, inv.close_btn.x + 6.0F, inv.close_btn.y + 5.0F, 1.4F, "X",
                   ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});

        AppendText(out, inv.panel.x + 14.0F, inv.panel.y + 28.0F, 1.1F,
                   "GEAR", ColorRgba{0.72F, 0.82F, 0.96F, 1.0F});
        AppendText(out, inv.panel.x + 128.0F, inv.panel.y + 28.0F, 1.1F,
                   "HOTBAR SLOTS (1-7)", ColorRgba{0.72F, 0.82F, 0.96F, 1.0F});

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
            AppendText(out, r.x + 50.0F, r.y + 8.0F, 1.1F, kWNames[w],
                       ColorRgba{0.78F, 0.86F, 0.96F, 1.0F});
            const ItemStack ws = worker.Items().Wearable(kWSlots[w]);
            if (!ws.Empty()) {
                AppendText(out, r.x + 50.0F, r.y + 22.0F, 1.0F,
                           GetItemInfo(ws.id).short_name,
                           ColorRgba{0.62F, 0.94F, 0.68F, 1.0F});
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

        AppendText(out, inv.panel.x + 128.0F, inv.panel.y + 88.0F, 1.1F,
                   "BASKET STORAGE", ColorRgba{0.72F, 0.82F, 0.96F, 1.0F});
        int row = 0;
        for (int i = 0; i < kPrimarySlotCount && row < 3; ++i) {
            const PrimarySlot& ps = worker.Items().Slot(i);
            if (ps.item.id != ItemId::kBasket) {
                continue;
            }
            char b_lbl[12];
            std::snprintf(b_lbl, sizeof(b_lbl), "B%d", i + 1);
            AppendText(out, inv.panel.x + 132.0F,
                       inv.panel.y + 114.0F + static_cast<float>(row) * 46.0F,
                       1.2F, b_lbl, ColorRgba{0.86F, 0.72F, 0.42F, 1.0F});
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
            AppendText(out, inv.panel.x + 132.0F, inv.panel.y + 114.0F, 1.15F,
                       "NO BASKETS IN HOTBAR", ColorRgba{0.62F, 0.68F, 0.78F, 1.0F});
        }

        char inv_footer[72];
        if (has_moving_slot_) {
            const ItemStack ms = worker.Items().GetSlotStack(moving_slot_);
            std::snprintf(inv_footer, sizeof(inv_footer),
                          "MOVING %s - CLICK TARGET SLOT TO SWAP/STACK",
                          GetItemInfo(ms.id).name);
            AppendText(out, inv.panel.x + 14.0F, inv.panel.y + inv.panel.h - 22.0F,
                       1.1F, inv_footer, ColorRgba{0.98F, 0.86F, 0.28F, 1.0F});
        } else {
            AppendText(out, inv.panel.x + 14.0F, inv.panel.y + inv.panel.h - 22.0F,
                       1.05F, "LMB: PICK/SWAP/STACK   RMB: EQUIP OR EAT   ESC: CLOSE",
                       ColorRgba{0.76F, 0.86F, 0.96F, 1.0F});
        }
    }

    // 3c. Collapsible Controls & Quick Guide (H / F1 / ? button).
    if (help_open_) {
        const HelpLayout h = ComputeHelpLayout(win_width, win_height);
        AppendPanel(out, h.panel, ColorRgba{0.07F, 0.09F, 0.15F, 0.96F},
                    ColorRgba{0.46F, 0.68F, 0.92F, 1.0F});
        AppendText(out, h.panel.x + 14.0F, h.panel.y + 12.0F, 1.45F,
                   "CONTROLS & QUICK GUIDE", ColorRgba{0.98F, 0.92F, 0.62F, 1.0F});
        AppendPanel(out, h.close_btn, ColorRgba{0.46F, 0.16F, 0.16F, 0.95F},
                    ColorRgba{0.92F, 0.38F, 0.38F, 1.0F});
        AppendText(out, h.close_btn.x + 6.0F, h.close_btn.y + 5.0F, 1.4F, "X",
                   ColorRgba{1.0F, 1.0F, 1.0F, 1.0F});

        constexpr std::array<const char*, 12> kHelpLines = {{
            "MOUSE ACTIONS:",
            " LMB TILE       MOVE, MINE, PLACE, OR TOGGLE QUEUE",
            " LMB/RMB DRAG   PAN CAMERA AROUND WORLD",
            " RMB TILE       OPEN STATION, SLEEP BED, OR CANCEL",
            " SCROLL WHEEL   ZOOM SMOOTHLY TO MAP VIEW",
            "INVENTORY & GEAR:",
            " I OR TAB       OPEN BAG TO SWAP SLOTS & WEAR GEAR",
            " 1-7 / Q        PICK HOTBAR SLOT / CYCLE BASKET SUB",
            " RMB SLOT       QUICK-EQUIP GEAR OR EAT FOOD",
            "SURVIVAL & CAMERA:",
            " P STATS  E EAT  Z SLEEP  M MEDITATE  X CLEAR QUEUE",
            " F FOLLOW  C RECENTER  T FAST-FORWARD  ESC CLOSE/EXIT",
        }};
        for (int i = 0; i < static_cast<int>(kHelpLines.size()); ++i) {
            const bool heading = (i == 0 || i == 5 || i == 9);
            AppendText(out, h.panel.x + 16.0F,
                       h.panel.y + 42.0F + static_cast<float>(i) * 20.0F,
                       1.12F, kHelpLines[static_cast<std::size_t>(i)],
                       heading ? ColorRgba{0.98F, 0.84F, 0.32F, 1.0F}
                               : ColorRgba{0.86F, 0.92F, 0.98F, 1.0F});
        }
    }

    // 4. Bottom-left Quick-Action Shortcut Pills + 7-Slot Hotbar + Basket Drawer.
    auto draw_pill = [&](Rect r, const char* txt, bool active) {
        const bool hov = r.Contains(ctx.mouse_x, ctx.mouse_y);
        AppendPanel(out, r,
                    active ? ColorRgba{0.18F, 0.32F, 0.46F, 0.92F}
                           : (hov ? ColorRgba{0.15F, 0.22F, 0.32F, 0.92F}
                                  : ColorRgba{0.08F, 0.11F, 0.18F, 0.84F}),
                    active ? ColorRgba{0.98F, 0.84F, 0.24F, 1.0F}
                           : (hov ? ColorRgba{0.70F, 0.86F, 1.00F, 1.0F}
                                  : ColorRgba{0.32F, 0.42F, 0.56F, 1.0F}),
                    1.5F);
        AppendText(out, r.x + 8.0F, r.y + 6.0F, 1.15F, txt,
                   ColorRgba{0.94F, 0.97F, 1.0F, 1.0F});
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
        AppendPanel(out, pprev, ColorRgba{0.14F, 0.18F, 0.26F, 0.92F},
                    ColorRgba{0.44F, 0.56F, 0.74F, 1.0F}, 1.5F);
        AppendText(out, pprev.x + 8.0F, pprev.y + 7.0F, 1.3F, "<", ColorRgba{1, 1, 1, 1});
        AppendPanel(out, pbox, ColorRgba{0.08F, 0.11F, 0.18F, 0.90F},
                    ColorRgba{0.44F, 0.56F, 0.74F, 1.0F}, 1.5F);
        AppendRect(out, Rect{pbox.x + 5.0F, pbox.y + 4.0F, 16.0F, 16.0F},
                   ColorRgba{pc.r, pc.g, pc.b, 1.0F});
        char pbuf[24];
        std::snprintf(pbuf, sizeof(pbuf), "#%d (%d)", static_cast<int>(pid),
                      worker.PaintBucketUses());
        AppendText(out, pbox.x + 25.0F, pbox.y + 7.0F, 1.1F, pbuf,
                   ColorRgba{0.96F, 0.98F, 1.0F, 1.0F});
        AppendPanel(out, pnext, ColorRgba{0.14F, 0.18F, 0.26F, 0.92F},
                    ColorRgba{0.44F, 0.56F, 0.74F, 1.0F}, 1.5F);
        AppendText(out, pnext.x + 8.0F, pnext.y + 7.0F, 1.3F, ">", ColorRgba{1, 1, 1, 1});
    }

    // Contextual Hover Tooltip or Active Held Item Strip above hotbar.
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
                std::snprintf(title_buf, sizeof(title_buf), "%s (X%d)", info.name, hs.count);
            } else {
                std::snprintf(title_buf, sizeof(title_buf), "%s", info.name);
            }
            line1 = title_buf;
            line2 = inventory_open_ ? "LMB: MOVE/SWAP  |  RMB: EQUIP/EAT"
                                    : DescribeItemCategory(info, hs.id);
        }
    } else if (ctx.has_world_hover && !ctx.world_hover_title.empty()) {
        line1 = ctx.world_hover_title;
        line2 = ctx.world_hover_hint;
    } else {
        const ItemStack as = worker.Items().ActiveStack();
        const ItemInfo& active_info = GetItemInfo(as.id);
        char active_buf[64];
        if (!as.Empty() && as.count > 1) {
            std::snprintf(active_buf, sizeof(active_buf), "HELD: %s (X%d)",
                          active_info.name, as.count);
        } else {
            std::snprintf(active_buf, sizeof(active_buf), "HELD: %s", active_info.name);
        }
        line1 = active_buf;
        if (basket_open) {
            line2 = "BASKET OPEN - CLICK SUB-SLOT OR PRESS Q";
        }
    }

    const float tip_w = std::clamp(
        static_cast<float>(std::max(line1.size(), line2.size())) * 6.9F + 20.0F,
        170.0F,
        static_cast<float>(win_width) - 40.0F);
    const float tip_h = line2.empty() ? 22.0F : 38.0F;
    const Rect tip_rect{(static_cast<float>(win_width) - tip_w) * 0.5F,
                        base_label_y - tip_h - 6.0F, tip_w, tip_h};
    AppendPanel(out, tip_rect, ColorRgba{0.06F, 0.08F, 0.14F, 0.88F},
                ColorRgba{0.34F, 0.46F, 0.64F, 0.95F}, 1.5F);
    AppendText(out, tip_rect.x + 10.0F, tip_rect.y + 6.0F, 1.15F, line1.c_str(),
               ColorRgba{0.98F, 0.96F, 0.84F, 1.0F});
    if (!line2.empty()) {
        AppendText(out, tip_rect.x + 10.0F, tip_rect.y + 21.0F, 1.05F, line2.c_str(),
                   ColorRgba{0.72F, 0.86F, 0.98F, 1.0F});
    }

    return out;
}

}  // namespace blockheads
