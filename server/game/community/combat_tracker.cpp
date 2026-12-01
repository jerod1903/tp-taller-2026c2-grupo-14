#include "server/game/community/combat_tracker.h"

#include <cstddef>
#include <map>

#include "server/game/characters/player.h"
#include "server/game/world/dungeon/dungeon.h"
#include "server/game/world/dungeon/dungeon_level.h"

namespace {
constexpr uint8_t SKELETON_STREAK_TARGET = 3;
constexpr std::size_t VAMPIRE_PAIR_TARGET = 2;
constexpr std::size_t ORC_GROUP_TARGET = 4;
}  // namespace

CombatProgress CombatTracker::PlayerState::to_dto() const {
    return CombatProgress{skeleton_streak, SKELETON_STREAK_TARGET, vampire_pair, orc_group,
                          skull_survived};
}

bool CombatTracker::PlayerState::all_done() const {
    return (skeleton_done || skeleton_streak >= SKELETON_STREAK_TARGET) && vampire_pair &&
           orc_group && skull_survived;
}

bool CombatTracker::on_kill(Player& player, const World::EnemyKill& kill, Dungeon& dungeon) {
    PlayerState& state = states[player.get_id()];
    sync_room(player, state, dungeon);
    const CombatProgress before = state.to_dto();

    switch (kill.enemy_type) {
        case EntityType::Skeleton: {
            if (state.current_room != nullptr && !state.killed_skeleton_in_room) {
                state.killed_skeleton_in_room = true;
                if (!state.skeleton_done && state.skeleton_streak < SKELETON_STREAK_TARGET) {
                    ++state.skeleton_streak;
                    if (state.skeleton_streak >= SKELETON_STREAK_TARGET) {
                        state.skeleton_done = true;
                    }
                }
            }
            break;
        }
        case EntityType::Vampire:
        case EntityType::Vampiress: {
            if (!state.vampire_pair && kill.pair_id != 0) {
                auto& killed = state.vampire_kills_by_pair[kill.pair_id];
                killed.insert(kill.enemy_id);
                if (killed.size() >= VAMPIRE_PAIR_TARGET) {
                    state.vampire_pair = true;
                }
            }
            break;
        }
        case EntityType::Orc: {
            if (!state.orc_group && kill.group_id != 0) {
                auto& killed = state.orc_kills_by_group[kill.group_id];
                killed.insert(kill.enemy_id);
                if (killed.size() >= ORC_GROUP_TARGET) {
                    state.orc_group = true;
                }
            }
            break;
        }
        default:
            break;
    }

    return state.to_dto() != before;
}

bool CombatTracker::update_player(Player& player, Dungeon& dungeon) {
    PlayerState& state = states[player.get_id()];
    const CombatProgress before = state.to_dto();
    sync_room(player, state, dungeon);
    return state.to_dto() != before;
}

CombatProgress CombatTracker::progress_for(uint32_t player_id) const {
    auto it = states.find(player_id);
    return it != states.end() ? it->second.to_dto() : CombatProgress{};
}

bool CombatTracker::is_done(uint32_t player_id) const {
    auto it = states.find(player_id);
    return it != states.end() && it->second.all_done();
}

void CombatTracker::sync_room(const Player& player, PlayerState& state, Dungeon& dungeon) {
    DungeonLevel* room = dungeon.level_at(player.get_location());
    if (room != state.current_room) {
        if (state.current_room != nullptr) {
            if (!state.skeleton_done && !state.killed_skeleton_in_room) {
                state.skeleton_streak = 0;
            }
            if (state.encountered_skull_in_room && !state.skull_survived && player.is_alive() &&
                player.hurt_count() == state.room_entry_hurt_count) {
                state.skull_survived = true;
            }
        }
        state.current_room = room;
        state.killed_skeleton_in_room = false;
        state.encountered_skull_in_room = room != nullptr && room->has_skull();
        state.room_entry_hurt_count = player.hurt_count();
    } else if (room != nullptr && !state.encountered_skull_in_room && room->has_skull()) {
        state.encountered_skull_in_room = true;
    }
}

std::map<uint32_t, SavedCombat> CombatTracker::saved() const {
    std::map<uint32_t, SavedCombat> out;
    for (const auto& [player_id, state]: states) {
        out[player_id] = SavedCombat{state.skeleton_streak, state.skeleton_done, state.vampire_pair,
                                     state.orc_group, state.skull_survived};
    }
    return out;
}

void CombatTracker::restore(const std::map<uint32_t, SavedCombat>& saved) {
    states.clear();
    for (const auto& [player_id, combat]: saved) {
        PlayerState& state = states[player_id];
        state.skeleton_streak = combat.skeleton_streak;
        state.skeleton_done = combat.skeleton_done;
        state.vampire_pair = combat.vampire_pair;
        state.orc_group = combat.orc_group;
        state.skull_survived = combat.skull_survived;
    }
}
