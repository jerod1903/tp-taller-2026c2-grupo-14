#include "server/game/world/farm/decorations.h"

#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "common/decoration.h"

namespace {
std::unique_ptr<Decoration> make_decoration(ItemType item) {
    if (item == ItemType::Chest) {
        return std::make_unique<Chest>();
    }
    return std::make_unique<Decoration>(item);
}
}  // namespace

bool Decorations::place(const Position& cell, ItemType item) {
    if (!is_decoration(item) || decorations.contains(cell)) {
        return false;
    }
    decorations.emplace(cell, make_decoration(item));
    changed = true;
    return true;
}

std::optional<ItemType> Decorations::remove(const Position& cell) {
    auto it = decorations.find(cell);
    if (it == decorations.end() || !it->second->can_remove()) {
        return std::nullopt;
    }
    ItemType item = it->second->get_item();
    decorations.erase(it);
    changed = true;
    return item;
}

bool Decorations::contains(const Position& cell) const { return decorations.contains(cell); }

Chest* Decorations::chest_at(const Position& cell) {
    auto it = decorations.find(cell);
    return it == decorations.end() ? nullptr : it->second->as_chest();
}

const std::map<Position, std::unique_ptr<Decoration>>& Decorations::get() const {
    return decorations;
}

std::vector<PlacedDecoration> Decorations::state() const {
    std::vector<PlacedDecoration> placed;
    for (const auto& [cell, decoration]: decorations) {
        placed.push_back(PlacedDecoration{static_cast<uint16_t>(cell.x),
                                          static_cast<uint16_t>(cell.y), decoration->get_item()});
    }
    return placed;
}

bool Decorations::take_changes() { return std::exchange(changed, false); }
