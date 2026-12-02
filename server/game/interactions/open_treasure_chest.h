#ifndef OPEN_TREASURE_CHEST_H
#define OPEN_TREASURE_CHEST_H

#include "server/game/interactions/interaction.h"

class OpenTreasureChest: public Interaction {
public:
    const Outcome& try_with(Player& player, GameContext& context) const override;
    int energy_cost() const override;
};

#endif  // OPEN_TREASURE_CHEST_H
