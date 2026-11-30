#ifndef BLOCKHEADS_SRC_INVENTORY_HPP_
#define BLOCKHEADS_SRC_INVENTORY_HPP_

#include "world.hpp"

#include <array>
#include <cstdint>

namespace blockheads {

inline constexpr int kPrimarySlotCount = 7;
inline constexpr int kBasketSubSlotCount = 4;
inline constexpr int kMaxStackSize = 99;
inline constexpr int kWearableSlotCount = 4;

enum class WearableSlot : std::uint8_t {
    kHead = 0,
    kTorso = 1,
    kLegs = 2,
    kFeet = 3,
};

enum class ItemId : std::uint16_t {
    kNone = 0,
    kDirt,
    kStone,
    kSand,
    kClay,
    kLimestone,
    kMarble,
    kWood,
    kStick,
    kFlint,
    kCharcoal,
    kCopperOre,
    kTinOre,
    kIronOre,
    kCopperIngot,
    kTinIngot,
    kBronzeIngot,
    kIronIngot,
    kRedBrick,
    kGlass,
    kReinforcedPlatform,
    kLinen,
    kFlax,
    kDodoFeather,
    kTimeCrystal,
    kApple,
    kCarrot,
    kCookedMeat,
    kKelp,
    kFlintPickaxe,
    kStonePickaxe,
    kBronzePickaxe,
    kFlintSpade,
    kStoneSpade,
    kTinSpade,
    kFlintMachete,
    kFlintAxe,
    kBasket,
    kTorch,
    kOilLantern,
    kWorkbench,
    kCampfire,
    kWoodworkBench,
    kCraftBench,
    kToolBench,
    kKiln,
    kFurnace,
    kWoodenBed,
    kSoftBed,
    kWoodenChest,
    kLinenCap,
    kLinenShirt,
    kLinenPants,
    kFurBoots,
    kSandstone,
    kRedMarble,
    kGranite,
    kBlackSand,
    kLapisLazuli,
    kBasalt,
    kGoldOre,
    kPlatinumOre,
    kTitaniumOre,
    kGoldIngot,
    kPlatinumIngot,
    kTitaniumIngot,
    kAmethyst,
    kSapphire,
    kEmerald,
    kRuby,
    kDiamond,
    kSteelLantern,
    kGoldenChest,
    kNorthPoleHat,
    kSunriseHat,
    kSouthPoleBoots,
    kSunsetSkirt,
    // Phase 6 items
    kSteelIngot,
    kCarbonFiber,
    kOil,
    kJetpackFuel,
    kPigmentRed,
    kPigmentBlue,
    kPigmentYellow,
    kTinBucket,
    kIronPickaxe,
    kSteelPickaxe,
    kGoldPickaxe,
    kTitaniumPickaxe,
    kAmethystPickaxe,
    kSapphirePickaxe,
    kEmeraldPickaxe,
    kRubyPickaxe,
    kDiamondPickaxe,
    kIronHelmet,
    kIceArmor,
    kTitaniumArmor,
    kTinFoilHat,
    kJetpack,
    kBoat,
    kRailHandcar,
    kSteamLocomotive,
    kPaintBucket,
    kPaintStripper,
    kTailorBench,
    kDyeBench,
    kMixingBench,
    kPress,
    kBuildersBench,
    kMetalworkBench,
    kArmorBench,
    kTrainYard,
    kRefinery,
    kElectricSluice,
    kEggExtractor,
    kSteamGenerator,
    kSolarPanel,
    kFlywheel,
    kCopperWire,
    kElevatorMotor,
    kLadder,
    kStairs,
    kWoodenDoor,
    kIronDoor,
    kTrapdoor,
    kElevatorShaft,
    kRail,
    kTrainStation,
    kSafe,
    kDisplayCabinet,
    kFeederChest,
    kPortalChest,
    kOwnershipSign,
    kGoldenBed,
    // Phase 7 items (Flora, Fauna, Weapons, Coins & Economy)
    kCompost,
    kPineCone,
    kCherry,
    kMapleSeed,
    kLime,
    kOrange,
    kMango,
    kCoffeeCherry,
    kCoconut,
    kChilli,
    kSunflower,
    kTomato,
    kPricklyPear,
    kWheat,
    kCorn,
    kTulipBulb,
    kTulipSeed,
    kRainbowCake,
    kRawMeat,
    kLeather,
    kMilk,
    kPoison,
    kDodoEgg,
    kRazor,
    kFishingRod,
    kCarrotOnStick,
    kBronzeSword,
    kIronSword,
    kTitaniumSword,
    kCopperBow,
    kCage,
    kCopperCoin,
    kGoldCoin,
    kPlatinumCoin,
    kTradePortal,
    kCompostBin,
    kShop,
    kItemCount,
};

constexpr int GetGemPickaxeMultiplier(ItemId id) noexcept {
    switch (id) {
        case ItemId::kAmethystPickaxe:
            return 2;
        case ItemId::kSapphirePickaxe:
            return 3;
        case ItemId::kEmeraldPickaxe:
            return 4;
        case ItemId::kRubyPickaxe:
            return 5;
        case ItemId::kDiamondPickaxe:
            return 6;
        default:
            return 1;
    }
}

constexpr bool IsPickaxeTool(ItemId id) noexcept {
    switch (id) {
        case ItemId::kFlintPickaxe:
        case ItemId::kStonePickaxe:
        case ItemId::kBronzePickaxe:
        case ItemId::kIronPickaxe:
        case ItemId::kSteelPickaxe:
        case ItemId::kGoldPickaxe:
        case ItemId::kTitaniumPickaxe:
        case ItemId::kAmethystPickaxe:
        case ItemId::kSapphirePickaxe:
        case ItemId::kEmeraldPickaxe:
        case ItemId::kRubyPickaxe:
        case ItemId::kDiamondPickaxe:
            return true;
        default:
            return false;
    }
}

struct ItemInfo {
    const char* name = "Empty";
    const char* short_name = "";
    int max_stack = kMaxStackSize;
    BlockType place_block = BlockType::kAir;
    MidgroundType place_midground = MidgroundType::kNone;
    bool is_food = false;
    float hunger_restore = 0.0F;
    float health_restore = 0.0F;
    float air_restore = 0.0F;
    bool is_wearable = false;
    WearableSlot wearable_slot = WearableSlot::kHead;
    float warmth_bonus = 0.0F;
    float icon_r = 0.5F;
    float icon_g = 0.5F;
    float icon_b = 0.5F;
};

const ItemInfo& GetItemInfo(ItemId id) noexcept;

struct ItemStack {
    ItemId id = ItemId::kNone;
    int count = 0;

