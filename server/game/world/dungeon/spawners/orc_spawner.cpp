#include "server/game/world/dungeon/spawners/orc_spawner.h"

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <memory>
#include <optional>
#include <random>
#include <utility>

#include "server/config/server_config.h"
#include "server/game/characters/enemies/orc.h"
#include "server/game/world/dungeon/dungeon_level.h"

namespace {
// Hasta cuántas celdas (en x y en y) del primero aparecen los demás
constexpr int GROUP_SPREAD = 2;
}  // namespace

void OrcSpawner::spawn(DungeonLevel& level) const {
    const ServerConfig::Orc& config = server_config().enemies.orc;
    std::mt19937 rng(level.new_seed());
    int size = std::uniform_int_distribution<int>(config.min_group, config.max_group)(rng);
    std::optional<Position> first = level.spawn_cell();
    if (!first) {
        return;
    }

    static std::atomic<uint32_t> next_group_id{1};
    const uint32_t gid = next_group_id.fetch_add(1, std::memory_order_relaxed);

    auto leader = std::make_unique<Orc>(level.new_enemy_id(), *first, level, level.get_visitors(),
                                        level.new_seed());
    leader->set_group_id(gid);
    level.spawn(std::move(leader));

    for (int i = 1; i < size; ++i) {
        std::optional<Position> cell = level.spawn_cell([&first](const Position& pos) {
            return std::max(std::abs(pos.x - first->x), std::abs(pos.y - first->y)) <= GROUP_SPREAD;
        });
        if (!cell) {
            return;
        }
        auto member = std::make_unique<Orc>(level.new_enemy_id(), *cell, level,
                                            level.get_visitors(), level.new_seed());
        member->set_group_id(gid);
        level.spawn(std::move(member));
    }
}
