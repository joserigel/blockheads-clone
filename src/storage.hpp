#ifndef BLOCKHEADS_SRC_STORAGE_HPP_
#define BLOCKHEADS_SRC_STORAGE_HPP_

#include "inventory.hpp"
#include "world.hpp"

#include <array>
#include <cstdint>
#include <unordered_map>

namespace blockheads {

inline constexpr int kContainerSlotCount = 16;
inline constexpr int kOwnershipRadius = 15;  // 31x31 box around Ownership Sign.

class ContainerInventory {
public:
    const ItemStack& Slot(int index) const noexcept;
    bool SetSlot(int index, ItemId id, int count);
    bool AddItem(ItemId id, int count);
    bool RemoveItem(ItemId id, int count);
    int CountItem(ItemId id) const noexcept;
    bool IsEmpty() const noexcept;

private:
    std::array<ItemStack, kContainerSlotCount> slots_{};
};

class StorageManager {
public:
    ContainerInventory* OpenContainer(const World& world,
                                      int x,
                                      int y,
                                      int actor_id = 0);
    const ContainerInventory* PeekContainer(const World& world,
                                            int x,
                                            int y) const noexcept;
    ContainerInventory& PortalChest() noexcept;
    const ContainerInventory& PortalChest() const noexcept;

    void SetSafeOwner(const World& world, int x, int y, int owner_id);
    int GetSafeOwner(const World& world, int x, int y) const noexcept;
    bool StashSafeOnPickup(const World& world, int x, int y, int actor_id);
    bool RestoreSafeOnPlace(const World& world, int x, int y, int actor_id);
    bool HasStashedSafe(int actor_id) const noexcept;

    void SetSignOwner(const World& world, int x, int y, int owner_id);
    void RemoveSign(const World& world, int x, int y);
    int GetClaimOwnerAt(const World& world, int x, int y) const noexcept;

    void SetPortalChestAllowed(bool allowed) noexcept;
    bool PortalChestAllowed() const noexcept;

    const std::unordered_map<std::uint64_t, ContainerInventory>& Containers() const noexcept;
    const std::unordered_map<std::uint64_t, int>& SafeOwners() const noexcept;
    const std::unordered_map<int, ContainerInventory>& StashedSafes() const noexcept;
    const std::unordered_map<std::uint64_t, int>& OwnershipSigns() const noexcept;
    void RestoreState(std::unordered_map<std::uint64_t, ContainerInventory> containers,
                      ContainerInventory portal_chest,
                      std::unordered_map<std::uint64_t, int> safe_owners,
                      std::unordered_map<int, ContainerInventory> stashed_safes,
                      std::unordered_map<std::uint64_t, int> ownership_signs);

private:
    static std::uint64_t PackCoord(int wrapped_x, int y) noexcept;

    bool portal_chest_allowed_ = true;
    std::unordered_map<std::uint64_t, ContainerInventory> containers_;
    ContainerInventory portal_chest_;
    std::unordered_map<std::uint64_t, int> safe_owners_;
    std::unordered_map<int, ContainerInventory> stashed_safes_;
    std::unordered_map<std::uint64_t, int> ownership_signs_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_STORAGE_HPP_
