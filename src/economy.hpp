#ifndef BLOCKHEADS_SRC_ECONOMY_HPP_
#define BLOCKHEADS_SRC_ECONOMY_HPP_

#include "game_rules.hpp"
#include "inventory.hpp"

#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace blockheads {

inline constexpr std::int64_t kCopperPerGold = 100;
inline constexpr std::int64_t kGoldPerPlatinum = 100;
inline constexpr std::int64_t kCopperPerPlatinum = 10000;

constexpr std::int64_t TotalCopperFromCoins(int copper,
                                            int gold,
                                            int platinum) noexcept {
    return static_cast<std::int64_t>(copper) +
           static_cast<std::int64_t>(gold) * kCopperPerGold +
           static_cast<std::int64_t>(platinum) * kCopperPerPlatinum;
}

void SplitCopperToCoins(std::int64_t total_copper,
                        int& out_copper,
                        int& out_gold,
                        int& out_platinum) noexcept;

struct TradeJob {
    int id = 0;
    const char* title = "Supply";
    ItemId required_item = ItemId::kDirt;
    int required_count = 10;
    std::int64_t reward_copper = 50;
    bool completed = false;
};

class EconomyManager {
public:
    EconomyManager();

    void AddCopper(std::int64_t amount) noexcept;
    bool SpendCopper(std::int64_t amount) noexcept;
    std::int64_t WalletCopper() const noexcept;
    void SetWalletCopper(std::int64_t amount) noexcept;

    // Deposits any coin items inside worker inventory into wallet.
    int DepositInventoryCoins(Inventory& inv) noexcept;

    int TradePortalLevel() const noexcept;
    void SetTradePortalLevel(int level) noexcept;
    bool CanAccessTradePortal(int main_portal_level,
                              const GameRules& rules) const noexcept;
    bool UpgradeTradePortal(Inventory& inv) noexcept;

    void MarkDiscovered(ItemId id);
    void MarkDiscoveredFromInventory(const Inventory& inv);
    bool IsDiscovered(ItemId id, const GameRules& rules) const noexcept;

    std::int64_t BaseBuyPriceCopper(ItemId id) const noexcept;
    std::int64_t BuyPriceCopper(ItemId id,
                                const GameRules& rules) const noexcept;
    std::int64_t SellPriceCopper(ItemId id,
                                 const GameRules& rules) const noexcept;

    bool BuyItem(ItemId id,
                 int quantity,
                 Inventory& inv,
                 const GameRules& rules);
    bool SellItem(ItemId id,
                  int quantity,
                  Inventory& inv,
                  const GameRules& rules);

    const std::vector<ItemId>& CatalogItems() const noexcept;
    const std::vector<TradeJob>& Jobs() const noexcept;
    bool CompleteJob(int job_id, Inventory& inv);

    const std::unordered_set<std::uint16_t>& DiscoveredSet() const noexcept;
    const std::unordered_map<std::uint16_t, float>& MarketMultipliers() const noexcept;
    void RestoreState(std::int64_t wallet_copper,
                      int trade_portal_level,
                      std::unordered_set<std::uint16_t> discovered,
                      std::unordered_map<std::uint16_t, float> multipliers,
                      std::vector<TradeJob> jobs);

private:
    float GetMultiplier(ItemId id) const noexcept;
    void InitDefaults();

    std::int64_t wallet_copper_ = 120;
    int trade_portal_level_ = 1;
    std::unordered_set<std::uint16_t> discovered_;
    std::unordered_map<std::uint16_t, float> market_mult_;
    std::vector<TradeJob> jobs_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_ECONOMY_HPP_
