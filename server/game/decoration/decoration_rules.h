#ifndef DECORATION_RULES_H
#define DECORATION_RULES_H

#include <optional>
#include <string>
#include <vector>

#include "server/game/characters/player.h"
#include "server/game/storage/chest_access.h"
#include "server/game/world/farm/decorated_area.h"
#include "server/game/world/location.h"
#include "server/game/world/position.h"

struct DecorationRequest {
    const Player& player;
    const Location& location;
    const DecoratedArea& area;
    const ChestAccess& chests;
    Position cell;
};

class DecorationRule {
public:
    virtual std::optional<std::string> reject(const DecorationRequest& request) const = 0;

    virtual ~DecorationRule() = default;
};

const std::vector<const DecorationRule*>& placement_rules();
const std::vector<const DecorationRule*>& removal_rules();

std::optional<std::string> first_rejection(const std::vector<const DecorationRule*>& rules,
                                           const DecorationRequest& request);

#endif  // DECORATION_RULES_H
