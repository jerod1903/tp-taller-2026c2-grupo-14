#ifndef PLACE_DECORATION_COMMAND_H
#define PLACE_DECORATION_COMMAND_H

#include <cstdint>

#include "common/game_dto.h"
#include "server/game/commands/game_command.h"
#include "server/game/world/position.h"

class PlaceDecorationCommand: public GameCommand {
public:
    PlaceDecorationCommand(uint32_t player_id, const ClickRequest& request);
    void execute(GameContext& context) override;

private:
    const Position cell;
};

#endif  // PLACE_DECORATION_COMMAND_H
