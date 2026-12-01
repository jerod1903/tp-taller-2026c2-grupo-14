#include "server/game/interactions/pick_up_parcel.h"

#include "server/game/commands/game_context.h"

const Outcome& PickUpParcel::try_with(Player& player, GameContext& context) const {
    return context.community().pick_up_parcel(player);
}

int PickUpParcel::energy_cost() const { return 0; }
