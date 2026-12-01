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

// Lleva el progreso individual de cada jugador en los 4 hitos del set de combate.
class CombatTracker {
public:
    // Registra una baja y devuelve true si cambió el progreso visible del jugador.
    bool on_kill(Player& player, const World::EnemyKill& kill, Dungeon& dungeon);

    // Sincroniza cambios de sala y supervivencia sin daño; devuelve true si cambió el progreso.
    bool update_player(Player& player, Dungeon& dungeon);

    CombatProgress progress_for(uint32_t player_id) const;
    bool is_done(uint32_t player_id) const;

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
        bool all_done() const;
    };

    std::map<uint32_t, PlayerState> states;

    void sync_room(const Player& player, PlayerState& state, Dungeon& dungeon);
};

#endif  // COMBAT_TRACKER_H
