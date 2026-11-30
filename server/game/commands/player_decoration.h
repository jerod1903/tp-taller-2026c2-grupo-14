#ifndef PLAYER_DECORATION_H
#define PLAYER_DECORATION_H

#include <optional>
#include <string>

#include "server/game/characters/player.h"
#include "server/game/world/position.h"

class PlayerDecoration {
public:
    virtual std::optional<std::string> place(Player& player, const Position& cell) = 0;
    virtual std::optional<std::string> remove(Player& player, const Position& cell) = 0;
    virtual bool has_decoration_at(const Player& player, const Position& cell) = 0;

    virtual ~PlayerDecoration() = default;
};

#endif  // PLAYER_DECORATION_H
