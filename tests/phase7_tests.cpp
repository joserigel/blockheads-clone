#include "audio.hpp"
#include "crafting.hpp"
#include "economy.hpp"
#include "ecosystem.hpp"
#include "electricity.hpp"
#include "game_rules.hpp"
#include "inventory.hpp"
#include "persistence.hpp"
#include "storage.hpp"
#include "worker_manager.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <cstdlib>
#include <iostream>
#include <sstream>

namespace {

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << "\n";
        std::exit(1);
    }
}

void TestFloraCompostFruitingAndTulipGenetics() {
    blockheads::WorldConfig cfg;
    cfg.width = 64;
    cfg.height = 64;
    cfg.sea_level = 30;
    cfg.generate_terrain = false;
    blockheads::World world;
    world.Initialize(cfg);
    for (int x = 0; x < 64; ++x) {
        world.SetForeground(x, 30, blockheads::BlockType::kStone);
        world.SetTileLighting(x, 31, 24, 0);
    }
    world.SetForeground(10, 30, blockheads::BlockType::kDirt);
    world.SetForeground(14, 30, blockheads::BlockType::kCompost);
    world.SetForeground(20, 30, blockheads::BlockType::kDirt);
    world.SetForeground(21, 30, blockheads::BlockType::kDirt);
    world.SetForeground(22, 30, blockheads::BlockType::kDirt);

    blockheads::EcosystemManager eco;
    const blockheads::GameRules rules = blockheads::GameRules::Normal();

    // Cactus requires Sand OR Compost.
    Expect(!eco.PlantCrop(world, 10, 31, blockheads::CropSpecies::kCactus),
           "Cactus must not plant directly on plain Dirt");
    Expect(eco.PlantCrop(world, 14, 31, blockheads::CropSpecies::kCactus, 0.2F),
           "Compost must accept any plant species including Cactus");

    // Mature tree bears fruit every 4 game-days and passes genetics on harvest.
    Expect(eco.PlantTree(world, 10, 31, blockheads::TreeSpecies::kCherry,
                         {1.25F, 1.15F}, 1.0F),
           "Cherry tree should plant cleanly on Dirt");
    blockheads::WorldClock clock;
    const blockheads::SkyState noon = clock.EvaluateSky(10.0F, 64);
    blockheads::Inventory inv;
    Expect(eco.HarvestAt(world, 10, 31, inv) &&
               inv.CountItem(blockheads::ItemId::kCherry) >= 1,
           "Mature Cherry tree harvests Cherries into inventory");

    // Advance 4 game days to verify 4-day fruiting cycle.
    for (int i = 0; i < 40; ++i) {
        eco.Step(world, noon, 120.0F, rules);
    }
    blockheads::PlantGenetics inherited{};
    Expect(eco.HarvestAt(world, 10, 31, inv, &inherited) &&
               inherited.growth_rate > 1.2F,
           "Tree should re-fruit every ~4 game-days and preserve seed genetics");

    // Tulip bulb cloning vs seed cross-pollination.
    Expect(eco.PlantTulip(world, 20, 31,
                          {blockheads::TulipColor::kRed,
                           blockheads::TulipColor::kRed, false},
                          false),
           "Red tulip bulb plants cleanly");
    Expect(eco.PlantTulip(world, 21, 31,
                          {blockheads::TulipColor::kYellow,
                           blockheads::TulipColor::kYellow, false},
                          true),
           "Yellow tulip seed plants beside Red tulip");
    const auto& tulips = eco.Tulips();
    Expect(tulips.size() == 2 && tulips[1].genetics.is_hybrid &&
               tulips[1].genetics.secondary == blockheads::TulipColor::kRed,
           "Adjacent tulips cross-pollinate when planted from Seed");
}

