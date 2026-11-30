#include "ecosystem.hpp"

#include "climate.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace blockheads {

namespace {

const std::array<TreeSpeciesInfo, static_cast<std::size_t>(TreeSpecies::kCount)>
    kTreeTable = {{
        {"Pine", -25.0F, 18.0F, ItemId::kPineCone, {0.14F, 0.44F, 0.22F}, {0.42F, 0.28F, 0.16F}},
        {"Apple", -4.0F, 34.0F, ItemId::kApple, {0.22F, 0.64F, 0.24F}, {0.48F, 0.30F, 0.16F}},
        {"Cherry", 0.0F, 32.0F, ItemId::kCherry, {0.92F, 0.56F, 0.68F}, {0.44F, 0.28F, 0.18F}},
        {"Maple", -6.0F, 30.0F, ItemId::kMapleSeed, {0.86F, 0.42F, 0.16F}, {0.48F, 0.30F, 0.16F}},
        {"Lime", 10.0F, 42.0F, ItemId::kLime, {0.36F, 0.72F, 0.24F}, {0.50F, 0.34F, 0.18F}},
        {"Orange", 8.0F, 42.0F, ItemId::kOrange, {0.24F, 0.66F, 0.26F}, {0.50F, 0.34F, 0.18F}},
        {"Mango", 16.0F, 46.0F, ItemId::kMango, {0.18F, 0.58F, 0.22F}, {0.46F, 0.30F, 0.16F}},
        {"Coffee", 12.0F, 40.0F, ItemId::kCoffeeCherry, {0.20F, 0.54F, 0.20F}, {0.42F, 0.26F, 0.14F}},
        {"Coconut", 18.0F, 48.0F, ItemId::kCoconut, {0.26F, 0.68F, 0.24F}, {0.58F, 0.44F, 0.26F}},
    }};

const std::array<CropSpeciesInfo, static_cast<std::size_t>(CropSpecies::kCount)>
    kCropTable = {{
        {"Flax", 2.0F, 36.0F, ItemId::kFlax, false, false, false, {0.44F, 0.72F, 0.38F}},
        {"Carrot", 0.0F, 36.0F, ItemId::kCarrot, false, false, false, {0.94F, 0.52F, 0.16F}},
        {"Chilli", 14.0F, 48.0F, ItemId::kChilli, true, false, false, {0.94F, 0.20F, 0.16F}},
        {"Sunflower", 6.0F, 40.0F, ItemId::kSunflower, true, false, false, {0.98F, 0.84F, 0.18F}},
        {"Kelp", -4.0F, 38.0F, ItemId::kKelp, false, true, false, {0.18F, 0.62F, 0.34F}},
        {"Vines", 8.0F, 42.0F, ItemId::kStick, false, false, false, {0.22F, 0.58F, 0.24F}},
        {"Tomato", 10.0F, 40.0F, ItemId::kTomato, false, false, false, {0.90F, 0.22F, 0.18F}},
        {"Cactus", 16.0F, 56.0F, ItemId::kPricklyPear, false, false, true, {0.26F, 0.68F, 0.30F}},
        {"Wheat", 0.0F, 36.0F, ItemId::kWheat, false, false, false, {0.88F, 0.78F, 0.32F}},
        {"Corn", 8.0F, 42.0F, ItemId::kCorn, false, false, false, {0.96F, 0.84F, 0.24F}},
    }};

bool HasSoilBlock(BlockType b) noexcept {
    return b == BlockType::kDirt || b == BlockType::kGrass ||
           b == BlockType::kCompost;
}

bool HasNearHeatSource(const World& world, int wx, int y) noexcept {
    for (int dy = -3; dy <= 3; ++dy) {
        if (!world.IsValidY(y + dy)) {
            continue;
        }
        for (int dx = -4; dx <= 4; ++dx) {
            const Tile t = world.GetTile(wx + dx, y + dy);
            if (t.midground == MidgroundType::kCampfire ||
                t.midground == MidgroundType::kFurnace ||
                t.midground == MidgroundType::kKiln ||
                t.midground == MidgroundType::kSteamGenerator ||
                t.foreground == BlockType::kMagma) {
                return true;
            }
        }
    }
    return false;
}

DodoVariant NextDodoMutation(DodoVariant v) noexcept {
    const int iv = static_cast<int>(v);
    if (iv + 1 < static_cast<int>(DodoVariant::kCount)) {
        return static_cast<DodoVariant>(iv + 1);
    }
    return DodoVariant::kRainbow;
}

}  // namespace

