#include "crafting.hpp"

#include <array>

namespace blockheads {

namespace {

constexpr Recipe MakeRecipe(int id,
                          MidgroundType station,
                          int min_level,
                          const char* name,
                          ItemId output,
                          int output_count,
                          float seconds,
                          std::array<Ingredient, 3> ingredients,
                          int ingredient_count,
                          bool is_upgrade = false,
                          int target_level = 1) noexcept {
    Recipe r;
    r.id = id;
    r.station = station;
    r.min_level = min_level;
    r.name = name;
    r.output = output;
    r.output_count = output_count;
    r.craft_seconds = seconds;
    r.ingredients = ingredients;
    r.ingredient_count = ingredient_count;
    r.is_upgrade = is_upgrade;
    r.target_level = target_level;
    return r;
}

const std::array<Recipe, 30> kAllRecipes = {{
    // Portal
    MakeRecipe(1, MidgroundType::kPortal, 1, "Warp Workbench", ItemId::kWorkbench, 1, 1.5F, {{{ItemId::kDirt, 1}}}, 1),

    // Workbench Lv 1-2
    MakeRecipe(10, MidgroundType::kWorkbench, 1, "Campfire", ItemId::kCampfire, 1, 1.5F, {{{ItemId::kStick, 10}}}, 1),
    MakeRecipe(11, MidgroundType::kWorkbench, 1, "Woodwork Bench", ItemId::kWoodworkBench, 1, 1.5F, {{{ItemId::kStick, 4}}}, 1),
    MakeRecipe(12, MidgroundType::kWorkbench, 1, "Craft Bench", ItemId::kCraftBench, 1, 1.5F, {{{ItemId::kDirt, 1}, {ItemId::kStick, 1}}}, 2),
    MakeRecipe(13, MidgroundType::kWorkbench, 1, "Tool Bench", ItemId::kToolBench, 1, 1.5F, {{{ItemId::kDirt, 1}, {ItemId::kFlint, 1}}}, 2),
    MakeRecipe(14, MidgroundType::kWorkbench, 1, "Upgrade Lv.2", ItemId::kNone, 0, 2.0F, {{{ItemId::kStone, 5}}}, 1, true, 2),
    MakeRecipe(15, MidgroundType::kWorkbench, 2, "Kiln", ItemId::kKiln, 1, 2.5F, {{{ItemId::kStone, 1}, {ItemId::kClay, 1}, {ItemId::kStick, 10}}}, 3),
    MakeRecipe(16, MidgroundType::kWorkbench, 2, "Furnace", ItemId::kFurnace, 1, 2.5F, {{{ItemId::kStone, 1}, {ItemId::kCharcoal, 10}}}, 2),

    // Campfire
    MakeRecipe(20, MidgroundType::kCampfire, 1, "Torch x2", ItemId::kTorch, 2, 1.0F, {{{ItemId::kStick, 1}}}, 1),
    MakeRecipe(21, MidgroundType::kCampfire, 1, "Charcoal x2", ItemId::kCharcoal, 2, 1.5F, {{{ItemId::kStick, 2}}}, 1),
    MakeRecipe(22, MidgroundType::kCampfire, 1, "Cooked Meal", ItemId::kCookedMeat, 1, 2.0F, {{{ItemId::kApple, 1}, {ItemId::kStick, 1}}}, 2),

    // Craft Bench
    MakeRecipe(30, MidgroundType::kCraftBench, 1, "Basket", ItemId::kBasket, 1, 1.5F, {{{ItemId::kStick, 5}}}, 1),
    MakeRecipe(31, MidgroundType::kCraftBench, 1, "Platform x2", ItemId::kReinforcedPlatform, 2, 1.5F, {{{ItemId::kStone, 2}}}, 1),

    // Woodwork Bench
    MakeRecipe(40, MidgroundType::kWoodworkBench, 1, "Wooden Bed", ItemId::kWoodenBed, 1, 2.0F, {{{ItemId::kStick, 6}}}, 1),
    MakeRecipe(41, MidgroundType::kWoodworkBench, 1, "Soft Bed", ItemId::kSoftBed, 1, 2.5F, {{{ItemId::kWoodenBed, 1}, {ItemId::kLinen, 3}}}, 2),
    MakeRecipe(42, MidgroundType::kWoodworkBench, 1, "Wooden Chest", ItemId::kWoodenChest, 1, 2.0F, {{{ItemId::kStick, 8}}}, 1),

    // Tool Bench Lv 1-3
    MakeRecipe(50, MidgroundType::kToolBench, 1, "Flint Pickaxe", ItemId::kFlintPickaxe, 1, 1.5F, {{{ItemId::kStick, 1}, {ItemId::kFlint, 2}}}, 2),
    MakeRecipe(51, MidgroundType::kToolBench, 1, "Flint Spade", ItemId::kFlintSpade, 1, 1.5F, {{{ItemId::kStick, 1}, {ItemId::kFlint, 1}}}, 2),
    MakeRecipe(52, MidgroundType::kToolBench, 1, "Flint Machete", ItemId::kFlintMachete, 1, 1.5F, {{{ItemId::kStick, 1}, {ItemId::kFlint, 2}}}, 2),
    MakeRecipe(53, MidgroundType::kToolBench, 1, "Upgrade Lv.2", ItemId::kNone, 0, 2.0F, {{{ItemId::kStone, 5}}}, 1, true, 2),
    MakeRecipe(54, MidgroundType::kToolBench, 2, "Stone Pickaxe", ItemId::kStonePickaxe, 1, 2.0F, {{{ItemId::kStick, 1}, {ItemId::kStone, 2}}}, 2),
    MakeRecipe(55, MidgroundType::kToolBench, 2, "Stone Spade", ItemId::kStoneSpade, 1, 2.0F, {{{ItemId::kStick, 1}, {ItemId::kStone, 1}}}, 2),
    MakeRecipe(56, MidgroundType::kToolBench, 2, "Upgrade Lv.3", ItemId::kNone, 0, 2.5F, {{{ItemId::kBronzeIngot, 5}}}, 1, true, 3),
    MakeRecipe(57, MidgroundType::kToolBench, 3, "Bronze Pickaxe", ItemId::kBronzePickaxe, 1, 2.5F, {{{ItemId::kStick, 1}, {ItemId::kBronzeIngot, 3}}}, 2),
    MakeRecipe(58, MidgroundType::kToolBench, 3, "Tin Spade", ItemId::kTinSpade, 1, 2.5F, {{{ItemId::kStick, 1}, {ItemId::kTinIngot, 2}}}, 2),

    // Kiln
    MakeRecipe(60, MidgroundType::kKiln, 1, "Charcoal x2", ItemId::kCharcoal, 2, 1.5F, {{{ItemId::kStick, 2}}}, 1),
    MakeRecipe(61, MidgroundType::kKiln, 1, "Glass", ItemId::kGlass, 1, 1.5F, {{{ItemId::kSand, 2}}}, 1),
    MakeRecipe(62, MidgroundType::kKiln, 1, "Red Brick", ItemId::kRedBrick, 1, 1.5F, {{{ItemId::kClay, 2}}}, 1),
    MakeRecipe(63, MidgroundType::kKiln, 1, "Oil Lantern", ItemId::kOilLantern, 1, 2.0F, {{{ItemId::kClay, 1}, {ItemId::kGlass, 1}}}, 2),

    // Furnace (plus Bronze alloy = 30 total)
    MakeRecipe(70, MidgroundType::kFurnace, 1, "Copper Ingot", ItemId::kCopperIngot, 1, 2.0F, {{{ItemId::kCopperOre, 3}}}, 1),
}};

const std::array<Recipe, 3> kExtraFurnaceRecipes = {{
    MakeRecipe(71, MidgroundType::kFurnace, 1, "Tin Ingot", ItemId::kTinIngot, 1, 2.0F, {{{ItemId::kTinOre, 3}}}, 1),
    MakeRecipe(72, MidgroundType::kFurnace, 1, "Bronze Ingot", ItemId::kBronzeIngot, 1, 2.5F, {{{ItemId::kCopperIngot, 2}, {ItemId::kTinIngot, 1}}}, 2),
    MakeRecipe(73, MidgroundType::kFurnace, 1, "Iron Ingot", ItemId::kIronIngot, 1, 2.5F, {{{ItemId::kIronOre, 3}}}, 1),
}};

}  // namespace

std::vector<Recipe> GetRecipesForStation(MidgroundType station,
                                         int station_level) {
    std::vector<Recipe> out;
    auto collect = [&](const Recipe& recipe) {
        if (recipe.station != station) {
            return;
        }
        if (recipe.is_upgrade) {
            if (recipe.target_level == station_level + 1) {
                out.push_back(recipe);
            }
        } else if (station_level >= recipe.min_level) {
            out.push_back(recipe);
        }
    };

    for (const Recipe& r : kAllRecipes) {
        collect(r);
    }
    for (const Recipe& r : kExtraFurnaceRecipes) {
        collect(r);
    }
    return out;
}

bool CanCraftRecipe(const Inventory& inv,
                    const Recipe& recipe,
                    int quantity) noexcept {
    if (quantity <= 0) {
        return false;
    }
    if (recipe.is_upgrade && quantity != 1) {
        return false;
    }
    for (int i = 0; i < recipe.ingredient_count; ++i) {
        const Ingredient& ing = recipe.ingredients[static_cast<std::size_t>(i)];
        if (inv.CountItem(ing.id) < ing.count * quantity) {
            return false;
        }
    }
    return true;
}

bool ConsumeRecipeIngredients(Inventory& inv,
                              const Recipe& recipe,
                              int quantity) {
    if (!CanCraftRecipe(inv, recipe, quantity)) {
        return false;
    }
    for (int i = 0; i < recipe.ingredient_count; ++i) {
        const Ingredient& ing = recipe.ingredients[static_cast<std::size_t>(i)];
        if (!inv.RemoveItem(ing.id, ing.count * quantity)) {
            return false;
        }
    }
    return true;
}

}  // namespace blockheads