void TestFaunaDodoDonkeyUnicornYakAquaticAndCaveTroll() {
    blockheads::WorldConfig cfg;
    cfg.width = 64;
    cfg.height = 64;
    cfg.sea_level = 30;
    cfg.generate_terrain = false;
    blockheads::World world;
    world.Initialize(cfg);
    for (int x = 0; x < 64; ++x) {
        world.SetForeground(x, 30, blockheads::BlockType::kStone);
    }

    blockheads::EcosystemManager eco;
    const blockheads::GameRules rules = blockheads::GameRules::Normal();
    blockheads::Inventory inv;
    inv.AddItem(blockheads::ItemId::kBasket, 2);
    inv.AddItem(blockheads::ItemId::kApple, 5);
    inv.AddItem(blockheads::ItemId::kCarrot, 5);
    inv.AddItem(blockheads::ItemId::kGoldCoin, 12);
    inv.AddItem(blockheads::ItemId::kRazor, 1);
    inv.AddItem(blockheads::ItemId::kTinBucket, 1);

    // Dodo mutation chain.
    const int d1 = eco.SpawnCreature(blockheads::CreatureType::kDodo, 10.5F, 31.0F,
                                     rules, blockheads::DodoVariant::kNormal);
    const int d2 = eco.SpawnCreature(blockheads::CreatureType::kDodo, 11.5F, 31.0F,
                                     rules, blockheads::DodoVariant::kNormal);
    Expect(eco.FeedCreature(d1, blockheads::ItemId::kApple, inv) &&
               eco.FeedCreature(d2, blockheads::ItemId::kApple, inv),
           "Taming Dodos with Apples succeeds");
    const int d_child = eco.BreedPair(d1, d2, rules);
    const auto* child_ptr = eco.GetCreature(d_child);
    Expect(child_ptr != nullptr &&
               child_ptr->dodo_variant == blockheads::DodoVariant::kDirt &&
               blockheads::DodoEggDrop(child_ptr->dodo_variant) ==
                   blockheads::ItemId::kDirt,
           "Breeding tamed Dodos mutates to next Egg Extractor resource tier");

    // 12-color Donkey -> Rainbow Donkey -> Unicorn with infinite jump / no fall damage.
    const int k1 = eco.SpawnCreature(blockheads::CreatureType::kDonkey, 15.5F, 31.0F,
                                     rules, blockheads::DodoVariant::kNormal, 11);
    const int k2 = eco.SpawnCreature(blockheads::CreatureType::kDonkey, 16.5F, 31.0F,
                                     rules, blockheads::DodoVariant::kNormal, 11);
    Expect(eco.FeedCreature(k1, blockheads::ItemId::kCarrot, inv) &&
               eco.FeedCreature(k2, blockheads::ItemId::kCarrot, inv),
           "Taming Rainbow Donkeys with Carrots succeeds");
    const int uni_id = eco.BreedPair(k1, k2, rules);
    const auto* uni = eco.GetCreature(uni_id);
    Expect(uni != nullptr && uni->type == blockheads::CreatureType::kUnicorn,
           "Breeding Rainbow Donkeys yields a Unicorn");

    // Yak shaving, Fish scooping, and 10 Gold Coin Cave Troll taming + combat drop.
    const int yak_id = eco.SpawnCreature(blockheads::CreatureType::kYak, 20.5F, 31.0F, rules);
    Expect(eco.ShaveYak(yak_id, inv) &&
               inv.CountItem(blockheads::ItemId::kMilk) >= 1,
           "Shaving Yak with Razor collects wool & milk");
    const int fish_id = eco.SpawnCreature(blockheads::CreatureType::kFish, 22.5F, 31.0F, rules);
    Expect(eco.ScoopAquaticCreature(fish_id, inv),
           "Scooping Fish with Tin Bucket succeeds");

    const int troll_id = eco.SpawnCreature(blockheads::CreatureType::kCaveTroll, 26.5F, 31.0F, rules);
    for (int i = 0; i < 10; ++i) {
        Expect(eco.FeedCreature(troll_id, blockheads::ItemId::kGoldCoin, inv),
               "Feeding Gold Coin to Cave Troll works");
    }
    const auto* troll = eco.GetCreature(troll_id);
    Expect(troll != nullptr && troll->tamed,
           "10 Gold Coins tames a Cave Troll");

    // Dropbear & Scorpion drop table on defeat.
    const int db_id = eco.SpawnCreature(blockheads::CreatureType::kDropbear, 30.5F, 31.0F, rules);
    Expect(eco.AttackCreature(db_id, 100.0F, inv) &&
               inv.CountItem(blockheads::ItemId::kFurBoots) >= 1,
           "Defeating Dropbear drops Leather/Fur");
    const int sc_id = eco.SpawnCreature(blockheads::CreatureType::kScorpion, 32.5F, 31.0F, rules);
    Expect(eco.AttackCreature(sc_id, 100.0F, inv) &&
               inv.CountItem(blockheads::ItemId::kPoison) >= 2,
           "Defeating Scorpion drops Poison");
}

