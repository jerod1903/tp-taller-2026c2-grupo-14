#ifndef SONIDOS_COMBATE_H
#define SONIDOS_COMBATE_H

#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "client/audio/sonido.h"
#include "common/farm_dto.h"
#include "common/game_dto.h"

std::set<Sonido> sonidos_combate(const std::vector<EntityState>& antes,
                                 const std::vector<EntityState>& despues, const std::string& area,
                                 uint32_t id_propio, ItemType en_mano);
bool se_rompio_una_veta(const DungeonState& antes, const DungeonState& despues);

#endif
