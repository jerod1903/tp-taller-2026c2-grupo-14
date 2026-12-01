#include "server/game/interactions/donate_to_bundle.h"

#include "server/config/server_config.h"
#include "server/game/commands/game_context.h"

const Outcome& DonateToBundle::try_with(Player& player, GameContext& context) const {
    return context.community().donate(player);
}

int DonateToBundle::energy_cost() const { return server_config().energy.talk; }
