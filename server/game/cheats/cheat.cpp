#include "server/game/cheats/cheat.h"

#include <charconv>
#include <map>
#include <string>

#include "common/game_dto.h"
#include "server/game/characters/player.h"
#include "server/game/cheats/add_gold_cheat.h"
#include "server/game/cheats/animal_cheat.h"
#include "server/game/cheats/bundle_cheat.h"
#include "server/game/cheats/finish_cheat.h"
#include "server/game/cheats/lose_gold_cheat.h"
#include "server/game/cheats/seeds_cheat.h"
#include "server/game/cheats/sleep_cheat.h"
#include "server/game/cheats/stat_cheat.h"
#include "server/game/commands/game_context.h"

std::optional<int> Cheat::amount(const std::string& payload, int fallback) {
    if (payload.empty()) {
        return fallback;
    }
    int value = 0;
    const char* end = payload.data() + payload.size();
    auto [parsed_until, error] = std::from_chars(payload.data(), end, value);
    if (error != std::errc() || parsed_until != end || value <= 0) {
        return std::nullopt;
    }
    return value;
}

void Cheat::tell(const Player& player, GameContext& context, const std::string& text) {
    context.sessions().send_to(player.get_id(), ChatMessage{ChatKind::System, "", text});
}

const Cheat* cheat_for(const std::string& name) {
    static const SeedsCheat seeds;
    static const AddGoldCheat add_gold;
    static const LoseGoldCheat lose_gold;
    static const SleepCheat sleep;
    static const FinishCheat finish;
    static const BundleCheat bundle;
    static const AnimalCheat cow(AnimalKind::Cow, "cow");
    static const AnimalCheat chicken(AnimalKind::Chicken, "chicken");
    static const StatCheat health(PlayerStat::Health, "max_health");
    static const StatCheat energy(PlayerStat::Energy, "max_energy");
    static const std::map<std::string, const Cheat*> cheats = {
            {"seeds", &seeds},       {"add_gold", &add_gold}, {"lose_gold", &lose_gold},
            {"sleep", &sleep},       {"finish", &finish},     {"bundle", &bundle},
            {"cow", &cow},           {"chicken", &chicken},   {"max_health", &health},
            {"max_energy", &energy},
    };
    auto it = cheats.find(name);
    return it != cheats.end() ? it->second : nullptr;
}
