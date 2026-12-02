#ifndef STAT_CHEAT_H
#define STAT_CHEAT_H

#include <string>

#include "server/game/cheats/cheat.h"

enum class PlayerStat { Health, Energy };

class StatCheat: public Cheat {
public:
    StatCheat(PlayerStat stat, std::string name);

    void apply(Player& player, GameContext& context, const std::string& payload) const override;

private:
    PlayerStat stat;
    std::string name;
};

#endif  // STAT_CHEAT_H
