#include "inventory.hpp"

#include <algorithm>
#include <array>

namespace blockheads {

namespace {

constexpr ItemInfo kUnknownItem{};

const std::array<ItemInfo, static_cast<std::size_t>(ItemId::kItemCount)> kItemTable = {{
    // kNone
    {"Bare Hand", "HAND", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.85F, 0.70F, 0.55F},
    // kDirt
    {"Dirt", "DIRT", 99, BlockType::kDirt, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.55F, 0.37F, 0.22F},
    // kStone
    {"Stone", "STONE", 99, BlockType::kStone, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.50F, 0.52F, 0.55F},
    // kSand
    {"Sand", "SAND", 99, BlockType::kSand, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.86F, 0.78F, 0.52F},
    // kClay
    {"Clay", "CLAY", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.68F, 0.48F, 0.38F},
    // kLimestone
    {"Limestone", "LIMES", 99, BlockType::kLimestone, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.74F, 0.71F, 0.62F},
    // kMarble
    {"Marble", "MARBL", 99, BlockType::kMarble, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.90F, 0.90F, 0.92F},
    // kWood
    {"Wood", "WOOD", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.56F, 0.36F, 0.18F},
    // kStick
    {"Stick", "STICK", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.66F, 0.46F, 0.24F},
    // kFlint
    {"Flint", "FLINT", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.36F, 0.38F, 0.42F},
    // kCharcoal
    {"Charcoal", "COAL", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.18F, 0.18F, 0.20F},
    // kCopperOre
    {"Copper Ore", "CU ORE", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.78F, 0.44F, 0.24F},
    // kTinOre
    {"Tin Ore", "TN ORE", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.68F, 0.72F, 0.76F},
    // kIronOre
    {"Iron Ore", "FE ORE", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.58F, 0.42F, 0.36F},
    // kCopperIngot
    {"Copper Ingot", "COPPER", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.85F, 0.48F, 0.22F},
    // kTinIngot
    {"Tin Ingot", "TIN", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.76F, 0.80F, 0.84F},
    // kBronzeIngot
    {"Bronze Ingot", "BRONZE", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.76F, 0.56F, 0.26F},
    // kIronIngot
    {"Iron Ingot", "IRON", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.82F, 0.84F, 0.88F},
    // kRedBrick
    {"Red Brick", "BRICK", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.76F, 0.30F, 0.22F},
    // kGlass
    {"Glass", "GLASS", 99, BlockType::kGlass, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.72F, 0.90F, 0.96F},
    // kReinforcedPlatform
    {"Platform", "PLATFM", 99, BlockType::kReinforcedPlatform, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.48F, 0.52F, 0.58F},
    // kLinen
    {"Linen", "LINEN", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.92F, 0.90F, 0.82F},
    // kFlax
    {"Flax", "FLAX", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.70F, 0.78F, 0.44F},
    // kDodoFeather
    {"Feather", "FEATHR", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.90F, 0.86F, 0.94F},
    // kTimeCrystal
    {"Time Crystal", "TC", 9999, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.64F, 0.42F, 0.96F},
    // kApple
    {"Apple", "APPLE", 99, BlockType::kAir, MidgroundType::kNone, true, 22.0F, 6.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.88F, 0.22F, 0.20F},
    // kCarrot
    {"Carrot", "CARROT", 99, BlockType::kAir, MidgroundType::kNone, true, 26.0F, 8.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.96F, 0.54F, 0.14F},
    // kCookedMeat
    {"Cooked Meal", "MEAL", 99, BlockType::kAir, MidgroundType::kNone, true, 48.0F, 22.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.78F, 0.38F, 0.22F},
    // kKelp
    {"Kelp", "KELP", 99, BlockType::kAir, MidgroundType::kNone, true, 10.0F, 4.0F, 50.0F, false, WearableSlot::kHead, 0.0F, 0.20F, 0.64F, 0.34F},
    // kFlintPickaxe
    {"Flint Pickaxe", "F PICK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.62F, 0.64F, 0.68F},
    // kStonePickaxe
    {"Stone Pickaxe", "S PICK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.70F, 0.72F, 0.76F},
    // kBronzePickaxe
    {"Bronze Pickaxe", "B PICK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.78F, 0.56F, 0.26F},
    // kFlintSpade
    {"Flint Spade", "F SPAD", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.76F, 0.62F, 0.44F},
    // kStoneSpade
    {"Stone Spade", "S SPAD", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.68F, 0.70F, 0.74F},
    // kTinSpade
    {"Tin Spade", "T SPAD", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.78F, 0.84F, 0.88F},
    // kFlintMachete
    {"Flint Machete", "MACHET", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.64F, 0.64F, 0.68F},
    // kFlintAxe
    {"Flint Axe", "AXE", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.60F, 0.54F, 0.46F},
    // kBasket
    {"Basket", "BASKET", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.74F, 0.56F, 0.30F},
    // kTorch
    {"Torch", "TORCH", 99, BlockType::kAir, MidgroundType::kTorch, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.98F, 0.76F, 0.24F},
    // kOilLantern
    {"Oil Lantern", "LANTRN", 99, BlockType::kAir, MidgroundType::kOilLantern, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.98F, 0.86F, 0.42F},
    // kWorkbench
    {"Workbench", "BENCH", 99, BlockType::kAir, MidgroundType::kWorkbench, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.64F, 0.42F, 0.22F},
    // kCampfire
    {"Campfire", "FIRE", 99, BlockType::kAir, MidgroundType::kCampfire, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.96F, 0.48F, 0.14F},
    // kWoodworkBench
    {"Woodwork Bench", "WOODBK", 99, BlockType::kAir, MidgroundType::kWoodworkBench, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.72F, 0.50F, 0.28F},
    // kCraftBench
    {"Craft Bench", "CRAFT", 99, BlockType::kAir, MidgroundType::kCraftBench, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.56F, 0.44F, 0.30F},
    // kToolBench
    {"Tool Bench", "TOOLS", 99, BlockType::kAir, MidgroundType::kToolBench, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.58F, 0.60F, 0.64F},
    // kKiln
    {"Kiln", "KILN", 99, BlockType::kAir, MidgroundType::kKiln, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.76F, 0.36F, 0.24F},
    // kFurnace
    {"Furnace", "FURNAC", 99, BlockType::kAir, MidgroundType::kFurnace, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.42F, 0.44F, 0.48F},
    // kWoodenBed
    {"Wooden Bed", "W BED", 99, BlockType::kAir, MidgroundType::kWoodenBed, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.68F, 0.44F, 0.24F},
    // kSoftBed
    {"Soft Bed", "S BED", 99, BlockType::kAir, MidgroundType::kSoftBed, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.88F, 0.32F, 0.36F},
    // kWoodenChest
    {"Wooden Chest", "CHEST", 99, BlockType::kAir, MidgroundType::kWoodenChest, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.68F, 0.48F, 0.24F},
    // kLinenCap
    {"Linen Cap", "CAP", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kHead, 0.20F, 0.88F, 0.86F, 0.76F},
    // kLinenShirt
    {"Linen Shirt", "SHIRT", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kTorso, 0.25F, 0.24F, 0.50F, 0.84F},
    // kLinenPants
    {"Linen Pants", "PANTS", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kLegs, 0.25F, 0.26F, 0.34F, 0.48F},
    // kFurBoots
    {"Fur Boots", "BOOTS", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kFeet, 0.50F, 0.54F, 0.40F, 0.28F},
    // kSandstone
    {"Sandstone", "SDSTN", 99, BlockType::kSandstone, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.78F, 0.64F, 0.44F},
    // kRedMarble
    {"Red Marble", "RMARB", 99, BlockType::kRedMarble, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.72F, 0.34F, 0.32F},
    // kGranite
    {"Granite", "GRANT", 99, BlockType::kGranite, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.44F, 0.44F, 0.48F},
    // kBlackSand
    {"Black Sand", "BSAND", 99, BlockType::kBlackSand, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.22F, 0.22F, 0.25F},
    // kLapisLazuli
    {"Lapis Lazuli", "LAPIS", 99, BlockType::kLapisLazuli, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.16F, 0.34F, 0.80F},
    // kBasalt
    {"Basalt", "BASLT", 99, BlockType::kBasalt, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.16F, 0.17F, 0.20F},
    // kGoldOre
    {"Gold Ore", "AU ORE", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.94F, 0.78F, 0.20F},
    // kPlatinumOre
    {"Platinum Ore", "PT ORE", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.76F, 0.84F, 0.92F},
    // kTitaniumOre
    {"Titanium Ore", "TI ORE", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.62F, 0.68F, 0.78F},
    // kGoldIngot
    {"Gold Ingot", "GOLD", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.98F, 0.82F, 0.22F},
    // kPlatinumIngot
    {"Platinum Ingot", "PLATN", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.84F, 0.90F, 0.96F},
    // kTitaniumIngot
    {"Titanium Ingot", "TITAN", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.70F, 0.76F, 0.84F},
    // kAmethyst
    {"Amethyst", "AMTHST", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.74F, 0.36F, 0.90F},
    // kSapphire
    {"Sapphire", "SAPPHR", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.22F, 0.48F, 0.96F},
    // kEmerald
    {"Emerald", "EMERLD", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.20F, 0.86F, 0.44F},
    // kRuby
    {"Ruby", "RUBY", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.94F, 0.18F, 0.26F},
    // kDiamond
    {"Diamond", "DIAMND", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.78F, 0.96F, 1.00F},
    // kSteelLantern
    {"Steel Lantern", "S LNTN", 99, BlockType::kAir, MidgroundType::kSteelLantern, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.92F, 0.96F, 1.00F},
    // kGoldenChest
    {"Golden Chest", "G CHST", 99, BlockType::kAir, MidgroundType::kGoldenChest, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.98F, 0.82F, 0.22F},
    // kNorthPoleHat
    {"North Pole Hat", "N HAT", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kHead, 0.75F, 0.92F, 0.96F, 1.00F},
    // kSunriseHat
    {"Sunrise Hat", "S HAT", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kHead, 0.25F, 0.98F, 0.68F, 0.22F},
    // kSouthPoleBoots
    {"South Pole Boots", "S BOOT", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kFeet, 0.75F, 0.84F, 0.92F, 1.00F},
    // kSunsetSkirt
    {"Sunset Skirt", "SKIRT", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kLegs, 0.25F, 0.92F, 0.34F, 0.62F},
    // kSteelIngot
    {"Steel Ingot", "STEEL", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.56F, 0.62F, 0.70F},
    // kCarbonFiber
    {"Carbon Fiber", "CARBON", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.20F, 0.22F, 0.26F},
    // kOil
    {"Crude Oil", "OIL", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.14F, 0.14F, 0.16F},
    // kJetpackFuel
    {"Jetpack Fuel", "FUEL", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.94F, 0.58F, 0.18F},
    // kPigmentRed
    {"Red Pigment", "RED", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.88F, 0.22F, 0.18F},
    // kPigmentBlue
    {"Blue Pigment", "BLUE", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.20F, 0.42F, 0.92F},
    // kPigmentYellow
    {"Yellow Pigment", "YELLOW", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.96F, 0.82F, 0.18F},
    // kTinBucket
    {"Tin Bucket", "BUCKET", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.76F, 0.80F, 0.86F},
    // kIronPickaxe
    {"Iron Pickaxe", "I PICK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.78F, 0.80F, 0.84F},
    // kSteelPickaxe
    {"Steel Pickaxe", "ST PCK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.52F, 0.58F, 0.68F},
    // kGoldPickaxe
    {"Gold Pickaxe", "G PICK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.98F, 0.82F, 0.22F},
    // kTitaniumPickaxe
    {"Titanium Pickaxe", "T PICK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.72F, 0.78F, 0.88F},
    // kAmethystPickaxe
    {"Amethyst Pick", "AM PCK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.76F, 0.38F, 0.94F},
    // kSapphirePickaxe
    {"Sapphire Pick", "SA PCK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.24F, 0.50F, 0.98F},
    // kEmeraldPickaxe
    {"Emerald Pick", "EM PCK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.20F, 0.88F, 0.44F},
    // kRubyPickaxe
    {"Ruby Pickaxe", "RB PCK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.96F, 0.20F, 0.28F},
    // kDiamondPickaxe
    {"Diamond Pick", "DM PCK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.78F, 0.96F, 1.00F},
    // kIronHelmet
    {"Iron Helmet", "HELMET", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kHead, 0.25F, 0.76F, 0.78F, 0.84F},
    // kIceArmor
    {"Ice Armor", "ICE AR", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kTorso, -0.50F, 0.62F, 0.90F, 1.00F},
    // kTitaniumArmor
    {"Titanium Armor", "ARMOR", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kTorso, 0.60F, 0.66F, 0.74F, 0.86F},
    // kTinFoilHat
    {"Tin Foil Hat", "FOIL H", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kHead, 0.15F, 0.86F, 0.90F, 0.96F},
    // kJetpack
    {"Jetpack", "JETPAK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, true, WearableSlot::kTorso, 0.20F, 0.88F, 0.38F, 0.20F},
    // kBoat
    {"Wooden Boat", "BOAT", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.64F, 0.42F, 0.22F},
    // kRailHandcar
    {"Rail Handcar", "HNDCAR", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.74F, 0.48F, 0.26F},
    // kSteamLocomotive
    {"Locomotive", "TRAIN", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.26F, 0.28F, 0.34F},
    // kPaintBucket
    {"Paint Bucket", "PAINT", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.94F, 0.46F, 0.66F},
    // kPaintStripper
    {"Paint Stripper", "STRIP", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.82F, 0.88F, 0.92F},
    // kTailorBench
    {"Tailor Bench", "TAILOR", 99, BlockType::kAir, MidgroundType::kTailorBench, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.76F, 0.56F, 0.44F},
    // kDyeBench
    {"Dye Bench", "DYE BN", 99, BlockType::kAir, MidgroundType::kDyeBench, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.86F, 0.44F, 0.62F},
    // kMixingBench
    {"Mixing Bench", "MIXING", 99, BlockType::kAir, MidgroundType::kMixingBench, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.46F, 0.76F, 0.86F},
    // kPress
    {"Press", "PRESS", 99, BlockType::kAir, MidgroundType::kPress, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.58F, 0.58F, 0.64F},
    // kBuildersBench
    {"Builders Bench", "BUILDR", 99, BlockType::kAir, MidgroundType::kBuildersBench, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.72F, 0.52F, 0.32F},
    // kMetalworkBench
    {"Metalwork", "METLBK", 99, BlockType::kAir, MidgroundType::kMetalworkBench, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.52F, 0.58F, 0.68F},
    // kArmorBench
    {"Armor Bench", "ARMORB", 99, BlockType::kAir, MidgroundType::kArmorBench, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.64F, 0.68F, 0.76F},
    // kTrainYard
    {"Train Yard", "TRNYRD", 99, BlockType::kAir, MidgroundType::kTrainYard, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.62F, 0.40F, 0.24F},
    // kRefinery
    {"Refinery", "REFINE", 99, BlockType::kAir, MidgroundType::kRefinery, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.48F, 0.52F, 0.58F},
    // kElectricSluice
    {"Elec Sluice", "SLUICE", 99, BlockType::kAir, MidgroundType::kElectricSluice, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.44F, 0.72F, 0.88F},
    // kEggExtractor
    {"Egg Extractor", "EGG EX", 99, BlockType::kAir, MidgroundType::kEggExtractor, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.90F, 0.82F, 0.46F},
    // kSteamGenerator
    {"Steam Gen", "STEAM", 99, BlockType::kAir, MidgroundType::kSteamGenerator, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.78F, 0.42F, 0.20F},
    // kSolarPanel
    {"Solar Panel", "SOLAR", 99, BlockType::kAir, MidgroundType::kSolarPanel, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.20F, 0.46F, 0.86F},
    // kFlywheel
    {"Flywheel", "FLYWEL", 99, BlockType::kAir, MidgroundType::kFlywheel, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.84F, 0.66F, 0.30F},
    // kCopperWire
    {"Copper Wire", "WIRE", 99, BlockType::kAir, MidgroundType::kCopperWire, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.86F, 0.48F, 0.22F},
    // kElevatorMotor
    {"Elev Motor", "MOTOR", 99, BlockType::kAir, MidgroundType::kElevatorMotor, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.56F, 0.62F, 0.74F},
    // kLadder
    {"Ladder", "LADDER", 99, BlockType::kAir, MidgroundType::kLadder, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.72F, 0.50F, 0.26F},
    // kStairs
    {"Stairs", "STAIRS", 99, BlockType::kAir, MidgroundType::kStairs, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.64F, 0.44F, 0.24F},
    // kWoodenDoor
    {"Wooden Door", "W DOOR", 99, BlockType::kAir, MidgroundType::kWoodenDoor, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.66F, 0.42F, 0.20F},
    // kIronDoor
    {"Iron Door", "I DOOR", 99, BlockType::kAir, MidgroundType::kIronDoor, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.72F, 0.76F, 0.82F},
    // kTrapdoor
    {"Trapdoor", "TRAPDR", 99, BlockType::kAir, MidgroundType::kTrapdoor, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.62F, 0.40F, 0.22F},
    // kElevatorShaft
    {"Elev Shaft", "SHAFT", 99, BlockType::kAir, MidgroundType::kElevatorShaft, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.48F, 0.54F, 0.62F},
    // kRail
    {"Rail", "RAIL", 99, BlockType::kAir, MidgroundType::kRail, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.54F, 0.56F, 0.60F},
    // kTrainStation
    {"Train Station", "STATN", 99, BlockType::kAir, MidgroundType::kTrainStation, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.78F, 0.34F, 0.24F},
    // kSafe
    {"Safe", "SAFE", 99, BlockType::kAir, MidgroundType::kSafe, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.42F, 0.46F, 0.52F},
    // kDisplayCabinet
    {"Cabinet", "CABINT", 99, BlockType::kAir, MidgroundType::kDisplayCabinet, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.72F, 0.86F, 0.94F},
    // kFeederChest
    {"Feeder Chest", "FEEDER", 99, BlockType::kAir, MidgroundType::kFeederChest, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.76F, 0.54F, 0.26F},
    // kPortalChest
    {"Portal Chest", "PCHST", 99, BlockType::kAir, MidgroundType::kPortalChest, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.42F, 0.74F, 0.98F},
    // kOwnershipSign
    {"Owner Sign", "SIGN", 99, BlockType::kAir, MidgroundType::kOwnershipSign, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.84F, 0.66F, 0.36F},
    // kGoldenBed
    {"Golden Bed", "G BED", 99, BlockType::kAir, MidgroundType::kGoldenBed, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.98F, 0.84F, 0.22F},
    // kCompost
    {"Compost", "COMPST", 99, BlockType::kCompost, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.34F, 0.24F, 0.14F},
    // kPineCone
    {"Pine Cone", "PINECN", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.48F, 0.32F, 0.18F},
    // kCherry
    {"Cherry", "CHERRY", 99, BlockType::kAir, MidgroundType::kNone, true, 16.0F, 4.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.86F, 0.16F, 0.28F},
    // kMapleSeed
    {"Maple Seed", "MAPLE", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.82F, 0.44F, 0.18F},
    // kLime
    {"Lime", "LIME", 99, BlockType::kAir, MidgroundType::kNone, true, 14.0F, 4.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.46F, 0.86F, 0.24F},
    // kOrange
    {"Orange", "ORANGE", 99, BlockType::kAir, MidgroundType::kNone, true, 18.0F, 5.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.96F, 0.56F, 0.14F},
    // kMango
    {"Mango", "MANGO", 99, BlockType::kAir, MidgroundType::kNone, true, 24.0F, 6.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.96F, 0.76F, 0.22F},
    // kCoffeeCherry
    {"Coffee Cherry", "COFFEE", 99, BlockType::kAir, MidgroundType::kNone, true, 12.0F, 3.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.54F, 0.22F, 0.18F},
    // kCoconut
    {"Coconut", "COCONT", 99, BlockType::kAir, MidgroundType::kNone, true, 20.0F, 6.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.48F, 0.34F, 0.22F},
    // kChilli
    {"Chilli Pepper", "CHILLI", 99, BlockType::kAir, MidgroundType::kNone, true, 18.0F, 6.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.94F, 0.20F, 0.16F},
    // kSunflower
    {"Sunflower", "SUNFLR", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.98F, 0.84F, 0.18F},
    // kTomato
    {"Tomato", "TOMATO", 99, BlockType::kAir, MidgroundType::kNone, true, 18.0F, 6.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.90F, 0.22F, 0.18F},
    // kPricklyPear
    {"Prickly Pear", "PEAR", 99, BlockType::kAir, MidgroundType::kNone, true, 16.0F, 5.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.86F, 0.28F, 0.54F},
    // kWheat
    {"Wheat", "WHEAT", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.88F, 0.78F, 0.36F},
    // kCorn
    {"Corn", "CORN", 99, BlockType::kAir, MidgroundType::kNone, true, 20.0F, 6.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.96F, 0.86F, 0.26F},
    // kTulipBulb
    {"Tulip Bulb", "TBULB", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.68F, 0.44F, 0.28F},
    // kTulipSeed
    {"Tulip Seed", "TSEED", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.92F, 0.48F, 0.74F},
    // kRainbowCake
    {"Rainbow Cake", "RCAKE", 99, BlockType::kAir, MidgroundType::kNone, true, 65.0F, 35.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.96F, 0.56F, 0.84F},
    // kRawMeat
    {"Raw Meat", "MEAT", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.78F, 0.26F, 0.26F},
    // kLeather
    {"Leather", "LEATHR", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.56F, 0.34F, 0.20F},
    // kMilk
    {"Milk", "MILK", 99, BlockType::kAir, MidgroundType::kNone, true, 24.0F, 10.0F, 0.0F, false, WearableSlot::kHead, 0.0F, 0.96F, 0.96F, 0.98F},
    // kPoison
    {"Poison", "POISON", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.48F, 0.84F, 0.26F},
    // kDodoEgg
    {"Dodo Egg", "EGG", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.92F, 0.90F, 0.82F},
    // kRazor
    {"Razor", "RAZOR", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.78F, 0.82F, 0.88F},
    // kFishingRod
    {"Fishing Rod", "F ROD", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.64F, 0.46F, 0.24F},
    // kCarrotOnStick
    {"Carrot Stick", "C STCK", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.92F, 0.56F, 0.20F},
    // kBronzeSword
    {"Bronze Sword", "B SWRD", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.80F, 0.58F, 0.26F},
    // kIronSword
    {"Iron Sword", "I SWRD", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.84F, 0.86F, 0.90F},
    // kTitaniumSword
    {"Titanium Sword", "T SWRD", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.70F, 0.82F, 0.96F},
    // kCopperBow
    {"Copper Bow", "BOW", 1, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.84F, 0.48F, 0.22F},
    // kCage
    {"Cage", "CAGE", 99, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.62F, 0.64F, 0.68F},
    // kCopperCoin
    {"Copper Coin", "C COIN", 9999, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.86F, 0.50F, 0.24F},
    // kGoldCoin
    {"Gold Coin", "G COIN", 9999, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.98F, 0.84F, 0.22F},
    // kPlatinumCoin
    {"Platinum Coin", "P COIN", 9999, BlockType::kAir, MidgroundType::kNone, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.86F, 0.92F, 0.98F},
    // kTradePortal
    {"Trade Portal", "TRADE", 99, BlockType::kAir, MidgroundType::kTradePortal, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.34F, 0.82F, 0.96F},
    // kCompostBin
    {"Compost Bin", "CMPOST", 99, BlockType::kAir, MidgroundType::kCompostBin, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.52F, 0.38F, 0.22F},
    // kShop
    {"Shop", "SHOP", 99, BlockType::kAir, MidgroundType::kShop, false, 0, 0, 0, false, WearableSlot::kHead, 0.0F, 0.78F, 0.62F, 0.30F},
}};

static_assert(kItemTable.size() == static_cast<std::size_t>(ItemId::kItemCount),
              "kItemTable must match ItemId enum count");

}  // namespace

const ItemInfo& GetItemInfo(ItemId id) noexcept {
    const std::size_t idx = static_cast<std::size_t>(id);
    if (idx >= kItemTable.size()) {
        return kUnknownItem;
    }
    return kItemTable[idx];
}

bool Inventory::AddItem(ItemId id, int count) {
    if (id == ItemId::kNone || count <= 0) {
        return false;
    }

    const int max_stack = GetItemInfo(id).max_stack;
    int remaining = count;

    auto stack_into = [&](ItemStack& stack) {
        if (remaining <= 0 || stack.id != id || stack.count >= max_stack) {
            return;
        }
        const int room = max_stack - stack.count;
        const int add = std::min(room, remaining);
        stack.count += add;
        remaining -= add;
    };

    auto place_into_empty = [&](ItemStack& stack) {
        if (remaining <= 0 || !stack.Empty()) {
            return;
        }
        const int add = std::min(max_stack, remaining);
        stack.id = id;
        stack.count = add;
        remaining -= add;
    };

    // Pass 1: stack into existing primary and active basket sub-slots.
    for (PrimarySlot& slot : slots_) {
        stack_into(slot.item);
        if (slot.item.id == ItemId::kBasket) {
            for (ItemStack& sub : slot.basket_slots) {
                stack_into(sub);
            }
        }
    }

    // Pass 2: fill empty primary slots first.
    for (PrimarySlot& slot : slots_) {
        place_into_empty(slot.item);
    }

    // Pass 3: fill empty sub-slots inside baskets sitting in primary slots.
    for (PrimarySlot& slot : slots_) {
        if (slot.item.id == ItemId::kBasket) {
            for (ItemStack& sub : slot.basket_slots) {
                place_into_empty(sub);
            }
        }
    }

    return remaining < count;
}

bool Inventory::RemoveItem(ItemId id, int count) {
    if (id == ItemId::kNone || count <= 0 || CountItem(id) < count) {
        return false;
    }

    int remaining = count;
    auto take_from = [&](ItemStack& stack) {
        if (remaining <= 0 || stack.id != id || stack.count <= 0) {
            return;
        }
        const int take = std::min(stack.count, remaining);
        stack.count -= take;
        remaining -= take;
        if (stack.count <= 0) {
            stack = ItemStack{};
        }
    };

    for (PrimarySlot& slot : slots_) {
        if (slot.item.id == ItemId::kBasket) {
            for (ItemStack& sub : slot.basket_slots) {
                take_from(sub);
            }
        }
        take_from(slot.item);
    }
    return true;
}

int Inventory::CountItem(ItemId id) const noexcept {
    if (id == ItemId::kNone) {
        return 0;
    }
    int total = 0;
    for (const PrimarySlot& slot : slots_) {
        if (slot.item.id == id) {
            total += slot.item.count;
        }
        if (slot.item.id == ItemId::kBasket) {
            for (const ItemStack& sub : slot.basket_slots) {
                if (sub.id == id) {
                    total += sub.count;
                }
            }
        }
    }
    return total;
}

bool Inventory::ConsumeActiveItem(int count) {
    if (count <= 0) {
        return false;
    }
    PrimarySlot& primary = slots_[static_cast<std::size_t>(active_primary_)];
    ItemStack* target = &primary.item;
    if (active_sub_ >= 0 && primary.item.id == ItemId::kBasket) {
        target = &primary.basket_slots[static_cast<std::size_t>(active_sub_)];
    }
    if (target->Empty() || target->count < count) {
        return false;
    }
    target->count -= count;
    if (target->count <= 0) {
        *target = ItemStack{};
    }
    return true;
}

void Inventory::SelectPrimary(int index) noexcept {
    if (index < 0 || index >= kPrimarySlotCount) {
        return;
    }
    active_primary_ = index;
    active_sub_ = -1;
}

void Inventory::SelectBasketSubSlot(int primary_index, int sub_index) noexcept {
    if (primary_index < 0 || primary_index >= kPrimarySlotCount ||
        sub_index < 0 || sub_index >= kBasketSubSlotCount) {
        return;
    }
    if (slots_[static_cast<std::size_t>(primary_index)].item.id != ItemId::kBasket) {
        return;
    }
    active_primary_ = primary_index;
    active_sub_ = sub_index;
}

int Inventory::ActivePrimary() const noexcept {
    return active_primary_;
}

int Inventory::ActiveSubSlot() const noexcept {
    return active_sub_;
}

ItemStack Inventory::ActiveStack() const noexcept {
    const PrimarySlot& primary = slots_[static_cast<std::size_t>(active_primary_)];
    if (active_sub_ >= 0 && primary.item.id == ItemId::kBasket) {
        return primary.basket_slots[static_cast<std::size_t>(active_sub_)];
    }
    return primary.item;
}

ItemId Inventory::ActiveItemId() const noexcept {
    const ItemStack active = ActiveStack();
    if (active.Empty()) {
        return ItemId::kNone;
    }
    return active.id;
}

const PrimarySlot& Inventory::Slot(int index) const noexcept {
    const int clamped = std::clamp(index, 0, kPrimarySlotCount - 1);
    return slots_[static_cast<std::size_t>(clamped)];
}

bool Inventory::SetSlotItem(int primary_index, ItemId id, int count) {
    if (primary_index < 0 || primary_index >= kPrimarySlotCount) {
        return false;
    }
    PrimarySlot& slot = slots_[static_cast<std::size_t>(primary_index)];
    if (id == ItemId::kNone || count <= 0) {
        slot = PrimarySlot{};
        return true;
    }
    slot.item = ItemStack{id, std::min(count, GetItemInfo(id).max_stack)};
    if (id != ItemId::kBasket) {
        slot.basket_slots = {};
    }
    return true;
}

bool Inventory::SetBasketSubItem(int primary_index,
                                 int sub_index,
                                 ItemId id,
                                 int count) {
    if (primary_index < 0 || primary_index >= kPrimarySlotCount ||
        sub_index < 0 || sub_index >= kBasketSubSlotCount) {
        return false;
    }
    PrimarySlot& slot = slots_[static_cast<std::size_t>(primary_index)];
    if (slot.item.id != ItemId::kBasket) {
        return false;
    }
    ItemStack& sub = slot.basket_slots[static_cast<std::size_t>(sub_index)];
    if (id == ItemId::kNone || count <= 0) {
        sub = ItemStack{};
        return true;
    }
    sub = ItemStack{id, std::min(count, GetItemInfo(id).max_stack)};
    return true;
}

ItemStack Inventory::Wearable(WearableSlot slot) const noexcept {
    return wearables_[static_cast<std::size_t>(slot)];
}

bool Inventory::EquipWearable(WearableSlot slot, ItemId id) {
    if (id == ItemId::kNone) {
        wearables_[static_cast<std::size_t>(slot)] = ItemStack{};
        return true;
    }
    const ItemInfo& info = GetItemInfo(id);
    if (!info.is_wearable || info.wearable_slot != slot) {
        return false;
    }
    wearables_[static_cast<std::size_t>(slot)] = ItemStack{id, 1};
    return true;
}

float Inventory::TotalWarmth() const noexcept {
    float warmth = 0.0F;
    for (const ItemStack& w : wearables_) {
        if (!w.Empty()) {
            warmth += GetItemInfo(w.id).warmth_bonus;
        }
    }
    return warmth;
}

ItemStack Inventory::GetSlotStack(const SlotRef& ref) const noexcept {
    switch (ref.kind) {
        case SlotRef::Kind::kPrimary:
            if (ref.primary < 0 || ref.primary >= kPrimarySlotCount) {
                return ItemStack{};
            }
            return slots_[static_cast<std::size_t>(ref.primary)].item;
        case SlotRef::Kind::kBasketSub:
            if (ref.primary < 0 || ref.primary >= kPrimarySlotCount ||
                ref.sub < 0 || ref.sub >= kBasketSubSlotCount) {
                return ItemStack{};
            }
            if (slots_[static_cast<std::size_t>(ref.primary)].item.id !=
                ItemId::kBasket) {
                return ItemStack{};
            }
            return slots_[static_cast<std::size_t>(ref.primary)]
                .basket_slots[static_cast<std::size_t>(ref.sub)];
        case SlotRef::Kind::kWearable:
            return Wearable(ref.wearable);
    }
    return ItemStack{};
}

bool Inventory::SetSlotStack(const SlotRef& ref, ItemStack stack) {
    if (stack.count <= 0 || stack.id == ItemId::kNone) {
        stack = ItemStack{};
    } else {
        stack.count = std::min(stack.count, GetItemInfo(stack.id).max_stack);
    }
    switch (ref.kind) {
        case SlotRef::Kind::kPrimary:
            return SetSlotItem(ref.primary, stack.id, stack.count);
        case SlotRef::Kind::kBasketSub:
            return SetBasketSubItem(ref.primary, ref.sub, stack.id, stack.count);
        case SlotRef::Kind::kWearable:
            return EquipWearable(ref.wearable, stack.id);
    }
    return false;
}

bool Inventory::ConsumeFromSlot(const SlotRef& ref, int count) {
    if (count <= 0) {
        return false;
    }
    ItemStack stack = GetSlotStack(ref);
    if (stack.Empty() || stack.count < count) {
        return false;
    }
    stack.count -= count;
    return SetSlotStack(ref, stack);
}

bool Inventory::SwapOrMergeSlots(const SlotRef& src, const SlotRef& dst) {
    if (src == dst) {
        return false;
    }
    if (src.kind == SlotRef::Kind::kBasketSub &&
        GetSlotStack(SlotRef{SlotRef::Kind::kPrimary, src.primary}).id !=
            ItemId::kBasket) {
        return false;
    }
    if (dst.kind == SlotRef::Kind::kBasketSub &&
        GetSlotStack(SlotRef{SlotRef::Kind::kPrimary, dst.primary}).id !=
            ItemId::kBasket) {
        return false;
    }

    ItemStack sa = GetSlotStack(src);
    ItemStack sb = GetSlotStack(dst);
    if (sa.Empty() && sb.Empty()) {
        return false;
    }

    // Swapping two primary slots preserves each Basket's nested sub-slots.
    if (src.kind == SlotRef::Kind::kPrimary &&
        dst.kind == SlotRef::Kind::kPrimary) {
        if (src.primary < 0 || src.primary >= kPrimarySlotCount ||
            dst.primary < 0 || dst.primary >= kPrimarySlotCount) {
            return false;
        }
        if (!sa.Empty() && sa.id == sb.id && GetItemInfo(sa.id).max_stack > 1) {
            const int max_stack = GetItemInfo(sa.id).max_stack;
            const int room = max_stack - sb.count;
            if (room > 0) {
                const int move = std::min(room, sa.count);
                sb.count += move;
                sa.count -= move;
                SetSlotItem(src.primary, sa.id, sa.count);
                SetSlotItem(dst.primary, sb.id, sb.count);
                return true;
            }
        }
        std::swap(slots_[static_cast<std::size_t>(src.primary)],
                  slots_[static_cast<std::size_t>(dst.primary)]);
        return true;
    }

    // Disallow nesting baskets inside basket sub-slots.
    if ((src.kind == SlotRef::Kind::kBasketSub && sb.id == ItemId::kBasket) ||
        (dst.kind == SlotRef::Kind::kBasketSub && sa.id == ItemId::kBasket)) {
        return false;
    }

    // Validate wearable slot compatibility on both endpoints.
    auto valid_for_ref = [](const SlotRef& target, const ItemStack& item) noexcept {
        if (target.kind != SlotRef::Kind::kWearable) {
            return true;
        }
        if (item.Empty()) {
            return true;
        }
        const ItemInfo& info = GetItemInfo(item.id);
        return info.is_wearable && info.wearable_slot == target.wearable;
    };
    if (!valid_for_ref(dst, sa) || !valid_for_ref(src, sb)) {
        return false;
    }

    // Merge identical stackables across primary <-> basket sub-slots.
    if (src.kind != SlotRef::Kind::kWearable &&
        dst.kind != SlotRef::Kind::kWearable && !sa.Empty() && sa.id == sb.id) {
        const int max_stack = GetItemInfo(sa.id).max_stack;
        const int room = max_stack - sb.count;
        if (room > 0) {
            const int move = std::min(room, sa.count);
            sb.count += move;
            sa.count -= move;
            SetSlotStack(src, sa);
            SetSlotStack(dst, sb);
            return true;
        }
    }

    if (!SetSlotStack(dst, sa)) {
        return false;
    }
    if (!SetSlotStack(src, sb)) {
        SetSlotStack(dst, sb);
        return false;
    }
    return true;
}

void Inventory::ClearAll() noexcept {
    slots_ = {};
    wearables_ = {};
    active_primary_ = 0;
    active_sub_ = -1;
}

void Inventory::GiveStarterLoadout() {
    ClearAll();
    SetSlotItem(0, ItemId::kFlintSpade, 1);
    SetSlotItem(1, ItemId::kBasket, 1);
    SetBasketSubItem(1, 0, ItemId::kApple, 5);
    SetBasketSubItem(1, 1, ItemId::kStick, 10);
    SetBasketSubItem(1, 2, ItemId::kFlint, 2);
    SetBasketSubItem(1, 3, ItemId::kTorch, 8);
    SetSlotItem(2, ItemId::kFlintPickaxe, 1);
    SetSlotItem(3, ItemId::kKelp, 2);
    SetSlotItem(4, ItemId::kDirt, 10);

    EquipWearable(WearableSlot::kTorso, ItemId::kLinenShirt);
    EquipWearable(WearableSlot::kLegs, ItemId::kLinenPants);
}

}  // namespace blockheads
