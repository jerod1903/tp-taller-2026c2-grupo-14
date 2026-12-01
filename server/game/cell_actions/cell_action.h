#ifndef CELL_ACTION_H
#define CELL_ACTION_H

#include <vector>

#include "server/game/world/position.h"

class Player;
class GameContext;

// Lo que hace el jugador sobre una celda, según lo que haya en ella. Sin estado.
class CellAction {
public:
    // false si en esa celda no hay con qué hacerla: se prueba la siguiente. Cobra su energía.
    virtual bool try_at(Player& player, GameContext& context, const Position& cell) const = 0;

    virtual ~CellAction() = default;
};

// Todas, en orden de prioridad: se hace la primera que aplique en la celda.
const std::vector<const CellAction*>& cell_actions();

#endif  // CELL_ACTION_H