const TreeSpeciesInfo& GetTreeSpeciesInfo(TreeSpecies species) noexcept {
    const std::size_t idx = static_cast<std::size_t>(species);
    if (idx >= kTreeTable.size()) {
        return kTreeTable[1];
    }
    return kTreeTable[idx];
}

const CropSpeciesInfo& GetCropSpeciesInfo(CropSpecies species) noexcept {
    const std::size_t idx = static_cast<std::size_t>(species);
    if (idx >= kCropTable.size()) {
        return kCropTable[0];
    }
    return kCropTable[idx];
}

std::array<float, 3> TulipColorRgb(TulipColor c) noexcept {
    switch (c) {
        case TulipColor::kRed:
            return {0.94F, 0.20F, 0.24F};
        case TulipColor::kYellow:
            return {0.98F, 0.86F, 0.18F};
        case TulipColor::kWhite:
            return {0.96F, 0.96F, 0.98F};
        case TulipColor::kBlue:
            return {0.22F, 0.48F, 0.96F};
        case TulipColor::kPurple:
            return {0.68F, 0.28F, 0.88F};
        default:
            return {0.94F, 0.20F, 0.24F};
    }
}

ItemId DodoEggDrop(DodoVariant variant) noexcept {
    switch (variant) {
        case DodoVariant::kNormal:
            return ItemId::kDodoEgg;
        case DodoVariant::kDirt:
            return ItemId::kDirt;
        case DodoVariant::kWood:
            return ItemId::kWood;
        case DodoVariant::kStone:
            return ItemId::kStone;
        case DodoVariant::kCopper:
            return ItemId::kCopperOre;
        case DodoVariant::kTin:
            return ItemId::kTinOre;
        case DodoVariant::kIron:
            return ItemId::kIronOre;
        case DodoVariant::kGold:
            return ItemId::kGoldOre;
        case DodoVariant::kPlatinum:
            return ItemId::kPlatinumOre;
        case DodoVariant::kTitanium:
            return ItemId::kTitaniumOre;
        case DodoVariant::kAmethyst:
            return ItemId::kAmethyst;
        case DodoVariant::kSapphire:
            return ItemId::kSapphire;
        case DodoVariant::kEmerald:
            return ItemId::kEmerald;
        case DodoVariant::kRuby:
            return ItemId::kRuby;
        case DodoVariant::kDiamond:
            return ItemId::kDiamond;
        case DodoVariant::kRainbow:
            return ItemId::kTimeCrystal;
        default:
            return ItemId::kDodoEgg;
    }
}

const char* CreatureName(CreatureType type) noexcept {
    switch (type) {
        case CreatureType::kDodo:
            return "Dodo";
        case CreatureType::kDonkey:
            return "Donkey";
        case CreatureType::kUnicorn:
            return "Unicorn";
        case CreatureType::kYak:
            return "Yak";
        case CreatureType::kDropbear:
            return "Dropbear";
        case CreatureType::kScorpion:
            return "Scorpion";
        case CreatureType::kFish:
            return "Fish";
        case CreatureType::kShark:
            return "Shark";
        case CreatureType::kCaveTroll:
            return "Cave Troll";
        default:
            return "Creature";
    }
}

