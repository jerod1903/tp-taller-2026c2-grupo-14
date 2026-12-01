#ifndef COMMUNITY_CENTER_H
#define COMMUNITY_CENTER_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "server/game/commands/player_community.h"
#include "server/game/commands/player_sessions.h"
#include "server/game/commerce/market.h"
#include "server/game/community/combat_tracker.h"
#include "server/game/world/position.h"
#include "server/game/world/world.h"

struct BundleStation {
    BundleId id;
    std::vector<Position> cells;
};

// Estado de los 5 sets del centro comunitario, puestos de entrega en su interior y premios.
class CommunityCenter: public PlayerCommunity {
public:
    CommunityCenter(World& world, Market& market, PlayerSessions& sessions,
                    std::vector<BundleStation> stations);

    const Outcome& donate(Player& player) override;
    void claim_pending(Player& player) override;

    // Marca completado el set de combate (se dispara al cumplir los 4 hitos).
    void complete_combat(Player& player);

    // Marca completado el set `id` (si faltaba) y dispara su premio. false si ya estaba completo.
    bool complete_bundle(Player& player, BundleId id) override;

    void send_state(uint32_t player_id) override;
    const Outcome& pick_up_parcel(Player& player) override;

    bool is_completed(BundleId id) const;
    bool is_all_completed() const;
    uint32_t completed_bundles() const;
    void restore_completed(uint32_t mask);
    std::map<uint32_t, SavedCombat> saved_combat() const;
    void restore_combat(const std::map<uint32_t, SavedCombat>& saved);

    void on_enemy_killed(const World::EnemyKill& kill);
    void update_combat();

private:
    World& world;
    Market& market;
    PlayerSessions& sessions;
    std::vector<BundleStation> stations;
    uint32_t completed_mask = 0;
    CombatTracker combat;

    CommunityState state_for(uint32_t player_id) const;
    RewardParcelState parcel_state_for(const Player& player) const;
    void send_parcel_state(const Player& player) const;

    const BundleStation* station_near(const Player& player) const;
    // Devuelve vacío si alcanzó y consumió los requisitos; si no, el detalle de lo que falta.
    std::string try_fulfill(Player& player, BundleId id) const;
    void mark_completed(const Player& player, BundleId id);
    void apply_reward(Player& player, BundleId id);
};

#endif  // COMMUNITY_CENTER_H
