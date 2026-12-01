#ifndef DECORATED_AREA_H
#define DECORATED_AREA_H

#include <map>
#include <optional>

#include "common/farm_dto.h"
#include "server/game/storage/chest.h"
#include "server/game/world/farm/decorations.h"
#include "server/game/world/position.h"

class DecoratedArea {
public:
    virtual bool place_decoration(const Position& cell, ItemType item) = 0;
    virtual std::optional<ItemType> remove_decoration(const Position& cell) = 0;
    virtual void clear_decorations() = 0;
    virtual bool has_decoration(const Position& cell) const = 0;
    virtual bool has_plot(const Position& cell) const = 0;
    virtual bool has_bed(const Position& cell) const = 0;
    virtual Chest* chest_at(const Position& cell) = 0;
    virtual std::map<Position, const Chest*> get_chests() const = 0;
    virtual const Decorations& get_decorations() const = 0;

    virtual ~DecoratedArea() = default;
};

#endif  // DECORATED_AREA_H
