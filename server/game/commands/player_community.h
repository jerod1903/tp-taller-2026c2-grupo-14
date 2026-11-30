#ifndef PLAYER_COMMUNITY_H
#define PLAYER_COMMUNITY_H

#include <array>
#include <cstdint>

#include "server/game/interactions/outcome.h"

class Player;

enum class BundleId : uint8_t {
    Crops = 0,
    Metals = 1,
    Animals = 2,
    Money = 3,
    Combat = 4,
};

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

    virtual ~PlayerCommunity() = default;
};

#endif  // PLAYER_COMMUNITY_H