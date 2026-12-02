#include "hud.hpp"

#include "paint.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace blockheads {

namespace {

// ---------------------------------------------------------------------------
// Theme Palette & Reusable SDF Styles (Rounded Squares, No Pills/Circles)
// ---------------------------------------------------------------------------

constexpr UiColor kTextPrimary{0.96F, 0.97F, 0.99F, 1.0F};
constexpr UiColor kTextSecondary{0.72F, 0.80F, 0.92F, 1.0F};
constexpr UiColor kTextMuted{0.52F, 0.60F, 0.72F, 1.0F};
constexpr UiColor kTextGold{0.98F, 0.86F, 0.42F, 1.0F};
constexpr UiColor kTextEmerald{0.46F, 0.90F, 0.56F, 1.0F};
constexpr UiColor kTextCoral{0.96F, 0.52F, 0.50F, 1.0F};
constexpr UiColor kAccentGold{0.96F, 0.80F, 0.28F, 1.0F};
constexpr UiColor kAccentSky{0.44F, 0.74F, 0.98F, 1.0F};
constexpr UiColor kAccentCyan{0.34F, 0.90F, 0.96F, 1.0F};
constexpr UiColor kDividerColor{1.0F, 1.0F, 1.0F, 0.08F};

UiRectStyle MakeCardStyle(float radius = 9.0F, bool highlighted = false) noexcept {
    UiRectStyle s;
    s.top_color = UiColor{0.10F, 0.14F, 0.21F, 0.92F};
    s.bottom_color = UiColor{0.06F, 0.09F, 0.15F, 0.95F};
    s.border_color = highlighted
                         ? kAccentGold.WithAlpha(0.95F)
                         : UiColor{0.38F, 0.48F, 0.66F, 0.48F};
    s.radius = radius;
    s.border_width = highlighted ? 1.8F : 1.0F;
    s.top_highlight = 0.06F;
    return s;
}

UiRectStyle MakeModalStyle() noexcept {
    UiRectStyle s;
    s.top_color = UiColor{0.09F, 0.13F, 0.20F, 0.97F};
    s.bottom_color = UiColor{0.05F, 0.08F, 0.13F, 0.98F};
    s.border_color = UiColor{0.44F, 0.58F, 0.80F, 0.58F};
    s.radius = 10.0F;
    s.border_width = 1.25F;
    s.top_highlight = 0.07F;
    return s;
}

UiRectStyle MakeButtonStyle(bool hovered = false,
                            bool active = false,
                            bool danger = false,
                            bool disabled = false,
                            float radius = 7.0F) noexcept {
    UiRectStyle s;
    s.radius = radius;
    s.border_width = 1.0F;
    s.top_highlight = disabled ? 0.0F : 0.06F;

    if (disabled) {
        s.top_color = UiColor{0.11F, 0.13F, 0.18F, 0.85F};
        s.bottom_color = UiColor{0.08F, 0.10F, 0.14F, 0.88F};
        s.border_color = UiColor{0.26F, 0.30F, 0.38F, 0.45F};
        return s;
    }
    if (danger) {
        s.top_color = hovered ? UiColor{0.46F, 0.18F, 0.20F, 0.96F}
                              : UiColor{0.34F, 0.13F, 0.16F, 0.94F};
        s.bottom_color = hovered ? UiColor{0.32F, 0.11F, 0.13F, 0.96F}
                                 : UiColor{0.24F, 0.09F, 0.11F, 0.94F};
        s.border_color = UiColor{0.92F, 0.42F, 0.42F, hovered ? 0.95F : 0.72F};
        return s;
    }
    if (active) {
        s.top_color = hovered ? UiColor{0.20F, 0.38F, 0.56F, 0.96F}
                              : UiColor{0.15F, 0.30F, 0.46F, 0.95F};
        s.bottom_color = hovered ? UiColor{0.14F, 0.28F, 0.44F, 0.96F}
                                 : UiColor{0.10F, 0.22F, 0.36F, 0.95F};
        s.border_color = kAccentSky.WithAlpha(0.95F);
        s.border_width = 1.5F;
        return s;
    }
    s.top_color = hovered ? UiColor{0.18F, 0.25F, 0.38F, 0.96F}
                          : UiColor{0.13F, 0.18F, 0.28F, 0.94F};
    s.bottom_color = hovered ? UiColor{0.12F, 0.18F, 0.28F, 0.96F}
                             : UiColor{0.09F, 0.13F, 0.21F, 0.94F};
    s.border_color = hovered ? UiColor{0.58F, 0.74F, 0.96F, 0.85F}
                             : UiColor{0.38F, 0.48F, 0.66F, 0.52F};
    return s;
}

UiRectStyle MakeGreenButtonStyle(bool hovered, bool enabled) noexcept {
    if (!enabled) {
        return MakeButtonStyle(false, false, false, true, 7.0F);
    }
    UiRectStyle s;
    s.top_color = hovered ? UiColor{0.20F, 0.54F, 0.32F, 0.96F}
                          : UiColor{0.16F, 0.44F, 0.26F, 0.95F};
    s.bottom_color = hovered ? UiColor{0.13F, 0.38F, 0.22F, 0.96F}
                             : UiColor{0.10F, 0.30F, 0.18F, 0.95F};
    s.border_color = UiColor{0.46F, 0.88F, 0.56F, hovered ? 0.95F : 0.75F};
    s.radius = 7.0F;
    s.border_width = 1.25F;
    s.top_highlight = 0.08F;
    return s;
}

float SnapPx(float v) noexcept {
    return std::floor(v + 0.5F);
}

std::string FormatTitleCase(std::string_view raw) {
    for (const char ch : raw) {
        if (std::islower(static_cast<unsigned char>(ch)) != 0) {
            return std::string(raw);
        }
    }
    std::string out;
    out.reserve(raw.size());
    bool cap_next = true;
    for (const char ch : raw) {
        const unsigned char uch = static_cast<unsigned char>(ch);
        if (std::isalpha(uch) != 0) {
            out.push_back(cap_next
                              ? static_cast<char>(std::toupper(uch))
                              : static_cast<char>(std::tolower(uch)));
            cap_next = false;
        } else {
            out.push_back(ch);
            cap_next = (ch == ' ' || ch == '-' || ch == '_' || ch == '/' ||
                        ch == '(' || ch == '.');
        }
    }
    return out;
}

std::string FormatCoinsCompact(std::int64_t total_copper) {
    int copper = 0;
    int gold = 0;
    int platinum = 0;
    SplitCopperToCoins(total_copper, copper, gold, platinum);
    char buf[48];
    if (platinum > 0) {
        std::snprintf(buf, sizeof(buf), "%dp %dg %dc", platinum, gold, copper);
    } else if (gold > 0) {
        std::snprintf(buf, sizeof(buf), "%dg %dc", gold, copper);
    } else {
        std::snprintf(buf, sizeof(buf), "%dc", copper);
    }
    return buf;
}

const char* WeatherDisplayName(WeatherType weather) noexcept {
    switch (weather) {
        case WeatherType::kClear:
            return "Clear";
        case WeatherType::kOvercast:
            return "Cloudy";
        case WeatherType::kRain:
            return "Rain";
        case WeatherType::kSnow:
            return "Snow";
    }
    return "Clear";
}

void DrawSegmentedLine(UiDrawList& out,
                       const UiFontAtlas& font,
                       FontStyle style,
                       float x,
                       float y,
                       UiColor text_col,
                       UiColor sep_col,
                       std::string_view s0,
                       std::string_view s1 = {},
                       std::string_view s2 = {}) {
    const float line_h = font.LineHeight(style);
    float pen = x;
    out.AddText(font, style, pen, y, s0, text_col);
    pen += font.MeasureText(style, s0);
    if (!s1.empty()) {
        out.AddFlatRect(UiRect{pen + 5.0F, y + line_h * 0.5F - 1.5F, 3.0F, 3.0F},
                        sep_col, 1.0F);
        pen += 13.0F;
        out.AddText(font, style, pen, y, s1, text_col);
        pen += font.MeasureText(style, s1);
    }
    if (!s2.empty()) {
        out.AddFlatRect(UiRect{pen + 5.0F, y + line_h * 0.5F - 1.5F, 3.0F, 3.0F},
                        sep_col, 1.0F);
        pen += 13.0F;
        out.AddText(font, style, pen, y, s2, text_col);
    }
}

void DrawWeatherIcon(UiDrawList& out, const UiRect& box, WeatherType weather) {
    out.AddFlatRect(box, UiColor{0.05F, 0.08F, 0.14F, 0.92F}, 6.0F,
                    UiColor{0.34F, 0.44F, 0.62F, 0.45F}, 1.0F);
    const float cx = box.x + box.w * 0.5F;
    const float cy = box.y + box.h * 0.5F;
    if (weather == WeatherType::kClear) {
        out.AddFlatRect(UiRect{cx - 5.5F, cy - 5.5F, 11.0F, 11.0F},
                        UiColor{0.98F, 0.80F, 0.24F, 1.0F}, 3.5F,
                        UiColor{1.0F, 0.92F, 0.58F, 0.85F}, 1.0F);
        return;
    }
    const UiColor cloud_col = (weather == WeatherType::kOvercast)
                                  ? UiColor{0.78F, 0.84F, 0.94F, 1.0F}
                                  : UiColor{0.66F, 0.74F, 0.88F, 1.0F};
    const float cloud_y = (weather == WeatherType::kOvercast) ? (cy - 2.0F) : (cy - 5.5F);
    out.AddFlatRect(UiRect{cx - 4.5F, cloud_y - 3.5F, 9.0F, 5.5F}, cloud_col, 2.5F);
    out.AddFlatRect(UiRect{cx - 7.5F, cloud_y, 15.0F, 6.5F}, cloud_col, 2.5F);

    if (weather == WeatherType::kRain) {
        for (int i = -1; i <= 1; ++i) {
            out.AddFlatRect(
                UiRect{cx - 1.0F + static_cast<float>(i) * 4.5F, cy + 3.0F, 2.0F, 5.0F},
                UiColor{0.42F, 0.78F, 0.98F, 1.0F}, 1.0F);
        }
    } else if (weather == WeatherType::kSnow) {
        for (int i = -1; i <= 1; ++i) {
            out.AddFlatRect(
                UiRect{cx - 1.5F + static_cast<float>(i) * 4.5F, cy + 3.5F, 3.0F, 3.0F},
                UiColor{0.90F, 0.96F, 1.0F, 1.0F}, 1.0F);
        }
    }
}

void DrawKeycapBadgeRight(UiDrawList& out,
                          const UiFontAtlas& font,
                          const UiRect& btn,
                          std::string_view key_label) {
    const float kw = std::max(28.0F, font.MeasureText(FontStyle::kSmall, key_label) + 12.0F);
    const UiRect cap{btn.x + btn.w - kw - 10.0F, btn.y + (btn.h - 20.0F) * 0.5F, kw, 20.0F};
    out.AddFlatRect(cap, UiColor{0.07F, 0.10F, 0.16F, 0.92F}, 4.5F,
                    UiColor{0.44F, 0.56F, 0.76F, 0.55F}, 1.0F);
    out.AddTextCentered(font, FontStyle::kSmall, cap, key_label, kTextSecondary);
}

// ---------------------------------------------------------------------------
// Unified Layout Geometry (Shared Across Render & Input)
// ---------------------------------------------------------------------------

UiRect PortraitRectFor(int index) noexcept {
    return UiRect{12.0F, 12.0F + static_cast<float>(index) * 64.0F, 184.0F, 56.0F};
}

UiRect FollowCardRect(int worker_count) noexcept {
    return UiRect{12.0F,
                  12.0F + static_cast<float>(std::max(1, worker_count)) * 64.0F + 2.0F,
                  158.0F,
                  26.0F};
}

UiRect MenuTopBtnRect(int win_w) noexcept {
    return UiRect{static_cast<float>(win_w) - 52.0F, 12.0F, 40.0F, 44.0F};
}

UiRect HelpTopBtnRect(int win_w) noexcept {
    return UiRect{static_cast<float>(win_w) - 98.0F, 12.0F, 40.0F, 44.0F};
}

UiRect TimeCardRect(int win_w) noexcept {
    return UiRect{static_cast<float>(win_w) - 310.0F, 12.0F, 204.0F, 44.0F};
}

UiRect CoinsCardRect(int win_w) noexcept {
    return UiRect{static_cast<float>(win_w) - 144.0F, 62.0F, 132.0F, 26.0F};
}

float DockStartX(int win_w) noexcept {
    // 54px Bag button + 12px gap + 7 slots (54px) with 7px gaps = 486px total.
    return SnapPx((static_cast<float>(win_w) - 486.0F) * 0.5F);
}

UiRect BagDockBtnRect(int win_w, int win_h) noexcept {
    return UiRect{DockStartX(win_w), static_cast<float>(win_h) - 66.0F, 54.0F, 54.0F};
}

UiRect HotbarSlotRect(int win_w, int win_h, int index) noexcept {
    const float sx = DockStartX(win_w) + 66.0F;
    const float y = static_cast<float>(win_h) - 66.0F;
    return UiRect{sx + static_cast<float>(index) * 61.0F, y, 54.0F, 54.0F};
}

UiRect BasketSubSlotRect(int win_w, int win_h, int primary_idx, int sub_idx) noexcept {
    const UiRect parent = HotbarSlotRect(win_w, win_h, primary_idx);
    constexpr float kSub = 46.0F;
    constexpr float kGap = 6.0F;
    const float total_w = kBasketSubSlotCount * kSub + (kBasketSubSlotCount - 1) * kGap;
    const float start_x = SnapPx(std::clamp(
        parent.x + (parent.w - total_w) * 0.5F,
        12.0F,
        std::max(12.0F, static_cast<float>(win_w) - total_w - 12.0F)));
    return UiRect{start_x + static_cast<float>(sub_idx) * (kSub + kGap),
                  parent.y - kSub - 8.0F,
                  kSub,
                  kSub};
}

UiRect PaintPrevBtnRect(int win_w, int win_h) noexcept {
    return UiRect{static_cast<float>(win_w) - 144.0F,
                  static_cast<float>(win_h) - 52.0F,
                  26.0F,
                  28.0F};
}

UiRect PaintNextBtnRect(int win_w, int win_h) noexcept {
    return UiRect{static_cast<float>(win_w) - 38.0F,
                  static_cast<float>(win_h) - 52.0F,
                  26.0F,
                  28.0F};
}

UiRect PaintBarRect(int win_w, int win_h) noexcept {
    return UiRect{static_cast<float>(win_w) - 144.0F,
                  static_cast<float>(win_h) - 52.0F,
                  132.0F,
                  28.0F};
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

int CountActiveBaskets(const Worker& worker) noexcept {
    int count = 0;
    for (int i = 0; i < kPrimarySlotCount && count < 3; ++i) {
        if (worker.Items().Slot(i).item.id == ItemId::kBasket) {
            ++count;
        }
    }
    return count;
}

struct InventoryLayout {
    UiRect panel{};
    UiRect close_btn{};
    int basket_rows = 0;

    UiRect EquipRect(int idx) const noexcept {
        return UiRect{panel.x + 18.0F,
                      panel.y + 78.0F + static_cast<float>(idx) * 58.0F,
                      48.0F,
                      48.0F};
    }

    UiRect InvPrimaryRect(int idx) const noexcept {
        return UiRect{panel.x + 210.0F + static_cast<float>(idx) * 52.0F,
                      panel.y + 78.0F,
                      48.0F,
                      48.0F};
    }

    UiRect InvBasketSubRect(int row, int sub) const noexcept {
        return UiRect{panel.x + 266.0F + static_cast<float>(sub) * 54.0F,
                      panel.y + 162.0F + static_cast<float>(row) * 56.0F,
                      48.0F,
                      48.0F};
    }
};

InventoryLayout ComputeInventoryLayout(int win_w,
                                       int win_h,
                                       const Worker& worker) noexcept {
    InventoryLayout l;
    l.basket_rows = CountActiveBaskets(worker);
    const float pw = 592.0F;
    const float ph = std::max(346.0F, 200.0F + static_cast<float>(l.basket_rows) * 56.0F);
    l.panel = UiRect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                     SnapPx(std::max(58.0F, (static_cast<float>(win_h) - ph) * 0.44F)),
                     pw,
                     ph};
    l.close_btn = UiRect{l.panel.x + pw - 38.0F, l.panel.y + 11.0F, 26.0F, 26.0F};
    return l;
}

struct HelpLayout {
    UiRect panel{};
    UiRect close_btn{};
};

HelpLayout ComputeHelpLayout(int win_w, int win_h) noexcept {
    HelpLayout h;
    const float pw = std::min(668.0F, static_cast<float>(win_w) - 24.0F);
    const float ph = 384.0F;
    h.panel = UiRect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                     SnapPx(std::max(58.0F, (static_cast<float>(win_h) - ph) * 0.44F)),
                     pw,
                     ph};
    h.close_btn = UiRect{h.panel.x + pw - 38.0F, h.panel.y + 11.0F, 26.0F, 26.0F};
    return h;
}

