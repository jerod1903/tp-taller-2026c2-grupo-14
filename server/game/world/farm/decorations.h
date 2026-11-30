#ifndef DECORATIONS_H
#define DECORATIONS_H

#include <map>
#include <memory>
#include <optional>
#include <vector>

#include "common/farm_dto.h"
#include "server/game/storage/chest.h"
#include "server/game/world/farm/decoration.h"
#include "server/game/world/position.h"

// Los muebles puestos en un área (la granja o la cabaña), uno por celda. Los cofres son muebles
// con inventario.
std::vector<Position> footprint(const Position& anchor, ItemType item);

class Decorations {
public:
    bool place(const Position& cell, ItemType item);
    std::optional<ItemType> remove(const Position& cell);
    void clear();

    bool contains(const Position& cell) const;
    std::optional<Position> anchor_at(const Position& cell) const;
    // El cofre de esa celda, o nullptr si no hay.
    Chest* chest_at(const Position& cell);
    const std::map<Position, std::unique_ptr<Decoration>>& get() const;
    std::map<Position, const Chest*> get_chests() const;

private:
    std::map<Position, std::unique_ptr<Decoration>> decorations;
};

#endif  // DECORATIONS_H