ItemId TameFoodFor(CreatureType type) noexcept {
    switch (type) {
        case CreatureType::kDodo:
            return ItemId::kApple;
        case CreatureType::kDonkey:
            return ItemId::kCarrot;
        case CreatureType::kUnicorn:
            return ItemId::kRainbowCake;
        case CreatureType::kYak:
            return ItemId::kWheat;
        case CreatureType::kDropbear:
            return ItemId::kPineCone;
        case CreatureType::kScorpion:
            return ItemId::kPricklyPear;
        case CreatureType::kFish:
        case CreatureType::kShark:
            return ItemId::kKelp;
        case CreatureType::kCaveTroll:
            return ItemId::kGoldCoin;
        default:
            return ItemId::kApple;
    }
}

float MaxHealthForCreature(CreatureType type, float mob_difficulty) noexcept {
    float base = 24.0F;
    switch (type) {
        case CreatureType::kDodo:
            base = 18.0F;
            break;
        case CreatureType::kDonkey:
            base = 42.0F;
            break;
        case CreatureType::kUnicorn:
            base = 65.0F;
            break;
        case CreatureType::kYak:
            base = 48.0F;
            break;
        case CreatureType::kDropbear:
            base = 45.0F;
            break;
        case CreatureType::kScorpion:
            base = 38.0F;
            break;
        case CreatureType::kFish:
            base = 12.0F;
            break;
        case CreatureType::kShark:
            base = 55.0F;
            break;
        case CreatureType::kCaveTroll:
            base = 140.0F;
            break;
        default:
            break;
    }
    return base * std::max(0.25F, mob_difficulty);
}

void EcosystemManager::Clear() noexcept {
    trees_.clear();
    crops_.clear();
    tulips_.clear();
    creatures_.clear();
    next_id_ = 1;
}

void EcosystemManager::PopulateInitial(const World& world,
                                         SpawnLocation near_spawn,
                                         const GameRules& rules) {
    Clear();
    if (world.Width() <= 0 || world.Height() <= 8) {
        return;
    }

    // Starter orchard and wild flora near spawn so world feels alive immediately.
    const std::array<int, 5> kOffsets = {{-10, -5, 4, 8, 13}};
    for (int i = 0; i < static_cast<int>(kOffsets.size()); ++i) {
        const int x = world.WrapX(near_spawn.x + kOffsets[static_cast<std::size_t>(i)]);
        const int sy = world.SurfaceHeightAt(x);
        if (sy + 1 < world.Height() &&
            HasSoilBlock(world.GetTile(x, sy).foreground)) {
            if (i == 0 || i == 2) {
                PlantTree(world, x, sy + 1,
                          (i == 0) ? TreeSpecies::kApple : TreeSpecies::kCherry,
                          {1.05F, 1.0F}, 1.0F);
            } else if (i == 1) {
                PlantCrop(world, x, sy + 1, CropSpecies::kFlax, 1.0F);
            } else if (i == 3) {
                PlantCrop(world, x, sy + 1, CropSpecies::kCarrot, 1.0F);
            } else {
                PlantTulip(world, x, sy + 1,
                           {TulipColor::kRed, TulipColor::kYellow, false}, false);
            }
        }
    }

    // Starter fauna nearby: friendly Dodo and wild Donkey.
    const int dodo_x = world.WrapX(near_spawn.x + 6);
    const int dodo_y = world.SurfaceHeightAt(dodo_x) + 1;
    SpawnCreature(CreatureType::kDodo, static_cast<float>(dodo_x) + 0.5F,
                  static_cast<float>(dodo_y), rules, DodoVariant::kNormal, 0);

    const int donkey_x = world.WrapX(near_spawn.x + 11);
    const int donkey_y = world.SurfaceHeightAt(donkey_x) + 1;
    SpawnCreature(CreatureType::kDonkey, static_cast<float>(donkey_x) + 0.5F,
                  static_cast<float>(donkey_y), rules, DodoVariant::kNormal, 2);
}

