#include "server/game/cheats/stat_cheat.h"

#include <string>
#include <utility>

#include "server/game/characters/player.h"

StatCheat::StatCheat(PlayerStat stat, std::string name): stat(stat), name(std::move(name)) {}

void StatCheat::apply(Player& player, GameContext& context, const std::string& payload) const {
    if (!payload.empty()) {
        tell(player, context, "Uso: $" + name);
        return;
    }
    if (stat == PlayerStat::Health) {
        player.set_health(player.get_max_health());
    } else {
        player.set_energy(player.get_max_energy());
    }
}
