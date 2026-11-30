#include "economy.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace blockheads {

namespace {

const std::vector<ItemId> kTradeCatalog = {
    ItemId::kDirt,
    ItemId::kStone,
    ItemId::kWood,
    ItemId::kFlax,
    ItemId::kApple,
    ItemId::kCarrot,
    ItemId::kCharcoal,
    ItemId::kCopperOre,
    ItemId::kTinOre,
    ItemId::kIronOre,
    ItemId::kGoldOre,
    ItemId::kGoldIngot,
    ItemId::kSteelIngot,
    ItemId::kDiamond,
    ItemId::kRainbowCake,
};

}  // namespace

void SplitCopperToCoins(std::int64_t total_copper,
                        int& out_copper,
                        int& out_gold,
                        int& out_platinum) noexcept {
    const std::int64_t clamped = std::max<std::int64_t>(0, total_copper);
    out_platinum = static_cast<int>(clamped / kCopperPerPlatinum);
    const std::int64_t rem_p = clamped % kCopperPerPlatinum;
    out_gold = static_cast<int>(rem_p / kCopperPerGold);
    out_copper = static_cast<int>(rem_p % kCopperPerGold);
}

EconomyManager::EconomyManager() {
    InitDefaults();
}

void EconomyManager::InitDefaults() {
    discovered_.clear();
    market_mult_.clear();
    wallet_copper_ = 120;
    trade_portal_level_ = 1;

    // Early essentials are discovered by default so the Trade Portal is immediately useful.
    for (const ItemId id :
         {ItemId::kDirt, ItemId::kStone, ItemId::kWood, ItemId::kApple,
          ItemId::kCarrot, ItemId::kFlax, ItemId::kCharcoal,
          ItemId::kCopperOre}) {
        discovered_.insert(static_cast<std::uint16_t>(id));
    }

    jobs_ = {
        {1, "Stone Supply", ItemId::kStone, 5, 45, false},
        {2, "Charcoal Order", ItemId::kCharcoal, 4, 80, false},
        {3, "Copper Shipment", ItemId::kCopperIngot, 3, 150, false},
        {4, "Orchard Harvest", ItemId::kApple, 5, 60, false},
        {5, "Gold Reserve", ItemId::kGoldIngot, 2, 420, false},
    };
}

void EconomyManager::AddCopper(std::int64_t amount) noexcept {
    if (amount > 0) {
        wallet_copper_ += amount;
    }
}

bool EconomyManager::SpendCopper(std::int64_t amount) noexcept {
    if (amount < 0 || wallet_copper_ < amount) {
        return false;
    }
    wallet_copper_ -= amount;
    return true;
}

std::int64_t EconomyManager::WalletCopper() const noexcept {
    return wallet_copper_;
}

void EconomyManager::SetWalletCopper(std::int64_t amount) noexcept {
    wallet_copper_ = std::max<std::int64_t>(0, amount);
}

int EconomyManager::DepositInventoryCoins(Inventory& inv) noexcept {
    int converted = 0;
    const int c = inv.CountItem(ItemId::kCopperCoin);
    if (c > 0 && inv.RemoveItem(ItemId::kCopperCoin, c)) {
        AddCopper(c);
        converted += c;
    }
    const int g = inv.CountItem(ItemId::kGoldCoin);
    if (g > 0 && inv.RemoveItem(ItemId::kGoldCoin, g)) {
        AddCopper(static_cast<std::int64_t>(g) * kCopperPerGold);
        converted += g * 100;
    }
    const int p = inv.CountItem(ItemId::kPlatinumCoin);
    if (p > 0 && inv.RemoveItem(ItemId::kPlatinumCoin, p)) {
        AddCopper(static_cast<std::int64_t>(p) * kCopperPerPlatinum);
        converted += p * 10000;
    }
    return converted;
}

int EconomyManager::TradePortalLevel() const noexcept {
    return trade_portal_level_;
}

void EconomyManager::SetTradePortalLevel(int level) noexcept {
    trade_portal_level_ = std::clamp(level, 1, 6);
}

bool EconomyManager::CanAccessTradePortal(int main_portal_level,
                                          const GameRules& rules) const noexcept {
    if (rules.trade_portal_requires_diamond_portal && main_portal_level < 6) {
        return false;
    }
    return true;
}

bool EconomyManager::UpgradeTradePortal(Inventory& inv) noexcept {
    if (trade_portal_level_ >= 6) {
        return false;
    }
    const std::int64_t upgrade_cost =
        static_cast<std::int64_t>(trade_portal_level_) * 100;  // 1..5 Gold equivalent
    if (wallet_copper_ >= upgrade_cost) {
        wallet_copper_ -= upgrade_cost;
        ++trade_portal_level_;
        return true;
    }
    if (inv.RemoveItem(ItemId::kGoldIngot, trade_portal_level_)) {
        ++trade_portal_level_;
        return true;
    }
    return false;
}

void EconomyManager::MarkDiscovered(ItemId id) {
    if (id != ItemId::kNone && id < ItemId::kItemCount) {
        discovered_.insert(static_cast<std::uint16_t>(id));
    }
}

void EconomyManager::MarkDiscoveredFromInventory(const Inventory& inv) {
    for (int i = 0; i < kPrimarySlotCount; ++i) {
        const PrimarySlot& ps = inv.Slot(i);
        if (!ps.item.Empty()) {
            MarkDiscovered(ps.item.id);
        }
        if (ps.item.id == ItemId::kBasket) {
            for (const ItemStack& sub : ps.basket_slots) {
                if (!sub.Empty()) {
                    MarkDiscovered(sub.id);
                }
            }
        }
    }
}

