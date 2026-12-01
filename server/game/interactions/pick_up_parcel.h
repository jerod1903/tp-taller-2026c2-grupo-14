#ifndef PICK_UP_PARCEL_H
#define PICK_UP_PARCEL_H

#include "server/game/interactions/interaction.h"

// Recoge los ítems del paquete de recompensas junto a la puerta de la cabaña. No cansa.
class PickUpParcel: public Interaction {
public:
    const Outcome& try_with(Player& player, GameContext& context) const override;
    int energy_cost() const override;
};

#endif  // PICK_UP_PARCEL_H
