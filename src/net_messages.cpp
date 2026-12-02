#include "net_messages.hpp"

#include "paint.hpp"

#include <algorithm>
#include <array>
#include <cstring>

namespace blockheads {

namespace {

constexpr std::size_t kChunkTileCount =
    static_cast<std::size_t>(kChunkSize * kChunkSize);
constexpr std::size_t kChunkRawPlaneBytes = kChunkTileCount * 9U;

void WriteSlotRef(ByteWriter& w, const SlotRef& ref) {
    w.WriteU8(static_cast<std::uint8_t>(ref.kind));
    w.WriteI32(ref.primary);
    w.WriteI32(ref.sub);
    w.WriteU8(static_cast<std::uint8_t>(ref.wearable));
}

bool ReadSlotRef(ByteReader& r, SlotRef& out_ref) noexcept {
    std::uint8_t k = 0U;
    std::uint8_t ws = 0U;
    if (!r.ReadU8(k) || !r.ReadI32(out_ref.primary) ||
        !r.ReadI32(out_ref.sub) || !r.ReadU8(ws)) {
        return false;
    }
    if (k > static_cast<std::uint8_t>(SlotRef::Kind::kWearable) ||
        ws >= static_cast<std::uint8_t>(kWearableSlotCount)) {
        return false;
    }
    out_ref.kind = static_cast<SlotRef::Kind>(k);
    out_ref.wearable = static_cast<WearableSlot>(ws);
    return true;
}

void WriteItemStack(ByteWriter& w, const ItemStack& s) {
    w.WriteU16(static_cast<std::uint16_t>(s.id));
    w.WriteI32(s.count);
}

bool ReadItemStack(ByteReader& r, ItemStack& out_s) noexcept {
    std::uint16_t raw_id = 0U;
    std::int32_t cnt = 0;
    if (!r.ReadU16(raw_id) || !r.ReadI32(cnt) ||
        raw_id >= static_cast<std::uint16_t>(ItemId::kItemCount)) {
        return false;
    }
    out_s.id = static_cast<ItemId>(raw_id);
    out_s.count = cnt;
    return true;
}

void WriteInventory(ByteWriter& w, const Inventory& inv) {
    w.WriteI32(inv.ActivePrimary());
    w.WriteI32(inv.ActiveSubSlot());
    for (int p = 0; p < kPrimarySlotCount; ++p) {
        const PrimarySlot& ps = inv.Slot(p);
        WriteItemStack(w, ps.item);
        for (int s = 0; s < kBasketSubSlotCount; ++s) {
            WriteItemStack(w, ps.basket_slots[static_cast<std::size_t>(s)]);
        }
    }
    for (int ws = 0; ws < kWearableSlotCount; ++ws) {
        WriteItemStack(w, inv.Wearable(static_cast<WearableSlot>(ws)));
    }
}

bool ReadInventory(ByteReader& r, Inventory& inv) noexcept {
    std::int32_t ap = 0;
    std::int32_t as = -1;
    if (!r.ReadI32(ap) || !r.ReadI32(as)) {
        return false;
    }
    inv.ClearAll();
    for (int p = 0; p < kPrimarySlotCount; ++p) {
        ItemStack item{};
        if (!ReadItemStack(r, item)) {
            return false;
        }
        inv.SetSlotItem(p, item.id, item.count);
        for (int s = 0; s < kBasketSubSlotCount; ++s) {
            ItemStack sub{};
            if (!ReadItemStack(r, sub)) {
                return false;
            }
            if (item.id == ItemId::kBasket) {
                inv.SetBasketSubItem(p, s, sub.id, sub.count);
            }
        }
    }
    for (int ws = 0; ws < kWearableSlotCount; ++ws) {
        ItemStack wstack{};
        if (!ReadItemStack(r, wstack)) {
            return false;
        }
        if (!wstack.Empty()) {
            inv.EquipWearable(static_cast<WearableSlot>(ws), wstack.id);
        }
    }
    if (as >= 0) {
        inv.SelectBasketSubSlot(ap, as);
    } else {
        inv.SelectPrimary(ap);
    }
    return true;
}

void WriteContainer(ByteWriter& w, const ContainerInventory& c) {
    for (int i = 0; i < kContainerSlotCount; ++i) {
        WriteItemStack(w, c.Slot(i));
    }
}

bool ReadContainer(ByteReader& r, ContainerInventory& c) noexcept {
    for (int i = 0; i < kContainerSlotCount; ++i) {
        ItemStack st{};
        if (!ReadItemStack(r, st)) {
            return false;
        }
        c.SetSlot(i, st.id, st.count);
    }
    return true;
}

template <typename T>
void WritePodBytes(ByteWriter& w, const T& val) {
    w.WriteBytes(&val, sizeof(T));
}

template <typename T>
bool ReadPodBytes(ByteReader& r, T& out_val) noexcept {
    return r.ReadBytes(&out_val, sizeof(T));
}

bool TryPlantHeldItemNet(EcosystemManager& eco,
                         const World& world,
                         int x,
                         int y,
                         ItemId item) {
    switch (item) {
        case ItemId::kPineCone:
            return eco.PlantTree(world, x, y, TreeSpecies::kPine);
        case ItemId::kApple:
            return eco.PlantTree(world, x, y, TreeSpecies::kApple);
        case ItemId::kCherry:
            return eco.PlantTree(world, x, y, TreeSpecies::kCherry);
        case ItemId::kMapleSeed:
            return eco.PlantTree(world, x, y, TreeSpecies::kMaple);
        case ItemId::kLime:
            return eco.PlantTree(world, x, y, TreeSpecies::kLime);
        case ItemId::kOrange:
            return eco.PlantTree(world, x, y, TreeSpecies::kOrange);
        case ItemId::kMango:
            return eco.PlantTree(world, x, y, TreeSpecies::kMango);
        case ItemId::kCoffeeCherry:
            return eco.PlantTree(world, x, y, TreeSpecies::kCoffee);
        case ItemId::kCoconut:
            return eco.PlantTree(world, x, y, TreeSpecies::kCoconut);
        case ItemId::kFlax:
            return eco.PlantCrop(world, x, y, CropSpecies::kFlax);
        case ItemId::kCarrot:
            return eco.PlantCrop(world, x, y, CropSpecies::kCarrot);
        case ItemId::kChilli:
            return eco.PlantCrop(world, x, y, CropSpecies::kChilli);
        case ItemId::kSunflower:
            return eco.PlantCrop(world, x, y, CropSpecies::kSunflower);
        case ItemId::kKelp:
            return eco.PlantCrop(world, x, y, CropSpecies::kKelp);
        case ItemId::kTomato:
            return eco.PlantCrop(world, x, y, CropSpecies::kTomato);
        case ItemId::kPricklyPear:
            return eco.PlantCrop(world, x, y, CropSpecies::kCactus);
        case ItemId::kWheat:
            return eco.PlantCrop(world, x, y, CropSpecies::kWheat);
        case ItemId::kCorn:
            return eco.PlantCrop(world, x, y, CropSpecies::kCorn);
        case ItemId::kTulipBulb:
            return eco.PlantTulip(world, x, y,
                                  {TulipColor::kRed, TulipColor::kRed, false},
                                  false);
        case ItemId::kTulipSeed:
            return eco.PlantTulip(world, x, y,
                                  {TulipColor::kBlue, TulipColor::kBlue, false},
                                  true);
        default:
            return false;
    }
}

float AttackDamageForToolNet(ItemId item) noexcept {
    switch (item) {
        case ItemId::kTitaniumSword:
            return 28.0F;
        case ItemId::kIronSword:
            return 20.0F;
        case ItemId::kBronzeSword:
        case ItemId::kCopperBow:
            return 15.0F;
        case ItemId::kFlintMachete:
        case ItemId::kFlintAxe:
            return 10.0F;
        default:
            return 6.0F;
    }
}

}  // namespace

bool ApplyPlayerCommand(SimStateRefs& sim,
                        std::uint32_t player_id,
                        const PlayerCommand& cmd,
                        std::string* out_toast) {
    if (cmd.worker_index < 0 || cmd.worker_index >= sim.workers.Count()) {
        return false;
    }
    Worker& worker = sim.workers.At(cmd.worker_index);
    if (player_id != 0U && worker.OwnerPlayerId() != player_id) {
        return false;
    }

    auto set_toast = [&](const std::string& msg) {
        if (out_toast != nullptr) {
            *out_toast = msg;
        }
    };

    switch (cmd.type) {
        case PlayerCommandType::kQueueTile: {
            if (!sim.world.IsValidY(cmd.y)) {
                return false;
            }
            const int wx = sim.world.WrapX(cmd.x);
            return worker.QueueOrToggleTile(sim.world, wx, cmd.y, cmd.flag);
        }
        case PlayerCommandType::kClearQueue:
            worker.ClearQueue();
            return true;
        case PlayerCommandType::kSelectSlot:
            if (cmd.arg1 >= 0) {
                worker.Items().SelectBasketSubSlot(cmd.arg0, cmd.arg1);
            } else {
                worker.Items().SelectPrimary(cmd.arg0);
            }
            return true;
        case PlayerCommandType::kSwapSlots:
            return worker.Items().SwapOrMergeSlots(cmd.slot_a, cmd.slot_b);
        case PlayerCommandType::kQuickUseSlot:
            return worker.QuickUseSlot(cmd.slot_a);
        case PlayerCommandType::kEatFood:
            return worker.EatFirstAvailableFood();
        case PlayerCommandType::kSleepToggle:
            if (worker.IsRestingOrMeditating()) {
                worker.WakeUp();
            } else {
                worker.StartSleepOnFloor();
            }
            return true;
        case PlayerCommandType::kQueueSleepAt: {
            if (!sim.world.IsValidY(cmd.y)) {
                return false;
            }
            const RestMode mode = static_cast<RestMode>(
                std::clamp<int>(cmd.arg0, 0, static_cast<int>(RestMode::kMeditating)));
            return worker.QueueSleepAt(sim.world, sim.world.WrapX(cmd.x), cmd.y, mode);
        }
        case PlayerCommandType::kMeditate:
            if (!sim.rules.allow_meditation) {
                set_toast("MEDITATION DISABLED IN EXPERT MODE");
                return false;
            }
            worker.StartMeditate(&sim.rules);
            return true;
        case PlayerCommandType::kCyclePaint:
            worker.CyclePaintColor(cmd.arg0);
            return true;
        case PlayerCommandType::kCycleStyle:
            worker.CycleAppearance();
            return true;
        case PlayerCommandType::kCraft: {
            if (!sim.world.IsValidY(cmd.y)) {
                return false;
            }
            const int wx = sim.world.WrapX(cmd.x);
            const MidgroundType st_type = static_cast<MidgroundType>(cmd.arg0);
            const int level = sim.world.GetStationLevel(wx, cmd.y);
            const std::vector<Recipe> recipes = GetRecipesForStation(st_type, level);
            if (recipes.empty() || cmd.arg1 < 0 ||
                cmd.arg1 >= static_cast<int>(recipes.size())) {
                return false;
            }
            const Recipe& chosen = recipes[static_cast<std::size_t>(cmd.arg1)];
            const int qty = chosen.is_upgrade ? 1 : std::clamp(cmd.arg2, 1, 10);
            if (!worker.QueueCraft(sim.world, wx, cmd.y, chosen, qty)) {
                set_toast("CANNOT CRAFT (CHECK ITEMS/POWER)");
                return false;
            }
            return true;
        }
        case PlayerCommandType::kContainerClick: {
            if (!sim.world.IsValidY(cmd.y) ||
                cmd.arg0 < 0 || cmd.arg0 >= kContainerSlotCount) {
                return false;
            }
            const int wx = sim.world.WrapX(cmd.x);
            const int actor_id = static_cast<int>(worker.OwnerPlayerId());
            ContainerInventory* ci = sim.storage.OpenContainer(sim.world, wx, cmd.y, actor_id);
            if (ci == nullptr) {
                return false;
            }
            const ItemStack cs = ci->Slot(cmd.arg0);
            if (!cs.Empty()) {
                if (worker.Items().AddItem(cs.id, cs.count)) {
                    ci->SetSlot(cmd.arg0, ItemId::kNone, 0);
                    return true;
                }
                return false;
            }
            const ItemStack held = worker.Items().ActiveStack();
            if (!held.Empty() && held.id != ItemId::kBasket) {
                ci->SetSlot(cmd.arg0, held.id, held.count);
                worker.Items().ConsumeActiveItem(held.count);
                return true;
            }
            return false;
        }
        case PlayerCommandType::kContainerStoreSlot: {
            if (!sim.world.IsValidY(cmd.y) ||
                cmd.slot_a.kind == SlotRef::Kind::kWearable) {
                return false;
            }
            const int wx = sim.world.WrapX(cmd.x);
            const int actor_id = static_cast<int>(worker.OwnerPlayerId());
            const ItemStack st = worker.Items().GetSlotStack(cmd.slot_a);
            if (st.Empty() || st.id == ItemId::kBasket) {
                return false;
            }
            ContainerInventory* ci = sim.storage.OpenContainer(sim.world, wx, cmd.y, actor_id);
            if (ci == nullptr || !ci->AddItem(st.id, st.count)) {
                return false;
            }
            return worker.Items().ConsumeFromSlot(cmd.slot_a, st.count);
        }
        case PlayerCommandType::kTradeBuy: {
            if (cmd.arg0 <= 0 ||
                cmd.arg0 >= static_cast<int>(ItemId::kItemCount)) {
                return false;
            }
            const ItemId id = static_cast<ItemId>(cmd.arg0);
            const int qty = std::clamp(cmd.arg1, 1, 99);
            if (sim.economy.BuyItem(id, qty, worker.Items(), sim.rules)) {
                set_toast(std::string("BOUGHT ") + GetItemInfo(id).name);
                return true;
            }
            set_toast("CANNOT BUY (UNDISCOVERED OR LOW COINS)");
            return false;
        }
        case PlayerCommandType::kTradeSell: {
            if (cmd.arg0 <= 0 ||
                cmd.arg0 >= static_cast<int>(ItemId::kItemCount)) {
                return false;
            }
            const ItemId id = static_cast<ItemId>(cmd.arg0);
            const int qty = std::clamp(cmd.arg1, 1, 99);
            if (sim.economy.SellItem(id, qty, worker.Items(), sim.rules)) {
                set_toast(std::string("SOLD ") + GetItemInfo(id).name);
                return true;
            }
            set_toast("NONE IN INVENTORY TO SELL");
            return false;
        }
        case PlayerCommandType::kTradeJob:
            if (sim.economy.CompleteJob(cmd.arg0, worker.Items())) {
                set_toast("JOB COMPLETED! COINS ADDED");
                return true;
            }
            set_toast("MISSING REQUIRED ITEMS FOR JOB");
            return false;
        case PlayerCommandType::kTradeUpgrade:
            if (sim.economy.UpgradeTradePortal(worker.Items())) {
                set_toast("TRADE PORTAL UPGRADED!");
                return true;
            }
            set_toast("NEED MORE COINS OR GOLD INGOTS");
            return false;
        case PlayerCommandType::kAttackCreature: {
            const float dmg = AttackDamageForToolNet(worker.Items().ActiveItemId());
            if (sim.ecosystem.AttackCreature(cmd.arg0, dmg, worker.Items())) {
                set_toast("CREATURE DEFEATED - DROPS COLLECTED!");
            }
            return true;
        }
        case PlayerCommandType::kInteractCreature: {
            const ItemId held = worker.Items().ActiveItemId();
            if (cmd.arg1 == 1 && held == ItemId::kRazor &&
                sim.ecosystem.ShaveYak(cmd.arg0, worker.Items())) {
                set_toast("SHAVED YAK FOR WOOL & MILK!");
                return true;
            }
            if (cmd.arg1 == 2 && held == ItemId::kTinBucket &&
                sim.ecosystem.ScoopAquaticCreature(cmd.arg0, worker.Items())) {
                set_toast("SCOOPED AQUATIC CREATURE!");
                return true;
            }
            if (sim.ecosystem.FeedCreature(cmd.arg0, held, worker.Items())) {
                set_toast("FED CREATURE!");
                return true;
            }
            return false;
        }
        case PlayerCommandType::kPlant: {
            if (!sim.world.IsValidY(cmd.y)) {
                return false;
            }
            const int wx = sim.world.WrapX(cmd.x);
            if (!IsSolidOpaque(sim.world.GetTile(wx, cmd.y).foreground) &&
                TryPlantHeldItemNet(sim.ecosystem, sim.world, wx, cmd.y,
                                    worker.Items().ActiveItemId())) {
                worker.Items().ConsumeActiveItem(1);
                set_toast("PLANTED SEED/SAPLING!");
                return true;
            }
            return false;
        }
        case PlayerCommandType::kHarvest: {
            if (!sim.world.IsValidY(cmd.y)) {
                return false;
            }
            const int wx = sim.world.WrapX(cmd.x);
            if (sim.ecosystem.HarvestAt(sim.world, wx, cmd.y, worker.Items())) {
                set_toast("HARVESTED PLANT!");
                return true;
            }
            return false;
        }
        case PlayerCommandType::kRefuelGenerator: {
            if (!sim.world.IsValidY(cmd.y)) {
                return false;
            }
            const int wx = sim.world.WrapX(cmd.x);
            if (sim.power.AddGeneratorFuel(sim.world, wx, cmd.y,
                                           worker.Items().ActiveItemId())) {
                worker.Items().ConsumeActiveItem(1);
                return true;
            }
            return false;
        }
        case PlayerCommandType::kRecruitWorker: {
            if (!sim.world.IsValidY(cmd.y)) {
                return false;
            }
            const SpawnLocation portal_loc{sim.world.WrapX(cmd.x), cmd.y};
            if (sim.workers.RecruitAtPortalForOwner(
                    worker.OwnerPlayerId(), cmd.worker_index, sim.world,
                    portal_loc, &sim.rules)) {
                set_toast("RECRUITED NEW BLOCKHEAD!");
                return true;
            }
            set_toast("NEED REQUIRED TIME CRYSTALS & FRUIT");
            return false;
        }
    }
    return false;
}

std::vector<std::uint8_t> EncodeLanDiscoverReq(std::uint32_t nonce) {
    ByteWriter w;
    w.WriteU32(nonce);
    return w.TakeData();
}

bool DecodeLanDiscoverReq(const std::vector<std::uint8_t>& buf,
                          std::uint32_t& out_nonce) noexcept {
    ByteReader r(buf);
    return r.ReadU32(out_nonce);
}

std::vector<std::uint8_t> EncodeLanDiscoverResp(std::uint32_t nonce,
                                                const LanServerInfo& info) {
    ByteWriter w;
    w.WriteU32(nonce);
    w.WriteString(info.server_name);
    w.WriteString(info.mode_name);
    w.WriteU16(info.address.port);
    w.WriteU8(info.player_count);
    w.WriteU8(info.max_players);
    w.WriteI32(info.day_number);
    return w.TakeData();
}

bool DecodeLanDiscoverResp(const std::vector<std::uint8_t>& buf,
                           std::uint32_t& out_nonce,
                           LanServerInfo& out_info) {
    ByteReader r(buf);
    return r.ReadU32(out_nonce) &&
           r.ReadString(out_info.server_name, 128U) &&
           r.ReadString(out_info.mode_name, 64U) &&
           r.ReadU16(out_info.address.port) &&
           r.ReadU8(out_info.player_count) &&
           r.ReadU8(out_info.max_players) &&
           r.ReadI32(out_info.day_number);
}

std::vector<std::uint8_t> EncodeJoinRequest(const std::string& player_name,
                                            int appearance_preset) {
    ByteWriter w;
    w.WriteString(player_name);
    w.WriteI32(appearance_preset);
    return w.TakeData();
}

bool DecodeJoinRequest(const std::vector<std::uint8_t>& buf,
                       std::string& out_name,
                       int& out_preset) {
    ByteReader r(buf);
    std::int32_t preset = 0;
    if (!r.ReadString(out_name, 64U) || !r.ReadI32(preset)) {
        return false;
    }
    out_preset = preset;
    return true;
}

std::vector<std::uint8_t> EncodeJoinAccept(std::uint32_t player_id,
                                           std::int32_t worker_index,
                                           const std::string& server_name) {
    ByteWriter w;
    w.WriteU32(player_id);
    w.WriteI32(worker_index);
    w.WriteString(server_name);
    return w.TakeData();
}

bool DecodeJoinAccept(const std::vector<std::uint8_t>& buf,
                      std::uint32_t& out_player_id,
                      std::int32_t& out_worker_index,
                      std::string& out_server_name) {
    ByteReader r(buf);
    return r.ReadU32(out_player_id) &&
           r.ReadI32(out_worker_index) &&
           r.ReadString(out_server_name, 128U);
}

std::vector<std::uint8_t> EncodeWorldInit(const SimStateRefs& sim) {
    ByteWriter w;
    WritePodBytes(w, sim.world.Config());
    w.WriteF64(sim.clock.ElapsedSeconds());
    WritePodBytes(w, sim.portal);
    WritePodBytes(w, sim.rules);

    const auto& slevels = sim.world.StationLevels();
    w.WriteU32(static_cast<std::uint32_t>(slevels.size()));
    for (const auto& [k, lv] : slevels) {
        w.WriteU64(k);
        w.WriteI32(lv);
    }

    w.WriteBool(sim.storage.PortalChestAllowed());
    WriteContainer(w, sim.storage.PortalChest());
    return w.TakeData();
}

bool ApplyWorldInit(const std::vector<std::uint8_t>& buf, SimStateRefs& sim) {
    ByteReader r(buf);
    WorldConfig cfg{};
    double elapsed = 0.0;
    if (!ReadPodBytes(r, cfg) || !r.ReadF64(elapsed) ||
        !ReadPodBytes(r, sim.portal) || !ReadPodBytes(r, sim.rules)) {
        return false;
    }
    sim.world.ResetForLoad(cfg);
    sim.clock.SetElapsedSeconds(elapsed);

    std::uint32_t sl_count = 0U;
    if (!r.ReadU32(sl_count) || sl_count > 100000U) {
        return false;
    }
    std::unordered_map<std::uint64_t, int> slevels;
    for (std::uint32_t i = 0U; i < sl_count; ++i) {
        std::uint64_t key = 0ULL;
        std::int32_t lv = 1;
        if (!r.ReadU64(key) || !r.ReadI32(lv)) {
            return false;
        }
        slevels[key] = lv;
    }
    sim.world.SetStationLevels(slevels);

    bool pchest_allowed = true;
    ContainerInventory pchest{};
    if (!r.ReadBool(pchest_allowed) || !ReadContainer(r, pchest)) {
        return false;
    }
    sim.storage.SetPortalChestAllowed(pchest_allowed);
    sim.storage.RestoreState({}, pchest, {}, {}, {});
    return true;
}

std::vector<std::uint8_t> EncodeChunkData(const Chunk& ch) {
    std::vector<std::uint8_t> raw(kChunkRawPlaneBytes, 0U);
    for (std::size_t i = 0U; i < kChunkTileCount; ++i) {
        raw[i] = static_cast<std::uint8_t>(ch.tiles[i].foreground);
        raw[kChunkTileCount + i] = static_cast<std::uint8_t>(ch.tiles[i].midground);
        raw[kChunkTileCount * 2U + i] = static_cast<std::uint8_t>(ch.tiles[i].backwall);
    }
    std::memcpy(raw.data() + kChunkTileCount * 3U, ch.sky_light.data(), kChunkTileCount);
    std::memcpy(raw.data() + kChunkTileCount * 4U, ch.block_light.data(), kChunkTileCount);
    std::memcpy(raw.data() + kChunkTileCount * 5U, ch.explored.data(), kChunkTileCount);
    std::memcpy(raw.data() + kChunkTileCount * 6U, ch.water_level.data(), kChunkTileCount);
    std::memcpy(raw.data() + kChunkTileCount * 7U, ch.fg_paint.data(), kChunkTileCount);
    std::memcpy(raw.data() + kChunkTileCount * 8U, ch.bg_paint.data(), kChunkTileCount);

    const std::vector<std::uint8_t> compressed =
        RleCompress(raw.data(), raw.size());
    ByteWriter w;
    w.WriteI32(ch.chunk_x);
    w.WriteI32(ch.chunk_y);
    w.WriteU64(ch.revision);
    w.WriteU32(static_cast<std::uint32_t>(compressed.size()));
    w.WriteBytes(compressed.data(), compressed.size());
    return w.TakeData();
}

bool DecodeAndApplyChunkData(const std::vector<std::uint8_t>& buf, World& world) {
    ByteReader r(buf);
    std::int32_t cx = 0;
    std::int32_t cy = 0;
    std::uint64_t rev = 0ULL;
    std::uint32_t comp_len = 0U;
    if (!r.ReadI32(cx) || !r.ReadI32(cy) || !r.ReadU64(rev) ||
        !r.ReadU32(comp_len) || comp_len > r.Remaining()) {
        return false;
    }
    if (!world.IsValidChunkY(cy)) {
        return false;
    }
    std::vector<std::uint8_t> comp(comp_len);
    if (comp_len > 0U && !r.ReadBytes(comp.data(), comp_len)) {
        return false;
    }
    std::vector<std::uint8_t> raw;
    if (!RleDecompress(comp.data(), comp.size(), kChunkRawPlaneBytes, raw)) {
        return false;
    }

    Chunk ch{};
    ch.chunk_x = world.WrapChunkX(cx);
    ch.chunk_y = cy;
    ch.revision = rev;
    for (std::size_t i = 0U; i < kChunkTileCount; ++i) {
        ch.tiles[i].foreground = static_cast<BlockType>(raw[i]);
        ch.tiles[i].midground =
            static_cast<MidgroundType>(raw[kChunkTileCount + i]);
        ch.tiles[i].backwall =
            static_cast<BlockType>(raw[kChunkTileCount * 2U + i]);
    }
    std::memcpy(ch.sky_light.data(), raw.data() + kChunkTileCount * 3U, kChunkTileCount);
    std::memcpy(ch.block_light.data(), raw.data() + kChunkTileCount * 4U, kChunkTileCount);
    std::memcpy(ch.explored.data(), raw.data() + kChunkTileCount * 5U, kChunkTileCount);
    std::memcpy(ch.water_level.data(), raw.data() + kChunkTileCount * 6U, kChunkTileCount);
    std::memcpy(ch.fg_paint.data(), raw.data() + kChunkTileCount * 7U, kChunkTileCount);
    std::memcpy(ch.bg_paint.data(), raw.data() + kChunkTileCount * 8U, kChunkTileCount);
    world.ImportChunk(std::move(ch));
    return true;
}

std::vector<std::uint8_t> EncodeRequestChunk(std::int32_t cx, std::int32_t cy) {
    ByteWriter w;
    w.WriteI32(cx);
    w.WriteI32(cy);
    return w.TakeData();
}

bool DecodeRequestChunk(const std::vector<std::uint8_t>& buf,
                        std::int32_t& out_cx,
                        std::int32_t& out_cy) noexcept {
    ByteReader r(buf);
    return r.ReadI32(out_cx) && r.ReadI32(out_cy);
}

std::vector<std::uint8_t> EncodeStateSnapshot(
    const SimStateRefs& sim,
    std::uint32_t recipient_player_id,
    std::uint32_t server_tick,
    float time_scale,
    bool include_entities_and_storage) {
    ByteWriter w;
    w.WriteU32(server_tick);
    w.WriteF64(sim.clock.ElapsedSeconds());
    w.WriteF32(time_scale);
    WritePodBytes(w, sim.rules);

    const auto& workers = sim.workers.All();
    w.WriteU16(static_cast<std::uint16_t>(workers.size()));
    for (const Worker& wk : workers) {
        w.WriteU32(wk.OwnerPlayerId());
        w.WriteF32(wk.PosX());
        w.WriteF32(wk.PosY());
        w.WriteI32(wk.FacingDir());
        w.WriteF32(wk.AnimTime());
        w.WriteBool(wk.IsWorking());
        w.WriteF32(wk.ActionProgress());
        w.WriteBool(wk.ShowGearIndicator());
        w.WriteU8(wk.SelectedPaintColor());
        w.WriteI32(wk.PaintBucketUses());
        w.WriteF32(wk.JetpackFuel());
        w.WriteI32(wk.AppearancePreset());
        WritePodBytes(w, wk.PortalLocation());

        const WorkerAppearance& app = wk.Appearance();
        w.WriteString(app.name);
        WritePodBytes(w, app.skin);
        WritePodBytes(w, app.hair);
        WritePodBytes(w, app.tunic);
        WritePodBytes(w, app.pants);
        WritePodBytes(w, wk.Survival());

        const bool is_owner = (wk.OwnerPlayerId() == recipient_player_id);
        w.WriteBool(is_owner);
        if (is_owner) {
            WriteInventory(w, wk.Items());
            const auto& q = wk.Queue();
            const std::uint16_t qcount =
                static_cast<std::uint16_t>(std::min<std::size_t>(q.size(), 64U));
            w.WriteU16(qcount);
            for (std::uint16_t qi = 0U; qi < qcount; ++qi) {
                const QueuedAction& qa = q[qi];
                w.WriteU8(static_cast<std::uint8_t>(qa.type));
                w.WriteI32(qa.x);
                w.WriteI32(qa.y);
            }
        } else {
            // Remote workers still sync held active item + wearables for rendering.
            WriteItemStack(w, wk.Items().ActiveStack());
            for (int ws = 0; ws < kWearableSlotCount; ++ws) {
                WriteItemStack(w, wk.Items().Wearable(static_cast<WearableSlot>(ws)));
            }
        }
    }

    w.WriteBool(include_entities_and_storage);
    if (include_entities_and_storage) {
        // Ecosystem
        w.WriteI32(sim.ecosystem.NextEntityId());
        const auto& trees = sim.ecosystem.Trees();
        w.WriteU32(static_cast<std::uint32_t>(trees.size()));
        for (const TreeInstance& t : trees) {
            WritePodBytes(w, t);
        }
        const auto& crops = sim.ecosystem.Crops();
        w.WriteU32(static_cast<std::uint32_t>(crops.size()));
        for (const CropInstance& c : crops) {
            WritePodBytes(w, c);
        }
        const auto& tulips = sim.ecosystem.Tulips();
        w.WriteU32(static_cast<std::uint32_t>(tulips.size()));
        for (const TulipInstance& tl : tulips) {
            WritePodBytes(w, tl);
        }
        const auto& creatures = sim.ecosystem.Creatures();
        w.WriteU32(static_cast<std::uint32_t>(creatures.size()));
        for (const CreatureInstance& cr : creatures) {
            WritePodBytes(w, cr);
        }

        // Station levels
        const auto& slevels = sim.world.StationLevels();
        w.WriteU32(static_cast<std::uint32_t>(slevels.size()));
        for (const auto& [k, lv] : slevels) {
            w.WriteU64(k);
            w.WriteI32(lv);
        }

        // Storage
        w.WriteBool(sim.storage.PortalChestAllowed());
        WriteContainer(w, sim.storage.PortalChest());
        const auto& containers = sim.storage.Containers();
        w.WriteU32(static_cast<std::uint32_t>(containers.size()));
        for (const auto& [k, ci] : containers) {
            w.WriteU64(k);
            WriteContainer(w, ci);
        }
        const auto& safes = sim.storage.SafeOwners();
        w.WriteU32(static_cast<std::uint32_t>(safes.size()));
        for (const auto& [k, own] : safes) {
            w.WriteU64(k);
            w.WriteI32(own);
        }
        const auto& signs = sim.storage.OwnershipSigns();
        w.WriteU32(static_cast<std::uint32_t>(signs.size()));
        for (const auto& [k, own] : signs) {
            w.WriteU64(k);
            w.WriteI32(own);
        }

        // Economy
        w.WriteU64(static_cast<std::uint64_t>(sim.economy.WalletCopper()));
        w.WriteI32(sim.economy.TradePortalLevel());
        const auto& disc = sim.economy.DiscoveredSet();
        w.WriteU32(static_cast<std::uint32_t>(disc.size()));
        for (const std::uint16_t id : disc) {
            w.WriteU16(id);
        }
        const auto& mults = sim.economy.MarketMultipliers();
        w.WriteU32(static_cast<std::uint32_t>(mults.size()));
        for (const auto& [id, m] : mults) {
            w.WriteU16(id);
            w.WriteF32(m);
        }
        const auto& jobs = sim.economy.Jobs();
        w.WriteU32(static_cast<std::uint32_t>(jobs.size()));
        for (const TradeJob& j : jobs) {
            w.WriteI32(j.id);
            w.WriteU16(static_cast<std::uint16_t>(j.required_item));
            w.WriteI32(j.required_count);
            w.WriteU64(static_cast<std::uint64_t>(j.reward_copper));
            w.WriteBool(j.completed);
        }
    }

    return w.TakeData();
}

bool ApplyStateSnapshot(const std::vector<std::uint8_t>& buf,
                        std::uint32_t local_player_id,
                        SimStateRefs& sim,
                        std::uint32_t& in_out_last_tick,
                        float& out_time_scale) {
    ByteReader r(buf);
    std::uint32_t tick = 0U;
    double elapsed = 0.0;
    float tscale = 1.0F;
    GameRules new_rules{};
    if (!r.ReadU32(tick) || !r.ReadF64(elapsed) || !r.ReadF32(tscale) ||
        !ReadPodBytes(r, new_rules)) {
        return false;
    }
    if (tick <= in_out_last_tick && in_out_last_tick != 0U) {
        return true;  // Ignore stale out-of-order snapshot.
    }
    in_out_last_tick = tick;
    out_time_scale = tscale;
    sim.clock.SetElapsedSeconds(elapsed);
    sim.rules = new_rules;

    std::uint16_t wcount = 0U;
    if (!r.ReadU16(wcount) || wcount > kMaxNetworkWorkers) {
        return false;
    }

    const int prev_active = sim.workers.ActiveIndex();
    std::vector<Worker> synced_workers;
    synced_workers.reserve(wcount);
    for (std::uint16_t wi = 0U; wi < wcount; ++wi) {
        Worker w;
        std::uint32_t owner_id = 1U;
        float px = 0.0F;
        float py = 0.0F;
        std::int32_t facing = 1;
        float anim = 0.0F;
        bool working = false;
        float progress = 0.0F;
        bool show_gear = false;
        std::uint8_t paint_col = 2U;
        std::int32_t paint_uses = kPaintBucketUses;
        float jetpack_fuel = 100.0F;
        std::int32_t apreset = 0;
        SpawnLocation pspawn{};
        WorkerAppearance app{};
        SurvivalStats surv{};
        bool is_owner = false;

        if (!r.ReadU32(owner_id) || !r.ReadF32(px) || !r.ReadF32(py) ||
            !r.ReadI32(facing) || !r.ReadF32(anim) || !r.ReadBool(working) ||
            !r.ReadF32(progress) || !r.ReadBool(show_gear) ||
            !r.ReadU8(paint_col) || !r.ReadI32(paint_uses) ||
            !r.ReadF32(jetpack_fuel) || !r.ReadI32(apreset) ||
            !ReadPodBytes(r, pspawn) || !r.ReadString(app.name, 64U) ||
            !ReadPodBytes(r, app.skin) || !ReadPodBytes(r, app.hair) ||
            !ReadPodBytes(r, app.tunic) || !ReadPodBytes(r, app.pants) ||
            !ReadPodBytes(r, surv) || !r.ReadBool(is_owner)) {
            return false;
        }

        w.SetOwnerPlayerId(owner_id);
        w.ApplyNetworkVisualState(px, py, facing, anim, working, progress, show_gear);
        w.SetPortalLocation(pspawn);
        w.SetPaintState(paint_col, paint_uses);
        w.SetJetpackFuel(jetpack_fuel);
        w.SetAppearancePreset(apreset);
        w.SetAppearance(app);
        w.Survival() = surv;

        if (is_owner) {
            if (!ReadInventory(r, w.Items())) {
                return false;
            }
            std::uint16_t qcount = 0U;
            if (!r.ReadU16(qcount) || qcount > 256U) {
                return false;
            }
            std::deque<QueuedAction> q;
            for (std::uint16_t qi = 0U; qi < qcount; ++qi) {
                std::uint8_t raw_t = 0U;
                std::int32_t qx = 0;
                std::int32_t qy = 0;
                if (!r.ReadU8(raw_t) || !r.ReadI32(qx) || !r.ReadI32(qy)) {
                    return false;
                }
                QueuedAction qa;
                qa.type = static_cast<ActionType>(raw_t);
                qa.x = qx;
                qa.y = qy;
                q.push_back(qa);
            }
            w.SetQueueForSync(std::move(q));
        } else {
            ItemStack active{};
            if (!ReadItemStack(r, active)) {
                return false;
            }
            w.Items().ClearAll();
            w.Items().SetSlotItem(0, active.id, active.count);
            w.Items().SelectPrimary(0);
            for (int ws = 0; ws < kWearableSlotCount; ++ws) {
                ItemStack wst{};
                if (!ReadItemStack(r, wst)) {
                    return false;
                }
                if (!wst.Empty()) {
                    w.Items().EquipWearable(static_cast<WearableSlot>(ws), wst.id);
                }
            }
        }

        synced_workers.push_back(std::move(w));
    }

    sim.workers.RestoreWorkers(std::move(synced_workers), prev_active);
    sim.workers.EnsureActiveOwnedBy(local_player_id);

    bool has_entities = false;
    if (!r.ReadBool(has_entities)) {
        return false;
    }
    if (!has_entities) {
        return true;
    }

    // Ecosystem
    std::int32_t next_id = 1;
    std::uint32_t cnt = 0U;
    if (!r.ReadI32(next_id) || !r.ReadU32(cnt) || cnt > 20000U) {
        return false;
    }
    std::vector<TreeInstance> trees(cnt);
    for (std::uint32_t i = 0U; i < cnt; ++i) {
        if (!ReadPodBytes(r, trees[i])) {
            return false;
        }
    }
    if (!r.ReadU32(cnt) || cnt > 20000U) {
        return false;
    }
    std::vector<CropInstance> crops(cnt);
    for (std::uint32_t i = 0U; i < cnt; ++i) {
        if (!ReadPodBytes(r, crops[i])) {
            return false;
        }
    }
    if (!r.ReadU32(cnt) || cnt > 20000U) {
        return false;
    }
    std::vector<TulipInstance> tulips(cnt);
    for (std::uint32_t i = 0U; i < cnt; ++i) {
        if (!ReadPodBytes(r, tulips[i])) {
            return false;
        }
    }
    if (!r.ReadU32(cnt) || cnt > 20000U) {
        return false;
    }
    std::vector<CreatureInstance> creatures(cnt);
    for (std::uint32_t i = 0U; i < cnt; ++i) {
        if (!ReadPodBytes(r, creatures[i])) {
            return false;
        }
    }
    sim.ecosystem.RestoreState(std::move(trees), std::move(crops),
                               std::move(tulips), std::move(creatures), next_id);

    // Station levels
    if (!r.ReadU32(cnt) || cnt > 50000U) {
        return false;
    }
    std::unordered_map<std::uint64_t, int> slevels;
    for (std::uint32_t i = 0U; i < cnt; ++i) {
        std::uint64_t k = 0ULL;
        std::int32_t lv = 1;
        if (!r.ReadU64(k) || !r.ReadI32(lv)) {
            return false;
        }
        slevels[k] = lv;
    }
    sim.world.SetStationLevels(slevels);

    // Storage
    bool pchest_allowed = true;
    ContainerInventory pchest{};
    if (!r.ReadBool(pchest_allowed) || !ReadContainer(r, pchest)) {
        return false;
    }
    sim.storage.SetPortalChestAllowed(pchest_allowed);

    if (!r.ReadU32(cnt) || cnt > 50000U) {
        return false;
    }
    std::unordered_map<std::uint64_t, ContainerInventory> containers;
    for (std::uint32_t i = 0U; i < cnt; ++i) {
        std::uint64_t k = 0ULL;
        ContainerInventory ci{};
        if (!r.ReadU64(k) || !ReadContainer(r, ci)) {
            return false;
        }
        containers[k] = ci;
    }

    if (!r.ReadU32(cnt) || cnt > 50000U) {
        return false;
    }
    std::unordered_map<std::uint64_t, int> safe_owners;
    for (std::uint32_t i = 0U; i < cnt; ++i) {
        std::uint64_t k = 0ULL;
        std::int32_t o = 0;
        if (!r.ReadU64(k) || !r.ReadI32(o)) {
            return false;
        }
        safe_owners[k] = o;
    }

    if (!r.ReadU32(cnt) || cnt > 50000U) {
        return false;
    }
    std::unordered_map<std::uint64_t, int> signs;
    for (std::uint32_t i = 0U; i < cnt; ++i) {
        std::uint64_t k = 0ULL;
        std::int32_t o = 0;
        if (!r.ReadU64(k) || !r.ReadI32(o)) {
            return false;
        }
        signs[k] = o;
    }
    sim.storage.RestoreState(std::move(containers), pchest,
                             std::move(safe_owners), {}, std::move(signs));

    // Economy
    std::uint64_t wallet = 0ULL;
    std::int32_t tlevel = 1;
    if (!r.ReadU64(wallet) || !r.ReadI32(tlevel) || !r.ReadU32(cnt) || cnt > 2000U) {
        return false;
    }
    std::unordered_set<std::uint16_t> disc;
    for (std::uint32_t i = 0U; i < cnt; ++i) {
        std::uint16_t id = 0U;
        if (!r.ReadU16(id)) {
            return false;
        }
        disc.insert(id);
    }
    if (!r.ReadU32(cnt) || cnt > 2000U) {
        return false;
    }
    std::unordered_map<std::uint16_t, float> mults;
    for (std::uint32_t i = 0U; i < cnt; ++i) {
        std::uint16_t id = 0U;
        float m = 1.0F;
        if (!r.ReadU16(id) || !r.ReadF32(m)) {
            return false;
        }
        mults[id] = m;
    }
    if (!r.ReadU32(cnt) || cnt > 512U) {
        return false;
    }
    std::vector<TradeJob> jobs(cnt);
    for (std::uint32_t i = 0U; i < cnt; ++i) {
        std::uint16_t req_item = 0U;
        std::uint64_t rew = 0ULL;
        if (!r.ReadI32(jobs[i].id) || !r.ReadU16(req_item) ||
            !r.ReadI32(jobs[i].required_count) || !r.ReadU64(rew) ||
            !r.ReadBool(jobs[i].completed)) {
            return false;
        }
        jobs[i].title = "Supply";
        jobs[i].required_item = static_cast<ItemId>(req_item);
        jobs[i].reward_copper = static_cast<std::int64_t>(rew);
    }
    sim.economy.RestoreState(static_cast<std::int64_t>(wallet), tlevel,
                             std::move(disc), std::move(mults), std::move(jobs));
    return true;
}

std::vector<std::uint8_t> EncodePlayerCommand(const PlayerCommand& cmd) {
    ByteWriter w;
    w.WriteU8(static_cast<std::uint8_t>(cmd.type));
    w.WriteI32(cmd.worker_index);
    w.WriteI32(cmd.x);
    w.WriteI32(cmd.y);
    w.WriteBool(cmd.flag);
    w.WriteI32(cmd.arg0);
    w.WriteI32(cmd.arg1);
    w.WriteI32(cmd.arg2);
    WriteSlotRef(w, cmd.slot_a);
    WriteSlotRef(w, cmd.slot_b);
    return w.TakeData();
}

bool DecodePlayerCommand(const std::vector<std::uint8_t>& buf,
                         PlayerCommand& out_cmd) noexcept {
    ByteReader r(buf);
    std::uint8_t raw_t = 0U;
    if (!r.ReadU8(raw_t) ||
        raw_t > static_cast<std::uint8_t>(PlayerCommandType::kRecruitWorker)) {
        return false;
    }
    out_cmd.type = static_cast<PlayerCommandType>(raw_t);
    return r.ReadI32(out_cmd.worker_index) &&
           r.ReadI32(out_cmd.x) &&
           r.ReadI32(out_cmd.y) &&
           r.ReadBool(out_cmd.flag) &&
           r.ReadI32(out_cmd.arg0) &&
           r.ReadI32(out_cmd.arg1) &&
           r.ReadI32(out_cmd.arg2) &&
           ReadSlotRef(r, out_cmd.slot_a) &&
           ReadSlotRef(r, out_cmd.slot_b);
}

std::vector<std::uint8_t> EncodeServerToast(const std::string& message) {
    ByteWriter w;
    w.WriteString(message);
    return w.TakeData();
}

bool DecodeServerToast(const std::vector<std::uint8_t>& buf,
                       std::string& out_message) {
    ByteReader r(buf);
    return r.ReadString(out_message, 256U);
}

}  // namespace blockheads
