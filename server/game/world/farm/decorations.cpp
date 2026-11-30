#include "server/game/world/farm/decorations.h"

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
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

std::vector<Position> footprint(const Position& anchor, ItemType item) {
    std::optional<DecorationSpec> spec = decoration_spec(item);
    std::vector<Position> cells;
    if (!spec) {
        return cells;
    }
    for (int dy = 0; dy < spec->height; ++dy) {
        for (int dx = 0; dx < spec->width; ++dx) {
            cells.push_back(Position{anchor.x + dx, anchor.y + dy});
        }
    }
    return cells;
}

bool Decorations::place(const Position& cell, ItemType item) {
    std::vector<Position> cells = footprint(cell, item);
    if (!is_decoration(item) ||
        std::any_of(cells.begin(), cells.end(),
                    [this](const Position& taken) { return contains(taken); })) {
        return false;
    }
    decorations.emplace(cell, make_decoration(item));
    return true;
}

std::optional<ItemType> Decorations::remove(const Position& cell) {
    std::optional<Position> anchor = anchor_at(cell);
    if (!anchor) {
        return std::nullopt;
    }
    auto it = decorations.find(*anchor);
    if (it == decorations.end() || !it->second->can_remove()) {
        return std::nullopt;
    }
    ItemType item = it->second->get_item();
    decorations.erase(it);
    return item;
}

void Decorations::clear() {
    decorations.clear();
}

bool Decorations::contains(const Position& cell) const { return anchor_at(cell).has_value(); }

std::optional<Position> Decorations::anchor_at(const Position& cell) const {
    for (const auto& [anchor, decoration]: decorations) {
        std::vector<Position> cells = footprint(anchor, decoration->get_item());
        if (std::find(cells.begin(), cells.end(), cell) != cells.end()) {
            return anchor;
        }
    }
    return std::nullopt;
}

Chest* Decorations::chest_at(const Position& cell) {
    std::optional<Position> anchor = anchor_at(cell);
    if (!anchor) {
        return nullptr;
    }
    auto it = decorations.find(*anchor);
    return it == decorations.end() ? nullptr : it->second->as_chest();
}

const std::map<Position, std::unique_ptr<Decoration>>& Decorations::get() const {
    return decorations;
}

std::map<Position, const Chest*> Decorations::get_chests() const {
    std::map<Position, const Chest*> chests;
    for (const auto& [cell, decoration] : decorations) {
        if (const Chest* chest = decoration->as_chest()) {
            chests.emplace(cell, chest);
        }
    }
    return chests;
}
