#ifndef REMOVE_DECORATION_COMMAND_H
#define REMOVE_DECORATION_COMMAND_H

#include <cstdint>

#include "common/game_dto.h"
#include "server/game/commands/game_command.h"
#include "server/game/world/position.h"

class RemoveDecorationCommand: public GameCommand {
public:
    RemoveDecorationCommand(uint32_t player_id, const ClickRequest& request);
    void execute(GameContext& context) override;

private:
    const Position cell;
};

#endif  // REMOVE_DECORATION_COMMAND_H
