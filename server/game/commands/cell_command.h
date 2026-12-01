#ifndef CELL_COMMAND_H
#define CELL_COMMAND_H

#include <cstdint>

#include "common/game_dto.h"
#include "server/game/commands/game_command.h"
#include "server/game/world/position.h"

// El jugador actúa sobre una celda: hace la primera CellAction que aplique ahí.
class CellCommand: public GameCommand {
public:
    CellCommand(uint32_t player_id, const CellRequest& request);
    void execute(GameContext& context) override;

private:
    const Position cell;
};

#endif  // CELL_COMMAND_H
