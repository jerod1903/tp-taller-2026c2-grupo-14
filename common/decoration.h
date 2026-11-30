#ifndef COMMON_DECORATION_H
#define COMMON_DECORATION_H

#include <map>
#include <optional>

#include "common/farm_dto.h"
#include "common/map/MapDefinition.h"

struct DecorationSpec {
    stardew::maps::ElementType sprite;
    int width;
    int height;
};

inline const std::map<ItemType, DecorationSpec>& decoration_specs() {
    static const std::map<ItemType, DecorationSpec> specs = {
            {ItemType::Chest, {stardew::maps::ElementType::Chest, 1, 1}},
            {ItemType::Barrel, {stardew::maps::ElementType::Barrel, 1, 1}},
            {ItemType::Crate, {stardew::maps::ElementType::Crate, 1, 1}},
            {ItemType::Statue, {stardew::maps::ElementType::Statue, 2, 2}},
            {ItemType::Lamp, {stardew::maps::ElementType::Lamp, 1, 1}},
            {ItemType::Flowers, {stardew::maps::ElementType::Flowers, 1, 1}},
            {ItemType::Torch, {stardew::maps::ElementType::Torch, 1, 1}},
    };
    return specs;
}

inline bool is_decoration(ItemType item) { return decoration_specs().contains(item); }

inline std::optional<DecorationSpec> decoration_spec(ItemType item) {
    auto it = decoration_specs().find(item);
    if (it == decoration_specs().end()) {
        return std::nullopt;
    }
    return it->second;
}

#endif  // COMMON_DECORATION_H
