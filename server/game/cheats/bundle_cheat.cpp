#include "server/game/cheats/bundle_cheat.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <optional>
#include <string>

#include "server/game/commands/game_context.h"
#include "server/game/commands/player_community.h"

namespace {

std::string to_lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return text;
}

std::optional<BundleId> parse_bundle(const std::string& name) {
    static const std::map<std::string, BundleId> sets = {
            {"crops", BundleId::Crops},     {"cultivos", BundleId::Crops},
            {"metals", BundleId::Metals},   {"metales", BundleId::Metals},
            {"animals", BundleId::Animals}, {"animales", BundleId::Animals},
            {"money", BundleId::Money},     {"dinero", BundleId::Money},
            {"combat", BundleId::Combat},   {"combate", BundleId::Combat},
            {"pelea", BundleId::Combat},
    };
    auto it = sets.find(name);
    if (it == sets.end()) {
        return std::nullopt;
    }
    return it->second;
}

}  // namespace

void BundleCheat::apply(Player& player, GameContext& context, const std::string& payload) const {
    const std::string key = to_lower(payload);
    if (key == "all") {
        bool completed_any = false;
        for (BundleId id: ALL_BUNDLES) {
            if (context.community().complete_bundle(player, id)) {
                completed_any = true;
            }
        }
        if (!completed_any) {
            tell(player, context, "Todos los sets ya están completados");
        }
        return;
    }

    std::optional<BundleId> bundle = parse_bundle(key);
    if (!bundle) {
        tell(player, context, "Uso: $bundle <crops|metals|animals|money|combat|all>");
        return;
    }
    if (!context.community().complete_bundle(player, *bundle)) {
        tell(player, context, "Ese set ya está completado");
    }
}
