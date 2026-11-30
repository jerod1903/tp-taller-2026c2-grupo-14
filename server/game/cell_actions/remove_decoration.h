#ifndef REMOVE_DECORATION_H
#define REMOVE_DECORATION_H

#include "server/game/cell_actions/cell_action.h"

class RemoveDecoration: public CellAction {
public:
    bool try_at(Player& player, GameContext& context, const Position& cell) const override;
};

#endif  // REMOVE_DECORATION_H