bool EcosystemManager::HasCompostOrSoilForTree(const World& world,
                                              int x,
                                              int y) const noexcept {
    if (!world.IsValidY(y) || y <= 0) {
        return false;
    }
    const BlockType ground = world.GetTile(x, y - 1).foreground;
    return HasSoilBlock(ground) || ground == BlockType::kSand;
}

bool EcosystemManager::CanGrowCropAt(const World& world,
                                     int x,
                                     int y,
                                     CropSpecies species,
                                     bool& out_has_compost) const noexcept {
    out_has_compost = false;
    if (!world.IsValidY(y) || y <= 0) {
        return false;
    }
    const BlockType ground = world.GetTile(x, y - 1).foreground;
    out_has_compost = (ground == BlockType::kCompost);
    if (out_has_compost) {
        return true;  // Compost accepts every crop including aquatic/desert!
    }
    const CropSpeciesInfo& info = GetCropSpeciesInfo(species);
    if (info.requires_deep_water) {
        int water_depth = 0;
        for (int dy = 0; dy < 5 && world.IsValidY(y + dy); ++dy) {
            if (world.GetTile(x, y + dy).foreground == BlockType::kWater) {
                ++water_depth;
            }
        }
        return water_depth >= 4 && IsSolidOpaque(ground);
    }
    if (info.requires_sand) {
        return ground == BlockType::kSand || ground == BlockType::kBlackSand;
    }
    return HasSoilBlock(ground);
}

bool EcosystemManager::PlantTree(const World& world,
                                 int x,
                                 int y,
                                 TreeSpecies species,
                                 PlantGenetics genetics,
                                 float initial_growth) {
    if (!HasCompostOrSoilForTree(world, x, y)) {
        return false;
    }
    const int wx = world.WrapX(x);
    TreeInstance t;
    t.id = next_id_++;
    t.x = wx;
    t.y = y;
    t.species = species;
    t.growth = std::clamp(initial_growth, 0.01F, 1.0F);
    t.fruit_count = (t.growth >= 1.0F) ? 2 : 0;
    t.genetics = genetics;
    t.alive = true;
    trees_.push_back(t);
    return true;
}

bool EcosystemManager::PlantCrop(const World& world,
                                 int x,
                                 int y,
                                 CropSpecies species,
                                 float initial_growth) {
    bool compost = false;
    if (!CanGrowCropAt(world, x, y, species, compost)) {
        return false;
    }
    CropInstance c;
    c.id = next_id_++;
    c.x = world.WrapX(x);
    c.y = y;
    c.species = species;
    c.growth = std::clamp(initial_growth, 0.01F, 1.0F);
    c.mature = (c.growth >= 1.0F);
    c.genetics = compost ? PlantGenetics{1.6F, 1.35F} : PlantGenetics{1.0F, 1.0F};
    c.alive = true;
    crops_.push_back(c);
    return true;
}

bool EcosystemManager::PlantTulip(const World& world,
                                  int x,
                                  int y,
                                  TulipGenetics genetics,
                                  bool is_seed_cross_pollinate) {
    if (!world.IsValidY(y) || y <= 0) {
        return false;
    }
    const BlockType ground = world.GetTile(x, y - 1).foreground;
    if (!HasSoilBlock(ground)) {
        return false;
    }
    const int wx = world.WrapX(x);
    TulipGenetics result_gen = genetics;
    if (is_seed_cross_pollinate) {
        for (const TulipInstance& other : tulips_) {
            if (!other.alive || other.y != y) {
                continue;
            }
            const int dx = std::abs(other.x - wx);
            if (dx >= 1 && dx <= 2) {
                if (other.genetics.primary != genetics.primary) {
                    result_gen.primary = genetics.primary;
                    result_gen.secondary = other.genetics.primary;
                    result_gen.is_hybrid = true;
                }
                break;
            }
        }
    }
    TulipInstance t;
    t.id = next_id_++;
    t.x = wx;
    t.y = y;
    t.genetics = result_gen;
    t.growth = 1.0F;
    t.mature = true;
    t.alive = true;
    tulips_.push_back(t);
    return true;
}