struct ProfileLayout {
    UiRect panel{};
    UiRect eat_btn{};
    UiRect sleep_btn{};
    UiRect med_btn{};
    UiRect style_btn{};
};

ProfileLayout ComputeProfileLayout(int worker_count) noexcept {
    const float top_y =
        12.0F + static_cast<float>(std::max(1, worker_count)) * 64.0F + 34.0F;
    ProfileLayout p;
    p.panel = UiRect{12.0F, top_y, 262.0F, 246.0F};
    const float bx0 = p.panel.x + 14.0F;
    const float bx1 = p.panel.x + 136.0F;
    const float by0 = p.panel.y + 170.0F;
    const float by1 = p.panel.y + 206.0F;
    p.eat_btn = UiRect{bx0, by0, 112.0F, 28.0F};
    p.sleep_btn = UiRect{bx1, by0, 112.0F, 28.0F};
    p.med_btn = UiRect{bx0, by1, 112.0F, 28.0F};
    p.style_btn = UiRect{bx1, by1, 112.0F, 28.0F};
    return p;
}

struct PauseLayout {
    UiRect panel{};
    UiRect close_btn{};
    UiRect lan_btn{};
    UiRect save_btn{};
    UiRect load_btn{};
    UiRect audio_btn{};
    UiRect inf_hp_btn{};
    UiRect cam_mode_btn{};
    UiRect mode_normal_btn{};
    UiRect mode_expert_btn{};
    UiRect mode_free_btn{};
    UiRect controls_btn{};
    UiRect exit_btn{};
};

PauseLayout ComputePauseLayout(int win_w, int win_h) noexcept {
    PauseLayout p;
    const float pw = 424.0F;
    const float ph = 436.0F;
    p.panel = UiRect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                     SnapPx(std::max(54.0F, (static_cast<float>(win_h) - ph) * 0.44F)),
                     pw,
                     ph};
    const float x = p.panel.x;
    const float y = p.panel.y;
    p.close_btn = UiRect{x + pw - 38.0F, y + 11.0F, 26.0F, 26.0F};
    p.lan_btn = UiRect{x + 20.0F, y + 58.0F, 384.0F, 34.0F};
    p.save_btn = UiRect{x + 20.0F, y + 120.0F, 186.0F, 34.0F};
    p.load_btn = UiRect{x + 218.0F, y + 120.0F, 186.0F, 34.0F};
    p.audio_btn = UiRect{x + 20.0F, y + 184.0F, 186.0F, 32.0F};
    p.inf_hp_btn = UiRect{x + 218.0F, y + 184.0F, 186.0F, 32.0F};
    p.cam_mode_btn = UiRect{x + 20.0F, y + 224.0F, 384.0F, 32.0F};
    p.mode_normal_btn = UiRect{x + 20.0F, y + 284.0F, 122.0F, 32.0F};
    p.mode_expert_btn = UiRect{x + 151.0F, y + 284.0F, 122.0F, 32.0F};
    p.mode_free_btn = UiRect{x + 282.0F, y + 284.0F, 122.0F, 32.0F};
    p.controls_btn = UiRect{x + 20.0F, y + 344.0F, 384.0F, 32.0F};
    p.exit_btn = UiRect{x + 20.0F, y + 384.0F, 384.0F, 34.0F};
    return p;
}

struct LanLayout {
    UiRect panel{};
    UiRect close_btn{};
    UiRect status_box{};
    UiRect host_btn{};
    UiRect scan_btn{};
    UiRect ip_box{};
    UiRect join_ip_btn{};
    UiRect disconnect_btn{};

    UiRect ServerRowRect(int idx) const noexcept {
        return UiRect{panel.x + 20.0F,
                    panel.y + 166.0F + static_cast<float>(idx) * 34.0F,
                    panel.w - 40.0F,
                    30.0F};
    }
};

LanLayout ComputeLanLayout(int win_w, int win_h) noexcept {
    LanLayout l;
    const float pw = 468.0F;
    const float ph = 412.0F;
    l.panel = UiRect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                     SnapPx(std::max(54.0F, (static_cast<float>(win_h) - ph) * 0.44F)),
                     pw,
                     ph};
    const float x = l.panel.x;
    const float y = l.panel.y;
    l.close_btn = UiRect{x + pw - 38.0F, y + 11.0F, 26.0F, 26.0F};
    l.status_box = UiRect{x + 20.0F, y + 58.0F, pw - 40.0F, 32.0F};
    l.host_btn = UiRect{x + 20.0F, y + 98.0F, 208.0F, 34.0F};
    l.scan_btn = UiRect{x + 240.0F, y + 98.0F, 208.0F, 34.0F};
    l.ip_box = UiRect{x + 20.0F, y + 324.0F, 310.0F, 32.0F};
    l.join_ip_btn = UiRect{x + 340.0F, y + 324.0F, 108.0F, 32.0F};
    l.disconnect_btn = UiRect{x + 20.0F, y + 364.0F, pw - 40.0F, 32.0F};
    return l;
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

struct ContainerLayout {
    UiRect panel{};
    UiRect close_btn{};

    UiRect SlotRect(int idx) const noexcept {
        const int col = idx % 4;
        const int row = idx / 4;
        return UiRect{panel.x + 22.0F + static_cast<float>(col) * 56.0F,
                      panel.y + 58.0F + static_cast<float>(row) * 56.0F,
                      48.0F,
                      48.0F};
    }
};

ContainerLayout ComputeContainerLayout(int win_w, int win_h) noexcept {
    ContainerLayout c;
    const float pw = 264.0F;
    const float ph = 318.0F;
    c.panel = UiRect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                     SnapPx(std::max(58.0F, (static_cast<float>(win_h) - ph) * 0.44F)),
                     pw,
                     ph};
    c.close_btn = UiRect{c.panel.x + pw - 38.0F, c.panel.y + 11.0F, 26.0F, 26.0F};
    return c;
}

struct StationLayout {
    UiRect panel{};
    UiRect close_btn{};
    UiRect prev_page_btn{};
    UiRect next_page_btn{};
    UiRect recruit_btn{};
    UiRect minus_btn{};
    UiRect plus_btn{};
    UiRect craft_btn{};
};

StationLayout ComputeStationLayout(int win_w, int win_h) noexcept {
    StationLayout s;
    const float pw = 486.0F;
    const float ph = 412.0F;
    s.panel = UiRect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                     SnapPx(std::max(58.0F, (static_cast<float>(win_h) - ph) * 0.44F)),
                     pw,
                     ph};
    s.close_btn = UiRect{s.panel.x + pw - 38.0F, s.panel.y + 11.0F, 26.0F, 26.0F};
    s.prev_page_btn = UiRect{s.panel.x + 18.0F, s.panel.y + ph - 114.0F, 84.0F, 26.0F};
    s.next_page_btn = UiRect{s.panel.x + pw - 102.0F, s.panel.y + ph - 114.0F, 84.0F, 26.0F};
    s.recruit_btn = UiRect{s.panel.x + 18.0F, s.panel.y + ph - 80.0F, pw - 36.0F, 28.0F};
    s.minus_btn = UiRect{s.panel.x + 18.0F, s.panel.y + ph - 44.0F, 34.0F, 30.0F};
    s.plus_btn = UiRect{s.panel.x + 114.0F, s.panel.y + ph - 44.0F, 34.0F, 30.0F};
    s.craft_btn = UiRect{s.panel.x + 160.0F, s.panel.y + ph - 44.0F, pw - 178.0F, 30.0F};
    return s;
}

UiRect StationRecipeRowRect(const StationLayout& s, int row) noexcept {
    return UiRect{s.panel.x + 16.0F,
                  s.panel.y + 56.0F + static_cast<float>(row) * 38.0F,
                  s.panel.w - 32.0F,
                  34.0F};
}

struct TradeLayout {
    UiRect panel{};
    UiRect close_btn{};
    UiRect tab_buy{};
    UiRect tab_sell{};
    UiRect tab_jobs{};
    UiRect prev_page{};
    UiRect next_page{};
    UiRect upgrade_btn{};
};

TradeLayout ComputeTradeLayout(int win_w, int win_h) noexcept {
    TradeLayout t;
    const float pw = 504.0F;
    const float ph = 414.0F;
    t.panel = UiRect{SnapPx((static_cast<float>(win_w) - pw) * 0.5F),
                     SnapPx(std::max(58.0F, (static_cast<float>(win_h) - ph) * 0.44F)),
                     pw,
                     ph};
    t.close_btn = UiRect{t.panel.x + pw - 38.0F, t.panel.y + 11.0F, 26.0F, 26.0F};
    t.tab_buy = UiRect{t.panel.x + 18.0F, t.panel.y + 56.0F, 92.0F, 28.0F};
    t.tab_sell = UiRect{t.panel.x + 118.0F, t.panel.y + 56.0F, 92.0F, 28.0F};
    t.tab_jobs = UiRect{t.panel.x + 218.0F, t.panel.y + 56.0F, 92.0F, 28.0F};
    t.prev_page = UiRect{t.panel.x + 18.0F, t.panel.y + ph - 46.0F, 88.0F, 30.0F};
    t.next_page = UiRect{t.panel.x + 116.0F, t.panel.y + ph - 46.0F, 88.0F, 30.0F};
    t.upgrade_btn = UiRect{t.panel.x + pw - 190.0F, t.panel.y + ph - 46.0F, 172.0F, 30.0F};
    return t;
}

UiRect TradeRowRect(const TradeLayout& t, int row) noexcept {
    return UiRect{t.panel.x + 18.0F,
                  t.panel.y + 94.0F + static_cast<float>(row) * 42.0F,
                  t.panel.w - 36.0F,
                  36.0F};
}

// ---------------------------------------------------------------------------
// Block Atlas Mapping & Rounded-Square Vector Item Silhouettes
// ---------------------------------------------------------------------------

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

bool IsIngotItem(ItemId id) noexcept {
    switch (id) {
        case ItemId::kCopperIngot:
        case ItemId::kTinIngot:
        case ItemId::kBronzeIngot:
        case ItemId::kIronIngot:
        case ItemId::kGoldIngot:
        case ItemId::kPlatinumIngot:
        case ItemId::kTitaniumIngot:
        case ItemId::kSteelIngot:
            return true;
        default:
            return false;
    }
}

bool IsGemCrystalItem(ItemId id) noexcept {
    switch (id) {
        case ItemId::kTimeCrystal:
        case ItemId::kAmethyst:
        case ItemId::kSapphire:
        case ItemId::kEmerald:
        case ItemId::kRuby:
        case ItemId::kDiamond:
            return true;
        default:
            return false;
    }
}

bool IsOreItem(ItemId id) noexcept {
    switch (id) {
        case ItemId::kCopperOre:
        case ItemId::kTinOre:
        case ItemId::kIronOre:
        case ItemId::kGoldOre:
        case ItemId::kPlatinumOre:
        case ItemId::kTitaniumOre:
            return true;
        default:
            return false;
    }
}

