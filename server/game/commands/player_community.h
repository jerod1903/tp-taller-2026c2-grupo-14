#ifndef PLAYER_COMMUNITY_H
#define PLAYER_COMMUNITY_H

#include <array>
#include <cstdint>

#include "common/game_dto.h"
#include "server/game/interactions/outcome.h"

class Player;

constexpr std::array<BundleId, 5> ALL_BUNDLES = {
        BundleId::Crops, BundleId::Metals, BundleId::Animals, BundleId::Money, BundleId::Combat,
};

constexpr uint32_t bundle_bit(BundleId id) { return 1u << static_cast<uint32_t>(id); }

constexpr uint32_t ALL_BUNDLES_MASK = bundle_bit(BundleId::Crops) | bundle_bit(BundleId::Metals) |
                                      bundle_bit(BundleId::Animals) | bundle_bit(BundleId::Money) |
                                      bundle_bit(BundleId::Combat);

// El centro comunitario: entrega de sets (bundles) y cobro de premios pendientes.
class PlayerCommunity {
public:
    // Intenta donar al puesto que el jugador tenga al alcance dentro del centro comunitario.
    // Outcome::not_here() si no está en el centro comunitario o no llega a ningún puesto.
    virtual const Outcome& donate(Player& player) = 0;

    // Acreditar al jugador los premios de sets completados mientras no estaba conectado.
    virtual void claim_pending(Player& player) = 0;

    // Marca completado el set `id` (si faltaba) y dispara su premio. false si ya estaba completo.
    virtual bool complete_bundle(Player& player, BundleId id) = 0;

    // Manda el estado del centro comunitario (sets y progreso propio de pelea) a ese jugador.
    virtual void send_state(uint32_t player_id) = 0;

    // Intenta recoger los ítems del paquete de recompensas junto a la puerta de la cabaña.
    // Outcome::not_here() si no está en la granja cerca del paquete o no tiene paquete pendiente.
    virtual const Outcome& pick_up_parcel(Player& player) = 0;

    virtual ~PlayerCommunity() = default;
};

#endif  // PLAYER_COMMUNITY_H
