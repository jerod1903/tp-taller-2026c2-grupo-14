#ifndef DECORATION_ACCESS_H
#define DECORATION_ACCESS_H

#include <optional>
#include <string>

#include "server/game/commands/player_decoration.h"
#include "server/game/storage/chest_access.h"
#include "server/game/world/world.h"

class DecorationAccess: public PlayerDecoration {
public:
    DecorationAccess(World& world, const ChestAccess& chests);

    std::optional<std::string> place(Player& player, const Position& cell) override;
    std::optional<std::string> remove(Player& player, const Position& cell) override;
    bool has_decoration_at(const Player& player, const Position& cell) override;

private:
    World& world;
    const ChestAccess& chests;
};

#endif  // DECORATION_ACCESS_H