bool EcosystemManager::HarvestAt(const World& world,
                                 int x,
                                 int y,
                                 Inventory& out_inv,
                                 PlantGenetics* out_seed_genetics,
                                 TulipGenetics* out_tulip_genetics) {
    const int wx = world.WrapX(x);
    for (TreeInstance& t : trees_) {
        if (t.alive && t.x == wx && std::abs(t.y - y) <= 2) {
            if (t.fruit_count > 0) {
                const TreeSpeciesInfo& info = GetTreeSpeciesInfo(t.species);
                out_inv.AddItem(info.fruit_item, t.fruit_count);
                out_inv.AddItem(ItemId::kStick, 1);
                t.fruit_count = 0;
                t.fruit_timer = 0.0F;
                if (out_seed_genetics != nullptr) {
                    *out_seed_genetics = t.genetics;
                }
                return true;
            }
            out_inv.AddItem(ItemId::kWood, 2);
            t.alive = false;
            return true;
        }
    }
    for (CropInstance& c : crops_) {
        if (c.alive && c.x == wx && c.y == y) {
            const CropSpeciesInfo& info = GetCropSpeciesInfo(c.species);
            const int yield = c.mature ? (c.genetics.max_size > 1.2F ? 3 : 2) : 1;
            out_inv.AddItem(info.harvest_item, yield);
            c.alive = false;
            return true;
        }
    }
    for (TulipInstance& tl : tulips_) {
        if (tl.alive && tl.x == wx && tl.y == y) {
            out_inv.AddItem(ItemId::kTulipBulb, 1);
            out_inv.AddItem(ItemId::kTulipSeed, 1);
            if (out_tulip_genetics != nullptr) {
                *out_tulip_genetics = tl.genetics;
            }
            tl.alive = false;
            return true;
        }
    }
    return false;
}

