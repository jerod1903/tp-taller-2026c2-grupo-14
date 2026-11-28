#ifndef COMMON_DECORATION_H
#define COMMON_DECORATION_H

#include <map>
#include <optional>

#include "common/farm_dto.h"
#include "common/map/MapDefinition.h"

// Los ítems que son muebles: se ponen en la granja o la cabaña y se dibujan con el sprite de ese
// elemento del mapa.
inline const std::map<ItemType, stardew::maps::ElementType>& decoration_sprites() {
    static const std::map<ItemType, stardew::maps::ElementType> sprites = {
            {ItemType::Chest, stardew::maps::ElementType::Chest},
            {ItemType::Barrel, stardew::maps::ElementType::Barrel},
            {ItemType::Crate, stardew::maps::ElementType::Crate},
            {ItemType::Statue, stardew::maps::ElementType::Statue},
            {ItemType::Lamp, stardew::maps::ElementType::Lamp},
            {ItemType::Flowers, stardew::maps::ElementType::Flowers},
            {ItemType::Torch, stardew::maps::ElementType::Torch},
    };
    return sprites;
}

inline bool is_decoration(ItemType item) { return decoration_sprites().contains(item); }

inline std::optional<stardew::maps::ElementType> decoration_sprite(ItemType item) {
    auto it = decoration_sprites().find(item);
    if (it == decoration_sprites().end()) {
        return std::nullopt;
    }
    return it->second;
}

#endif  // COMMON_DECORATION_H
