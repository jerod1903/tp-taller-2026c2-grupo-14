#ifndef CONSTANTES_MUSICA_H
#define CONSTANTES_MUSICA_H

#include <map>

#include "client/gui/rutas.h"
#include "common/map/MapDefinition.h"

inline const char* const MUSICA_POR_DEFECTO = RUTA_MUSICA_GRANJA_PUEBLO;
inline const std::map<stardew::maps::AreaType, const char*> MUSICA_DE_AREAS = {
        {stardew::maps::AreaType::Farm, RUTA_MUSICA_GRANJA_PUEBLO},
        {stardew::maps::AreaType::Village, RUTA_MUSICA_GRANJA_PUEBLO},
        {stardew::maps::AreaType::CabinArea, RUTA_MUSICA_GRANJA_PUEBLO},
        {stardew::maps::AreaType::DungeonLevel, RUTA_MUSICA_CAVERNA},
        {stardew::maps::AreaType::MarketArea, RUTA_MUSICA_MERCADO},
        {stardew::maps::AreaType::CommunityCenterArea, RUTA_MUSICA_MERCADO},
};

#endif
