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

bool CombatTracker::on_kill(Player& player, const World::EnemyKill& kill, Dungeon& dungeon) {
    const uint32_t player_id = player.get_id();
    PlayerState& state = states[player_id];
    const CombatProgress before = progress_for(player_id);

    sync_room(player, state, dungeon);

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

    return progress_for(player_id) != before;
}

bool CombatTracker::update_player(Player& player, Dungeon& dungeon) {
    const uint32_t player_id = player.get_id();
    PlayerState& state = states[player_id];
    const CombatProgress before = progress_for(player_id);

    sync_room(player, state, dungeon);

    return progress_for(player_id) != before;
}

CombatProgress CombatTracker::progress_for(uint32_t player_id) const {
    CombatProgress dto{};
    auto it = states.find(player_id);
    if (it != states.end()) {
        dto = it->second.to_dto();
    }
    add_team_progress(dto);
    return dto;
}

bool CombatTracker::is_done() const {
    CombatProgress team{};
    add_team_progress(team);
    return team.skeletonStreak >= SKELETON_STREAK_TARGET && team.vampirePair && team.orcGroup &&
           team.skullSurvived;
}

void CombatTracker::add_team_progress(CombatProgress& dto) const {
    for (const auto& entry: states) {
        const PlayerState& st = entry.second;
        if (st.skeleton_done) {
            dto.skeletonStreak = SKELETON_STREAK_TARGET;
            dto.skeletonTarget = SKELETON_STREAK_TARGET;
        }
        if (st.vampire_pair) {
            dto.vampirePair = true;
        }
        if (st.orc_group) {
            dto.orcGroup = true;
        }
        if (st.skull_survived) {
            dto.skullSurvived = true;
        }
    }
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
