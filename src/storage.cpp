#include "storage.hpp"

#include "pathfinder.hpp"

#include <algorithm>
#include <cmath>

namespace blockheads {

namespace {

const ItemStack kEmptyContainerStack{};

}  // namespace

const ItemStack& ContainerInventory::Slot(int index) const noexcept {
    if (index < 0 || index >= kContainerSlotCount) {
        return kEmptyContainerStack;
    }
    return slots_[static_cast<std::size_t>(index)];
}

bool ContainerInventory::SetSlot(int index, ItemId id, int count) {
    if (index < 0 || index >= kContainerSlotCount) {
        return false;
    }
    if (id == ItemId::kNone || count <= 0) {
        slots_[static_cast<std::size_t>(index)] = ItemStack{};
        return true;
    }
    slots_[static_cast<std::size_t>(index)] =
        ItemStack{id, std::min(count, GetItemInfo(id).max_stack)};
    return true;
}

bool ContainerInventory::AddItem(ItemId id, int count) {
    if (id == ItemId::kNone || count <= 0) {
        return false;
    }
    const int max_stack = GetItemInfo(id).max_stack;
    int remaining = count;
    for (ItemStack& s : slots_) {
        if (remaining <= 0) {
            break;
        }
        if (s.id == id && s.count < max_stack) {
            const int add = std::min(max_stack - s.count, remaining);
            s.count += add;
            remaining -= add;
        }
    }
    for (ItemStack& s : slots_) {
        if (remaining <= 0) {
            break;
        }
        if (s.Empty()) {
            const int add = std::min(max_stack, remaining);
            s = ItemStack{id, add};
            remaining -= add;
        }
    }
    return remaining < count;
}

bool ContainerInventory::RemoveItem(ItemId id, int count) {
    if (id == ItemId::kNone || count <= 0 || CountItem(id) < count) {
        return false;
    }
    int remaining = count;
    for (ItemStack& s : slots_) {
        if (remaining <= 0) {
            break;
        }
        if (s.id == id) {
            const int take = std::min(s.count, remaining);
            s.count -= take;
            remaining -= take;
            if (s.count <= 0) {
                s = ItemStack{};
            }
        }
    }
    return true;
}

int ContainerInventory::CountItem(ItemId id) const noexcept {
    int total = 0;
    for (const ItemStack& s : slots_) {
        if (s.id == id) {
            total += s.count;
        }
    }
    return total;
}

bool ContainerInventory::IsEmpty() const noexcept {
    for (const ItemStack& s : slots_) {
        if (!s.Empty()) {
            return false;
        }
    }
    return true;
}

std::uint64_t StorageManager::PackCoord(int wrapped_x, int y) noexcept {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(wrapped_x)) << 32) |
           static_cast<std::uint64_t>(static_cast<std::uint32_t>(y));
}

ContainerInventory* StorageManager::OpenContainer(const World& world,
                                                  int x,
                                                  int y,
                                                  int actor_id) {
    if (!world.IsValidY(y)) {
        return nullptr;
    }
    const int wx = world.WrapX(x);
    const MidgroundType mid = world.GetTile(wx, y).midground;
    if (!IsStorageContainer(mid)) {
        return nullptr;
    }
    if (mid == MidgroundType::kPortalChest) {
        return portal_chest_allowed_ ? &portal_chest_ : nullptr;
    }
    const std::uint64_t key = PackCoord(wx, y);
    if (mid == MidgroundType::kSafe) {
        const auto owner_it = safe_owners_.find(key);
        if (owner_it != safe_owners_.end() && owner_it->second != 0 &&
            actor_id != 0 && owner_it->second != actor_id) {
            return nullptr;
        }
    }
    return &containers_[key];
}

const ContainerInventory* StorageManager::PeekContainer(const World& world,
                                                        int x,
                                                        int y) const noexcept {
    if (!world.IsValidY(y)) {
        return nullptr;
    }
    const int wx = world.WrapX(x);
    const MidgroundType mid = world.GetTile(wx, y).midground;
    if (!IsStorageContainer(mid)) {
        return nullptr;
    }
    if (mid == MidgroundType::kPortalChest) {
        return portal_chest_allowed_ ? &portal_chest_ : nullptr;
    }
    const auto it = containers_.find(PackCoord(wx, y));
    return (it == containers_.end()) ? nullptr : &it->second;
}

ContainerInventory& StorageManager::PortalChest() noexcept {
    return portal_chest_;
}

const ContainerInventory& StorageManager::PortalChest() const noexcept {
    return portal_chest_;
}

void StorageManager::SetSafeOwner(const World& world,
                                  int x,
                                  int y,
                                  int owner_id) {
    if (world.IsValidY(y)) {
        safe_owners_[PackCoord(world.WrapX(x), y)] = owner_id;
    }
}

