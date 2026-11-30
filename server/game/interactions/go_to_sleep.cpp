#include "server/game/interactions/go_to_sleep.h"

#include "server/game/commands/game_context.h"

const Outcome& GoToSleep::try_with(Player& player, GameContext& context) const {
    if (!context.day().go_to_sleep(player)) {
        return Outcome::not_here();
    }
    return Outcome::done();
}

int GoToSleep::energy_cost() const { return 0; }