void DrawItemIcon(UiDrawList& out, const UiRect& box, ItemId id) {
    const ItemInfo& info = GetItemInfo(id);
    const UiColor col{info.icon_r, info.icon_g, info.icon_b, 1.0F};
    const UiColor col_dark{col.r * 0.65F, col.g * 0.65F, col.b * 0.65F, 1.0F};
    const UiColor col_light{std::min(1.0F, col.r * 1.18F + 0.08F),
                            std::min(1.0F, col.g * 1.18F + 0.08F),
                            std::min(1.0F, col.b * 1.18F + 0.08F),
                            1.0F};
    const UiColor wood{0.62F, 0.42F, 0.24F, 1.0F};
    const float cx = box.x + box.w * 0.5F;
    const float cy = box.y + box.h * 0.5F;

    if (info.place_block != BlockType::kAir) {
        const UiRect tile_box = box.Inset(1.5F);
        const AtlasTile at = SolidAtlasTileForBlock(info.place_block);
        const UiColor tint = (info.place_block == BlockType::kCompost)
                                 ? UiColor{0.52F, 0.38F, 0.26F, 1.0F}
                                 : UiColor{1.0F, 1.0F, 1.0F, 1.0F};
        if (at != AtlasTile::kWhite) {
            out.AddAtlasIcon(tile_box, at, 5.0F, tint);
        } else {
            out.AddFlatRect(tile_box, col, 5.0F);
        }
        out.AddFlatRect(tile_box, UiColor{0.0F, 0.0F, 0.0F, 0.0F}, 5.0F,
                        UiColor{1.0F, 1.0F, 1.0F, 0.16F}, 1.0F);
        return;
    }

    if (id == ItemId::kBasket) {
        out.AddFlatRect(UiRect{box.x + 7.0F, box.y + 2.0F, box.w - 14.0F, 8.0F},
                        UiColor{0.0F, 0.0F, 0.0F, 0.0F}, 3.0F,
                        UiColor{0.82F, 0.64F, 0.38F, 1.0F}, 2.2F);
        out.AddFlatRect(UiRect{box.x + 3.0F, cy - 1.0F, box.w - 6.0F, box.h * 0.44F},
                        col, 4.5F, col_dark, 1.0F);
        out.AddFlatRect(UiRect{box.x + 2.0F, cy - 3.0F, box.w - 4.0F, 5.0F},
                        col_light, 2.0F);
        return;
    }

    if (id == ItemId::kStick) {
        out.AddFlatRect(UiRect{box.x + 3.0F, cy - 5.0F, box.w - 6.0F, 4.2F},
                        col, 1.8F, col_dark, 0.8F);
        out.AddFlatRect(UiRect{box.x + 4.0F, cy + 1.5F, box.w - 8.0F, 4.2F},
                        col_light, 1.8F, col_dark, 0.8F);
        return;
    }

    if (id == ItemId::kFlint) {
        out.AddFlatRect(UiRect{box.x + 5.0F, box.y + 6.0F, box.w - 10.0F, box.h - 10.0F},
                        col, 3.5F, col_dark, 1.0F);
        out.AddFlatRect(UiRect{box.x + 7.0F, box.y + 3.0F, box.w * 0.44F, 6.0F},
                        col_light, 2.0F);
        out.AddFlatRect(UiRect{cx, cy, box.w * 0.28F, box.h * 0.26F},
                        col_dark, 1.5F);
        return;
    }

    if (id == ItemId::kCharcoal) {
        out.AddFlatRect(UiRect{box.x + 4.0F, box.y + 5.0F, box.w - 8.0F, box.h - 9.0F},
                        UiColor{0.18F, 0.20F, 0.24F, 1.0F}, 4.0F,
                        UiColor{0.34F, 0.36F, 0.42F, 0.90F}, 1.0F);
        out.AddFlatRect(UiRect{box.x + 7.0F, box.y + 8.0F, 6.0F, 5.0F},
                        UiColor{0.34F, 0.36F, 0.42F, 1.0F}, 1.5F);
        return;
    }

    if (IsIngotItem(id)) {
        out.AddFlatRect(UiRect{box.x + 2.5F, cy - 3.5F, box.w - 5.0F, 11.0F},
                        col_dark, 3.0F);
        out.AddFlatRect(UiRect{box.x + 4.0F, cy - 6.0F, box.w - 8.0F, 9.0F},
                        col, 2.5F, col_light, 1.0F);
        return;
    }

    if (IsGemCrystalItem(id)) {
        out.AddFlatRect(UiRect{cx - 6.0F, box.y + 3.0F, 12.0F, box.h - 6.0F},
                        col, 3.5F, col_dark, 1.0F);
        out.AddFlatRect(UiRect{cx - 3.0F, box.y + 6.0F, 4.0F, box.h - 14.0F},
                        col_light, 1.5F);
        return;
    }

    if (IsOreItem(id)) {
        out.AddFlatRect(box.Inset(3.0F), UiColor{0.36F, 0.38F, 0.42F, 1.0F}, 4.5F,
                        UiColor{0.22F, 0.24F, 0.28F, 1.0F}, 1.0F);
        out.AddFlatRect(UiRect{box.x + 6.0F, box.y + 7.0F, 6.5F, 6.5F}, col, 2.0F);
        out.AddFlatRect(UiRect{cx + 1.0F, cy, 6.5F, 6.5F}, col_light, 2.0F);
        return;
    }

    if (id == ItemId::kTinBucket || id == ItemId::kPaintBucket) {
        out.AddFlatRect(UiRect{box.x + 6.0F, box.y + 3.0F, box.w - 12.0F, 8.0F},
                        UiColor{0.0F, 0.0F, 0.0F, 0.0F}, 3.0F,
                        UiColor{0.76F, 0.80F, 0.86F, 1.0F}, 2.0F);
        out.AddFlatRect(UiRect{box.x + 5.0F, box.y + 8.0F, box.w - 10.0F, box.h - 11.0F},
                        col, 3.5F, col_dark, 1.0F);
        if (id == ItemId::kPaintBucket) {
            out.AddFlatRect(UiRect{box.x + 6.0F, box.y + 8.0F, box.w - 12.0F, 5.0F},
                            UiColor{0.96F, 0.36F, 0.46F, 1.0F}, 2.0F);
        }
        return;
    }

    if (id == ItemId::kCopperCoin || id == ItemId::kGoldCoin ||
        id == ItemId::kPlatinumCoin) {
        const UiRect coin = box.Inset(3.0F);
        out.AddFlatRect(coin, col, 4.5F, col_dark, 1.5F);
        out.AddFlatRect(coin.Inset(4.0F), col_light.WithAlpha(0.28F), 2.5F);
        out.AddFlatRect(UiRect{cx - 1.5F, box.y + 8.0F, 3.0F, box.h - 16.0F},
                        UiColor{1.0F, 1.0F, 0.90F, 0.78F}, 1.0F);
        return;
    }

    if (id == ItemId::kFlintSpade || id == ItemId::kStoneSpade ||
        id == ItemId::kTinSpade) {
        out.AddFlatRect(UiRect{cx - 4.0F, box.y + 2.0F, 8.0F, 3.5F}, wood, 1.5F);
        out.AddFlatRect(UiRect{cx - 1.8F, box.y + 4.0F, 3.6F, box.h - 16.0F}, wood, 1.5F);
        out.AddFlatRect(UiRect{cx - 6.0F, cy + 1.0F, 12.0F, 10.5F}, col, 3.5F, col_dark, 1.0F);
        out.AddFlatRect(UiRect{cx - 3.5F, cy + 8.5F, 7.0F, 4.5F}, col, 2.5F);
        return;
    }

    if (IsPickaxeTool(id)) {
        out.AddFlatRect(UiRect{cx - 1.8F, box.y + 7.0F, 3.6F, box.h - 9.0F}, wood, 1.5F);
        out.AddFlatRect(UiRect{box.x + 2.0F, box.y + 4.0F, box.w - 4.0F, 5.2F},
                        col, 2.5F, col_dark, 1.0F);
        out.AddFlatRect(UiRect{box.x + 2.0F, box.y + 7.5F, 4.8F, 4.8F}, col, 1.8F);
        out.AddFlatRect(UiRect{box.x + box.w - 6.8F, box.y + 7.5F, 4.8F, 4.8F}, col, 1.8F);
        out.AddFlatRect(UiRect{cx - 3.0F, box.y + 3.0F, 6.0F, 6.5F}, col_light, 2.0F);
        return;
    }

    if (id == ItemId::kFlintMachete || id == ItemId::kFlintAxe) {
        out.AddFlatRect(UiRect{cx - 4.0F, box.y + 5.0F, 3.6F, box.h - 7.0F}, wood, 1.5F);
        out.AddFlatRect(UiRect{cx - 1.0F, box.y + 4.0F, 9.5F, 10.5F}, col, 3.0F, col_dark, 1.0F);
        return;
    }

    if (id == ItemId::kBronzeSword || id == ItemId::kIronSword ||
        id == ItemId::kTitaniumSword || id == ItemId::kRazor) {
        out.AddFlatRect(UiRect{cx - 2.2F, box.y + 2.0F, 4.4F, box.h - 11.0F},
                        col, 2.0F, col_dark, 0.8F);
        out.AddFlatRect(UiRect{cx - 6.0F, box.y + box.h - 11.0F, 12.0F, 3.5F},
                        UiColor{0.76F, 0.58F, 0.28F, 1.0F}, 1.5F);
        out.AddFlatRect(UiRect{cx - 1.8F, box.y + box.h - 7.5F, 3.6F, 5.5F}, wood, 1.5F);
        return;
    }

    if (id == ItemId::kTorch || id == ItemId::kOilLantern ||
        id == ItemId::kSteelLantern) {
        out.AddFlatRect(UiRect{cx - 2.0F, box.y + 11.0F, 4.0F, box.h - 13.0F}, wood, 1.5F);
        out.AddFlatRect(UiRect{cx - 4.8F, box.y + 3.0F, 9.6F, 9.6F},
                        UiColor{1.0F, 0.72F, 0.22F, 1.0F}, 3.5F);
        out.AddFlatRect(UiRect{cx - 2.2F, box.y + 5.0F, 4.4F, 5.5F},
                        UiColor{1.0F, 0.96F, 0.72F, 1.0F}, 2.0F);
        return;
    }

    if (id == ItemId::kDodoEgg) {
        out.AddFlatRect(UiRect{box.x + 6.0F, box.y + 3.0F, box.w - 12.0F, box.h - 6.0F},
                        col, 5.0F, col_dark, 1.0F);
        return;
    }

    if (id == ItemId::kPineCone || id == ItemId::kMapleSeed ||
        id == ItemId::kTulipBulb || id == ItemId::kTulipSeed) {
        out.AddFlatRect(UiRect{cx - 1.8F, cy, 3.6F, box.h * 0.42F},
                        UiColor{0.24F, 0.74F, 0.30F, 1.0F}, 1.5F);
        out.AddFlatRect(UiRect{box.x + 6.0F, box.y + 3.0F, box.w - 12.0F, box.h * 0.46F},
                        col, 4.0F, col_dark, 0.8F);
        return;
    }

    if (info.is_wearable) {
        if (info.wearable_slot == WearableSlot::kHead) {
            out.AddFlatRect(UiRect{box.x + 5.0F, box.y + 4.0F, box.w - 10.0F, box.h * 0.56F},
                            col, 5.0F, col_dark, 1.0F);
            out.AddFlatRect(UiRect{box.x + 2.0F, cy + 2.0F, box.w - 4.0F, 5.0F}, col_light, 2.0F);
        } else if (info.wearable_slot == WearableSlot::kTorso) {
            out.AddFlatRect(UiRect{box.x + 3.0F, box.y + 4.0F, box.w - 6.0F, 8.0F}, col, 2.5F);
            out.AddFlatRect(UiRect{box.x + 6.0F, box.y + 4.0F, box.w - 12.0F, box.h - 7.0F},
                            col, 3.5F, col_dark, 1.0F);
        } else if (info.wearable_slot == WearableSlot::kLegs) {
            out.AddFlatRect(UiRect{box.x + 6.0F, box.y + 4.0F, box.w - 12.0F, 7.0F}, col, 2.0F);
            out.AddFlatRect(UiRect{box.x + 6.0F, box.y + 9.0F, 7.0F, box.h - 12.0F}, col, 2.0F);
            out.AddFlatRect(UiRect{box.x + box.w - 13.0F, box.y + 9.0F, 7.0F, box.h - 12.0F},
                            col, 2.0F);
        } else {
            out.AddFlatRect(UiRect{box.x + 6.0F, box.y + 4.0F, 8.0F, box.h - 9.0F}, col, 2.5F);
            out.AddFlatRect(UiRect{box.x + 6.0F, box.y + box.h - 8.5F, box.w - 10.0F, 5.5F},
                            col_light, 2.0F);
        }
        return;
    }

    if (info.is_food) {
        out.AddFlatRect(UiRect{box.x + 5.0F, box.y + 6.0F, box.w - 10.0F, box.h - 9.0F},
                        col, 5.5F, col_dark, 1.0F);
        out.AddFlatRect(UiRect{cx - 1.5F, box.y + 2.0F, 4.0F, 5.0F},
                        UiColor{0.34F, 0.82F, 0.30F, 1.0F}, 1.5F);
        return;
    }

    UiRectStyle s;
    s.top_color = col_light;
    s.bottom_color = col;
    s.border_color = col_dark;
    s.radius = 5.0F;
    s.border_width = 1.0F;
    s.top_highlight = 0.08F;
    out.AddRect(box.Inset(3.0F), s);
}

void DrawCloseBtn(UiDrawList& out,
                  const UiFontAtlas& font,
                  const UiRect& r,
                  bool hovered) {
    UiRectStyle s = MakeButtonStyle(hovered, false, hovered, false, 6.0F);
    if (!hovered) {
        s.top_color = UiColor{0.14F, 0.17F, 0.25F, 0.92F};
        s.bottom_color = UiColor{0.10F, 0.13F, 0.19F, 0.94F};
        s.border_color = UiColor{0.36F, 0.44F, 0.58F, 0.55F};
    }
    out.AddRect(r, s);
    out.AddTextCentered(font, FontStyle::kBody, r, "\xC3\x97",
                        hovered ? kTextPrimary : kTextSecondary);
}

void DrawItemSlot(UiDrawList& out,
                  const UiFontAtlas& font,
                  const UiRect& r,
                  const ItemStack& stack,
                  bool selected,
                  int badge_number = -1,
                  bool hovered = false,
                  bool moving = false,
                  int basket_used = -1) {
    UiRectStyle st;
    st.radius = 8.0F;
    st.top_highlight = 0.06F;
    if (moving) {
        st.top_color = UiColor{0.16F, 0.32F, 0.42F, 0.96F};
        st.bottom_color = UiColor{0.10F, 0.22F, 0.30F, 0.96F};
        st.border_color = kAccentCyan;
        st.border_width = 2.0F;
    } else if (selected) {
        st.top_color = UiColor{0.18F, 0.24F, 0.36F, 0.96F};
        st.bottom_color = UiColor{0.11F, 0.16F, 0.25F, 0.97F};
        st.border_color = kAccentGold;
        st.border_width = 2.0F;
    } else if (hovered) {
        st.top_color = UiColor{0.15F, 0.22F, 0.34F, 0.95F};
        st.bottom_color = UiColor{0.10F, 0.15F, 0.24F, 0.96F};
        st.border_color = UiColor{0.72F, 0.86F, 1.00F, 0.88F};
        st.border_width = 1.5F;
    } else {
        st.top_color = UiColor{0.10F, 0.14F, 0.21F, 0.90F};
        st.bottom_color = UiColor{0.07F, 0.10F, 0.16F, 0.94F};
        st.border_color = UiColor{0.36F, 0.46F, 0.64F, 0.44F};
        st.border_width = 1.0F;
    }
    out.AddRect(r, st);

    if (badge_number >= 1) {
        char num[2] = {static_cast<char>('0' + badge_number), '\0'};
        out.AddText(font, FontStyle::kSmall, r.x + 5.0F, r.y + 3.0F, num,
                    selected ? kTextGold : kTextMuted);
    }

    if (!stack.Empty()) {
        // Inset and shift slightly down-right so top-left badge 1..7 never touches icon art.
        const float pad_side = (r.w >= 52.0F) ? 12.0F : 10.5F;
        const float shift_y = (badge_number >= 1) ? 2.0F : 0.0F;
        const UiRect icon_box{
            r.x + pad_side,
            r.y + pad_side + shift_y,
            r.w - pad_side * 2.0F,
            r.h - pad_side * 2.0F};
        DrawItemIcon(out, icon_box, stack.id);

        if (stack.id == ItemId::kBasket && basket_used >= 0) {
            char b_buf[10];
            std::snprintf(b_buf, sizeof(b_buf), "%d/4", basket_used);
            const float tw = font.MeasureText(FontStyle::kSmall, b_buf);
            const UiRect badge{r.x + r.w - tw - 11.0F, r.y + r.h - 19.0F, tw + 7.0F, 15.0F};
            out.AddFlatRect(badge, UiColor{0.04F, 0.06F, 0.11F, 0.92F}, 4.0F,
                            UiColor{0.34F, 0.62F, 0.82F, 0.50F}, 0.8F);
            out.AddTextCentered(font, FontStyle::kSmall, badge, b_buf, kAccentCyan);
        } else if (stack.count > 1) {
            char count_buf[12];
            std::snprintf(count_buf, sizeof(count_buf), "%d", stack.count);
            const float tw = font.MeasureText(FontStyle::kSmall, count_buf);
            const UiRect badge{r.x + r.w - tw - 11.0F, r.y + r.h - 19.0F, tw + 7.0F, 15.0F};
            out.AddFlatRect(badge, UiColor{0.04F, 0.06F, 0.11F, 0.92F}, 4.0F,
                            UiColor{0.50F, 0.56F, 0.68F, 0.45F}, 0.8F);
            out.AddTextCentered(font, FontStyle::kSmall, badge, count_buf, kTextGold);
        }
    }
}

void DrawBagDockButton(UiDrawList& out,
                       const UiFontAtlas& font,
                       const UiRect& r,
                       bool open,
                       bool hovered) {
    out.AddRect(r, MakeButtonStyle(hovered, open, false, false, 8.0F));
    // Leather satchel vector silhouette lifted cleanly above centered "Bag" label.
    const float cx = r.x + r.w * 0.5F;
    out.AddFlatRect(UiRect{cx - 6.5F, r.y + 6.0F, 13.0F, 6.0F},
                    UiColor{0.0F, 0.0F, 0.0F, 0.0F}, 2.5F,
                    UiColor{0.84F, 0.66F, 0.40F, 1.0F}, 2.0F);
    out.AddFlatRect(UiRect{r.x + 13.0F, r.y + 10.0F, r.w - 26.0F, 19.0F},
                    UiColor{0.58F, 0.36F, 0.20F, 1.0F}, 4.0F,
                    UiColor{0.36F, 0.22F, 0.12F, 1.0F}, 1.0F);
    out.AddFlatRect(UiRect{r.x + 13.0F, r.y + 10.0F, r.w - 26.0F, 8.0F},
                    UiColor{0.72F, 0.48F, 0.28F, 1.0F}, 3.0F);
    out.AddFlatRect(UiRect{cx - 2.0F, r.y + 16.0F, 4.0F, 4.5F}, kAccentGold, 1.2F);
    out.AddTextCentered(font, FontStyle::kSmall,
                        UiRect{r.x, r.y + 32.0F, r.w, 16.0F},
                        "Bag", open ? kTextGold : kTextSecondary);
}

bool FindHoveredSlot(float mouse_x,
                     float mouse_y,
                     int win_w,
                     int win_h,
                     bool inventory_open,
                     bool any_modal_open,
                     const Worker& worker,
                     SlotRef& out_ref) noexcept {
    if (inventory_open) {
        const InventoryLayout inv = ComputeInventoryLayout(win_w, win_h, worker);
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
        return false;
    }

    if (any_modal_open) {
        return false;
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
        return "Bare Hand · Click a station to craft or ground to move";
    }
    if (id == ItemId::kBasket) {
        return "Basket · Holds 4 extra item stacks (press Q to cycle)";
    }
    if (id == ItemId::kPaintBucket) {
        return "Paint Bucket · Left-click block to paint · [ / ] cycles colors";
    }
    if (id == ItemId::kCopperCoin || id == ItemId::kGoldCoin ||
        id == ItemId::kPlatinumCoin) {
        return "Currency · Spend at a Trade Portal to buy goods";
    }
    if (info.is_wearable) {
        return "Wearable Gear · Right-click to equip immediately";
    }
    if (info.is_food) {
        return "Food & Crop · Right-click or press E to eat";
    }
    if (info.place_block != BlockType::kAir) {
        return "Building Block · Left-click empty tile to place";
    }
    if (info.place_midground != MidgroundType::kNone) {
        return "Fixture & Station · Left-click near floor or wall to place";
    }
    if (IsPickaxeTool(id)) {
        const int mult = GetGemPickaxeMultiplier(id);
        if (mult > 1) {
            return "Gem Pickaxe · Bonus ore and gem yield when mining";
        }
        return "Pickaxe · Faster rock and ore mining";
    }
    return "Tool & Resource · Use for gathering, crafting, or trading";
}

}  // namespace

