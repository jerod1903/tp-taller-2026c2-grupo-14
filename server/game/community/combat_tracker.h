#ifndef COMBAT_TRACKER_H
#define COMBAT_TRACKER_H

#include <cstdint>
#include <map>
#include <set>

#include "common/game_dto.h"
#include "server/game/world/world.h"

class Dungeon;
class DungeonLevel;
class Player;

class CombatTracker {
public:
    bool on_kill(Player& player, const World::EnemyKill& kill, Dungeon& dungeon);
    bool update_player(Player& player, Dungeon& dungeon);

    CombatProgress progress_for(uint32_t player_id) const;
    bool is_done() const;

    std::map<uint32_t, SavedCombat> saved() const;
    void restore(const std::map<uint32_t, SavedCombat>& saved);

private:
    struct PlayerState {
        uint8_t skeleton_streak = 0;
        bool skeleton_done = false;
        const DungeonLevel* current_room = nullptr;
        bool killed_skeleton_in_room = false;

        std::map<uint32_t, std::set<uint32_t>> vampire_kills_by_pair;
        bool vampire_pair = false;

        std::map<uint32_t, std::set<uint32_t>> orc_kills_by_group;
        bool orc_group = false;

        bool skull_survived = false;
        bool encountered_skull_in_room = false;
        uint32_t room_entry_hurt_count = 0;

        CombatProgress to_dto() const;
    };

    std::map<uint32_t, PlayerState> states;

    void sync_room(const Player& player, PlayerState& state, Dungeon& dungeon);
    void add_team_progress(CombatProgress& dto) const;
};

#endif  // COMBAT_TRACKER_H
