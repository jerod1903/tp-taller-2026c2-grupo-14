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
class Decorations {
public:
    bool place(const Position& cell, ItemType item);
    std::optional<ItemType> remove(const Position& cell);

    bool contains(const Position& cell) const;
    // El cofre de esa celda, o nullptr si no hay.
    Chest* chest_at(const Position& cell);
    const std::map<Position, std::unique_ptr<Decoration>>& get() const;
    // Lo que se le manda al cliente.
    std::vector<PlacedDecoration> state() const;
    // true si se puso o se sacó un mueble desde la última vez que se preguntó.
    bool take_changes();

private:
    std::map<Position, std::unique_ptr<Decoration>> decorations;
    bool changed = false;
};

#endif  // DECORATIONS_H