void EcosystemManager::Step(const World& world,
                            const SkyState& sky,
                            float dt,
                            const GameRules& rules) {
    if (dt <= 0.0F || world.Width() <= 0 || world.Height() <= 0) {
        return;
    }

    const float fruit_interval = 4.0F * kDayDurationSeconds;

    for (TreeInstance& t : trees_) {
        if (!t.alive) {
            continue;
        }
        const float temp_c = ComputeTemperatureCelsius(world, sky, t.x, t.y);
        const TreeSpeciesInfo& info = GetTreeSpeciesInfo(t.species);
        const bool compost =
            (t.y > 0 && world.GetTile(t.x, t.y - 1).foreground == BlockType::kCompost);
        const bool heated = HasNearHeatSource(world, t.x, t.y);
        if (t.growth < 1.0F && !heated &&
            (temp_c < info.min_temp_c - 12.0F || temp_c > info.max_temp_c + 12.0F)) {
            t.alive = false;
            continue;
        }
        const int light = std::max(world.GetSkyLight(t.x, t.y),
                                   world.GetBlockLight(t.x, t.y));
        const float light_mult = (light >= 8) ? 1.0F : 0.35F;
        const float soil_mult = compost ? 1.6F : 1.0F;
        if (t.growth < 1.0F) {
            t.growth = std::min(
                1.0F, t.growth + (dt / 180.0F) * t.genetics.growth_rate * light_mult * soil_mult);
        } else {
            t.fruit_timer += dt * t.genetics.growth_rate * soil_mult;
            if (t.fruit_timer >= fruit_interval) {
                t.fruit_timer -= fruit_interval;
                t.fruit_count = std::min(5, t.fruit_count + 2);
            }
        }
    }

    for (CropInstance& c : crops_) {
        if (!c.alive) {
            continue;
        }
        const CropSpeciesInfo& info = GetCropSpeciesInfo(c.species);
        const float temp_c = ComputeTemperatureCelsius(world, sky, c.x, c.y);
        if (!c.mature && !HasNearHeatSource(world, c.x, c.y) &&
            (temp_c < info.min_temp_c - 12.0F || temp_c > info.max_temp_c + 12.0F)) {
            c.alive = false;
            continue;
        }
        if (!c.mature) {
            c.growth = std::min(1.0F, c.growth + (dt / 120.0F) * c.genetics.growth_rate);
            if (c.growth >= 1.0F) {
                c.mature = true;
            }
        }
    }

    // Step creatures (gentle wander + breed cooldowns).
    for (CreatureInstance& cr : creatures_) {
        if (!cr.alive || cr.caged) {
            continue;
        }
        if (cr.breed_cooldown > 0.0F) {
            cr.breed_cooldown = std::max(0.0F, cr.breed_cooldown - dt);
        }
        const float speed =
            (cr.type == CreatureType::kUnicorn || cr.type == CreatureType::kShark)
                ? 2.2F
                : 1.0F;
        const float next_x = cr.x + static_cast<float>(cr.facing) * speed * dt;
        const int nx = world.WrapX(static_cast<int>(std::floor(next_x)));
        const int ny = std::clamp(static_cast<int>(std::floor(cr.y)),
                                  1, std::max(1, world.Height() - 2));
        const BlockType ahead = world.GetTile(nx, ny).foreground;
        const BlockType below = world.GetTile(nx, ny - 1).foreground;
        const bool is_aquatic =
            (cr.type == CreatureType::kFish || cr.type == CreatureType::kShark);
        if (is_aquatic) {
            if (ahead == BlockType::kWater) {
                cr.x = (next_x < 0.0F) ? next_x + static_cast<float>(world.Width())
                                       : std::fmod(next_x, static_cast<float>(world.Width()));
            } else {
                cr.facing = -cr.facing;
            }
        } else {
            if (!IsSolidOpaque(ahead) && IsSolidOpaque(below)) {
                cr.x = (next_x < 0.0F) ? next_x + static_cast<float>(world.Width())
                                       : std::fmod(next_x, static_cast<float>(world.Width()));
            } else {
                cr.facing = -cr.facing;
            }
        }
        (void)rules;
    }
}

int EcosystemManager::SpawnCreature(CreatureType type,
                                    float x,
                                    float y,
                                    const GameRules& rules,
                                    DodoVariant dodo_var,
                                    int equine_color) {
    CreatureInstance c;
    c.id = next_id_++;
    c.type = type;
    c.x = x;
    c.y = y;
    c.max_hp = MaxHealthForCreature(type, rules.mob_difficulty);
    c.hp = c.max_hp;
    c.dodo_variant = dodo_var;
    c.equine_color = std::clamp(equine_color, 0, kEquineColorCount - 1);
    c.hostile = (type == CreatureType::kDropbear ||
                 type == CreatureType::kScorpion ||
                 type == CreatureType::kShark ||
                 type == CreatureType::kCaveTroll);
    c.alive = true;
    creatures_.push_back(c);
    return c.id;
}

bool EcosystemManager::FeedCreature(int creature_id,
                                    ItemId food,
                                    Inventory& actor_inv) {
    CreatureInstance* c = GetMutableCreature(creature_id);
    if (c == nullptr || !c->alive) {
        return false;
    }
    const ItemId req = TameFoodFor(c->type);
    if (food != req || actor_inv.CountItem(food) <= 0) {
        return false;
    }
    actor_inv.RemoveItem(food, 1);
    ++c->tame_progress;
    const int req_feeds = (c->type == CreatureType::kCaveTroll) ? 10 : 1;
    if (c->tame_progress >= req_feeds) {
        c->tamed = true;
        c->hostile = false;
    }
    return true;
}

