#ifndef DONATE_TO_BUNDLE_H
#define DONATE_TO_BUNDLE_H

#include "server/game/interactions/interaction.h"

// Entrega los objetos u oro requeridos en un puesto del centro comunitario.
class DonateToBundle: public Interaction {
public:
    const Outcome& try_with(Player& player, GameContext& context) const override;
    int energy_cost() const override;
};

#endif  // DONATE_TO_BUNDLE_H