void TestEconomyTradePortalAndGameModes() {
    // 100 Copper = 1 Gold, 100 Gold = 1 Platinum.
    int c = 0;
    int g = 0;
    int p = 0;
    blockheads::SplitCopperToCoins(blockheads::TotalCopperFromCoins(25, 4, 2), c, g, p);
    Expect(c == 25 && g == 4 && p == 2,
           "Coin denomination conversion matches 100C=1G and 100G=1P");

    blockheads::EconomyManager eco;
    const blockheads::GameRules normal = blockheads::GameRules::Normal();
    blockheads::Inventory inv;

    // 25% sell-to-buy ratio.
    const auto buy_stone = eco.BuyPriceCopper(blockheads::ItemId::kStone, normal);
    const auto sell_stone = eco.SellPriceCopper(blockheads::ItemId::kStone, normal);
    Expect(sell_stone == std::max<std::int64_t>(1, buy_stone / 4),
           "Trade Portal sell price obeys 25% ratio");

    // Discovery gating: Diamond undiscovered until found.
    Expect(!eco.IsDiscovered(blockheads::ItemId::kDiamond, normal),
           "Diamond is initially discovery-gated");
    Expect(!eco.BuyItem(blockheads::ItemId::kDiamond, 1, inv, normal),
           "Cannot buy undiscovered item");

    // Dynamic supply/demand: buying raises price.
    eco.AddCopper(500);
    const auto before_buy = eco.BuyPriceCopper(blockheads::ItemId::kStone, normal);
    Expect(eco.BuyItem(blockheads::ItemId::kStone, 4, inv, normal),
           "Buying discovered Stone succeeds");
    const auto after_buy = eco.BuyPriceCopper(blockheads::ItemId::kStone, normal);
    Expect(after_buy >= before_buy,
           "Buying raises market price dynamically");

    // Automated Job completion pays Copper reward.
    const auto wallet_before_job = eco.WalletCopper();
    inv.AddItem(blockheads::ItemId::kStone, 5);
    Expect(eco.CompleteJob(1, inv) && eco.WalletCopper() > wallet_before_job,
           "Completing Trade Job deducts required items and pays reward");

    // Custom Free Trade Mode disables natural TC spawning and unlocks all items free.
    const blockheads::GameRules free_mode = blockheads::GameRules::CustomFreeTrade();
    blockheads::WorldConfig free_cfg{};
    blockheads::ApplyRulesToWorldConfig(free_mode, free_cfg);
    Expect(!free_cfg.spawn_time_crystals &&
               eco.BuyPriceCopper(blockheads::ItemId::kDiamond, free_mode) == 0 &&
               eco.IsDiscovered(blockheads::ItemId::kDiamond, free_mode),
           "Free Trade custom mode unlocks free items and disables TC spawning");

    // Expert Mode gates meditation, portal chests, Trade Portal behind Lv.6, and 2x ore yield.
    const blockheads::GameRules expert = blockheads::GameRules::Expert();
    Expect(!expert.allow_meditation && !expert.allow_portal_chests &&
               expert.empty_handed_start && expert.ore_tool_yield_multiplier == 2 &&
               !eco.CanAccessTradePortal(5, expert) &&
               eco.CanAccessTradePortal(6, expert),
           "Expert Mode rules enforce Diamond Portal gate, empty start, 2x yield, and no meditation/Portal Chest");
}

