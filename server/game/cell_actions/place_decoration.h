#ifndef PLACE_DECORATION_H
#define PLACE_DECORATION_H

#include "server/game/cell_actions/cell_action.h"

class PlaceDecoration: public CellAction {
public:
    bool try_at(Player& player, GameContext& context, const Position& cell) const override;
};

#endif  // PLACE_DECORATION_H
