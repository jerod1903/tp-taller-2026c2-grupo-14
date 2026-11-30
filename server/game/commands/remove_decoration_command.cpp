#include "server/game/commands/remove_decoration_command.h"

#include <optional>
#include <string>

#include "server/game/characters/player.h"
#include "server/game/commands/game_context.h"

RemoveDecorationCommand::RemoveDecorationCommand(uint32_t player_id, const ClickRequest& request):
        GameCommand(player_id), cell{static_cast<int>(request.x), static_cast<int>(request.y)} {}

void RemoveDecorationCommand::execute(GameContext& context) {
    Player* player = context.characters().find_player(player_id);
    if (player == nullptr || player->is_unconscious()) {
        return;
    }
    std::optional<std::string> rejected = context.decor().remove(*player, cell);
    if (rejected) {
        context.sessions().send_to(player_id, ChatMessage{ChatKind::System, "", *rejected});
    } else {
        context.sessions().send_to(player_id, player->get_inventory_state());
    }
}
