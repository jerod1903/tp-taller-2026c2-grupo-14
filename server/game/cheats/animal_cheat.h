#ifndef ANIMAL_CHEAT_H
#define ANIMAL_CHEAT_H

#include <string>

#include "server/game/characters/animals/animal_kind.h"
#include "server/game/cheats/cheat.h"

class AnimalCheat: public Cheat {
public:
    AnimalCheat(AnimalKind kind, std::string name);

    void apply(Player& player, GameContext& context, const std::string& payload) const override;

private:
    AnimalKind kind;
    std::string name;
};

#endif  // ANIMAL_CHEAT_H
