#include "server/game/decoration/decoration_rules.h"

#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "common/decoration.h"
#include "server/consts.h"
#include "server/game/world/tile.h"

namespace {

const Chest* chest_at(const DecorationRequest& request) {
    std::map<Position, const Chest*> chests = request.area.get_chests();
    auto found = chests.find(request.cell);
    return found == chests.end() ? nullptr : found->second;
}

class SelectedIsDecoration: public DecorationRule {
public:
    std::optional<std::string> reject(const DecorationRequest& request) const override {
        if (!is_decoration(request.player.selected_item())) {
            return ServerConstants::DECORATION_NOT_SELECTED;
        }
        return std::nullopt;
    }
};

class NextToPlayer: public DecorationRule {
public:
    std::optional<std::string> reject(const DecorationRequest& request) const override {
        if (!are_adjacent(request.player.get_position(), request.cell)) {
            return ServerConstants::DECORATION_TOO_FAR;
        }
        return std::nullopt;
    }
};

bool is_free_for_decoration(const DecorationRequest& request, const Position& cell) {
    const Location& location = request.location;
    bool sleepable = location.get_grid().in_bounds(cell) &&
                     location.get_grid().at(cell).get_type() == TileType::Sleepable;
    return location.is_free(cell) && !sleepable && !location.get_ground_items().contains(cell) &&
           !request.area.has_plot(cell);
}

class FreeCell: public DecorationRule {
public:
    std::optional<std::string> reject(const DecorationRequest& request) const override {
        std::vector<Position> cells = footprint(request.cell, request.player.selected_item());
        if (!std::all_of(cells.begin(), cells.end(), [&request](const Position& cell) {
                return is_free_for_decoration(request, cell);
            })) {
            return ServerConstants::DECORATION_CELL_TAKEN;
        }
        return std::nullopt;
    }
};

class HasDecoration: public DecorationRule {
public:
    std::optional<std::string> reject(const DecorationRequest& request) const override {
        if (!request.area.has_decoration(request.cell)) {
            return ServerConstants::DECORATION_NOTHING_HERE;
        }
        return std::nullopt;
    }
};

class ChestNotInUse: public DecorationRule {
public:
    std::optional<std::string> reject(const DecorationRequest& request) const override {
        if (chest_at(request) != nullptr && request.chests.is_open(request.location, request.cell)) {
            return ServerConstants::DECORATION_CHEST_IN_USE;
        }
        return std::nullopt;
    }
};

class ChestEmpty: public DecorationRule {
public:
    std::optional<std::string> reject(const DecorationRequest& request) const override {
        const Chest* chest = chest_at(request);
        if (chest != nullptr && !chest->is_empty()) {
            return ServerConstants::DECORATION_CHEST_NOT_EMPTY;
        }
        return std::nullopt;
    }
};

class RoomInInventory: public DecorationRule {
public:
    std::optional<std::string> reject(const DecorationRequest& request) const override {
        const Decorations& decorations = request.area.get_decorations();
        ItemType item = decorations.get().at(*decorations.anchor_at(request.cell))->get_item();
        if (request.player.room_for(item) == 0) {
            return ServerConstants::DECORATION_NO_ROOM;
        }
        return std::nullopt;
    }
};

const SelectedIsDecoration selected_is_decoration;
const NextToPlayer next_to_player;
const FreeCell free_cell;
const HasDecoration has_decoration;
const ChestNotInUse chest_not_in_use;
const ChestEmpty chest_empty;
const RoomInInventory room_in_inventory;

}  // namespace

const std::vector<const DecorationRule*>& placement_rules() {
    static const std::vector<const DecorationRule*> all = {&selected_is_decoration,
                                                           &next_to_player, &free_cell};
    return all;
}

const std::vector<const DecorationRule*>& removal_rules() {
    static const std::vector<const DecorationRule*> all = {
            &next_to_player, &has_decoration, &chest_not_in_use, &chest_empty, &room_in_inventory};
    return all;
}

std::optional<std::string> first_rejection(const std::vector<const DecorationRule*>& rules,
                                           const DecorationRequest& request) {
    std::optional<std::string> reason;
    static_cast<void>(std::any_of(rules.begin(), rules.end(), [&](const DecorationRule* rule) {
        reason = rule->reject(request);
        return reason.has_value();
    }));
    return reason;
}