int EcosystemManager::BreedPair(int id_a, int id_b, const GameRules& rules) {
    CreatureInstance* a = GetMutableCreature(id_a);
    CreatureInstance* b = GetMutableCreature(id_b);
    if (a == nullptr || b == nullptr || !a->alive || !b->alive ||
        a->type != b->type || !a->tamed || !b->tamed ||
        a->breed_cooldown > 0.0F || b->breed_cooldown > 0.0F) {
        return 0;
    }

    a->breed_cooldown = 120.0F;
    b->breed_cooldown = 120.0F;
    const float sx = (a->x + b->x) * 0.5F;
    const float sy = a->y;

    if (a->type == CreatureType::kDodo) {
        const DodoVariant higher = (static_cast<int>(a->dodo_variant) >=
                                    static_cast<int>(b->dodo_variant))
                                       ? a->dodo_variant
                                       : b->dodo_variant;
        return SpawnCreature(CreatureType::kDodo, sx, sy, rules,
                             NextDodoMutation(higher), 0);
    }

    if (a->type == CreatureType::kDonkey) {
        const int best = std::max(a->equine_color, b->equine_color);
        if (a->equine_color == kEquineColorCount - 1 &&
            b->equine_color == kEquineColorCount - 1) {
            return SpawnCreature(CreatureType::kUnicorn, sx, sy, rules,
                                 DodoVariant::kNormal, 0);
        }
        return SpawnCreature(CreatureType::kDonkey, sx, sy, rules,
                             DodoVariant::kNormal,
                             std::min(kEquineColorCount - 1, best + 1));
    }

    if (a->type == CreatureType::kUnicorn) {
        const int best = std::max(a->equine_color, b->equine_color);
        return SpawnCreature(CreatureType::kUnicorn, sx, sy, rules,
                             DodoVariant::kNormal,
                             std::min(kEquineColorCount - 1, best + 1));
    }

    return SpawnCreature(a->type, sx, sy, rules);
}

bool EcosystemManager::AttackCreature(int creature_id,
                                      float damage,
                                      Inventory& out_drops) {
    CreatureInstance* c = GetMutableCreature(creature_id);
    if (c == nullptr || !c->alive || damage <= 0.0F) {
        return false;
    }
    c->hp = std::max(0.0F, c->hp - damage);
    if (c->hp > 0.0F) {
        return false;
    }
    c->alive = false;
    switch (c->type) {
        case CreatureType::kDodo:
            out_drops.AddItem(ItemId::kRawMeat, 1);
            out_drops.AddItem(ItemId::kDodoFeather, 2);
            break;
        case CreatureType::kDonkey:
        case CreatureType::kUnicorn:
            out_drops.AddItem(ItemId::kLeather, 2);
            break;
        case CreatureType::kYak:
            out_drops.AddItem(ItemId::kLeather, 2);
            out_drops.AddItem(ItemId::kMilk, 1);
            break;
        case CreatureType::kDropbear:
            out_drops.AddItem(ItemId::kLeather, 2);
            out_drops.AddItem(ItemId::kFurBoots, 1);
            break;
        case CreatureType::kScorpion:
            out_drops.AddItem(ItemId::kPoison, 2);
            break;
        case CreatureType::kFish:
        case CreatureType::kShark:
            out_drops.AddItem(ItemId::kRawMeat, 2);
            break;
        case CreatureType::kCaveTroll:
            out_drops.AddItem(ItemId::kIceArmor, 1);
            out_drops.AddItem(ItemId::kGoldCoin, 3);
            break;
        default:
            break;
    }
    return true;
}

bool EcosystemManager::ShaveYak(int creature_id, Inventory& actor_inv) {
    CreatureInstance* c = GetMutableCreature(creature_id);
    if (c == nullptr || !c->alive || c->type != CreatureType::kYak ||
        c->shaved || actor_inv.CountItem(ItemId::kRazor) <= 0) {
        return false;
    }
    c->shaved = true;
    actor_inv.AddItem(ItemId::kLinen, 2);
    actor_inv.AddItem(ItemId::kLeather, 1);
    actor_inv.AddItem(ItemId::kMilk, 1);
    return true;
}

