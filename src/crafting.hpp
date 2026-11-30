#ifndef BLOCKHEADS_SRC_CRAFTING_HPP_
#define BLOCKHEADS_SRC_CRAFTING_HPP_

#include "inventory.hpp"
#include "world.hpp"

#include <array>
#include <vector>

namespace blockheads {

struct Ingredient {
    ItemId id = ItemId::kNone;
    int count = 1;
};

struct Recipe {
    int id = 0;
    MidgroundType station = MidgroundType::kNone;
    int min_level = 1;
    const char* name = "";
    ItemId output = ItemId::kNone;
    int output_count = 1;
    float craft_seconds = 1.5F;
    std::array<Ingredient, 3> ingredients{};
    int ingredient_count = 0;
    bool is_upgrade = false;
    int target_level = 1;
    bool requires_power = false;
};

std::vector<Recipe> GetRecipesForStation(MidgroundType station,
                                         int station_level);
bool CanCraftRecipe(const Inventory& inv,
                    const Recipe& recipe,
                    int quantity = 1) noexcept;
bool ConsumeRecipeIngredients(Inventory& inv,
                              const Recipe& recipe,
                              int quantity = 1);

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_CRAFTING_HPP_