// ---------------------------------------------------------------------------
// Hud State Management (Single-Modal Rules & Fading Caption)
// ---------------------------------------------------------------------------

void Hud::CloseModals() noexcept {
    inventory_open_ = false;
    help_open_ = false;
    pause_menu_open_ = false;
    lan_menu_open_ = false;
    lan_ip_editing_ = false;
    station_open_ = false;
    container_open_ = false;
    trade_open_ = false;
    has_moving_slot_ = false;
}

bool Hud::HasActiveModal() const noexcept {
    return inventory_open_ || help_open_ || pause_menu_open_ ||
           lan_menu_open_ || station_open_ || container_open_ || trade_open_;
}

void Hud::Update(float dt, const Worker* active_worker) noexcept {
    if (toast_timer_ > 0.0F && dt > 0.0F) {
        toast_timer_ = std::max(0.0F, toast_timer_ - dt);
        if (toast_timer_ <= 0.0F) {
            toast_message_.clear();
        }
    }
    if (held_caption_timer_ > 0.0F && dt > 0.0F) {
        held_caption_timer_ = std::max(0.0F, held_caption_timer_ - dt);
        if (held_caption_timer_ <= 0.0F) {
            held_caption_text_.clear();
        }
    }
    if (active_worker != nullptr) {
        const ItemStack cur = active_worker->Items().ActiveStack();
        const int cur_p = active_worker->Items().ActivePrimary();
        const int cur_s = active_worker->Items().ActiveSubSlot();
        if (cur.id != last_held_id_ || cur_p != last_held_primary_ ||
            cur_s != last_held_sub_) {
            last_held_id_ = cur.id;
            last_held_primary_ = cur_p;
            last_held_sub_ = cur_s;
            if (!cur.Empty()) {
                const ItemInfo& info = GetItemInfo(cur.id);
                if (cur.id == ItemId::kBasket) {
                    held_caption_text_ =
                        "Basket (" +
                        std::to_string(CountBasketUsed(active_worker->Items().Slot(cur_p))) +
                        "/4) - Press Q to cycle";
                } else if (cur.count > 1) {
                    held_caption_text_ =
                        std::string(info.name) + " \xC3\x97" + std::to_string(cur.count);
                } else {
                    held_caption_text_ = info.name;
                }
                held_caption_timer_ = 2.2F;
            } else {
                held_caption_text_ = "Empty Hand";
                held_caption_timer_ = 1.4F;
            }
        }
    }
}

void Hud::ShowToast(const std::string& message, float seconds) {
    toast_message_ = FormatTitleCase(message);
    toast_timer_ = std::max(0.5F, seconds);
}

void Hud::ToggleProfile() noexcept {
    const bool next = !profile_open_;
    if (next) {
        CloseModals();
    }
    profile_open_ = next;
}

bool Hud::IsProfileOpen() const noexcept {
    return profile_open_;
}

void Hud::ToggleInventory() noexcept {
    const bool next = !inventory_open_;
    CloseModals();
    profile_open_ = false;
    inventory_open_ = next;
}

bool Hud::IsInventoryOpen() const noexcept {
    return inventory_open_;
}

void Hud::ToggleHelp() noexcept {
    const bool next = !help_open_;
    CloseModals();
    profile_open_ = false;
    help_open_ = next;
}

bool Hud::IsHelpOpen() const noexcept {
    return help_open_;
}

void Hud::TogglePauseMenu() noexcept {
    const bool next = !pause_menu_open_;
    CloseModals();
    profile_open_ = false;
    pause_menu_open_ = next;
}

bool Hud::IsPauseMenuOpen() const noexcept {
    return pause_menu_open_;
}

void Hud::OpenLanMenu() noexcept {
    CloseModals();
    profile_open_ = false;
    lan_menu_open_ = true;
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
    CloseModals();
    profile_open_ = false;
    station_open_ = true;
    station_x_ = x;
    station_y_ = y;
    station_type_ = type;
    station_page_ = 0;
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
    CloseModals();
    profile_open_ = false;
    container_open_ = true;
    container_x_ = x;
    container_y_ = y;
    container_type_ = type;
}

void Hud::CloseContainer() noexcept {
    container_open_ = false;
}

bool Hud::IsContainerOpen() const noexcept {
    return container_open_;
}

