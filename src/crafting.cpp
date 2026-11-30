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
                          int target_level = 1,
                          bool requires_power = false) noexcept {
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
    r.requires_power = requires_power;
    return r;
}

const Recipe kAllRecipes[] = {
    // Portal (Lv 1..6 upgrades + gem pickaxes + Portal Chest + Golden Bed)
    MakeRecipe(1, MidgroundType::kPortal, 1, "Warp Workbench", ItemId::kWorkbench, 1, 1.5F, {{{ItemId::kDirt, 1}}}, 1),
    MakeRecipe(2, MidgroundType::kPortal, 1, "Upgrade Amethyst", ItemId::kNone, 0, 2.5F, {{{ItemId::kAmethyst, 1}, {ItemId::kTimeCrystal, 20}}}, 2, true, 2),
    MakeRecipe(3, MidgroundType::kPortal, 2, "Amethyst Pickaxe", ItemId::kAmethystPickaxe, 1, 2.0F, {{{ItemId::kAmethyst, 3}, {ItemId::kGoldIngot, 2}}}, 2),
    MakeRecipe(4, MidgroundType::kPortal, 2, "Upgrade Sapphire", ItemId::kNone, 0, 2.5F, {{{ItemId::kSapphire, 1}, {ItemId::kTimeCrystal, 40}}}, 2, true, 3),
    MakeRecipe(5, MidgroundType::kPortal, 3, "Sapphire Pickaxe", ItemId::kSapphirePickaxe, 1, 2.0F, {{{ItemId::kSapphire, 3}, {ItemId::kGoldIngot, 2}}}, 2),
    MakeRecipe(6, MidgroundType::kPortal, 3, "Upgrade Emerald", ItemId::kNone, 0, 2.5F, {{{ItemId::kEmerald, 1}, {ItemId::kTimeCrystal, 60}}}, 2, true, 4),
    MakeRecipe(7, MidgroundType::kPortal, 4, "Emerald Pickaxe", ItemId::kEmeraldPickaxe, 1, 2.0F, {{{ItemId::kEmerald, 3}, {ItemId::kPlatinumIngot, 2}}}, 2),
    MakeRecipe(8, MidgroundType::kPortal, 4, "Upgrade Ruby", ItemId::kNone, 0, 2.5F, {{{ItemId::kRuby, 1}, {ItemId::kTimeCrystal, 80}}}, 2, true, 5),
    MakeRecipe(9, MidgroundType::kPortal, 5, "Ruby Pickaxe", ItemId::kRubyPickaxe, 1, 2.0F, {{{ItemId::kRuby, 3}, {ItemId::kPlatinumIngot, 2}}}, 2),
    MakeRecipe(100, MidgroundType::kPortal, 5, "Upgrade Diamond", ItemId::kNone, 0, 3.0F, {{{ItemId::kDiamond, 1}, {ItemId::kTimeCrystal, 100}}}, 2, true, 6),
    MakeRecipe(101, MidgroundType::kPortal, 6, "Diamond Pickaxe", ItemId::kDiamondPickaxe, 1, 2.5F, {{{ItemId::kDiamond, 3}, {ItemId::kTitaniumIngot, 2}}}, 2),
    MakeRecipe(102, MidgroundType::kPortal, 6, "Portal Chest", ItemId::kPortalChest, 1, 2.5F, {{{ItemId::kDiamond, 1}, {ItemId::kSteelIngot, 5}, {ItemId::kTimeCrystal, 10}}}, 3),
    MakeRecipe(103, MidgroundType::kPortal, 6, "Golden Bed", ItemId::kGoldenBed, 1, 2.5F, {{{ItemId::kSoftBed, 1}, {ItemId::kGoldIngot, 5}}}, 2),
    MakeRecipe(104, MidgroundType::kPortal, 1, "Trade Portal", ItemId::kTradePortal, 1, 2.5F, {{{ItemId::kGoldIngot, 2}, {ItemId::kTimeCrystal, 5}}}, 2),

    // Workbench Lv 1..4
    MakeRecipe(10, MidgroundType::kWorkbench, 1, "Campfire", ItemId::kCampfire, 1, 1.5F, {{{ItemId::kStick, 10}}}, 1),
    MakeRecipe(11, MidgroundType::kWorkbench, 1, "Woodwork Bench", ItemId::kWoodworkBench, 1, 1.5F, {{{ItemId::kStick, 4}}}, 1),
    MakeRecipe(12, MidgroundType::kWorkbench, 1, "Craft Bench", ItemId::kCraftBench, 1, 1.5F, {{{ItemId::kDirt, 1}, {ItemId::kStick, 1}}}, 2),
    MakeRecipe(13, MidgroundType::kWorkbench, 1, "Tool Bench", ItemId::kToolBench, 1, 1.5F, {{{ItemId::kDirt, 1}, {ItemId::kFlint, 1}}}, 2),
    MakeRecipe(14, MidgroundType::kWorkbench, 1, "Upgrade Lv.2", ItemId::kNone, 0, 2.0F, {{{ItemId::kStone, 5}}}, 1, true, 2),
    MakeRecipe(15, MidgroundType::kWorkbench, 2, "Kiln", ItemId::kKiln, 1, 2.5F, {{{ItemId::kStone, 1}, {ItemId::kClay, 1}, {ItemId::kStick, 10}}}, 3),
    MakeRecipe(16, MidgroundType::kWorkbench, 2, "Furnace", ItemId::kFurnace, 1, 2.5F, {{{ItemId::kStone, 1}, {ItemId::kCharcoal, 10}}}, 2),
    MakeRecipe(17, MidgroundType::kWorkbench, 2, "Tailor Bench", ItemId::kTailorBench, 1, 2.0F, {{{ItemId::kWood, 3}, {ItemId::kCopperIngot, 1}}}, 2),
    MakeRecipe(18, MidgroundType::kWorkbench, 2, "Press", ItemId::kPress, 1, 2.0F, {{{ItemId::kStone, 5}, {ItemId::kCopperIngot, 2}}}, 2),
    MakeRecipe(19, MidgroundType::kWorkbench, 2, "Builders Bench", ItemId::kBuildersBench, 1, 2.0F, {{{ItemId::kRedBrick, 5}, {ItemId::kStone, 5}}}, 2),
    MakeRecipe(109, MidgroundType::kWorkbench, 2, "Compost Bin", ItemId::kCompostBin, 1, 2.0F, {{{ItemId::kWood, 4}, {ItemId::kDirt, 2}}}, 2),
    MakeRecipe(110, MidgroundType::kWorkbench, 2, "Upgrade Lv.3", ItemId::kNone, 0, 2.5F, {{{ItemId::kBronzeIngot, 5}}}, 1, true, 3),
    MakeRecipe(111, MidgroundType::kWorkbench, 3, "Metalwork Bench", ItemId::kMetalworkBench, 1, 2.5F, {{{ItemId::kIronIngot, 3}, {ItemId::kMarble, 3}}}, 2),
    MakeRecipe(112, MidgroundType::kWorkbench, 3, "Dye Bench", ItemId::kDyeBench, 1, 2.0F, {{{ItemId::kWood, 3}, {ItemId::kTinBucket, 1}}}, 2),
    MakeRecipe(113, MidgroundType::kWorkbench, 3, "Mixing Bench", ItemId::kMixingBench, 1, 2.0F, {{{ItemId::kWood, 3}, {ItemId::kTinIngot, 2}}}, 2),
    MakeRecipe(114, MidgroundType::kWorkbench, 3, "Armor Bench", ItemId::kArmorBench, 1, 2.5F, {{{ItemId::kIronIngot, 5}, {ItemId::kMarble, 3}}}, 2),
    MakeRecipe(115, MidgroundType::kWorkbench, 3, "Train Yard", ItemId::kTrainYard, 1, 2.5F, {{{ItemId::kIronIngot, 5}, {ItemId::kWood, 5}}}, 2),
    MakeRecipe(124, MidgroundType::kWorkbench, 3, "Shop", ItemId::kShop, 1, 2.5F, {{{ItemId::kWood, 5}, {ItemId::kGoldCoin, 1}}}, 2),
    MakeRecipe(116, MidgroundType::kWorkbench, 3, "Upgrade Lv.4", ItemId::kNone, 0, 3.0F, {{{ItemId::kSteelIngot, 5}}}, 1, true, 4),
    MakeRecipe(117, MidgroundType::kWorkbench, 4, "Steam Generator", ItemId::kSteamGenerator, 1, 2.5F, {{{ItemId::kSteelIngot, 3}, {ItemId::kCopperWire, 2}}}, 2),
    MakeRecipe(118, MidgroundType::kWorkbench, 4, "Solar Panel", ItemId::kSolarPanel, 1, 2.5F, {{{ItemId::kGlass, 2}, {ItemId::kSteelIngot, 2}, {ItemId::kCopperWire, 2}}}, 3),
    MakeRecipe(119, MidgroundType::kWorkbench, 4, "Flywheel", ItemId::kFlywheel, 1, 2.5F, {{{ItemId::kSteelIngot, 3}, {ItemId::kCopperWire, 2}}}, 2),
    MakeRecipe(120, MidgroundType::kWorkbench, 4, "Elevator Motor", ItemId::kElevatorMotor, 1, 2.5F, {{{ItemId::kSteelIngot, 3}, {ItemId::kCopperWire, 3}}}, 2),
    MakeRecipe(121, MidgroundType::kWorkbench, 4, "Refinery", ItemId::kRefinery, 1, 3.0F, {{{ItemId::kSteelIngot, 5}, {ItemId::kCopperWire, 2}}}, 2),
    MakeRecipe(122, MidgroundType::kWorkbench, 4, "Electric Sluice", ItemId::kElectricSluice, 1, 3.0F, {{{ItemId::kSteelIngot, 4}, {ItemId::kCopperWire, 3}}}, 2),
    MakeRecipe(123, MidgroundType::kWorkbench, 4, "Egg Extractor", ItemId::kEggExtractor, 1, 3.0F, {{{ItemId::kSteelIngot, 4}, {ItemId::kGoldIngot, 1}, {ItemId::kCopperWire, 2}}}, 3),

    // Campfire
    MakeRecipe(20, MidgroundType::kCampfire, 1, "Torch x2", ItemId::kTorch, 2, 1.0F, {{{ItemId::kStick, 1}}}, 1),
    MakeRecipe(21, MidgroundType::kCampfire, 1, "Charcoal x2", ItemId::kCharcoal, 2, 1.5F, {{{ItemId::kStick, 2}}}, 1),
    MakeRecipe(22, MidgroundType::kCampfire, 1, "Cooked Meal", ItemId::kCookedMeat, 1, 2.0F, {{{ItemId::kApple, 1}, {ItemId::kStick, 1}}}, 2),

    // Craft Bench
    MakeRecipe(30, MidgroundType::kCraftBench, 1, "Basket", ItemId::kBasket, 1, 1.5F, {{{ItemId::kStick, 5}}}, 1),
    MakeRecipe(31, MidgroundType::kCraftBench, 1, "Platform x2", ItemId::kReinforcedPlatform, 2, 1.5F, {{{ItemId::kStone, 2}}}, 1),
    MakeRecipe(32, MidgroundType::kCraftBench, 1, "Copper Wire x4", ItemId::kCopperWire, 4, 1.5F, {{{ItemId::kCopperIngot, 1}}}, 1),
    MakeRecipe(33, MidgroundType::kCraftBench, 1, "Rail x5", ItemId::kRail, 5, 1.5F, {{{ItemId::kIronIngot, 1}, {ItemId::kWood, 1}}}, 2),
    MakeRecipe(34, MidgroundType::kCraftBench, 1, "Steel Lantern", ItemId::kSteelLantern, 1, 2.0F, {{{ItemId::kSteelIngot, 1}, {ItemId::kGlass, 1}}}, 2),
    MakeRecipe(35, MidgroundType::kCraftBench, 1, "Fishing Rod", ItemId::kFishingRod, 1, 1.5F, {{{ItemId::kStick, 2}, {ItemId::kLinen, 1}}}, 2),
    MakeRecipe(36, MidgroundType::kCraftBench, 1, "Carrot Stick", ItemId::kCarrotOnStick, 1, 1.5F, {{{ItemId::kStick, 1}, {ItemId::kCarrot, 1}}}, 2),
    MakeRecipe(37, MidgroundType::kCraftBench, 1, "Cage", ItemId::kCage, 1, 1.5F, {{{ItemId::kIronIngot, 2}, {ItemId::kWood, 1}}}, 2),

    // Woodwork Bench
    MakeRecipe(40, MidgroundType::kWoodworkBench, 1, "Wooden Bed", ItemId::kWoodenBed, 1, 2.0F, {{{ItemId::kStick, 6}}}, 1),
    MakeRecipe(41, MidgroundType::kWoodworkBench, 1, "Soft Bed", ItemId::kSoftBed, 1, 2.5F, {{{ItemId::kWoodenBed, 1}, {ItemId::kLinen, 3}}}, 2),
    MakeRecipe(42, MidgroundType::kWoodworkBench, 1, "Wooden Chest", ItemId::kWoodenChest, 1, 2.0F, {{{ItemId::kStick, 8}}}, 1),
    MakeRecipe(43, MidgroundType::kWoodworkBench, 1, "Ladder x4", ItemId::kLadder, 4, 1.5F, {{{ItemId::kWood, 2}}}, 1),
    MakeRecipe(44, MidgroundType::kWoodworkBench, 1, "Stairs x4", ItemId::kStairs, 4, 1.5F, {{{ItemId::kWood, 2}}}, 1),
    MakeRecipe(45, MidgroundType::kWoodworkBench, 1, "Wooden Door", ItemId::kWoodenDoor, 1, 1.5F, {{{ItemId::kWood, 2}}}, 1),
    MakeRecipe(46, MidgroundType::kWoodworkBench, 1, "Trapdoor", ItemId::kTrapdoor, 1, 1.5F, {{{ItemId::kWood, 2}}}, 1),
    MakeRecipe(47, MidgroundType::kWoodworkBench, 1, "Wooden Boat", ItemId::kBoat, 1, 2.5F, {{{ItemId::kWood, 5}}}, 1),
    MakeRecipe(48, MidgroundType::kWoodworkBench, 1, "Owner Sign", ItemId::kOwnershipSign, 1, 2.0F, {{{ItemId::kWood, 2}, {ItemId::kCopperIngot, 1}}}, 2),
    MakeRecipe(49, MidgroundType::kWoodworkBench, 1, "Cabinet", ItemId::kDisplayCabinet, 1, 2.0F, {{{ItemId::kWood, 2}, {ItemId::kGlass, 2}}}, 2),

    // Tool Bench Lv 1-4
    MakeRecipe(50, MidgroundType::kToolBench, 1, "Flint Pickaxe", ItemId::kFlintPickaxe, 1, 1.5F, {{{ItemId::kStick, 1}, {ItemId::kFlint, 2}}}, 2),
    MakeRecipe(51, MidgroundType::kToolBench, 1, "Flint Spade", ItemId::kFlintSpade, 1, 1.5F, {{{ItemId::kStick, 1}, {ItemId::kFlint, 1}}}, 2),
    MakeRecipe(52, MidgroundType::kToolBench, 1, "Flint Machete", ItemId::kFlintMachete, 1, 1.5F, {{{ItemId::kStick, 1}, {ItemId::kFlint, 2}}}, 2),
    MakeRecipe(53, MidgroundType::kToolBench, 1, "Upgrade Lv.2", ItemId::kNone, 0, 2.0F, {{{ItemId::kStone, 5}}}, 1, true, 2),
    MakeRecipe(54, MidgroundType::kToolBench, 2, "Stone Pickaxe", ItemId::kStonePickaxe, 1, 2.0F, {{{ItemId::kStick, 1}, {ItemId::kStone, 2}}}, 2),
    MakeRecipe(55, MidgroundType::kToolBench, 2, "Stone Spade", ItemId::kStoneSpade, 1, 2.0F, {{{ItemId::kStick, 1}, {ItemId::kStone, 1}}}, 2),
    MakeRecipe(56, MidgroundType::kToolBench, 2, "Upgrade Lv.3", ItemId::kNone, 0, 2.5F, {{{ItemId::kBronzeIngot, 5}}}, 1, true, 3),
    MakeRecipe(57, MidgroundType::kToolBench, 3, "Bronze Pickaxe", ItemId::kBronzePickaxe, 1, 2.5F, {{{ItemId::kStick, 1}, {ItemId::kBronzeIngot, 3}}}, 2),
    MakeRecipe(58, MidgroundType::kToolBench, 3, "Tin Spade", ItemId::kTinSpade, 1, 2.5F, {{{ItemId::kStick, 1}, {ItemId::kTinIngot, 2}}}, 2),
    MakeRecipe(59, MidgroundType::kToolBench, 3, "Iron Pickaxe", ItemId::kIronPickaxe, 1, 2.5F, {{{ItemId::kStick, 1}, {ItemId::kIronIngot, 3}}}, 2),

    // Kiln
    MakeRecipe(60, MidgroundType::kKiln, 1, "Charcoal x2", ItemId::kCharcoal, 2, 1.5F, {{{ItemId::kStick, 2}}}, 1),
    MakeRecipe(61, MidgroundType::kKiln, 1, "Glass", ItemId::kGlass, 1, 1.5F, {{{ItemId::kSand, 2}}}, 1),
    MakeRecipe(62, MidgroundType::kKiln, 1, "Red Brick", ItemId::kRedBrick, 1, 1.5F, {{{ItemId::kClay, 2}}}, 1),
    MakeRecipe(63, MidgroundType::kKiln, 1, "Oil Lantern", ItemId::kOilLantern, 1, 2.0F, {{{ItemId::kClay, 1}, {ItemId::kGlass, 1}}}, 2),

    // Furnace
    MakeRecipe(70, MidgroundType::kFurnace, 1, "Copper Ingot", ItemId::kCopperIngot, 1, 2.0F, {{{ItemId::kCopperOre, 3}}}, 1),
    MakeRecipe(71, MidgroundType::kFurnace, 1, "Tin Ingot", ItemId::kTinIngot, 1, 2.0F, {{{ItemId::kTinOre, 3}}}, 1),
    MakeRecipe(72, MidgroundType::kFurnace, 1, "Bronze Ingot", ItemId::kBronzeIngot, 1, 2.5F, {{{ItemId::kCopperIngot, 2}, {ItemId::kTinIngot, 1}}}, 2),
    MakeRecipe(73, MidgroundType::kFurnace, 1, "Iron Ingot", ItemId::kIronIngot, 1, 2.5F, {{{ItemId::kIronOre, 3}}}, 1),
    MakeRecipe(74, MidgroundType::kFurnace, 1, "Steel Ingot", ItemId::kSteelIngot, 1, 3.0F, {{{ItemId::kIronIngot, 3}, {ItemId::kCharcoal, 3}}}, 2),
    MakeRecipe(75, MidgroundType::kFurnace, 1, "Gold Ingot", ItemId::kGoldIngot, 1, 2.5F, {{{ItemId::kGoldOre, 3}}}, 1),
    MakeRecipe(76, MidgroundType::kFurnace, 1, "Platinum Ingot", ItemId::kPlatinumIngot, 1, 3.0F, {{{ItemId::kPlatinumOre, 3}}}, 1),
    MakeRecipe(77, MidgroundType::kFurnace, 1, "Titanium Ingot", ItemId::kTitaniumIngot, 1, 3.5F, {{{ItemId::kTitaniumOre, 3}, {ItemId::kCharcoal, 3}}}, 2),

    // Metalwork Bench
    MakeRecipe(200, MidgroundType::kMetalworkBench, 1, "Tin Bucket", ItemId::kTinBucket, 1, 1.5F, {{{ItemId::kTinIngot, 1}}}, 1),
    MakeRecipe(201, MidgroundType::kMetalworkBench, 1, "Steel Pickaxe", ItemId::kSteelPickaxe, 1, 2.5F, {{{ItemId::kSteelIngot, 3}, {ItemId::kStick, 1}}}, 2),
    MakeRecipe(202, MidgroundType::kMetalworkBench, 1, "Gold Pickaxe", ItemId::kGoldPickaxe, 1, 2.5F, {{{ItemId::kGoldIngot, 3}, {ItemId::kStick, 1}}}, 2),
    MakeRecipe(203, MidgroundType::kMetalworkBench, 1, "Titanium Pick", ItemId::kTitaniumPickaxe, 1, 3.0F, {{{ItemId::kTitaniumIngot, 3}, {ItemId::kStick, 1}}}, 2),
    MakeRecipe(204, MidgroundType::kMetalworkBench, 1, "Iron Door", ItemId::kIronDoor, 1, 2.0F, {{{ItemId::kIronIngot, 3}}}, 1),
    MakeRecipe(205, MidgroundType::kMetalworkBench, 1, "Safe", ItemId::kSafe, 1, 2.5F, {{{ItemId::kIronIngot, 5}}}, 1),
    MakeRecipe(206, MidgroundType::kMetalworkBench, 1, "Elev Shaft x4", ItemId::kElevatorShaft, 4, 2.0F, {{{ItemId::kSteelIngot, 2}, {ItemId::kCopperWire, 1}}}, 2),
    MakeRecipe(207, MidgroundType::kMetalworkBench, 1, "Razor", ItemId::kRazor, 1, 1.5F, {{{ItemId::kIronIngot, 1}, {ItemId::kStick, 1}}}, 2),
    MakeRecipe(208, MidgroundType::kMetalworkBench, 1, "Bronze Sword", ItemId::kBronzeSword, 1, 2.0F, {{{ItemId::kBronzeIngot, 2}, {ItemId::kStick, 1}}}, 2),
    MakeRecipe(209, MidgroundType::kMetalworkBench, 1, "Iron Sword", ItemId::kIronSword, 1, 2.0F, {{{ItemId::kIronIngot, 2}, {ItemId::kStick, 1}}}, 2),
    MakeRecipe(250, MidgroundType::kMetalworkBench, 1, "Titanium Sword", ItemId::kTitaniumSword, 1, 2.5F, {{{ItemId::kTitaniumIngot, 2}, {ItemId::kStick, 1}}}, 2),
    MakeRecipe(251, MidgroundType::kMetalworkBench, 1, "Copper Bow", ItemId::kCopperBow, 1, 2.0F, {{{ItemId::kCopperIngot, 2}, {ItemId::kLinen, 1}}}, 2),

    // Armor Bench & Tailor Bench
    MakeRecipe(210, MidgroundType::kTailorBench, 1, "Linen Cap", ItemId::kLinenCap, 1, 1.5F, {{{ItemId::kLinen, 2}}}, 1),
    MakeRecipe(211, MidgroundType::kTailorBench, 1, "Linen Shirt", ItemId::kLinenShirt, 1, 1.5F, {{{ItemId::kLinen, 3}}}, 1),
    MakeRecipe(212, MidgroundType::kTailorBench, 1, "Linen Pants", ItemId::kLinenPants, 1, 1.5F, {{{ItemId::kLinen, 3}}}, 1),
    MakeRecipe(213, MidgroundType::kTailorBench, 1, "Tin Foil Hat", ItemId::kTinFoilHat, 1, 2.0F, {{{ItemId::kTinIngot, 2}, {ItemId::kLinenCap, 1}}}, 2),
    MakeRecipe(214, MidgroundType::kArmorBench, 1, "Iron Helmet", ItemId::kIronHelmet, 1, 2.0F, {{{ItemId::kIronIngot, 3}}}, 1),
    MakeRecipe(215, MidgroundType::kArmorBench, 1, "Titanium Armor", ItemId::kTitaniumArmor, 1, 3.0F, {{{ItemId::kTitaniumIngot, 5}, {ItemId::kCarbonFiber, 2}}}, 2),
    MakeRecipe(216, MidgroundType::kArmorBench, 1, "Jetpack", ItemId::kJetpack, 1, 3.5F, {{{ItemId::kSteelIngot, 5}, {ItemId::kCarbonFiber, 3}, {ItemId::kJetpackFuel, 1}}}, 3),

    // Train Yard
    MakeRecipe(220, MidgroundType::kTrainYard, 1, "Train Station", ItemId::kTrainStation, 1, 2.5F, {{{ItemId::kSteelIngot, 3}, {ItemId::kWood, 5}}}, 2),
    MakeRecipe(221, MidgroundType::kTrainYard, 1, "Rail Handcar", ItemId::kRailHandcar, 1, 2.0F, {{{ItemId::kIronIngot, 3}, {ItemId::kWood, 2}}}, 2),
    MakeRecipe(222, MidgroundType::kTrainYard, 1, "Locomotive", ItemId::kSteamLocomotive, 1, 3.5F, {{{ItemId::kSteelIngot, 8}, {ItemId::kCopperIngot, 3}}}, 2),

    // Press, Dye Bench, Mixing Bench, Refinery, Builders Bench, Electric Sluice
    MakeRecipe(230, MidgroundType::kPress, 1, "Red Pigment", ItemId::kPigmentRed, 1, 1.5F, {{{ItemId::kClay, 2}}}, 1),
    MakeRecipe(231, MidgroundType::kPress, 1, "Blue Pigment", ItemId::kPigmentBlue, 1, 1.5F, {{{ItemId::kLapisLazuli, 1}}}, 1),
    MakeRecipe(232, MidgroundType::kPress, 1, "Yellow Pigment", ItemId::kPigmentYellow, 1, 1.5F, {{{ItemId::kSandstone, 2}}}, 1),
    MakeRecipe(233, MidgroundType::kPress, 1, "Carbon Fiber", ItemId::kCarbonFiber, 1, 2.0F, {{{ItemId::kCharcoal, 4}}}, 1),
    MakeRecipe(234, MidgroundType::kPress, 1, "Crude Oil", ItemId::kOil, 2, 2.0F, {{{ItemId::kBlackSand, 2}}}, 1),
    MakeRecipe(235, MidgroundType::kMixingBench, 1, "Paint Bucket", ItemId::kPaintBucket, 1, 2.0F, {{{ItemId::kTinBucket, 1}, {ItemId::kOil, 5}, {ItemId::kPigmentRed, 1}}}, 3),
    MakeRecipe(236, MidgroundType::kMixingBench, 1, "Paint Stripper", ItemId::kPaintStripper, 1, 1.5F, {{{ItemId::kOil, 2}, {ItemId::kLimestone, 1}}}, 2),
    MakeRecipe(237, MidgroundType::kDyeBench, 1, "Paint Bucket", ItemId::kPaintBucket, 1, 2.0F, {{{ItemId::kTinBucket, 1}, {ItemId::kOil, 5}, {ItemId::kPigmentBlue, 1}}}, 3),
    MakeRecipe(238, MidgroundType::kBuildersBench, 1, "Reinforced Plat", ItemId::kReinforcedPlatform, 4, 1.5F, {{{ItemId::kStone, 4}, {ItemId::kIronIngot, 1}}}, 2),
    MakeRecipe(239, MidgroundType::kBuildersBench, 1, "Feeder Chest", ItemId::kFeederChest, 1, 2.0F, {{{ItemId::kWood, 4}, {ItemId::kIronIngot, 1}}}, 2),
    MakeRecipe(240, MidgroundType::kRefinery, 1, "Jetpack Fuel x2", ItemId::kJetpackFuel, 2, 2.5F, {{{ItemId::kOil, 3}}}, 1, false, 1, true),
    MakeRecipe(241, MidgroundType::kElectricSluice, 1, "Sluice Gold Ore", ItemId::kGoldOre, 2, 2.5F, {{{ItemId::kDirt, 5}}}, 1, false, 1, true),
    MakeRecipe(242, MidgroundType::kEggExtractor, 1, "Extract Feather", ItemId::kDodoFeather, 2, 2.5F, {{{ItemId::kApple, 1}}}, 1, false, 1, true),
    // Phase 7: Compost Bin, Rainbow Cake, & Shop
    MakeRecipe(260, MidgroundType::kCompostBin, 1, "Compost x2", ItemId::kCompost, 2, 1.5F, {{{ItemId::kDirt, 2}, {ItemId::kFlax, 1}}}, 2),
    MakeRecipe(261, MidgroundType::kCompostBin, 1, "Compost (Apple)", ItemId::kCompost, 2, 1.5F, {{{ItemId::kDirt, 2}, {ItemId::kApple, 1}}}, 2),
    MakeRecipe(262, MidgroundType::kMixingBench, 1, "Rainbow Cake", ItemId::kRainbowCake, 1, 2.5F, {{{ItemId::kWheat, 2}, {ItemId::kMilk, 1}, {ItemId::kDodoEgg, 1}}}, 3),
    MakeRecipe(263, MidgroundType::kCampfire, 1, "Cooked Meal (Meat)", ItemId::kCookedMeat, 1, 2.0F, {{{ItemId::kRawMeat, 1}, {ItemId::kStick, 1}}}, 2),
    MakeRecipe(264, MidgroundType::kShop, 1, "Sell Flax (5C)", ItemId::kCopperCoin, 5, 1.0F, {{{ItemId::kFlax, 2}}}, 1),
    MakeRecipe(265, MidgroundType::kShop, 1, "Sell Wood (10C)", ItemId::kCopperCoin, 10, 1.0F, {{{ItemId::kWood, 2}}}, 1),
};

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
