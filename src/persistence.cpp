#include "persistence.hpp"

#include "paint.hpp"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

namespace blockheads {

namespace {

constexpr std::array<char, 8> kSaveMagic = {'B', 'H', 'E', 'A', 'D', 'S', '0', '7'};
constexpr std::uint32_t kSaveVersion = 1U;

template <typename T>
void WritePod(std::ostream& out, const T& val) {
    out.write(reinterpret_cast<const char*>(&val), sizeof(T));
}

template <typename T>
bool ReadPod(std::istream& in, T& val) {
    return static_cast<bool>(in.read(reinterpret_cast<char*>(&val), sizeof(T)));
}

void WriteString(std::ostream& out, const std::string& s) {
    const std::uint32_t len = static_cast<std::uint32_t>(s.size());
    WritePod(out, len);
    if (len > 0U) {
        out.write(s.data(), len);
    }
}

bool ReadString(std::istream& in, std::string& s) {
    std::uint32_t len = 0U;
    if (!ReadPod(in, len) || len > 4096U) {
        return false;
    }
    s.resize(len);
    if (len > 0U && !in.read(s.data(), len)) {
        return false;
    }
    return true;
}

void WriteContainer(std::ostream& out, const ContainerInventory& c) {
    for (int i = 0; i < kContainerSlotCount; ++i) {
        const ItemStack st = c.Slot(i);
        WritePod(out, st.id);
        WritePod(out, st.count);
    }
}

bool ReadContainer(std::istream& in, ContainerInventory& c) {
    for (int i = 0; i < kContainerSlotCount; ++i) {
        ItemId id = ItemId::kNone;
        int count = 0;
        if (!ReadPod(in, id) || !ReadPod(in, count)) {
            return false;
        }
        c.SetSlot(i, id, count);
    }
    return true;
}

}  // namespace

bool SaveSnapshot(std::ostream& out, const GameSaveState& state) {
    out.write(kSaveMagic.data(), static_cast<std::streamsize>(kSaveMagic.size()));
    WritePod(out, kSaveVersion);

    // 1. World config & clock & portal.
    WritePod(out, state.world.Config());
    WritePod(out, state.clock.ElapsedSeconds());
    WritePod(out, state.portal);

    // 2. Game rules.
    WritePod(out, state.rules);

    // 3. Chunks.
    const auto& chunks = state.world.Chunks();
    const std::uint32_t chunk_count = static_cast<std::uint32_t>(chunks.size());
    WritePod(out, chunk_count);
    for (const auto& [key, ch] : chunks) {
        (void)key;
        WritePod(out, ch.chunk_x);
        WritePod(out, ch.chunk_y);
        WritePod(out, ch.revision);
        out.write(reinterpret_cast<const char*>(ch.tiles.data()),
                  static_cast<std::streamsize>(sizeof(ch.tiles)));
        out.write(reinterpret_cast<const char*>(ch.sky_light.data()),
                  static_cast<std::streamsize>(sizeof(ch.sky_light)));
        out.write(reinterpret_cast<const char*>(ch.block_light.data()),
                  static_cast<std::streamsize>(sizeof(ch.block_light)));
        out.write(reinterpret_cast<const char*>(ch.explored.data()),
                  static_cast<std::streamsize>(sizeof(ch.explored)));
        out.write(reinterpret_cast<const char*>(ch.water_level.data()),
                  static_cast<std::streamsize>(sizeof(ch.water_level)));
        out.write(reinterpret_cast<const char*>(ch.fg_paint.data()),
                  static_cast<std::streamsize>(sizeof(ch.fg_paint)));
        out.write(reinterpret_cast<const char*>(ch.bg_paint.data()),
                  static_cast<std::streamsize>(sizeof(ch.bg_paint)));
    }

    // 4. Station levels.
    const auto& slevels = state.world.StationLevels();
    const std::uint32_t sl_count = static_cast<std::uint32_t>(slevels.size());
    WritePod(out, sl_count);
    for (const auto& [k, lv] : slevels) {
        WritePod(out, k);
        WritePod(out, lv);
    }

    // 5. Workers & active index.
    WritePod(out, state.workers.Count());
    WritePod(out, state.workers.ActiveIndex());
    for (const Worker& w : state.workers.All()) {
        WritePod(out, w.PosX());
        WritePod(out, w.PosY());
        WritePod(out, w.FacingDir());
        WritePod(out, w.PortalLocation());
        WritePod(out, w.SelectedPaintColor());
        WritePod(out, w.PaintBucketUses());
        WritePod(out, w.JetpackFuel());
        WritePod(out, w.AppearancePreset());
        const WorkerAppearance& app = w.Appearance();
        WriteString(out, app.name);
        WritePod(out, app.skin);
        WritePod(out, app.hair);
        WritePod(out, app.tunic);
        WritePod(out, app.pants);
        WritePod(out, w.Survival());

        const Inventory& inv = w.Items();
        WritePod(out, inv.ActivePrimary());
        WritePod(out, inv.ActiveSubSlot());
        for (int p = 0; p < kPrimarySlotCount; ++p) {
            const PrimarySlot& ps = inv.Slot(p);
            WritePod(out, ps.item);
            WritePod(out, ps.basket_slots);
        }
        for (int ws = 0; ws < kWearableSlotCount; ++ws) {
            WritePod(out, inv.Wearable(static_cast<WearableSlot>(ws)));
        }
    }

    // 6. Storage.
    WritePod(out, state.storage.PortalChestAllowed());
    WriteContainer(out, state.storage.PortalChest());
    const auto& containers = state.storage.Containers();
    WritePod(out, static_cast<std::uint32_t>(containers.size()));
    for (const auto& [k, ci] : containers) {
        WritePod(out, k);
        WriteContainer(out, ci);
    }
    const auto& safes = state.storage.SafeOwners();
    WritePod(out, static_cast<std::uint32_t>(safes.size()));
    for (const auto& [k, own] : safes) {
        WritePod(out, k);
        WritePod(out, own);
    }
    const auto& stashed = state.storage.StashedSafes();
    WritePod(out, static_cast<std::uint32_t>(stashed.size()));
    for (const auto& [k, ci] : stashed) {
        WritePod(out, k);
        WriteContainer(out, ci);
    }
    const auto& signs = state.storage.OwnershipSigns();
    WritePod(out, static_cast<std::uint32_t>(signs.size()));
    for (const auto& [k, own] : signs) {
        WritePod(out, k);
        WritePod(out, own);
    }

    // 7. Power network.
    const auto& fuels = state.power.GeneratorFuelMap();
    WritePod(out, static_cast<std::uint32_t>(fuels.size()));
    for (const auto& [k, v] : fuels) {
        WritePod(out, k);
        WritePod(out, v);
    }
    const auto& flys = state.power.FlywheelChargeMap();
    WritePod(out, static_cast<std::uint32_t>(flys.size()));
    for (const auto& [k, v] : flys) {
        WritePod(out, k);
        WritePod(out, v);
    }

    // 8. Ecosystem.
    WritePod(out, state.ecosystem.NextEntityId());
    WritePod(out, static_cast<std::uint32_t>(state.ecosystem.Trees().size()));
    for (const TreeInstance& t : state.ecosystem.Trees()) {
        WritePod(out, t);
    }
    WritePod(out, static_cast<std::uint32_t>(state.ecosystem.Crops().size()));
    for (const CropInstance& c : state.ecosystem.Crops()) {
        WritePod(out, c);
    }
    WritePod(out, static_cast<std::uint32_t>(state.ecosystem.Tulips().size()));
    for (const TulipInstance& tl : state.ecosystem.Tulips()) {
        WritePod(out, tl);
    }
    WritePod(out, static_cast<std::uint32_t>(state.ecosystem.Creatures().size()));
    for (const CreatureInstance& cr : state.ecosystem.Creatures()) {
        WritePod(out, cr);
    }

    // 9. Economy.
    WritePod(out, state.economy.WalletCopper());
    WritePod(out, state.economy.TradePortalLevel());
    const auto& disc = state.economy.DiscoveredSet();
    WritePod(out, static_cast<std::uint32_t>(disc.size()));
    for (const std::uint16_t id : disc) {
        WritePod(out, id);
    }
    const auto& mults = state.economy.MarketMultipliers();
    WritePod(out, static_cast<std::uint32_t>(mults.size()));
    for (const auto& [id, m] : mults) {
        WritePod(out, id);
        WritePod(out, m);
    }
    const auto& jobs = state.economy.Jobs();
    WritePod(out, static_cast<std::uint32_t>(jobs.size()));
    for (const TradeJob& j : jobs) {
        WritePod(out, j.id);
        WritePod(out, j.required_item);
        WritePod(out, j.required_count);
        WritePod(out, j.reward_copper);
        WritePod(out, j.completed);
    }

    return static_cast<bool>(out);
}

bool LoadSnapshot(std::istream& in, GameSaveState& state) {
    std::array<char, 8> magic{};
    if (!in.read(magic.data(), static_cast<std::streamsize>(magic.size())) ||
        magic != kSaveMagic) {
        return false;
    }
    std::uint32_t version = 0U;
    if (!ReadPod(in, version) || version != kSaveVersion) {
        return false;
    }

    WorldConfig cfg{};
    double elapsed_sec = 0.0;
    if (!ReadPod(in, cfg) || !ReadPod(in, elapsed_sec) ||
        !ReadPod(in, state.portal) || !ReadPod(in, state.rules)) {
        return false;
    }
    state.world.ResetForLoad(cfg);
    state.clock.SetElapsedSeconds(elapsed_sec);

    std::uint32_t chunk_count = 0U;
    if (!ReadPod(in, chunk_count)) {
        return false;
    }
    for (std::uint32_t i = 0; i < chunk_count; ++i) {
        Chunk ch{};
        if (!ReadPod(in, ch.chunk_x) || !ReadPod(in, ch.chunk_y) ||
            !ReadPod(in, ch.revision) ||
            !in.read(reinterpret_cast<char*>(ch.tiles.data()),
                     static_cast<std::streamsize>(sizeof(ch.tiles))) ||
            !in.read(reinterpret_cast<char*>(ch.sky_light.data()),
                     static_cast<std::streamsize>(sizeof(ch.sky_light))) ||
            !in.read(reinterpret_cast<char*>(ch.block_light.data()),
                     static_cast<std::streamsize>(sizeof(ch.block_light))) ||
            !in.read(reinterpret_cast<char*>(ch.explored.data()),
                     static_cast<std::streamsize>(sizeof(ch.explored))) ||
            !in.read(reinterpret_cast<char*>(ch.water_level.data()),
                     static_cast<std::streamsize>(sizeof(ch.water_level))) ||
            !in.read(reinterpret_cast<char*>(ch.fg_paint.data()),
                     static_cast<std::streamsize>(sizeof(ch.fg_paint))) ||
            !in.read(reinterpret_cast<char*>(ch.bg_paint.data()),
                     static_cast<std::streamsize>(sizeof(ch.bg_paint)))) {
            return false;
        }
        state.world.ImportChunk(std::move(ch));
    }

    std::uint32_t sl_count = 0U;
    if (!ReadPod(in, sl_count)) {
        return false;
    }
    std::unordered_map<std::uint64_t, int> station_levels;
    for (std::uint32_t i = 0; i < sl_count; ++i) {
        std::uint64_t key = 0ULL;
        int lv = 1;
        if (!ReadPod(in, key) || !ReadPod(in, lv)) {
            return false;
        }
        station_levels[key] = lv;
    }
    state.world.SetStationLevels(station_levels);

    int wcount = 0;
    int active_idx = 0;
    if (!ReadPod(in, wcount) || !ReadPod(in, active_idx) || wcount <= 0 ||
        wcount > kMaxNetworkWorkers) {
        return false;
    }
    std::vector<Worker> loaded_workers;
    loaded_workers.reserve(static_cast<std::size_t>(wcount));
    for (int wi = 0; wi < wcount; ++wi) {
        Worker w;
        float px = 0.5F;
        float py = 0.0F;
        int facing = 1;
        SpawnLocation pspawn{};
        std::uint8_t pcol = 2U;
        int puses = kPaintBucketUses;
        float jfuel = 100.0F;
        int apreset = 0;
        WorkerAppearance app;
        SurvivalStats surv;
        if (!ReadPod(in, px) || !ReadPod(in, py) || !ReadPod(in, facing) ||
            !ReadPod(in, pspawn) || !ReadPod(in, pcol) || !ReadPod(in, puses) ||
            !ReadPod(in, jfuel) || !ReadPod(in, apreset) ||
            !ReadString(in, app.name) || !ReadPod(in, app.skin) ||
            !ReadPod(in, app.hair) || !ReadPod(in, app.tunic) ||
            !ReadPod(in, app.pants) || !ReadPod(in, surv)) {
            return false;
        }
        w.SpawnAt(state.world, static_cast<int>(px), static_cast<int>(py));
        w.SetPositionAndFacing(px, py, facing);
        w.SetPortalLocation(pspawn);
        w.SetPaintState(pcol, puses);
        w.SetJetpackFuel(jfuel);
        w.SetAppearancePreset(apreset);
        w.SetAppearance(app);
        w.Survival() = surv;

        int ap = 0;
        int as = -1;
        if (!ReadPod(in, ap) || !ReadPod(in, as)) {
            return false;
        }
        w.Items().ClearAll();
        for (int p = 0; p < kPrimarySlotCount; ++p) {
            ItemStack item;
            std::array<ItemStack, kBasketSubSlotCount> bslots{};
            if (!ReadPod(in, item) || !ReadPod(in, bslots)) {
                return false;
            }
            w.Items().SetSlotItem(p, item.id, item.count);
            if (item.id == ItemId::kBasket) {
                for (int s = 0; s < kBasketSubSlotCount; ++s) {
                    w.Items().SetBasketSubItem(p, s, bslots[s].id, bslots[s].count);
                }
            }
        }
        for (int ws = 0; ws < kWearableSlotCount; ++ws) {
            ItemStack wstack;
            if (!ReadPod(in, wstack)) {
                return false;
            }
            if (!wstack.Empty()) {
                w.Items().EquipWearable(static_cast<WearableSlot>(ws), wstack.id);
            }
        }
        if (as >= 0) {
            w.Items().SelectBasketSubSlot(ap, as);
        } else {
            w.Items().SelectPrimary(ap);
        }
        loaded_workers.push_back(std::move(w));
    }
    state.workers.RestoreWorkers(std::move(loaded_workers), active_idx);

    bool pchest_allowed = true;
    ContainerInventory pchest;
    if (!ReadPod(in, pchest_allowed) || !ReadContainer(in, pchest)) {
        return false;
    }
    state.storage.SetPortalChestAllowed(pchest_allowed);

    std::uint32_t map_count = 0U;
    std::unordered_map<std::uint64_t, ContainerInventory> containers;
    if (!ReadPod(in, map_count)) {
        return false;
    }
    for (std::uint32_t i = 0; i < map_count; ++i) {
        std::uint64_t k = 0ULL;
        ContainerInventory ci;
        if (!ReadPod(in, k) || !ReadContainer(in, ci)) {
            return false;
        }
        containers[k] = ci;
    }

    std::unordered_map<std::uint64_t, int> safe_owners;
    if (!ReadPod(in, map_count)) {
        return false;
    }
    for (std::uint32_t i = 0; i < map_count; ++i) {
        std::uint64_t k = 0ULL;
        int o = 0;
        if (!ReadPod(in, k) || !ReadPod(in, o)) {
            return false;
        }
        safe_owners[k] = o;
    }

    std::unordered_map<int, ContainerInventory> stashed;
    if (!ReadPod(in, map_count)) {
        return false;
    }
    for (std::uint32_t i = 0; i < map_count; ++i) {
        int k = 0;
        ContainerInventory ci;
        if (!ReadPod(in, k) || !ReadContainer(in, ci)) {
            return false;
        }
        stashed[k] = ci;
    }

    std::unordered_map<std::uint64_t, int> signs;
    if (!ReadPod(in, map_count)) {
        return false;
    }
    for (std::uint32_t i = 0; i < map_count; ++i) {
        std::uint64_t k = 0ULL;
        int o = 0;
        if (!ReadPod(in, k) || !ReadPod(in, o)) {
            return false;
        }
        signs[k] = o;
    }
    state.storage.RestoreState(std::move(containers), pchest, std::move(safe_owners),
                               std::move(stashed), std::move(signs));

    std::unordered_map<std::uint64_t, float> fuels;
    if (!ReadPod(in, map_count)) {
        return false;
    }
    for (std::uint32_t i = 0; i < map_count; ++i) {
        std::uint64_t k = 0ULL;
        float v = 0.0F;
        if (!ReadPod(in, k) || !ReadPod(in, v)) {
            return false;
        }
        fuels[k] = v;
    }

    std::unordered_map<std::uint64_t, float> flys;
    if (!ReadPod(in, map_count)) {
        return false;
    }
    for (std::uint32_t i = 0; i < map_count; ++i) {
        std::uint64_t k = 0ULL;
        float v = 0.0F;
        if (!ReadPod(in, k) || !ReadPod(in, v)) {
            return false;
        }
        flys[k] = v;
    }
    state.power.RestoreState(std::move(fuels), std::move(flys));

    int next_eid = 1;
    if (!ReadPod(in, next_eid)) {
        return false;
    }
    std::vector<TreeInstance> trees;
    if (!ReadPod(in, map_count)) {
        return false;
    }
    trees.resize(map_count);
    for (std::uint32_t i = 0; i < map_count; ++i) {
        if (!ReadPod(in, trees[i])) {
            return false;
        }
    }
    std::vector<CropInstance> crops;
    if (!ReadPod(in, map_count)) {
        return false;
    }
    crops.resize(map_count);
    for (std::uint32_t i = 0; i < map_count; ++i) {
        if (!ReadPod(in, crops[i])) {
            return false;
        }
    }
    std::vector<TulipInstance> tulips;
    if (!ReadPod(in, map_count)) {
        return false;
    }
    tulips.resize(map_count);
    for (std::uint32_t i = 0; i < map_count; ++i) {
        if (!ReadPod(in, tulips[i])) {
            return false;
        }
    }
    std::vector<CreatureInstance> creatures;
    if (!ReadPod(in, map_count)) {
        return false;
    }
    creatures.resize(map_count);
    for (std::uint32_t i = 0; i < map_count; ++i) {
        if (!ReadPod(in, creatures[i])) {
            return false;
        }
    }
    state.ecosystem.RestoreState(std::move(trees), std::move(crops),
                                 std::move(tulips), std::move(creatures),
                                 next_eid);

    std::int64_t wallet = 0;
    int tp_lv = 1;
    if (!ReadPod(in, wallet) || !ReadPod(in, tp_lv)) {
        return false;
    }
    std::unordered_set<std::uint16_t> disc;
    if (!ReadPod(in, map_count)) {
        return false;
    }
    for (std::uint32_t i = 0; i < map_count; ++i) {
        std::uint16_t id = 0;
        if (!ReadPod(in, id)) {
            return false;
        }
        disc.insert(id);
    }
    std::unordered_map<std::uint16_t, float> mults;
    if (!ReadPod(in, map_count)) {
        return false;
    }
    for (std::uint32_t i = 0; i < map_count; ++i) {
        std::uint16_t id = 0;
        float m = 1.0F;
        if (!ReadPod(in, id) || !ReadPod(in, m)) {
            return false;
        }
        mults[id] = m;
    }
    if (!ReadPod(in, map_count)) {
        return false;
    }
    std::vector<TradeJob> jobs = state.economy.Jobs();
    for (std::uint32_t i = 0; i < map_count; ++i) {
        int jid = 0;
        ItemId req = ItemId::kDirt;
        int rc = 1;
        std::int64_t rew = 10;
        bool comp = false;
        if (!ReadPod(in, jid) || !ReadPod(in, req) || !ReadPod(in, rc) ||
            !ReadPod(in, rew) || !ReadPod(in, comp)) {
            return false;
        }
        if (i < jobs.size()) {
            jobs[i].id = jid;
            jobs[i].required_item = req;
            jobs[i].required_count = rc;
            jobs[i].reward_copper = rew;
            jobs[i].completed = comp;
        }
    }
    state.economy.RestoreState(wallet, tp_lv, std::move(disc), std::move(mults),
                               std::move(jobs));

    return true;
}

bool SaveSnapshotToFile(const std::string& path, const GameSaveState& state) {
    const std::filesystem::path p(path);
    if (p.has_parent_path()) {
        std::filesystem::create_directories(p.parent_path());
    }
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    return SaveSnapshot(out, state);
}

bool LoadSnapshotFromFile(const std::string& path, GameSaveState& state) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        return false;
    }
    return LoadSnapshot(in, state);
}

}  // namespace blockheads
