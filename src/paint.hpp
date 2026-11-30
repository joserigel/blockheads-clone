#ifndef BLOCKHEADS_SRC_PAINT_HPP_
#define BLOCKHEADS_SRC_PAINT_HPP_

#include <cstdint>

namespace blockheads {

inline constexpr int kPaintColorCount = 148;
inline constexpr int kPaintBucketUses = 128;

struct PaintRgb {
    float r = 1.0F;
    float g = 1.0F;
    float b = 1.0F;
};

// paint_id == 0 is unpainted (1,1,1); 1..148 span all 148 paint colors.
PaintRgb PaintColorRgb(std::uint8_t paint_id) noexcept;
const char* PaintColorName(std::uint8_t paint_id) noexcept;
std::uint8_t MixPigmentColor(int red_parts,
                             int yellow_parts = 0,
                             int blue_parts = 0,
                             int white_parts = 0,
                             int black_parts = 0) noexcept;

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_PAINT_HPP_