int StorageManager::GetSafeOwner(const World& world,
                                 int x,
                                 int y) const noexcept {
    if (!world.IsValidY(y)) {
        return 0;
    }
    const auto it = safe_owners_.find(PackCoord(world.WrapX(x), y));
    return (it == safe_owners_.end()) ? 0 : it->second;
}

bool StorageManager::StashSafeOnPickup(const World& world,
                                         int x,
                                         int y,
                                         int actor_id) {
    if (!world.IsValidY(y)) {
        return false;
    }
    const int wx = world.WrapX(x);
    const std::uint64_t key = PackCoord(wx, y);
    const auto owner_it = safe_owners_.find(key);
    if (owner_it != safe_owners_.end() && owner_it->second != 0 &&
        actor_id != 0 && owner_it->second != actor_id) {
        return false;
    }
    const auto it = containers_.find(key);
    if (it != containers_.end() && !it->second.IsEmpty()) {
        stashed_safes_[actor_id] = it->second;
    }
    containers_.erase(key);
    safe_owners_.erase(key);
    return true;
}

bool StorageManager::RestoreSafeOnPlace(const World& world,
                                          int x,
                                          int y,
                                          int actor_id) {
    if (!world.IsValidY(y)) {
        return false;
    }
    const int wx = world.WrapX(x);
    const std::uint64_t key = PackCoord(wx, y);
    if (actor_id != 0) {
        safe_owners_[key] = actor_id;
    }
    const auto stash_it = stashed_safes_.find(actor_id);
    if (stash_it != stashed_safes_.end()) {
        containers_[key] = stash_it->second;
        stashed_safes_.erase(stash_it);
        return true;
    }
    return false;
}

bool StorageManager::HasStashedSafe(int actor_id) const noexcept {
    return stashed_safes_.contains(actor_id);
}

void StorageManager::SetSignOwner(const World& world,
                                  int x,
                                  int y,
                                  int owner_id) {
    if (world.IsValidY(y)) {
        ownership_signs_[PackCoord(world.WrapX(x), y)] = owner_id;
    }
}

void StorageManager::RemoveSign(const World& world, int x, int y) {
    if (world.IsValidY(y)) {
        ownership_signs_.erase(PackCoord(world.WrapX(x), y));
    }
}

int StorageManager::GetClaimOwnerAt(const World& world,
                                    int x,
                                    int y) const noexcept {
    if (!world.IsValidY(y) || world.Width() <= 0) {
        return 0;
    }
    const int wx = world.WrapX(x);
    for (const auto& [key, owner] : ownership_signs_) {
        if (owner == 0) {
            continue;
        }
        const int sx = static_cast<int>(static_cast<std::uint32_t>(key >> 32));
        const int sy = static_cast<int>(static_cast<std::uint32_t>(key & 0xFFFFFFFFULL));
        if (world.GetTile(sx, sy).midground != MidgroundType::kOwnershipSign) {
            continue;
        }
        const int dx = std::abs(WrappedDeltaX(sx, wx, world.Width()));
        const int dy = std::abs(y - sy);
        if (dx <= kOwnershipRadius && dy <= kOwnershipRadius) {
            return owner;
        }
    }
    return 0;
}

void StorageManager::SetPortalChestAllowed(bool allowed) noexcept {
    portal_chest_allowed_ = allowed;
}

bool StorageManager::PortalChestAllowed() const noexcept {
    return portal_chest_allowed_;
}

const std::unordered_map<std::uint64_t, ContainerInventory>&
StorageManager::Containers() const noexcept {
    return containers_;
}

const std::unordered_map<std::uint64_t, int>& StorageManager::SafeOwners() const noexcept {
    return safe_owners_;
}

const std::unordered_map<int, ContainerInventory>& StorageManager::StashedSafes() const noexcept {
    return stashed_safes_;
}

const std::unordered_map<std::uint64_t, int>& StorageManager::OwnershipSigns() const noexcept {
    return ownership_signs_;
}

void StorageManager::RestoreState(
    std::unordered_map<std::uint64_t, ContainerInventory> containers,
    ContainerInventory portal_chest,
    std::unordered_map<std::uint64_t, int> safe_owners,
    std::unordered_map<int, ContainerInventory> stashed_safes,
    std::unordered_map<std::uint64_t, int> ownership_signs) {
    containers_ = std::move(containers);
    portal_chest_ = std::move(portal_chest);
    safe_owners_ = std::move(safe_owners);
    stashed_safes_ = std::move(stashed_safes);
    ownership_signs_ = std::move(ownership_signs);
}

}  // namespace blockheads
