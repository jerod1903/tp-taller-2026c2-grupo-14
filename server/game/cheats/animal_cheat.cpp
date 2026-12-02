#include "server/game/cheats/animal_cheat.h"

#include <optional>
#include <string>
#include <utility>

#include "server/game/characters/player.h"
#include "server/game/commands/game_context.h"

AnimalCheat::AnimalCheat(AnimalKind kind, std::string name): kind(kind), name(std::move(name)) {}

void AnimalCheat::apply(Player& player, GameContext& context, const std::string& payload) const {
    std::optional<int> quantity = amount(payload, 1);
    if (!quantity) {
        tell(player, context, "Uso: $" + name + " [cantidad]");
        return;
    }
    int added = context.commerce().add_animals(kind, *quantity);
    if (added < *quantity) {
        tell(player, context, "Solo entraron " + std::to_string(added));
    }
}