bool EcosystemManager::ScoopAquaticCreature(int creature_id,
                                            Inventory& actor_inv) {
    CreatureInstance* c = GetMutableCreature(creature_id);
    if (c == nullptr || !c->alive) {
        return false;
    }
    if ((c->type == CreatureType::kFish ||
         (c->type == CreatureType::kShark && !c->adult)) &&
        actor_inv.CountItem(ItemId::kTinBucket) > 0) {
        c->caged = true;
        c->alive = false;
        actor_inv.AddItem(ItemId::kRawMeat, 1);
        return true;
    }
    return false;
}

bool EcosystemManager::RideMountStep(int creature_id,
                                     float dx,
                                     float dy,
                                     bool* out_has_infinite_jump,
                                     bool* out_no_fall_damage) noexcept {
    CreatureInstance* c = GetMutableCreature(creature_id);
    if (c == nullptr || !c->alive || !c->tamed ||
        (c->type != CreatureType::kDonkey && c->type != CreatureType::kUnicorn)) {
        return false;
    }
    c->x += dx;
    if (c->type == CreatureType::kUnicorn) {
        c->y += dy;  // Unicorn supports air/infinite jump traversal!
        if (out_has_infinite_jump != nullptr) {
            *out_has_infinite_jump = true;
        }
        if (out_no_fall_damage != nullptr) {
            *out_no_fall_damage = true;
        }
    } else {
        if (out_has_infinite_jump != nullptr) {
            *out_has_infinite_jump = false;
        }
        if (out_no_fall_damage != nullptr) {
            *out_no_fall_damage = false;
        }
    }
    return true;
}

int EcosystemManager::FindCreatureNear(const World& world,
                                       float wx,
                                       float wy,
                                       float radius) const noexcept {
    int best_id = 0;
    float best_d2 = radius * radius;
    const float w_f = static_cast<float>(std::max(1, world.Width()));
    for (const CreatureInstance& c : creatures_) {
        if (!c.alive || c.caged) {
            continue;
        }
        float dx = std::fmod(c.x - wx, w_f);
        if (dx > w_f * 0.5F) {
            dx -= w_f;
        } else if (dx < -w_f * 0.5F) {
            dx += w_f;
        }
        const float dy = (c.y + 0.5F) - wy;
        const float d2 = dx * dx + dy * dy;
        if (d2 <= best_d2) {
            best_d2 = d2;
            best_id = c.id;
        }
    }
    return best_id;
}

const CreatureInstance* EcosystemManager::GetCreature(int id) const noexcept {
    for (const CreatureInstance& c : creatures_) {
        if (c.id == id) {
            return &c;
        }
    }
    return nullptr;
}

CreatureInstance* EcosystemManager::GetMutableCreature(int id) noexcept {
    for (CreatureInstance& c : creatures_) {
        if (c.id == id) {
            return &c;
        }
    }
    return nullptr;
}

const std::vector<TreeInstance>& EcosystemManager::Trees() const noexcept {
    return trees_;
}

const std::vector<CropInstance>& EcosystemManager::Crops() const noexcept {
    return crops_;
}

const std::vector<TulipInstance>& EcosystemManager::Tulips() const noexcept {
    return tulips_;
}

const std::vector<CreatureInstance>& EcosystemManager::Creatures() const noexcept {
    return creatures_;
}

int EcosystemManager::NextEntityId() const noexcept {
    return next_id_;
}

void EcosystemManager::RestoreState(std::vector<TreeInstance> trees,
                                    std::vector<CropInstance> crops,
                                    std::vector<TulipInstance> tulips,
                                    std::vector<CreatureInstance> creatures,
                                    int next_id) {
    trees_ = std::move(trees);
    crops_ = std::move(crops);
    tulips_ = std::move(tulips);
    creatures_ = std::move(creatures);
    next_id_ = std::max(1, next_id);
}

}  // namespace blockheads