    bool Empty() const noexcept {
        return id == ItemId::kNone || count <= 0;
    }
};

struct PrimarySlot {
    ItemStack item{};
    std::array<ItemStack, kBasketSubSlotCount> basket_slots{};
};

struct SlotRef {
    enum class Kind : std::uint8_t {
        kPrimary = 0,
        kBasketSub,
        kWearable,
    };

    Kind kind = Kind::kPrimary;
    int primary = 0;
    int sub = -1;
    WearableSlot wearable = WearableSlot::kHead;

    bool operator==(const SlotRef& other) const noexcept = default;
};

class Inventory {
public:
    Inventory() = default;

    bool AddItem(ItemId id, int count = 1);
    bool RemoveItem(ItemId id, int count = 1);
    int CountItem(ItemId id) const noexcept;
    bool ConsumeActiveItem(int count = 1);

    void SelectPrimary(int index) noexcept;
    void SelectBasketSubSlot(int primary_index, int sub_index) noexcept;

    int ActivePrimary() const noexcept;
    int ActiveSubSlot() const noexcept;
    ItemStack ActiveStack() const noexcept;
    ItemId ActiveItemId() const noexcept;

    const PrimarySlot& Slot(int index) const noexcept;
    bool SetSlotItem(int primary_index, ItemId id, int count);
    bool SetBasketSubItem(int primary_index, int sub_index, ItemId id, int count);

    ItemStack Wearable(WearableSlot slot) const noexcept;
    bool EquipWearable(WearableSlot slot, ItemId id);
    float TotalWarmth() const noexcept;

    ItemStack GetSlotStack(const SlotRef& ref) const noexcept;
    bool SetSlotStack(const SlotRef& ref, ItemStack stack);
    bool ConsumeFromSlot(const SlotRef& ref, int count = 1);
    bool SwapOrMergeSlots(const SlotRef& src, const SlotRef& dst);

    void ClearAll() noexcept;
    void GiveStarterLoadout();

private:
    std::array<PrimarySlot, kPrimarySlotCount> slots_{};
    std::array<ItemStack, kWearableSlotCount> wearables_{};
    int active_primary_ = 0;
    int active_sub_ = -1;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_INVENTORY_HPP_