bool EconomyManager::IsDiscovered(ItemId id,
                                  const GameRules& rules) const noexcept {
    if (rules.free_trade_portal) {
        return true;
    }
    return discovered_.contains(static_cast<std::uint16_t>(id));
}

float EconomyManager::GetMultiplier(ItemId id) const noexcept {
    const auto it = market_mult_.find(static_cast<std::uint16_t>(id));
    return (it == market_mult_.end()) ? 1.0F : it->second;
}

std::int64_t EconomyManager::BaseBuyPriceCopper(ItemId id) const noexcept {
    switch (id) {
        case ItemId::kDirt:
        case ItemId::kSand:
        case ItemId::kFlax:
            return 4;
        case ItemId::kStone:
        case ItemId::kWood:
        case ItemId::kApple:
        case ItemId::kCarrot:
            return 8;
        case ItemId::kCharcoal:
        case ItemId::kCopperOre:
        case ItemId::kTinOre:
            return 16;
        case ItemId::kIronOre:
        case ItemId::kCopperIngot:
            return 32;
        case ItemId::kGoldOre:
        case ItemId::kSteelIngot:
            return 90;
        case ItemId::kGoldIngot:
        case ItemId::kRainbowCake:
            return 240;
        case ItemId::kDiamond:
            return 1200;
        default:
            return 40;
    }
}

std::int64_t EconomyManager::BuyPriceCopper(ItemId id,
                                            const GameRules& rules) const noexcept {
    if (rules.free_trade_portal) {
        return 0;
    }
    const double base = static_cast<double>(BaseBuyPriceCopper(id));
    const double lv_discount =
        1.0 - static_cast<double>(trade_portal_level_ - 1) * 0.04;
    const double price =
        base * static_cast<double>(GetMultiplier(id)) * std::max(0.75, lv_discount);
    return std::max<std::int64_t>(1, static_cast<std::int64_t>(std::llround(price)));
}

std::int64_t EconomyManager::SellPriceCopper(ItemId id,
                                             const GameRules& rules) const noexcept {
    if (rules.free_trade_portal) {
        return 0;
    }
    return std::max<std::int64_t>(1, BuyPriceCopper(id, rules) / 4);
}

bool EconomyManager::BuyItem(ItemId id,
                             int quantity,
                             Inventory& inv,
                             const GameRules& rules) {
    if (quantity <= 0 || !IsDiscovered(id, rules)) {
        return false;
    }
    const std::int64_t unit = BuyPriceCopper(id, rules);
    const std::int64_t total = unit * static_cast<std::int64_t>(quantity);
    if (!rules.free_trade_portal && wallet_copper_ < total) {
        return false;
    }
    if (!inv.AddItem(id, quantity)) {
        return false;
    }
    if (!rules.free_trade_portal) {
        wallet_copper_ -= total;
        const float next_mult = std::clamp(
            GetMultiplier(id) * std::pow(1.06F, static_cast<float>(quantity)),
            0.35F,
            5.0F);
        market_mult_[static_cast<std::uint16_t>(id)] = next_mult;
    }
    return true;
}

bool EconomyManager::SellItem(ItemId id,
                              int quantity,
                              Inventory& inv,
                              const GameRules& rules) {
    if (quantity <= 0 || inv.CountItem(id) < quantity) {
        return false;
    }
    const std::int64_t unit_sell = SellPriceCopper(id, rules);
    if (!inv.RemoveItem(id, quantity)) {
        return false;
    }
    MarkDiscovered(id);
    if (!rules.free_trade_portal) {
        wallet_copper_ += unit_sell * static_cast<std::int64_t>(quantity);
        const float next_mult = std::clamp(
            GetMultiplier(id) * std::pow(0.95F, static_cast<float>(quantity)),
            0.35F,
            5.0F);
        market_mult_[static_cast<std::uint16_t>(id)] = next_mult;
    }
    return true;
}

const std::vector<ItemId>& EconomyManager::CatalogItems() const noexcept {
    return kTradeCatalog;
}

const std::vector<TradeJob>& EconomyManager::Jobs() const noexcept {
    return jobs_;
}

bool EconomyManager::CompleteJob(int job_id, Inventory& inv) {
    for (TradeJob& job : jobs_) {
        if (job.id == job_id && !job.completed) {
            if (!inv.RemoveItem(job.required_item, job.required_count)) {
                return false;
            }
            job.completed = true;
            wallet_copper_ += job.reward_copper;
            return true;
        }
    }
    return false;
}

const std::unordered_set<std::uint16_t>& EconomyManager::DiscoveredSet() const noexcept {
    return discovered_;
}

const std::unordered_map<std::uint16_t, float>&
EconomyManager::MarketMultipliers() const noexcept {
    return market_mult_;
}

void EconomyManager::RestoreState(
    std::int64_t wallet_copper,
    int trade_portal_level,
    std::unordered_set<std::uint16_t> discovered,
    std::unordered_map<std::uint16_t, float> multipliers,
    std::vector<TradeJob> jobs) {
    wallet_copper_ = std::max<std::int64_t>(0, wallet_copper);
    trade_portal_level_ = std::clamp(trade_portal_level, 1, 6);
    discovered_ = std::move(discovered);
    market_mult_ = std::move(multipliers);
    if (!jobs.empty()) {
        jobs_ = std::move(jobs);
    }
}

}  // namespace blockheads
