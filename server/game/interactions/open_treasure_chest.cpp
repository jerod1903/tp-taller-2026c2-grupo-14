#include "server/game/interactions/open_treasure_chest.h"

#include <optional>

#include "server/game/characters/player.h"
#include "server/game/world/dungeon/dungeon_level.h"

const Outcome& OpenTreasureChest::try_with(Player& player, GameContext&) const {
    auto* level = dynamic_cast<DungeonLevel*>(&player.get_location());
    if (level == nullptr) {
        return Outcome::not_here();
    }
    std::optional<int> gold = level->open_chest(player.facing_cell());
    if (!gold) {
        return Outcome::not_here();
    }
    player.add_gold(*gold);
    return Outcome::done();
}

int OpenTreasureChest::energy_cost() const { return 0; }
