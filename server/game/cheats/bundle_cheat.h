#ifndef BUNDLE_CHEAT_H
#define BUNDLE_CHEAT_H

#include <string>

#include "server/game/cheats/cheat.h"

// "$bundle <set|all>": completa ese set del centro comunitario (o todos) pasando por la lógica
// real.
class BundleCheat: public Cheat {
public:
    void apply(Player& player, GameContext& context, const std::string& payload) const override;
};

#endif  // BUNDLE_CHEAT_H
