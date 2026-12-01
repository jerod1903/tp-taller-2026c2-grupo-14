#ifndef CONSTANTES_SONIDOS_COMBATE_H
#define CONSTANTES_SONIDOS_COMBATE_H

#include <map>
#include <utility>

#include "client/audio/sonido.h"
#include "common/farm_dto.h"
#include "common/game_dto.h"

inline const std::map<std::pair<EntityType, EntityAction>, Sonido> SONIDOS_AL_EMPEZAR = {
        {{EntityType::Skeleton, EntityAction::Hurt}, Sonido::GolpeAcierta},
        {{EntityType::Vampire, EntityAction::Hurt}, Sonido::GolpeAcierta},
        {{EntityType::Vampiress, EntityAction::Hurt}, Sonido::GolpeAcierta},
        {{EntityType::Orc, EntityAction::Hurt}, Sonido::GolpeAcierta},
        {{EntityType::Skeleton, EntityAction::Dead}, Sonido::MuereEnemigo},
        {{EntityType::Vampire, EntityAction::Dead}, Sonido::MuereEnemigo},
        {{EntityType::Vampiress, EntityAction::Dead}, Sonido::MuereEnemigo},
        {{EntityType::Orc, EntityAction::Dead}, Sonido::MuereEnemigo},
        {{EntityType::Spikes, EntityAction::Attacking}, Sonido::Pinches},
        {{EntityType::FlamethrowerDown, EntityAction::Attacking}, Sonido::Lanzallamas},
        {{EntityType::FlamethrowerLeft, EntityAction::Attacking}, Sonido::Lanzallamas},
        {{EntityType::FlamethrowerRight, EntityAction::Attacking}, Sonido::Lanzallamas},
};

inline const std::map<EntityType, Sonido> SONIDOS_AL_APARECER = {
        {EntityType::Orc, Sonido::Grunido},
        {EntityType::Flame, Sonido::Llama},
        {EntityType::GreenFlame, Sonido::Llama},
};

inline const std::map<EntityType, Sonido> SONIDOS_AL_REVIVIR = {
        {EntityType::Skeleton, Sonido::Grunido},
        {EntityType::Vampire, Sonido::Grunido},
        {EntityType::Vampiress, Sonido::Grunido},
};

inline const std::map<ItemType, Sonido> SONIDOS_AL_USAR = {
        {ItemType::Sword, Sonido::Espadazo},
        {ItemType::Pickaxe, Sonido::Pico},
};

#endif
