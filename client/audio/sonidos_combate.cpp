#include "client/audio/sonidos_combate.h"

#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "client/audio/constantes_sonidos_combate.h"

namespace {
using Clave = std::pair<EntityType, uint32_t>;

std::map<Clave, EntityAction> acciones_del_area(const std::vector<EntityState>& entidades,
                                                const std::string& area) {
    std::map<Clave, EntityAction> acciones;
    for (const EntityState& entidad: entidades) {
        if (entidad.areaId == area) {
            acciones[Clave(entidad.type, entidad.entityId)] = entidad.action;
        }
    }
    return acciones;
}

std::optional<Sonido> sonido_propio(EntityAction accion, ItemType en_mano) {
    if (accion == EntityAction::Hurt) {
        return Sonido::TePegan;
    }
    if (accion == EntityAction::Attacking && SONIDOS_AL_USAR.contains(en_mano)) {
        return SONIDOS_AL_USAR.at(en_mano);
    }
    return std::nullopt;
}

std::optional<Sonido> sonido_de_cambio(const EntityState& entidad, EntityAction anterior,
                                       uint32_t id_propio, ItemType en_mano) {
    if (entidad.type == EntityType::Player) {
        if (entidad.entityId != id_propio) {
            return std::nullopt;
        }
        return sonido_propio(entidad.action, en_mano);
    }
    if (anterior == EntityAction::Dead && SONIDOS_AL_REVIVIR.contains(entidad.type)) {
        return SONIDOS_AL_REVIVIR.at(entidad.type);
    }
    std::pair<EntityType, EntityAction> cambio(entidad.type, entidad.action);
    if (SONIDOS_AL_EMPEZAR.contains(cambio)) {
        return SONIDOS_AL_EMPEZAR.at(cambio);
    }
    return std::nullopt;
}
}  // namespace

std::set<Sonido> sonidos_combate(const std::vector<EntityState>& antes,
                                 const std::vector<EntityState>& despues, const std::string& area,
                                 uint32_t id_propio, ItemType en_mano) {
    std::set<Sonido> sonidos;
    std::map<Clave, EntityAction> anteriores = acciones_del_area(antes, area);
    for (const EntityState& entidad: despues) {
        if (entidad.areaId != area) {
            continue;
        }
        Clave clave(entidad.type, entidad.entityId);
        if (!anteriores.contains(clave)) {
            if (SONIDOS_AL_APARECER.contains(entidad.type)) {
                sonidos.insert(SONIDOS_AL_APARECER.at(entidad.type));
            }
            continue;
        }
        EntityAction anterior = anteriores.at(clave);
        if (anterior == entidad.action) {
            continue;
        }
        std::optional<Sonido> sonido = sonido_de_cambio(entidad, anterior, id_propio, en_mano);
        if (sonido) {
            sonidos.insert(*sonido);
        }
    }
    return sonidos;
}

bool se_rompio_una_veta(const DungeonState& antes, const DungeonState& despues) {
    for (const OreDeposit& veta: antes.ores) {
        bool sigue = false;
        for (const OreDeposit& actual: despues.ores) {
            if (actual.x == veta.x && actual.y == veta.y) {
                sigue = true;
            }
        }
        if (!sigue) {
            return true;
        }
    }
    return false;
}