void TestAudioAndPersistenceRoundTrip() {
    // Procedural WAV buffer & Gymnopedie piano scheduler.
    blockheads::AudioEngine audio;
    const auto sfx_wav =
        blockheads::AudioEngine::BuildWavBuffer(blockheads::SoundEvent::kCoinChime, 0, 0.7F);
    const auto piano_wav =
        blockheads::AudioEngine::BuildWavBuffer(blockheads::SoundEvent::kPianoPhrase, 0, 0.6F);
    Expect(sfx_wav.size() > 44 && sfx_wav[0] == 'R' && sfx_wav[1] == 'I' &&
               sfx_wav[8] == 'W' && piano_wav.size() > sfx_wav.size(),
           "AudioEngine builds valid RIFF/WAVE buffers for SFX and piano phrases");
    audio.Update(35.0F, false, false);
    Expect(audio.PianoPhrasesTriggered() >= 1 && !audio.ConsumeQueue().empty(),
           "AudioEngine triggers periodic piano music cleanly");

    // Full binary Persistence save & load round-trip.
    blockheads::WorldConfig cfg;
    cfg.width = 64;
    cfg.height = 64;
    cfg.sea_level = 30;
    cfg.generate_terrain = false;
    blockheads::World world_out;
    world_out.Initialize(cfg);
    for (int x = 0; x < 64; ++x) {
        world_out.SetForeground(x, 30, blockheads::BlockType::kDirt);
    }
    world_out.SetForeground(12, 31, blockheads::BlockType::kCompost);
    world_out.SetMidground(10, 31, blockheads::MidgroundType::kTradePortal);
    world_out.SetStationLevel(10, 31, 4);

    blockheads::WorldClock clock_out;
    clock_out.Advance(321.5F, 1.0F);
    blockheads::GameRules rules_out = blockheads::GameRules::Normal();
    blockheads::SpawnLocation portal_out{10, 31};
    blockheads::WorkerManager workers_out;
    workers_out.SpawnInitial(world_out, {10, 31}, portal_out, &rules_out);
    workers_out.At(0).Items().AddItem(blockheads::ItemId::kDiamond, 3);
    blockheads::StorageManager storage_out;
    storage_out.PortalChest().AddItem(blockheads::ItemId::kGoldIngot, 7);
    blockheads::PowerNetwork power_out;
    blockheads::EcosystemManager eco_out;
    eco_out.PlantTree(world_out, 12, 32, blockheads::TreeSpecies::kMango, {1.4F, 1.2F}, 1.0F);
    eco_out.SpawnCreature(blockheads::CreatureType::kUnicorn, 14.5F, 31.0F, rules_out);
    blockheads::EconomyManager econ_out;
    econ_out.SetWalletCopper(9876);
    econ_out.SetTradePortalLevel(4);

    std::stringstream stream(std::ios::in | std::ios::out | std::ios::binary);
    blockheads::GameSaveState save_state{world_out, clock_out, rules_out, portal_out,
                                         workers_out, storage_out, power_out,
                                         eco_out, econ_out};
    Expect(blockheads::SaveSnapshot(stream, save_state),
           "SaveSnapshot serializes world and entity state");

    blockheads::World world_in;
    blockheads::WorldClock clock_in;
    blockheads::GameRules rules_in;
    blockheads::SpawnLocation portal_in{};
    blockheads::WorkerManager workers_in;
    blockheads::StorageManager storage_in;
    blockheads::PowerNetwork power_in;
    blockheads::EcosystemManager eco_in;
    blockheads::EconomyManager econ_in;
    blockheads::GameSaveState load_state{world_in, clock_in, rules_in, portal_in,
                                         workers_in, storage_in, power_in,
                                         eco_in, econ_in};
    Expect(blockheads::LoadSnapshot(stream, load_state),
           "LoadSnapshot deserializes saved state cleanly");
    Expect(world_in.GetTile(12, 31).foreground == blockheads::BlockType::kCompost &&
               world_in.GetTile(10, 31).midground == blockheads::MidgroundType::kTradePortal &&
               world_in.GetStationLevel(10, 31) == 4 &&
               workers_in.At(0).Items().CountItem(blockheads::ItemId::kDiamond) == 3 &&
               storage_in.PortalChest().CountItem(blockheads::ItemId::kGoldIngot) == 7 &&
               eco_in.Trees().size() == 1 && eco_in.Creatures().size() == 1 &&
               econ_in.WalletCopper() == 9876 && econ_in.TradePortalLevel() == 4,
           "Persistence round-trip restores tiles, inventory, storage, ecosystem, and economy identically");
}

}  // namespace

int main() {
    TestFloraCompostFruitingAndTulipGenetics();
    TestFaunaDodoDonkeyUnicornYakAquaticAndCaveTroll();
    TestEconomyTradePortalAndGameModes();
    TestAudioAndPersistenceRoundTrip();
    std::cout << "All Blockheads Phase 7 ecosystem/economy/audio/persistence tests passed.\n";
    return 0;
}
