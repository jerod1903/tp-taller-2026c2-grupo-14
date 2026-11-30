#include "server/game/cell_actions/place_decoration.h"

#include <optional>
#include <string>

#include "common/decoration.h"
#include "server/game/characters/player.h"
#include "server/game/commands/game_context.h"

bool PlaceDecoration::try_at(Player& player, GameContext& context, const Position& cell) const {
    if (!is_decoration(player.selected_item())) {
        return false;
    }
    std::optional<std::string> rejected = context.decor().place(player, cell);
    if (rejected) {
        context.sessions().send_to(player.get_id(), ChatMessage{ChatKind::System, "", *rejected});
    } else {
        context.sessions().send_to(player.get_id(), player.get_inventory_state());
    }
    return true;
}
