#include "server/game/decoration/decoration_access.h"

#include <optional>
#include <string>

#include "server/consts.h"
#include "server/game/decoration/decoration_rules.h"

DecorationAccess::DecorationAccess(World& world, const ChestAccess& chests):
        world(world), chests(chests) {}

std::optional<std::string> DecorationAccess::place(Player& player, const Position& cell) {
    const Location& location = world.location_of(player.get_id());
    DecoratedArea* area = world.decorated_area_of(location);
    if (area == nullptr) {
        return ServerConstants::DECORATION_WRONG_AREA;
    }
    DecorationRequest request{player, location, *area, chests, cell};
    if (std::optional<std::string> reason = first_rejection(placement_rules(), request)) {
        return reason;
    }
    area->place_decoration(cell, player.selected_item());
    player.remove_selected(1);
    return std::nullopt;
}

std::optional<std::string> DecorationAccess::remove(Player& player, const Position& cell) {
    const Location& location = world.location_of(player.get_id());
    DecoratedArea* area = world.decorated_area_of(location);
    if (area == nullptr) {
        return ServerConstants::DECORATION_WRONG_AREA;
    }
    DecorationRequest request{player, location, *area, chests, cell};
    if (std::optional<std::string> reason = first_rejection(removal_rules(), request)) {
        return reason;
    }
    if (std::optional<ItemType> item = area->remove_decoration(cell)) {
        player.receive(*item, 1);
    }
    return std::nullopt;
}

bool DecorationAccess::has_decoration_at(const Player& player, const Position& cell) {
    const DecoratedArea* area = world.decorated_area_of(world.location_of(player.get_id()));
    return area != nullptr && area->has_decoration(cell);
}
