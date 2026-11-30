#ifndef GO_TO_SLEEP_H
#define GO_TO_SLEEP_H

#include "server/game/interactions/interaction.h"

// Jugando solo y sobre su cama, se duerme y termina el día ya (ver PlayerDay::go_to_sleep). No
// cansa.
class GoToSleep: public Interaction {
public:
    const Outcome& try_with(Player& player, GameContext& context) const override;
    int energy_cost() const override;
};

#endif  // GO_TO_SLEEP_H