void Hud::OpenTradePortal(int x, int y) noexcept {
    CloseModals();
    profile_open_ = false;
    trade_open_ = true;
    trade_x_ = x;
    trade_y_ = y;
    trade_page_ = 0;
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
    if (HasActiveModal()) {
        CloseModals();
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
                         const WorkerManager* workers,
                         bool camera_mode,
                         std::uint32_t local_player_id) const noexcept {
    if (camera_mode) {
        return false;
    }
    if (HasActiveModal()) {
        return true;
    }
    const std::vector<int> owned =
        CollectOwnedWorkerIndices(workers, local_player_id);
    const int portrait_count =
        (workers != nullptr) ? static_cast<int>(owned.size()) : 1;
    for (int i = 0; i < portrait_count; ++i) {
        if (PortraitRectFor(i).Contains(mouse_x, mouse_y)) {
            return true;
        }
    }
    if (FollowCardRect(portrait_count).Contains(mouse_x, mouse_y) ||
        MenuTopBtnRect(win_width).Contains(mouse_x, mouse_y) ||
        HelpTopBtnRect(win_width).Contains(mouse_x, mouse_y) ||
        TimeCardRect(win_width).Contains(mouse_x, mouse_y) ||
        CoinsCardRect(win_width).Contains(mouse_x, mouse_y)) {
        return true;
    }
    if (!inventory_open_) {
        if (BagDockBtnRect(win_width, win_height).Contains(mouse_x, mouse_y)) {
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
                if (BasketSubSlotRect(win_width, win_height, active_p, s)
                        .Contains(mouse_x, mouse_y)) {
                    return true;
                }
            }
        }
        if (worker.Items().ActiveItemId() == ItemId::kPaintBucket &&
            PaintBarRect(win_width, win_height).Contains(mouse_x, mouse_y)) {
            return true;
        }
    }
    if (profile_open_ &&
        ComputeProfileLayout(portrait_count).panel.Contains(mouse_x, mouse_y)) {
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
    const bool remote_mode = (out_commands != nullptr);
    auto push_cmd = [&](const PlayerCommand& cmd) {
        if (out_commands != nullptr) {
            out_commands->push_back(cmd);
        }
    };

    if (MenuTopBtnRect(win_width).Contains(mouse_x, mouse_y)) {
        TogglePauseMenu();
        return true;
    }
    if (HelpTopBtnRect(win_width).Contains(mouse_x, mouse_y)) {
        ToggleHelp();
        return true;
    }

    if (pause_menu_open_) {
        const PauseLayout p = ComputePauseLayout(win_width, win_height);
        if (p.close_btn.Contains(mouse_x, mouse_y)) {
            pause_menu_open_ = false;
            return true;
        }
        if (p.lan_btn.Contains(mouse_x, mouse_y)) {
            OpenLanMenu();
            if (out_action != nullptr) {
                out_action->lan_scan = true;
            }
            return true;
        }
        if (out_action != nullptr) {
            if (p.save_btn.Contains(mouse_x, mouse_y)) {
                out_action->request_save = true;
                return true;
            }
            if (p.load_btn.Contains(mouse_x, mouse_y)) {
                out_action->request_load = true;
                return true;
            }
            if (p.audio_btn.Contains(mouse_x, mouse_y)) {
                out_action->toggle_audio_mute = true;
                return true;
            }
            if (p.inf_hp_btn.Contains(mouse_x, mouse_y)) {
                out_action->toggle_inf_health = true;
                return true;
            }
            if (p.cam_mode_btn.Contains(mouse_x, mouse_y)) {
                out_action->toggle_camera_mode = true;
                pause_menu_open_ = false;
                return true;
            }
            if (p.mode_normal_btn.Contains(mouse_x, mouse_y)) {
                out_action->apply_preset_normal = true;
                return true;
            }
            if (p.mode_expert_btn.Contains(mouse_x, mouse_y)) {
                out_action->apply_preset_expert = true;
                return true;
            }
            if (p.mode_free_btn.Contains(mouse_x, mouse_y)) {
                out_action->apply_preset_free_trade = true;
                return true;
            }
            if (p.controls_btn.Contains(mouse_x, mouse_y)) {
                ToggleHelp();
                return true;
            }
            if (p.exit_btn.Contains(mouse_x, mouse_y)) {
                out_action->request_exit = true;
                return true;
            }
        }
        if (!p.panel.Contains(mouse_x, mouse_y)) {
            pause_menu_open_ = false;
        }
        return true;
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
        if (!l.panel.Contains(mouse_x, mouse_y)) {
            CloseLanMenu();
        }
        return true;
    }

    if (help_open_) {
        const HelpLayout h = ComputeHelpLayout(win_width, win_height);
        if (h.close_btn.Contains(mouse_x, mouse_y) ||
            !h.panel.Contains(mouse_x, mouse_y)) {
            help_open_ = false;
        }
        return true;
    }

    if (inventory_open_) {
        const InventoryLayout inv = ComputeInventoryLayout(win_width, win_height, worker);
        if (inv.close_btn.Contains(mouse_x, mouse_y)) {
            ToggleInventory();
            return true;
        }
        SlotRef clicked_slot{};
        if (FindHoveredSlot(mouse_x, mouse_y, win_width, win_height, true, true, worker,
                            clicked_slot)) {
            if (!has_moving_slot_) {
                if (!worker.Items().GetSlotStack(clicked_slot).Empty()) {
                    has_moving_slot_ = true;
                    moving_slot_ = clicked_slot;
                } else if (clicked_slot.kind == SlotRef::Kind::kPrimary) {
                    if (remote_mode) {
                        PlayerCommand cmd;
                        cmd.type = PlayerCommandType::kSelectSlot;
                        cmd.worker_index = active_idx;
                        cmd.arg0 = clicked_slot.primary;
                        cmd.arg1 = -1;
                        push_cmd(cmd);
                    } else {
                        worker.Items().SelectPrimary(clicked_slot.primary);
                    }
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
        if (!inv.panel.Contains(mouse_x, mouse_y)) {
            ToggleInventory();
        }
        return true;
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
        constexpr int kRowsPerPage = 6;
        const int item_count = (trade_tab_ == 2)
                                   ? static_cast<int>(economy->Jobs().size())
                                   : static_cast<int>(economy->CatalogItems().size());
        const int max_trade_page = std::max(0, (item_count - 1) / kRowsPerPage);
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
                ShowToast("Trade Portal upgraded!");
            } else {
                ShowToast("Need more coins or gold ingots");
            }
            return true;
        }
        if (trade_tab_ == 2) {
            const auto& jobs = economy->Jobs();
            const int start = trade_page_ * kRowsPerPage;
            for (int r = 0;
                 r < kRowsPerPage && start + r < static_cast<int>(jobs.size()); ++r) {
                if (TradeRowRect(tl, r).Contains(mouse_x, mouse_y)) {
                    const TradeJob& j = jobs[static_cast<std::size_t>(start + r)];
                    if (remote_mode) {
                        PlayerCommand cmd;
                        cmd.type = PlayerCommandType::kTradeJob;
                        cmd.worker_index = active_idx;
                        cmd.arg0 = j.id;
                        push_cmd(cmd);
                    } else if (economy->CompleteJob(j.id, worker.Items())) {
                        ShowToast("Job completed! Coins added");
                    } else {
                        ShowToast("Missing required items for job");
                    }
                    return true;
                }
            }
        } else {
            const auto& catalog = economy->CatalogItems();
            const int start = trade_page_ * kRowsPerPage;
            for (int r = 0;
                 r < kRowsPerPage && start + r < static_cast<int>(catalog.size()); ++r) {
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
                            ShowToast(std::string("Bought ") + GetItemInfo(item).name);
                        } else {
                            ShowToast("Undiscovered or insufficient coins");
                        }
                    } else {
                        if (economy->SellItem(item, 1, worker.Items(), *rules)) {
                            ShowToast(std::string("Sold ") + GetItemInfo(item).name);
                        } else {
                            ShowToast("None in inventory to sell");
                        }
                    }
                    return true;
                }
            }
        }
        if (!tl.panel.Contains(mouse_x, mouse_y)) {
            CloseTradePortal();
        }
        return true;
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
        if (!cl.panel.Contains(mouse_x, mouse_y)) {
            CloseContainer();
        }
        return true;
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
        const std::vector<Recipe> recipes = GetRecipesForStation(station_type_, level);
        constexpr int kRowsPerPage = 6;
        const int max_page =
            std::max(0, (static_cast<int>(recipes.size()) - 1) / kRowsPerPage);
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
            } else if (workers->RecruitAtPortal(world, SpawnLocation{station_x_, station_y_},
                                                rules)) {
                ShowToast("Recruited new Blockhead!");
            } else {
                ShowToast("Need required Time Crystals and Fruit");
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
                ShowToast("Cannot craft: check ingredients or power");
            }
            return true;
        }
        if (!s.panel.Contains(mouse_x, mouse_y)) {
            CloseStation();
        }
        return true;
    }

    // Standard HUD controls (no centered modal active).
    for (int i = 0; i < portrait_count; ++i) {
        if (PortraitRectFor(i).Contains(mouse_x, mouse_y)) {
            const int target_idx =
                (workers != nullptr) ? owned[static_cast<std::size_t>(i)] : 0;
            if (workers != nullptr && target_idx != workers->ActiveIndex()) {
                workers->SelectWorker(target_idx);
            } else {
                ToggleProfile();
            }
            return true;
        }
    }
    if (FollowCardRect(portrait_count).Contains(mouse_x, mouse_y)) {
        if (out_toggle_follow != nullptr) {
            *out_toggle_follow = true;
        }
        return true;
    }
    if (BagDockBtnRect(win_width, win_height).Contains(mouse_x, mouse_y)) {
        ToggleInventory();
        return true;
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
            } else if (worker.IsRestingOrMeditating()) {
                worker.WakeUp();
            } else {
                worker.StartSleepOnFloor();
            }
            return true;
        }
        if (p.med_btn.Contains(mouse_x, mouse_y)) {
            if (rules != nullptr && !rules->allow_meditation) {
                ShowToast("Meditation disabled in Expert mode");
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
        if (p.panel.Contains(mouse_x, mouse_y)) {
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
    if (FindHoveredSlot(mouse_x, mouse_y, win_width, win_height, inventory_open_,
                        HasActiveModal(), worker, hovered)) {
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

// ---------------------------------------------------------------------------
// Painter's-Order Polished UI Rendering
// ---------------------------------------------------------------------------

void Hud::BuildDrawList(UiDrawList& out,
                        const UiFontAtlas& font,
                        int win_width,
                        int win_height,
                        const World& world,
                        const Worker& worker,
                        const WorldClock& clock,
                        float time_scale,
                        const HudContextState& ctx) const {
    if (ctx.camera_mode || !font.IsReady()) {
        return;
    }

    const SurvivalStats& stats = worker.Survival();
    const std::vector<int> owned =
        CollectOwnedWorkerIndices(ctx.workers, ctx.local_player_id);
    const int portrait_count =
        (ctx.workers != nullptr) ? static_cast<int>(owned.size()) : 1;
    const int active_idx = (ctx.workers != nullptr) ? ctx.workers->ActiveIndex() : 0;
    const bool modal_active = HasActiveModal();

    // 1. Top-Left Worker Portrait Cards & Follow Cam Button (local player's workers).
    std::string top_micro_tip;
    UiRect top_micro_anchor{};
    for (int i = 0; i < portrait_count; ++i) {
        const int widx =
            (ctx.workers != nullptr) ? owned[static_cast<std::size_t>(i)] : 0;
        const Worker& w = (ctx.workers != nullptr) ? ctx.workers->At(widx) : worker;
        const UiRect pr = PortraitRectFor(i);
        const bool is_sel = (widx == active_idx);
        const bool hov = !modal_active && pr.Contains(ctx.mouse_x, ctx.mouse_y);
        UiRectStyle card_st = MakeCardStyle(9.0F, is_sel);
        if (!is_sel && hov) {
            card_st.border_color = kAccentSky.WithAlpha(0.85F);
        }
        out.AddShadowedPanel(pr, card_st, 12.0F, 0.30F);

        const UiRect face{pr.x + 10.0F, pr.y + 10.0F, 36.0F, 36.0F};
        const auto& app = w.Appearance();
        const UiColor hair_col{app.hair[0], app.hair[1], app.hair[2], 1.0F};
        out.AddFlatRect(face, UiColor{app.skin[0], app.skin[1], app.skin[2], 1.0F},
                        6.0F, UiColor{0.06F, 0.08F, 0.12F, 0.45F}, 1.0F);
        // Rounded top cap + square lower join prevents skin corner artifacts.
        out.AddFlatRect(UiRect{face.x, face.y, face.w, 8.0F}, hair_col, 5.0F);
        out.AddFlatRect(UiRect{face.x, face.y + 4.0F, face.w, 6.0F}, hair_col, 0.0F);
        out.AddFlatRect(UiRect{face.x + 8.0F, face.y + 18.0F, 4.0F, 5.0F},
                        UiColor{0.10F, 0.10F, 0.14F, 1.0F}, 1.5F);
        out.AddFlatRect(UiRect{face.x + 24.0F, face.y + 18.0F, 4.0F, 5.0F},
                        UiColor{0.10F, 0.10F, 0.14F, 1.0F}, 1.5F);

        out.AddText(font, FontStyle::kBody, pr.x + 56.0F, pr.y + 5.0F, app.name,
                    kTextPrimary);

        const SurvivalStats& ws = w.Survival();
        const float bx = pr.x + 56.0F;
        const float bw = pr.w - 68.0F;
        out.AddPillBar(UiRect{bx, pr.y + 26.0F, bw, 6.0F}, ws.health / 100.0F,
                       UiColor{0.94F, 0.34F, 0.34F, 1.0F},
                       UiColor{0.74F, 0.18F, 0.22F, 1.0F},
                       UiColor{0.05F, 0.07F, 0.12F, 0.90F}, 2.5F);
        out.AddPillBar(UiRect{bx, pr.y + 35.0F, bw, 6.0F}, ws.happiness / 100.0F,
                       UiColor{0.34F, 0.88F, 0.46F, 1.0F},
                       UiColor{0.18F, 0.68F, 0.30F, 1.0F},
                       UiColor{0.05F, 0.07F, 0.12F, 0.90F}, 2.5F);
        out.AddPillBar(UiRect{bx, pr.y + 44.0F, bw, 6.0F}, ws.energy / 100.0F,
                       UiColor{0.30F, 0.78F, 0.98F, 1.0F},
                       UiColor{0.16F, 0.56F, 0.82F, 1.0F},
                       UiColor{0.05F, 0.07F, 0.12F, 0.90F}, 2.5F);
        if (ws.air < 99.5F) {
            out.AddPillBar(UiRect{bx, pr.y + 51.0F, bw, 4.0F}, ws.air / 100.0F,
                           UiColor{0.58F, 0.94F, 1.0F, 1.0F},
                           UiColor{0.28F, 0.74F, 0.94F, 1.0F},
                           UiColor{0.05F, 0.07F, 0.12F, 0.90F}, 1.5F);
        }
        if (hov) {
            top_micro_tip = is_sel ? ("Click for " + app.name + "'s stats (P)")
                                   : ("Click to switch to " + app.name);
            top_micro_anchor = pr;
        }
    }

    const UiRect follow_r = FollowCardRect(portrait_count);
    const bool follow_hov = !modal_active && follow_r.Contains(ctx.mouse_x, ctx.mouse_y);
    out.AddShadowedPanel(follow_r,
                         MakeButtonStyle(follow_hov, ctx.follow_worker, false, false, 6.0F),
                         8.0F, 0.22F);
    out.AddFlatRect(
        UiRect{follow_r.x + 10.0F, follow_r.y + 9.5F, 7.0F, 7.0F},
        ctx.follow_worker ? kTextEmerald : kTextMuted, 2.0F);
    out.AddTextCentered(
        font, FontStyle::kSmall,
        UiRect{follow_r.x + 20.0F, follow_r.y, follow_r.w - 26.0F, follow_r.h},
        ctx.follow_worker ? "Follow Cam: On" : "Follow Cam: Off",
        ctx.follow_worker ? kTextPrimary : kTextSecondary);
    if (follow_hov && top_micro_tip.empty()) {
        top_micro_tip = "Toggle camera follow (F)";
        top_micro_anchor = follow_r;
    }

    // 2. Top-Right Unified Telemetry Card, Help [?], Hamburger Menu, & Coins Card.
    const UiRect time_r = TimeCardRect(win_width);
    const UiRect help_r = HelpTopBtnRect(win_width);
    const UiRect menu_r = MenuTopBtnRect(win_width);
    const UiRect coins_r = CoinsCardRect(win_width);

    out.AddShadowedPanel(time_r, MakeCardStyle(8.0F), 10.0F, 0.28F);
    DrawWeatherIcon(out, UiRect{time_r.x + 9.0F, time_r.y + 9.0F, 26.0F, 26.0F},
                    ctx.weather);

    const int total_mins =
        static_cast<int>(std::floor(clock.TimeOfDay() * 1440.0F)) % 1440;
    const int hour = total_mins / 60;
    const int minute = total_mins % 60;
    char day_s[20];
    std::snprintf(day_s, sizeof(day_s), "Day %d", clock.DayNumber());
    char clk_s[16];
    std::snprintf(clk_s, sizeof(clk_s), "%02d:%02d", hour, minute);
    DrawSegmentedLine(out, font, FontStyle::kBody, time_r.x + 42.0F, time_r.y + 4.0F,
                      kTextPrimary, kTextMuted, day_s, clk_s);

    if (time_scale > 1.5F) {
        char spd_s[12];
        std::snprintf(spd_s, sizeof(spd_s), "%dx", static_cast<int>(time_scale + 0.5F));
        const float sw = std::max(26.0F, font.MeasureText(FontStyle::kSmall, spd_s) + 10.0F);
        const UiRect spd_r{time_r.x + time_r.w - sw - 8.0F, time_r.y + 5.0F, sw, 17.0F};
        out.AddFlatRect(spd_r, UiColor{0.24F, 0.19F, 0.08F, 0.92F}, 4.0F,
                        kAccentGold.WithAlpha(0.75F), 1.0F);
        out.AddTextCentered(font, FontStyle::kSmall, spd_r, spd_s, kTextGold);
    }

    char temp_s[16];
    std::snprintf(temp_s, sizeof(temp_s), "%d\xC2\xB0" "C",
                  static_cast<int>(std::round(ctx.ambient_temp_c)));
    DrawSegmentedLine(out, font, FontStyle::kSmall, time_r.x + 42.0F, time_r.y + 23.0F,
                      kTextSecondary, kTextMuted, SeasonName(clock.CurrentSeason()),
                      temp_s, WeatherDisplayName(ctx.weather));

    const bool help_hov = help_r.Contains(ctx.mouse_x, ctx.mouse_y);
    out.AddShadowedPanel(help_r, MakeButtonStyle(help_hov, help_open_, false, false, 7.0F),
                         10.0F, 0.26F);
    out.AddTextCentered(font, FontStyle::kBody, help_r, "?",
                        help_open_ ? kTextGold : kTextPrimary);
    if (help_hov && !modal_active && top_micro_tip.empty()) {
        top_micro_tip = "Controls & Quick Guide (H)";
        top_micro_anchor = help_r;
    }

    const bool menu_hov = menu_r.Contains(ctx.mouse_x, ctx.mouse_y);
    out.AddShadowedPanel(menu_r,
                         MakeButtonStyle(menu_hov, pause_menu_open_, false, false, 7.0F),
                         10.0F, 0.26F);
    const UiColor bar_col = pause_menu_open_ ? kTextGold : kTextPrimary;
    for (int b = 0; b < 3; ++b) {
        out.AddFlatRect(UiRect{menu_r.x + 12.0F,
                               menu_r.y + 15.0F + static_cast<float>(b) * 6.0F,
                               16.0F,
                               2.2F},
                        bar_col, 1.0F);
    }
    if (menu_hov && !modal_active && top_micro_tip.empty()) {
        top_micro_tip = "Settings & Save Menu (Esc)";
        top_micro_anchor = menu_r;
    }

    const std::string coin_str = FormatCoinsCompact(
        (ctx.economy != nullptr) ? ctx.economy->WalletCopper() : 0LL);
    const float coin_w =
        std::max(84.0F, font.MeasureText(FontStyle::kSmall, coin_str) + 34.0F);
    const UiRect dynamic_coins{static_cast<float>(win_width) - 12.0F - coin_w,
                               coins_r.y, coin_w, coins_r.h};
    out.AddShadowedPanel(dynamic_coins, MakeCardStyle(7.0F), 8.0F, 0.24F);
    out.AddFlatRect(UiRect{dynamic_coins.x + 9.0F, dynamic_coins.y + 7.5F, 11.0F, 11.0F},
                    kAccentGold, 3.0F, UiColor{0.68F, 0.48F, 0.14F, 1.0F}, 1.0F);
    out.AddText(font, FontStyle::kSmall, dynamic_coins.x + 25.0F,
                dynamic_coins.y + 5.0F, coin_str, kTextGold);
    if (!modal_active && dynamic_coins.Contains(ctx.mouse_x, ctx.mouse_y) &&
        top_micro_tip.empty()) {
        top_micro_tip = "Wallet coins (spend at Trade Portal)";
        top_micro_anchor = dynamic_coins;
    }

    if (ctx.lan_hosting || ctx.lan_connected || ctx.lan_connecting) {
        char lan_buf[48];
        if (ctx.lan_hosting) {
            std::snprintf(lan_buf, sizeof(lan_buf), "Host :%u · %dp",
                          static_cast<unsigned>(ctx.lan_port),
                          ctx.lan_player_count);
        } else if (ctx.lan_connected) {
            std::snprintf(lan_buf, sizeof(lan_buf), "LAN %d ms · %dp",
                          ctx.lan_rtt_ms, ctx.lan_player_count);
        } else {
            std::snprintf(lan_buf, sizeof(lan_buf), "LAN connecting...");
        }
        const float lw =
            std::max(108.0F, font.MeasureText(FontStyle::kSmall, lan_buf) + 30.0F);
        const UiRect lan_r{dynamic_coins.x - lw - 8.0F, coins_r.y, lw, coins_r.h};
        UiRectStyle lan_st = MakeCardStyle(7.0F);
        lan_st.border_color = ctx.lan_connecting
                                  ? kAccentGold.WithAlpha(0.85F)
                                  : kTextEmerald.WithAlpha(0.75F);
        out.AddShadowedPanel(lan_r, lan_st, 8.0F, 0.24F);
        out.AddFlatRect(UiRect{lan_r.x + 9.0F, lan_r.y + 9.5F, 7.0F, 7.0F},
                        ctx.lan_connecting ? kTextGold : kTextEmerald, 2.0F);
        out.AddText(font, FontStyle::kSmall, lan_r.x + 21.0F, lan_r.y + 5.0F,
                    lan_buf,
                    ctx.lan_connecting ? kTextGold : kTextEmerald);
    }

    // 3. Compact Profile Drawer (only when open & no centered modal active).
    if (profile_open_ && !modal_active) {
        const ProfileLayout p = ComputeProfileLayout(portrait_count);
        out.AddShadowedPanel(p.panel, MakeCardStyle(9.0F), 14.0F, 0.34F);

        const UiColor mood_col =
            (stats.happiness >= 65.0F)
                ? kTextEmerald
                : ((stats.happiness >= 30.0F) ? kTextGold : kTextCoral);
        const std::string p_name = worker.Appearance().name;
        out.AddText(font, FontStyle::kBody, p.panel.x + 14.0F, p.panel.y + 10.0F,
                    p_name, kTextPrimary);
        const float nw = font.MeasureText(FontStyle::kBody, p_name);
        out.AddFlatRect(UiRect{p.panel.x + 14.0F + nw + 6.0F, p.panel.y + 18.0F, 3.0F, 3.0F},
                        kTextMuted, 1.0F);
        out.AddText(font, FontStyle::kBody, p.panel.x + 14.0F + nw + 15.0F,
                    p.panel.y + 10.0F, FormatTitleCase(StatusText(stats)), mood_col);
        out.AddFlatRect(UiRect{p.panel.x + 14.0F, p.panel.y + 34.0F, p.panel.w - 28.0F, 1.0F},
                        kDividerColor);

        struct StatRow {
            const char* label;
            float val;
            UiColor top;
            UiColor bot;
        };
        const std::array<StatRow, 5> rows = {{
            {"Health", stats.health, {0.94F, 0.34F, 0.34F, 1.0F}, {0.74F, 0.18F, 0.22F, 1.0F}},
            {"Happiness", stats.happiness, {0.34F, 0.88F, 0.46F, 1.0F}, {0.18F, 0.66F, 0.30F, 1.0F}},
            {"Hunger", stats.hunger, {0.96F, 0.64F, 0.24F, 1.0F}, {0.78F, 0.44F, 0.14F, 1.0F}},
            {"Energy", stats.energy, {0.30F, 0.78F, 0.98F, 1.0F}, {0.16F, 0.56F, 0.82F, 1.0F}},
            {"Environ", stats.environment, {0.58F, 0.86F, 0.96F, 1.0F}, {0.34F, 0.66F, 0.82F, 1.0F}},
        }};
        for (int i = 0; i < 5; ++i) {
            const float ry = p.panel.y + 42.0F + static_cast<float>(i) * 20.0F;
            out.AddText(font, FontStyle::kSmall, p.panel.x + 14.0F, ry,
                        rows[static_cast<std::size_t>(i)].label, kTextSecondary);
            out.AddPillBar(UiRect{p.panel.x + 88.0F, ry + 3.0F, 158.0F, 9.0F},
                           rows[static_cast<std::size_t>(i)].val / 100.0F,
                           rows[static_cast<std::size_t>(i)].top,
                           rows[static_cast<std::size_t>(i)].bot,
                           UiColor{0.05F, 0.07F, 0.12F, 0.90F}, 2.5F);
        }

        char warm_buf[24];
        std::snprintf(warm_buf, sizeof(warm_buf), "Warmth %d%%",
                      static_cast<int>(std::round(worker.Items().TotalWarmth() * 100.0F)));
        char tc_buf[32];
        std::snprintf(tc_buf, sizeof(tc_buf), "Time Crystals: %d",
                      worker.Items().CountItem(ItemId::kTimeCrystal));
        out.AddText(font, FontStyle::kSmall, p.panel.x + 14.0F, p.panel.y + 146.0F,
                    warm_buf, kTextSecondary);
        out.AddTextRight(font, FontStyle::kSmall, p.panel.x + p.panel.w - 14.0F,
                         p.panel.y + 146.0F, tc_buf, kAccentCyan);

        const bool resting = worker.IsRestingOrMeditating();
        out.AddRect(p.eat_btn,
                    MakeGreenButtonStyle(p.eat_btn.Contains(ctx.mouse_x, ctx.mouse_y), true));
        out.AddTextCentered(font, FontStyle::kBody, p.eat_btn, "Eat", kTextPrimary);

        out.AddRect(p.sleep_btn,
                    MakeButtonStyle(p.sleep_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    resting, false, false, 7.0F));
        out.AddTextCentered(font, FontStyle::kBody, p.sleep_btn,
                            resting ? "Wake Up" : "Sleep",
                            resting ? kTextGold : kTextPrimary);

        out.AddRect(p.med_btn,
                    MakeButtonStyle(p.med_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    false, false, false, 7.0F));
        out.AddTextCentered(font, FontStyle::kBody, p.med_btn, "Meditate", kTextPrimary);

        out.AddRect(p.style_btn,
                    MakeButtonStyle(p.style_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    false, false, false, 7.0F));
        out.AddTextCentered(font, FontStyle::kBody, p.style_btn, "Style", kTextPrimary);
    }

    // 4. Bottom Dock (Bag + 7 Hotbar Slots + Temporary Basket Drawer when No Modal Active).
    SlotRef hovered_slot{};
    const bool has_hovered_slot = FindHoveredSlot(
        ctx.mouse_x, ctx.mouse_y, win_width, win_height, inventory_open_,
        modal_active, worker, hovered_slot);

    const int active_p = worker.Items().ActivePrimary();
    const int active_s = worker.Items().ActiveSubSlot();
    const bool basket_open =
        !modal_active &&
        (worker.Items().Slot(active_p).item.id == ItemId::kBasket);

    if (!inventory_open_) {
        const UiRect bag_r = BagDockBtnRect(win_width, win_height);
        DrawBagDockButton(out, font, bag_r, inventory_open_,
                          !modal_active && bag_r.Contains(ctx.mouse_x, ctx.mouse_y));

        for (int i = 0; i < kPrimarySlotCount; ++i) {
            const SlotRef ref{SlotRef::Kind::kPrimary, i, -1, WearableSlot::kHead};
            const PrimarySlot& ps = worker.Items().Slot(i);
            const bool selected = (i == active_p && active_s < 0);
            const bool hov =
                (!modal_active && has_hovered_slot && hovered_slot == ref);
            const bool mov = (has_moving_slot_ && moving_slot_ == ref);
            const int b_used =
                (ps.item.id == ItemId::kBasket) ? CountBasketUsed(ps) : -1;
            DrawItemSlot(out, font, HotbarSlotRect(win_width, win_height, i),
                         ps.item, selected, i + 1, hov, mov, b_used);
        }

        if (basket_open) {
            for (int s = 0; s < kBasketSubSlotCount; ++s) {
                const SlotRef ref{SlotRef::Kind::kBasketSub, active_p, s,
                                  WearableSlot::kHead};
                const bool hov = (has_hovered_slot && hovered_slot == ref);
                const bool mov = (has_moving_slot_ && moving_slot_ == ref);
                DrawItemSlot(
                    out, font, BasketSubSlotRect(win_width, win_height, active_p, s),
                    worker.Items().Slot(active_p).basket_slots[static_cast<std::size_t>(s)],
                    active_s == s, -1, hov, mov);
            }
        }

        if (!modal_active && worker.Items().ActiveItemId() == ItemId::kPaintBucket) {
            const UiRect pbar = PaintBarRect(win_width, win_height);
            const UiRect pprev = PaintPrevBtnRect(win_width, win_height);
            const UiRect pnext = PaintNextBtnRect(win_width, win_height);
            const std::uint8_t pid = worker.SelectedPaintColor();
            const PaintRgb pc = PaintColorRgb(pid);

            out.AddShadowedPanel(pbar, MakeCardStyle(7.0F), 8.0F, 0.25F);
            out.AddRect(pprev,
                        MakeButtonStyle(pprev.Contains(ctx.mouse_x, ctx.mouse_y),
                                        false, false, false, 6.0F));
            out.AddTextCentered(font, FontStyle::kBody, pprev, "<", kTextPrimary);

            out.AddFlatRect(UiRect{pbar.x + 32.0F, pbar.y + 6.0F, 16.0F, 16.0F},
                            UiColor{pc.r, pc.g, pc.b, 1.0F}, 4.0F,
                            UiColor{1.0F, 1.0F, 1.0F, 0.35F}, 1.0F);
            char pbuf[24];
            std::snprintf(pbuf, sizeof(pbuf), "#%d", static_cast<int>(pid));
            out.AddText(font, FontStyle::kSmall, pbar.x + 54.0F, pbar.y + 6.0F, pbuf,
                        kTextPrimary);

            out.AddRect(pnext,
                        MakeButtonStyle(pnext.Contains(ctx.mouse_x, ctx.mouse_y),
                                        false, false, false, 6.0F));
            out.AddTextCentered(font, FontStyle::kBody, pnext, ">", kTextPrimary);
        }
    }

    // 5. Contextual Hover Tooltip, Micro Chrome Tooltip, or Fading Held-Item Caption.
    if (!modal_active) {
        if (!top_micro_tip.empty()) {
            const float tw =
                font.MeasureText(FontStyle::kSmall, top_micro_tip) + 22.0F;
            const float tx = std::clamp(
                top_micro_anchor.x + (top_micro_anchor.w - tw) * 0.5F,
                12.0F,
                static_cast<float>(win_width) - tw - 12.0F);
            const UiRect mr{SnapPx(tx), SnapPx(top_micro_anchor.y + top_micro_anchor.h + 6.0F),
                            SnapPx(tw), 24.0F};
            out.AddShadowedPanel(mr, MakeCardStyle(6.0F), 8.0F, 0.26F);
            out.AddTextCentered(font, FontStyle::kSmall, mr, top_micro_tip, kTextPrimary);
        }

        const float base_y =
            basket_open ? BasketSubSlotRect(win_width, win_height, active_p, 0).y
                        : HotbarSlotRect(win_width, win_height, 0).y;
        std::string tip_title;
        std::string tip_sub;
        float tip_alpha = 1.0F;

        if (has_hovered_slot) {
            const ItemStack hs = worker.Items().GetSlotStack(hovered_slot);
            if (hs.Empty()) {
                tip_title = "Empty Slot";
                tip_sub = "Click to select bare hand";
            } else {
                const ItemInfo& info = GetItemInfo(hs.id);
                tip_title = (hs.count > 1)
                                ? (std::string(info.name) + " \xC3\x97" +
                                   std::to_string(hs.count))
                                : std::string(info.name);
                tip_sub = DescribeItemCategory(info, hs.id);
            }
        } else if (!ctx.hovered_entity_title.empty()) {
            tip_title = FormatTitleCase(ctx.hovered_entity_title);
            tip_sub = FormatTitleCase(ctx.hovered_entity_hint);
        } else if (ctx.has_world_hover && !ctx.world_hover_title.empty()) {
            tip_title = FormatTitleCase(ctx.world_hover_title);
            tip_sub = FormatTitleCase(ctx.world_hover_hint);
        } else if (held_caption_timer_ > 0.0F && !held_caption_text_.empty()) {
            tip_title = held_caption_text_;
            tip_alpha = std::min(1.0F, held_caption_timer_ / 0.55F);
        }

        if (!tip_title.empty()) {
            const float title_w = font.MeasureText(FontStyle::kBody, tip_title);
            const float sub_w =
                tip_sub.empty() ? 0.0F : font.MeasureText(FontStyle::kSmall, tip_sub);
            const float card_w = std::clamp(std::max(title_w, sub_w) + 32.0F,
                                            136.0F,
                                            static_cast<float>(win_width) - 32.0F);
            const float card_h = tip_sub.empty() ? 30.0F : 48.0F;
            const UiRect tip_r{
                SnapPx((static_cast<float>(win_width) - card_w) * 0.5F),
                SnapPx(base_y - card_h - 10.0F),
                card_w,
                card_h};
            UiRectStyle ts = MakeCardStyle(8.0F);
            ts.top_color = ts.top_color.ScaledAlpha(tip_alpha);
            ts.bottom_color = ts.bottom_color.ScaledAlpha(tip_alpha);
            ts.border_color = ts.border_color.ScaledAlpha(tip_alpha);
            out.AddShadow(tip_r, 8.0F, 12.0F, 4.0F, 0.28F * tip_alpha);
            out.AddRect(tip_r, ts);

            if (tip_sub.empty()) {
                out.AddTextCentered(font, FontStyle::kBody, tip_r, tip_title,
                                    kTextPrimary.WithAlpha(tip_alpha));
            } else {
                out.AddTextCentered(font, FontStyle::kBody,
                                    UiRect{tip_r.x, tip_r.y + 5.0F, tip_r.w, 20.0F},
                                    tip_title, kTextGold.WithAlpha(tip_alpha));
                out.AddTextCentered(font, FontStyle::kSmall,
                                    UiRect{tip_r.x, tip_r.y + 25.0F, tip_r.w, 16.0F},
                                    tip_sub, kTextSecondary.WithAlpha(tip_alpha));
            }
        }
    }

    // 6. Dimmed Backdrop Scrim Behind Any Centered Modal.
    if (modal_active) {
        out.AddFlatRect(UiRect{0.0F, 0.0F, static_cast<float>(win_width),
                               static_cast<float>(win_height)},
                        UiColor{0.02F, 0.03F, 0.06F, 0.58F});
    }

    // 7a. Inventory & Equipment Modal.
    if (inventory_open_) {
        const InventoryLayout inv = ComputeInventoryLayout(win_width, win_height, worker);
        out.AddShadowedPanel(inv.panel, MakeModalStyle(), 22.0F, 0.48F);
        out.AddText(font, FontStyle::kTitle, inv.panel.x + 20.0F, inv.panel.y + 12.0F,
                    "Inventory & Equipment", kTextPrimary);
        DrawCloseBtn(out, font, inv.close_btn,
                     inv.close_btn.Contains(ctx.mouse_x, ctx.mouse_y));
        out.AddFlatRect(UiRect{inv.panel.x + 18.0F, inv.panel.y + 46.0F,
                               inv.panel.w - 36.0F, 1.0F},
                        kDividerColor);

        out.AddText(font, FontStyle::kSmall, inv.panel.x + 18.0F, inv.panel.y + 56.0F,
                    "Wearables", kTextSecondary);
        out.AddText(font, FontStyle::kSmall, inv.panel.x + 210.0F, inv.panel.y + 56.0F,
                    "Hotbar (1-7)", kTextSecondary);

        // Vertical divider separating Wearables from Hotbar & Baskets.
        out.AddFlatRect(UiRect{inv.panel.x + 194.0F, inv.panel.y + 56.0F, 1.0F,
                               inv.panel.h - 94.0F},
                        kDividerColor);

        constexpr std::array<WearableSlot, 4> kWSlots = {{
            WearableSlot::kHead,
            WearableSlot::kTorso,
            WearableSlot::kLegs,
            WearableSlot::kFeet,
        }};
        constexpr std::array<const char*, 4> kWNames = {{"Head", "Body", "Legs", "Feet"}};
        int equipped_count = 0;
        for (int w = 0; w < 4; ++w) {
            const SlotRef ref{SlotRef::Kind::kWearable, 0, -1, kWSlots[w]};
            const UiRect r = inv.EquipRect(w);
            const ItemStack ws = worker.Items().Wearable(kWSlots[w]);
            if (!ws.Empty()) {
                ++equipped_count;
            }
            const bool hov = (has_hovered_slot && hovered_slot == ref);
            const bool mov = (has_moving_slot_ && moving_slot_ == ref);
            DrawItemSlot(out, font, r, ws, false, -1, hov, mov);
            out.AddText(font, FontStyle::kSmall, r.x + 56.0F, r.y + 15.0F,
                        ws.Empty() ? kWNames[w] : GetItemInfo(ws.id).name,
                        ws.Empty() ? kTextMuted : kTextEmerald);
        }

        for (int i = 0; i < kPrimarySlotCount; ++i) {
            const SlotRef ref{SlotRef::Kind::kPrimary, i, -1, WearableSlot::kHead};
            const PrimarySlot& ps = worker.Items().Slot(i);
            const bool sel = (i == active_p && active_s < 0);
            const bool hov = (has_hovered_slot && hovered_slot == ref);
            const bool mov = (has_moving_slot_ && moving_slot_ == ref);
            const int b_used =
                (ps.item.id == ItemId::kBasket) ? CountBasketUsed(ps) : -1;
            DrawItemSlot(out, font, inv.InvPrimaryRect(i), ps.item, sel, i + 1, hov,
                         mov, b_used);
        }

        out.AddText(font, FontStyle::kSmall, inv.panel.x + 210.0F, inv.panel.y + 138.0F,
                    "Baskets", kTextSecondary);
        int row = 0;
        for (int i = 0; i < kPrimarySlotCount && row < 3; ++i) {
            const PrimarySlot& ps = worker.Items().Slot(i);
            if (ps.item.id != ItemId::kBasket) {
                continue;
            }
            char b_lbl[16];
            std::snprintf(b_lbl, sizeof(b_lbl), "Slot %d", i + 1);
            out.AddText(font, FontStyle::kSmall, inv.panel.x + 210.0F,
                        inv.panel.y + 178.0F + static_cast<float>(row) * 56.0F, b_lbl,
                        kTextGold);
            for (int s = 0; s < kBasketSubSlotCount; ++s) {
                const SlotRef ref{SlotRef::Kind::kBasketSub, i, s, WearableSlot::kHead};
                const bool sel = (i == active_p && s == active_s);
                const bool hov = (has_hovered_slot && hovered_slot == ref);
                const bool mov = (has_moving_slot_ && moving_slot_ == ref);
                DrawItemSlot(out, font, inv.InvBasketSubRect(row, s),
                             ps.basket_slots[static_cast<std::size_t>(s)], sel, -1, hov,
                             mov);
            }
            ++row;
        }
        if (row == 0) {
            out.AddText(font, FontStyle::kSmall, inv.panel.x + 210.0F,
                        inv.panel.y + 166.0F,
                        "Place a Basket in your hotbar to store extra stacks.", kTextMuted);
        }

        if (row <= 1) {
            const UiRect sum_box{inv.panel.x + 210.0F, inv.panel.y + 228.0F, 360.0F, 76.0F};
            out.AddFlatRect(sum_box, UiColor{0.05F, 0.08F, 0.14F, 0.85F}, 8.0F,
                            UiColor{0.34F, 0.44F, 0.62F, 0.35F}, 1.0F);
            char eq_s[32];
            std::snprintf(eq_s, sizeof(eq_s), "Equipped Gear: %d / 4", equipped_count);
            char wm_s[24];
            std::snprintf(wm_s, sizeof(wm_s), "Warmth: %d%%",
                          static_cast<int>(std::round(worker.Items().TotalWarmth() * 100.0F)));
            out.AddText(font, FontStyle::kBody, sum_box.x + 14.0F, sum_box.y + 12.0F,
                        eq_s, kTextPrimary);
            out.AddTextRight(font, FontStyle::kBody, sum_box.x + sum_box.w - 14.0F,
                             sum_box.y + 12.0F, wm_s, kTextEmerald);

            std::string sub_info = "Hover a slot to inspect its item details.";
            if (has_hovered_slot) {
                const ItemStack hs = worker.Items().GetSlotStack(hovered_slot);
                if (!hs.Empty()) {
                    sub_info = DescribeItemCategory(GetItemInfo(hs.id), hs.id);
                } else {
                    sub_info = "Empty slot - click with an item selected to store.";
                }
            }
            out.AddText(font, FontStyle::kSmall, sum_box.x + 14.0F, sum_box.y + 42.0F,
                        sub_info, kTextSecondary);
        }

        std::string inv_footer;
        UiColor footer_col = kTextSecondary;
        if (has_moving_slot_) {
            const ItemStack ms = worker.Items().GetSlotStack(moving_slot_);
            inv_footer = std::string("Moving ") + GetItemInfo(ms.id).name +
                         " - Click any slot to swap or stack";
            footer_col = kTextGold;
        } else if (has_hovered_slot) {
            const ItemStack hs = worker.Items().GetSlotStack(hovered_slot);
            if (!hs.Empty()) {
                inv_footer = std::string(GetItemInfo(hs.id).name) +
                             (hs.count > 1 ? " \xC3\x97" + std::to_string(hs.count) : "") +
                             " - Left-click to move, Right-click to equip or eat";
                footer_col = kTextPrimary;
            } else {
                inv_footer = "Empty slot - Left-click with an item selected to store";
            }
        } else {
            inv_footer = "Left-click to move or swap - Right-click to equip or eat";
        }
        out.AddText(font, FontStyle::kSmall, inv.panel.x + 20.0F,
                    inv.panel.y + inv.panel.h - 24.0F, inv_footer, footer_col);
    }

    // 7b. Settings Modal (LAN Multiplayer, Storage, Preferences & Game Mode).
    if (pause_menu_open_) {
        const PauseLayout p = ComputePauseLayout(win_width, win_height);
        out.AddShadowedPanel(p.panel, MakeModalStyle(), 22.0F, 0.48F);
        out.AddText(font, FontStyle::kTitle, p.panel.x + 20.0F, p.panel.y + 12.0F,
                    "Settings", kTextPrimary);
        DrawCloseBtn(out, font, p.close_btn,
                     p.close_btn.Contains(ctx.mouse_x, ctx.mouse_y));
        out.AddFlatRect(UiRect{p.panel.x + 20.0F, p.panel.y + 46.0F,
                               p.panel.w - 40.0F, 1.0F},
                        kDividerColor);

        const bool lan_active = (ctx.lan_hosting || ctx.lan_connected);
        out.AddRect(p.lan_btn,
                    MakeButtonStyle(p.lan_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    lan_active, false, false, 7.0F));
        out.AddFlatRect(UiRect{p.lan_btn.x + 12.0F, p.lan_btn.y + 13.5F, 7.0F, 7.0F},
                        lan_active ? kTextEmerald : kTextMuted, 2.0F);
        out.AddText(font, FontStyle::kBody, p.lan_btn.x + 26.0F, p.lan_btn.y + 7.0F,
                    "LAN Multiplayer", kTextPrimary);
        DrawKeycapBadgeRight(out, font, p.lan_btn, lan_active ? "Live" : "UDP");

        out.AddText(font, FontStyle::kSmall, p.panel.x + 20.0F, p.panel.y + 100.0F,
                    "World Storage", kTextSecondary);
        out.AddRect(p.save_btn,
                    MakeButtonStyle(p.save_btn.Contains(ctx.mouse_x, ctx.mouse_y)));
        out.AddText(font, FontStyle::kBody, p.save_btn.x + 14.0F, p.save_btn.y + 7.0F,
                    "Save World", kTextPrimary);
        DrawKeycapBadgeRight(out, font, p.save_btn, "F5");

        out.AddRect(p.load_btn,
                    MakeButtonStyle(p.load_btn.Contains(ctx.mouse_x, ctx.mouse_y)));
        out.AddText(font, FontStyle::kBody, p.load_btn.x + 14.0F, p.load_btn.y + 7.0F,
                    "Load World", kTextPrimary);
        DrawKeycapBadgeRight(out, font, p.load_btn, "F9");

        out.AddText(font, FontStyle::kSmall, p.panel.x + 20.0F, p.panel.y + 164.0F,
                    "Preferences", kTextSecondary);
        out.AddRect(p.audio_btn,
                    MakeButtonStyle(p.audio_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    !ctx.audio_muted));
        out.AddFlatRect(UiRect{p.audio_btn.x + 12.0F, p.audio_btn.y + 12.5F, 7.0F, 7.0F},
                        ctx.audio_muted ? kTextMuted : kTextEmerald, 2.0F);
        out.AddTextCentered(
            font, FontStyle::kBody,
            UiRect{p.audio_btn.x + 16.0F, p.audio_btn.y, p.audio_btn.w - 20.0F,
                   p.audio_btn.h},
            ctx.audio_muted ? "Audio: Muted" : "Audio: On",
            ctx.audio_muted ? kTextSecondary : kTextPrimary);

        const bool inf_hp = (ctx.rules != nullptr && ctx.rules->infinite_health);
        out.AddRect(p.inf_hp_btn,
                    MakeButtonStyle(p.inf_hp_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    inf_hp));
        out.AddFlatRect(UiRect{p.inf_hp_btn.x + 12.0F, p.inf_hp_btn.y + 12.5F, 7.0F, 7.0F},
                        inf_hp ? kTextGold : kTextMuted, 2.0F);
        out.AddTextCentered(
            font, FontStyle::kBody,
            UiRect{p.inf_hp_btn.x + 16.0F, p.inf_hp_btn.y, p.inf_hp_btn.w - 20.0F,
                   p.inf_hp_btn.h},
            inf_hp ? "Infinite HP: On" : "Infinite HP: Off",
            inf_hp ? kTextGold : kTextPrimary);

        out.AddRect(p.cam_mode_btn,
                    MakeButtonStyle(p.cam_mode_btn.Contains(ctx.mouse_x, ctx.mouse_y)));
        out.AddText(font, FontStyle::kBody, p.cam_mode_btn.x + 14.0F,
                    p.cam_mode_btn.y + 6.0F, "Hide HUD Camera Mode", kTextPrimary);
        DrawKeycapBadgeRight(out, font, p.cam_mode_btn, "F2");

        out.AddText(font, FontStyle::kSmall, p.panel.x + 20.0F, p.panel.y + 264.0F,
                    "Game Mode", kTextSecondary);
        const GameMode cur_mode =
            (ctx.rules != nullptr) ? ctx.rules->mode : GameMode::kNormal;
        out.AddRect(p.mode_normal_btn,
                    MakeButtonStyle(p.mode_normal_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    cur_mode == GameMode::kNormal));
        out.AddTextCentered(font, FontStyle::kBody, p.mode_normal_btn, "Normal",
                            (cur_mode == GameMode::kNormal) ? kTextGold : kTextPrimary);

        out.AddRect(p.mode_expert_btn,
                    MakeButtonStyle(p.mode_expert_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    cur_mode == GameMode::kExpert));
        out.AddTextCentered(font, FontStyle::kBody, p.mode_expert_btn, "Expert",
                            (cur_mode == GameMode::kExpert) ? kTextGold : kTextPrimary);

        out.AddRect(p.mode_free_btn,
                    MakeButtonStyle(p.mode_free_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    cur_mode == GameMode::kCustom));
        out.AddTextCentered(font, FontStyle::kBody, p.mode_free_btn, "Free Trade",
                            (cur_mode == GameMode::kCustom) ? kTextGold : kTextPrimary);

        out.AddFlatRect(UiRect{p.panel.x + 20.0F, p.panel.y + 332.0F,
                               p.panel.w - 40.0F, 1.0F},
                        kDividerColor);

        out.AddRect(p.controls_btn,
                    MakeButtonStyle(p.controls_btn.Contains(ctx.mouse_x, ctx.mouse_y)));
        out.AddText(font, FontStyle::kBody, p.controls_btn.x + 14.0F,
                    p.controls_btn.y + 6.0F, "Controls & Quick Guide", kTextPrimary);
        DrawKeycapBadgeRight(out, font, p.controls_btn, "H");

        out.AddRect(p.exit_btn,
                    MakeButtonStyle(p.exit_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    false, true));
        out.AddTextCentered(font, FontStyle::kBody, p.exit_btn, "Exit Game",
                            kTextPrimary);
    }

    // 7b-2. LAN Multiplayer (UDP) Modal.
    if (lan_menu_open_) {
        const LanLayout l = ComputeLanLayout(win_width, win_height);
        out.AddShadowedPanel(l.panel, MakeModalStyle(), 22.0F, 0.48F);
        out.AddText(font, FontStyle::kTitle, l.panel.x + 20.0F, l.panel.y + 12.0F,
                    "LAN Multiplayer", kTextPrimary);
        DrawCloseBtn(out, font, l.close_btn,
                     l.close_btn.Contains(ctx.mouse_x, ctx.mouse_y));
        out.AddFlatRect(UiRect{l.panel.x + 20.0F, l.panel.y + 46.0F,
                               l.panel.w - 40.0F, 1.0F},
                        kDividerColor);

        out.AddFlatRect(l.status_box, UiColor{0.05F, 0.08F, 0.14F, 0.90F}, 7.0F,
                        UiColor{0.34F, 0.44F, 0.62F, 0.38F}, 1.0F);
        char status_buf[72];
        UiColor pip_col = kTextMuted;
        if (ctx.lan_hosting) {
            std::snprintf(status_buf, sizeof(status_buf),
                          "Hosting UDP :%u (%d players connected)",
                          static_cast<unsigned>(ctx.lan_port), ctx.lan_player_count);
            pip_col = kTextEmerald;
        } else if (ctx.lan_connected) {
            std::snprintf(status_buf, sizeof(status_buf),
                          "Connected (%d ms latency, %d players)",
                          ctx.lan_rtt_ms, ctx.lan_player_count);
            pip_col = kTextEmerald;
        } else if (ctx.lan_connecting) {
            std::snprintf(status_buf, sizeof(status_buf),
                          "Connecting to LAN server...");
            pip_col = kTextGold;
        } else {
            std::snprintf(status_buf, sizeof(status_buf),
                          "Offline (Singleplayer mode)");
        }
        out.AddFlatRect(UiRect{l.status_box.x + 12.0F, l.status_box.y + 12.5F, 7.0F, 7.0F},
                        pip_col, 2.0F);
        out.AddText(font, FontStyle::kSmall, l.status_box.x + 26.0F,
                    l.status_box.y + 8.0F, status_buf, kTextPrimary);

        out.AddRect(
            l.host_btn,
            ctx.lan_hosting
                ? MakeButtonStyle(l.host_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                  false, true, false, 7.0F)
                : MakeGreenButtonStyle(l.host_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                       true));
        out.AddTextCentered(font, FontStyle::kBody, l.host_btn,
                            ctx.lan_hosting ? "Stop Hosting" : "Host LAN Game",
                            kTextPrimary);

        out.AddRect(l.scan_btn,
                    MakeButtonStyle(l.scan_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    false, false, false, 7.0F));
        out.AddTextCentered(font, FontStyle::kBody, l.scan_btn, "Scan LAN Servers",
                            kTextPrimary);

        out.AddText(font, FontStyle::kSmall, l.panel.x + 20.0F, l.panel.y + 144.0F,
                    "Discovered LAN Games (Click to Join)", kTextSecondary);

        const int srv_count =
            (ctx.lan_servers != nullptr)
                ? static_cast<int>(std::min<std::size_t>(4U, ctx.lan_servers->size()))
                : 0;
        for (int i = 0; i < 4; ++i) {
            const UiRect sr = l.ServerRowRect(i);
            if (i < srv_count) {
                const LanServerInfo& s = (*ctx.lan_servers)[static_cast<std::size_t>(i)];
                const bool hov = sr.Contains(ctx.mouse_x, ctx.mouse_y);
                out.AddRect(sr, MakeButtonStyle(hov, false, false, false, 7.0F));
                char left_txt[64];
                std::snprintf(left_txt, sizeof(left_txt), "%s · %s · %u players",
                              s.server_name.c_str(), s.mode_name.c_str(),
                              static_cast<unsigned>(s.player_count));
                out.AddText(font, FontStyle::kSmall, sr.x + 12.0F, sr.y + 7.0F,
                            left_txt, kTextPrimary);
                out.AddTextRight(font, FontStyle::kSmall, sr.x + sr.w - 12.0F,
                                 sr.y + 7.0F, s.address.ToString(), kAccentSky);
            } else {
                out.AddFlatRect(sr, UiColor{0.06F, 0.08F, 0.14F, 0.65F}, 7.0F,
                                UiColor{0.26F, 0.34F, 0.48F, 0.32F}, 1.0F);
                if (i == 0 && srv_count == 0) {
                    out.AddText(font, FontStyle::kSmall, sr.x + 12.0F, sr.y + 7.0F,
                                "No LAN servers found yet - click Scan to refresh.",
                                kTextMuted);
                }
            }
        }

        out.AddText(font, FontStyle::kSmall, l.panel.x + 20.0F, l.panel.y + 304.0F,
                    "Direct Connect", kTextSecondary);
        UiRectStyle ip_st;
        ip_st.top_color = lan_ip_editing_ ? UiColor{0.12F, 0.18F, 0.28F, 0.98F}
                                          : UiColor{0.06F, 0.09F, 0.15F, 0.95F};
        ip_st.bottom_color = ip_st.top_color;
        ip_st.border_color =
            lan_ip_editing_ ? kAccentGold : UiColor{0.38F, 0.48F, 0.66F, 0.52F};
        ip_st.border_width = lan_ip_editing_ ? 1.6F : 1.0F;
        ip_st.radius = 7.0F;
        ip_st.top_highlight = 0.04F;
        out.AddRect(l.ip_box, ip_st);
        const std::string ip_disp =
            ctx.lan_direct_ip + (lan_ip_editing_ ? "_" : "");
        out.AddText(font, FontStyle::kSmall, l.ip_box.x + 12.0F, l.ip_box.y + 8.0F,
                    ip_disp, kTextPrimary);

        out.AddRect(l.join_ip_btn,
                    MakeGreenButtonStyle(l.join_ip_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                         true));
        out.AddTextCentered(font, FontStyle::kBody, l.join_ip_btn, "Join IP",
                            kTextPrimary);

        const bool can_disc = (ctx.lan_connected || ctx.lan_connecting);
        out.AddRect(
            l.disconnect_btn,
            MakeButtonStyle(can_disc && l.disconnect_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                            false, can_disc, !can_disc, 7.0F));
        out.AddTextCentered(font, FontStyle::kBody, l.disconnect_btn,
                            "Disconnect to Singleplayer",
                            can_disc ? kTextPrimary : kTextMuted);
    }

    // 7c. 2-Column Uniform Keycap Controls Modal.
    if (help_open_) {
        const HelpLayout h = ComputeHelpLayout(win_width, win_height);
        out.AddShadowedPanel(h.panel, MakeModalStyle(), 22.0F, 0.48F);
        out.AddText(font, FontStyle::kTitle, h.panel.x + 20.0F, h.panel.y + 12.0F,
                    "Controls & Quick Guide", kTextPrimary);
        DrawCloseBtn(out, font, h.close_btn,
                     h.close_btn.Contains(ctx.mouse_x, ctx.mouse_y));
        out.AddFlatRect(UiRect{h.panel.x + 20.0F, h.panel.y + 46.0F,
                               h.panel.w - 40.0F, 1.0F},
                        kDividerColor);

        struct Binding {
            const char* key;
            const char* desc;
        };
        constexpr std::array<Binding, 8> kLeftBindings = {{
            {"LMB", "Move, mine, place, attack"},
            {"Drag", "Pan camera across world"},
            {"RMB", "Open station, sleep, feed"},
            {"Wheel", "Zoom smoothly to map"},
            {"I / Tab", "Open inventory & gear"},
            {"1 - 7", "Select hotbar slot"},
            {"Q", "Cycle basket sub-slot"},
            {"[ / ]", "Cycle paint colors"},
        }};
        constexpr std::array<Binding, 8> kRightBindings = {{
            {"P", "Toggle worker stats"},
            {"E", "Eat first available food"},
            {"Z / M", "Sleep / Meditate"},
            {"X / G", "Clear queue / Next worker"},
            {"F / C", "Follow cam / Recenter"},
            {"T", "Hold to fast-forward time"},
            {"F5 / F9", "Save / Load world"},
            {"F2 / Esc", "Hide HUD / Close panel"},
        }};

        auto draw_col = [&](float col_x, const char* heading,
                            const std::array<Binding, 8>& items, int split_idx,
                            const char* heading2) {
            float cy = h.panel.y + 56.0F;
            out.AddText(font, FontStyle::kBody, col_x, cy, heading, kTextGold);
            cy += 24.0F;
            constexpr float kCapW = 72.0F;
            for (int idx = 0; idx < 8; ++idx) {
                if (idx == split_idx && heading2 != nullptr) {
                    cy += 8.0F;
                    out.AddText(font, FontStyle::kBody, col_x, cy, heading2, kTextGold);
                    cy += 24.0F;
                }
                const Binding& b = items[static_cast<std::size_t>(idx)];
                const UiRect cap{col_x, cy, kCapW, 24.0F};
                out.AddFlatRect(cap, UiColor{0.14F, 0.19F, 0.29F, 0.96F}, 5.0F,
                                UiColor{0.44F, 0.56F, 0.76F, 0.65F}, 1.0F);
                out.AddTextCentered(font, FontStyle::kSmall, cap, b.key, kTextPrimary);
                out.AddText(font, FontStyle::kSmall, col_x + kCapW + 12.0F, cy + 4.0F,
                            b.desc, kTextSecondary);
                cy += 30.0F;
            }
        };

        draw_col(h.panel.x + 20.0F, "Mouse & Inventory", kLeftBindings, 4,
                 "Slots & Painting");
        draw_col(h.panel.x + h.panel.w * 0.50F + 12.0F, "Survival & Needs",
                 kRightBindings, 4, "Camera & World");
    }

    // 7d. 16-Slot Container Modal.
    if (container_open_ && ctx.storage != nullptr) {
        const ContainerLayout cl = ComputeContainerLayout(win_width, win_height);
        out.AddShadowedPanel(cl.panel, MakeModalStyle(), 22.0F, 0.48F);
        out.AddText(font, FontStyle::kTitle, cl.panel.x + 20.0F, cl.panel.y + 12.0F,
                    FormatTitleCase(MidgroundName(container_type_)), kTextPrimary);
        DrawCloseBtn(out, font, cl.close_btn,
                     cl.close_btn.Contains(ctx.mouse_x, ctx.mouse_y));
        out.AddFlatRect(UiRect{cl.panel.x + 18.0F, cl.panel.y + 46.0F,
                               cl.panel.w - 36.0F, 1.0F},
                        kDividerColor);

        const ContainerInventory* ci =
            ctx.storage->PeekContainer(world, container_x_, container_y_);
        for (int idx = 0; idx < kContainerSlotCount; ++idx) {
            const UiRect r = cl.SlotRect(idx);
            const ItemStack st = (ci != nullptr) ? ci->Slot(idx) : ItemStack{};
            const bool hov = r.Contains(ctx.mouse_x, ctx.mouse_y);
            DrawItemSlot(out, font, r, st, false, -1, hov, false);
        }
        out.AddTextCentered(
            font, FontStyle::kSmall,
            UiRect{cl.panel.x, cl.panel.y + cl.panel.h - 28.0F, cl.panel.w, 20.0F},
            "Left-click to take or store", kTextSecondary);
    }

    // 7e. Crafting Station / Portal Modal.
    if (station_open_) {
        const StationLayout s = ComputeStationLayout(win_width, win_height);
        const int station_level = world.GetStationLevel(station_x_, station_y_);
        const std::vector<Recipe> recipes =
            GetRecipesForStation(station_type_, station_level);
        constexpr int kRowsPerPage = 6;
        const int max_page =
            std::max(0, (static_cast<int>(recipes.size()) - 1) / kRowsPerPage);
        const int clamped_page = std::clamp(station_page_, 0, max_page);
        const int start_idx = clamped_page * kRowsPerPage;
        const int clamped_sel = recipes.empty()
                                    ? 0
                                    : std::clamp(selected_recipe_index_, 0,
                                                 static_cast<int>(recipes.size()) - 1);

        out.AddShadowedPanel(s.panel, MakeModalStyle(), 22.0F, 0.48F);
        char title_buf[64];
        std::snprintf(title_buf, sizeof(title_buf), "%s - Lv.%d",
                      FormatTitleCase(MidgroundName(station_type_)).c_str(),
                      station_level);
        out.AddText(font, FontStyle::kTitle, s.panel.x + 20.0F, s.panel.y + 12.0F,
                    title_buf, kTextPrimary);
        DrawCloseBtn(out, font, s.close_btn,
                     s.close_btn.Contains(ctx.mouse_x, ctx.mouse_y));
        out.AddFlatRect(UiRect{s.panel.x + 18.0F, s.panel.y + 46.0F,
                               s.panel.w - 36.0F, 1.0F},
                        kDividerColor);

        const int page_count = std::min(
            kRowsPerPage, std::max(0, static_cast<int>(recipes.size()) - start_idx));
        for (int r = 0; r < page_count; ++r) {
            const int ridx = start_idx + r;
            const Recipe& rec = recipes[static_cast<std::size_t>(ridx)];
            const UiRect row_r = StationRecipeRowRect(s, r);
            const bool is_sel = (ridx == clamped_sel);
            const bool can = CanCraftRecipe(worker.Items(), rec,
                                            rec.is_upgrade ? 1 : craft_quantity_);
            const bool hov = row_r.Contains(ctx.mouse_x, ctx.mouse_y);

            UiRectStyle row_st = MakeButtonStyle(hov, is_sel, false, false, 7.0F);
            if (!is_sel && !can) {
                row_st.border_color = UiColor{0.34F, 0.36F, 0.44F, 0.35F};
            }
            out.AddRect(row_r, row_st);

            const ItemId icon_id = (rec.output != ItemId::kNone)
                                       ? rec.output
                                       : ItemId::kWorkbench;
            DrawItemIcon(out, UiRect{row_r.x + 6.0F, row_r.y + 4.0F, 26.0F, 26.0F},
                         icon_id);

            const std::string rec_name = FormatTitleCase(rec.name);
            out.AddText(font, FontStyle::kBody, row_r.x + 40.0F, row_r.y + 7.0F,
                        rec_name, can ? kTextPrimary : kTextMuted);

            std::string ing_txt;
            for (int k = 0; k < rec.ingredient_count && k < 3; ++k) {
                const auto& in = rec.ingredients[static_cast<std::size_t>(k)];
                if (in.id == ItemId::kNone || in.count <= 0) {
                    continue;
                }
                if (!ing_txt.empty()) {
                    ing_txt += " + ";
                }
                ing_txt += std::to_string(in.count) + " " + GetItemInfo(in.id).name;
            }
            if (rec.requires_power) {
                ing_txt += " (Power)";
            }
            out.AddTextRight(font, FontStyle::kSmall, row_r.x + row_r.w - 12.0F,
                             row_r.y + 9.0F, ing_txt,
                             can ? kTextSecondary : kTextMuted);
        }

        out.AddRect(s.prev_page_btn,
                    MakeButtonStyle(s.prev_page_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    false, false, clamped_page <= 0, 7.0F));
        out.AddTextCentered(font, FontStyle::kSmall, s.prev_page_btn, "< Prev",
                            kTextPrimary);
        char pg_buf[24];
        std::snprintf(pg_buf, sizeof(pg_buf), "Page %d / %d", clamped_page + 1,
                      max_page + 1);
        out.AddTextCentered(
            font, FontStyle::kSmall,
            UiRect{s.prev_page_btn.x + s.prev_page_btn.w, s.prev_page_btn.y,
                   s.next_page_btn.x - (s.prev_page_btn.x + s.prev_page_btn.w),
                   s.prev_page_btn.h},
            pg_buf, kTextSecondary);
        out.AddRect(s.next_page_btn,
                    MakeButtonStyle(s.next_page_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    false, false, clamped_page >= max_page, 7.0F));
        out.AddTextCentered(font, FontStyle::kSmall, s.next_page_btn, "Next >",
                            kTextPrimary);

        if (station_type_ == MidgroundType::kPortal && ctx.workers != nullptr) {
            if (ctx.workers->Count() < kMaxBlockheads) {
                int tc_cost = 0;
                ItemId fruit = ItemId::kNone;
                ctx.workers->RecruitCostForNext(tc_cost, fruit);
                const bool can_rec = ctx.workers->CanRecruitNext();
                char rec_buf[64];
                std::snprintf(rec_buf, sizeof(rec_buf),
                              "Recruit Blockhead (%d TC + %s)", tc_cost,
                              GetItemInfo(fruit).name);
                out.AddRect(s.recruit_btn,
                            MakeButtonStyle(
                                s.recruit_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                can_rec, false, !can_rec, 7.0F));
                out.AddTextCentered(font, FontStyle::kBody, s.recruit_btn, rec_buf,
                                    can_rec ? kTextPrimary : kTextMuted);
            } else {
                out.AddRect(s.recruit_btn,
                            MakeButtonStyle(false, false, false, true, 7.0F));
                out.AddTextCentered(font, FontStyle::kBody, s.recruit_btn,
                                    "Maximum 5 Blockheads Reached", kTextMuted);
            }
        }

        out.AddRect(s.minus_btn,
                    MakeButtonStyle(s.minus_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    false, false, false, 7.0F));
        out.AddTextCentered(font, FontStyle::kBody, s.minus_btn, "-", kTextPrimary);
        char qty_buf[20];
        std::snprintf(qty_buf, sizeof(qty_buf), "Qty: %d", craft_quantity_);
        out.AddTextCentered(
            font, FontStyle::kBody,
            UiRect{s.minus_btn.x + s.minus_btn.w, s.minus_btn.y,
                   s.plus_btn.x - (s.minus_btn.x + s.minus_btn.w), s.minus_btn.h},
            qty_buf, kTextPrimary);
        out.AddRect(s.plus_btn,
                    MakeButtonStyle(s.plus_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    false, false, false, 7.0F));
        out.AddTextCentered(font, FontStyle::kBody, s.plus_btn, "+", kTextPrimary);

        const bool can_craft_sel =
            !recipes.empty() &&
            CanCraftRecipe(
                worker.Items(), recipes[static_cast<std::size_t>(clamped_sel)],
                recipes[static_cast<std::size_t>(clamped_sel)].is_upgrade
                    ? 1
                    : craft_quantity_);
        out.AddRect(s.craft_btn,
                    MakeGreenButtonStyle(s.craft_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                         can_craft_sel));
        out.AddTextCentered(font, FontStyle::kBody, s.craft_btn, "Queue Craft",
                            can_craft_sel ? kTextPrimary : kTextMuted);
    }

    // 7f. Trade Portal Modal.
    if (trade_open_ && ctx.economy != nullptr && ctx.rules != nullptr) {
        const TradeLayout tl = ComputeTradeLayout(win_width, win_height);
        out.AddShadowedPanel(tl.panel, MakeModalStyle(), 22.0F, 0.48F);
        char tp_title[48];
        std::snprintf(tp_title, sizeof(tp_title), "Trade Portal - Lv.%d",
                      ctx.economy->TradePortalLevel());
        out.AddText(font, FontStyle::kTitle, tl.panel.x + 20.0F, tl.panel.y + 12.0F,
                    tp_title, kTextPrimary);
        DrawCloseBtn(out, font, tl.close_btn,
                     tl.close_btn.Contains(ctx.mouse_x, ctx.mouse_y));
        out.AddFlatRect(UiRect{tl.panel.x + 18.0F, tl.panel.y + 46.0F,
                               tl.panel.w - 36.0F, 1.0F},
                        kDividerColor);

        auto draw_tab = [&](const UiRect& r, const char* lbl, bool act) {
            out.AddRect(r, MakeButtonStyle(r.Contains(ctx.mouse_x, ctx.mouse_y), act,
                                           false, false, 7.0F));
            out.AddTextCentered(font, FontStyle::kBody, r, lbl,
                                act ? kTextGold : kTextPrimary);
        };
        draw_tab(tl.tab_buy, "Buy", trade_tab_ == 0);
        draw_tab(tl.tab_sell, "Sell", trade_tab_ == 1);
        draw_tab(tl.tab_jobs, "Jobs", trade_tab_ == 2);

        constexpr int kRows = 6;
        if (trade_tab_ == 2) {
            const auto& jobs = ctx.economy->Jobs();
            const int start = trade_page_ * kRows;
            for (int r = 0; r < kRows && start + r < static_cast<int>(jobs.size());
                 ++r) {
                const TradeJob& j = jobs[static_cast<std::size_t>(start + r)];
                const UiRect rr = TradeRowRect(tl, r);
                out.AddRect(rr,
                            MakeButtonStyle(rr.Contains(ctx.mouse_x, ctx.mouse_y),
                                            j.completed, false, false, 7.0F));
                DrawItemIcon(out, UiRect{rr.x + 8.0F, rr.y + 5.0F, 26.0F, 26.0F},
                             j.required_item);
                char jl[64];
                std::snprintf(jl, sizeof(jl), "%s (%d %s)",
                              FormatTitleCase(j.title).c_str(), j.required_count,
                              GetItemInfo(j.required_item).name);
                out.AddText(font, FontStyle::kSmall, rr.x + 42.0F, rr.y + 10.0F, jl,
                            j.completed ? kTextEmerald : kTextPrimary);
                char jr[24];
                std::snprintf(jr, sizeof(jr), j.completed ? "Done" : "+%lldc",
                              static_cast<long long>(j.reward_copper));
                out.AddTextRight(font, FontStyle::kSmall, rr.x + rr.w - 12.0F,
                                 rr.y + 10.0F, jr,
                                 j.completed ? kTextEmerald : kTextGold);
            }
        } else {
            const auto& catalog = ctx.economy->CatalogItems();
            const int start = trade_page_ * kRows;
            for (int r = 0;
                 r < kRows && start + r < static_cast<int>(catalog.size()); ++r) {
                const ItemId item = catalog[static_cast<std::size_t>(start + r)];
                const bool disc = ctx.economy->IsDiscovered(item, *ctx.rules);
                const UiRect rr = TradeRowRect(tl, r);
                out.AddRect(rr,
                            MakeButtonStyle(rr.Contains(ctx.mouse_x, ctx.mouse_y),
                                            false, false, !disc, 7.0F));
                DrawItemIcon(out, UiRect{rr.x + 8.0F, rr.y + 5.0F, 26.0F, 26.0F},
                             item);
                out.AddText(font, FontStyle::kBody, rr.x + 42.0F, rr.y + 8.0F,
                            GetItemInfo(item).name,
                            disc ? kTextPrimary : kTextMuted);
                char pr[36];
                if (trade_tab_ == 0) {
                    if (!disc) {
                        std::snprintf(pr, sizeof(pr), "Undiscovered");
                    } else if (ctx.rules->free_trade_portal) {
                        std::snprintf(pr, sizeof(pr), "Free");
                    } else {
                        std::snprintf(
                            pr, sizeof(pr), "Buy %lldc",
                            static_cast<long long>(
                                ctx.economy->BuyPriceCopper(item, *ctx.rules)));
                    }
                } else {
                    std::snprintf(
                        pr, sizeof(pr), "Sell %lldc (%d)",
                        static_cast<long long>(
                            ctx.economy->SellPriceCopper(item, *ctx.rules)),
                        worker.Items().CountItem(item));
                }
                out.AddTextRight(font, FontStyle::kSmall, rr.x + rr.w - 12.0F,
                                 rr.y + 10.0F, pr,
                                 disc ? kTextGold : kTextMuted);
            }
        }

        out.AddRect(tl.prev_page,
                    MakeButtonStyle(tl.prev_page.Contains(ctx.mouse_x, ctx.mouse_y),
                                    false, false, false, 7.0F));
        out.AddTextCentered(font, FontStyle::kSmall, tl.prev_page, "< Prev",
                            kTextPrimary);
        out.AddRect(tl.next_page,
                    MakeButtonStyle(tl.next_page.Contains(ctx.mouse_x, ctx.mouse_y),
                                    false, false, false, 7.0F));
        out.AddTextCentered(font, FontStyle::kSmall, tl.next_page, "Next >",
                            kTextPrimary);
        out.AddRect(tl.upgrade_btn,
                    MakeButtonStyle(tl.upgrade_btn.Contains(ctx.mouse_x, ctx.mouse_y),
                                    true, false, false, 7.0F));
        out.AddTextCentered(font, FontStyle::kSmall, tl.upgrade_btn,
                            "Upgrade Trade Portal", kTextPrimary);
    }

    // 8. Top-Center Toast Banner Rendered LAST (Always Unclipped in Open Sky Gap).
    if (!toast_message_.empty() && toast_timer_ > 0.0F) {
        const float fade = std::min(1.0F, toast_timer_ / 0.45F);
        const float tw = std::min(static_cast<float>(win_width) - 48.0F,
                                  font.MeasureText(FontStyle::kBody, toast_message_) + 28.0F);
        const UiRect toast_r{SnapPx((static_cast<float>(win_width) - tw) * 0.5F),
                             14.0F, tw, 32.0F};
        UiRectStyle ts = MakeCardStyle(8.0F);
        ts.top_color = ts.top_color.ScaledAlpha(fade);
        ts.bottom_color = ts.bottom_color.ScaledAlpha(fade);
        ts.border_color = kAccentGold.WithAlpha(0.85F * fade);
        ts.border_width = 1.2F;
        out.AddShadow(toast_r, 8.0F, 12.0F, 4.0F, 0.30F * fade);
        out.AddRect(toast_r, ts);
        out.AddTextCentered(font, FontStyle::kBody, toast_r, toast_message_,
                            kTextPrimary.WithAlpha(fade));
    }
}

}  // namespace blockheads
