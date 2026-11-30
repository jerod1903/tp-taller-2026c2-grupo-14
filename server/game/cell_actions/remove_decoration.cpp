#include "server/game/cell_actions/remove_decoration.h"

#include <optional>
#include <string>

#include "server/game/characters/player.h"
#include "server/game/commands/game_context.h"
#include "server/game/tools/tool.h"

bool RemoveDecoration::try_at(Player& player, GameContext& context, const Position& cell) const {
    if (tool_for(player.selected_item()) != nullptr ||
        !context.decor().has_decoration_at(player, cell)) {
        return false;
    }
    std::optional<std::string> rejected = context.decor().remove(player, cell);
    if (rejected) {
        context.sessions().send_to(player.get_id(), ChatMessage{ChatKind::System, "", *rejected});
    } else {
        context.sessions().send_to(player.get_id(), player.get_inventory_state());
    }
    return true;
}
