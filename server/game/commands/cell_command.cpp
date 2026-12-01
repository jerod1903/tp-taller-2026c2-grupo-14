#include "server/game/commands/cell_command.h"

#include <algorithm>
#include <vector>

#include "server/game/cell_actions/cell_action.h"
#include "server/game/characters/player.h"
#include "server/game/commands/game_context.h"

CellCommand::CellCommand(uint32_t player_id, const CellRequest& request):
        GameCommand(player_id), cell{static_cast<int>(request.x), static_cast<int>(request.y)} {}

void CellCommand::execute(GameContext& context) {
    Player* player = context.characters().find_player(player_id);
    if (player == nullptr || player->is_unconscious()) {
        return;
    }
    const std::vector<const CellAction*>& all = cell_actions();
    // Corta en la primera acción que se hace cargo; el resultado no se usa
    static_cast<void>(std::any_of(all.begin(), all.end(), [&](const CellAction* action) {
        return action->try_at(*player, context, cell);
    }));
}
