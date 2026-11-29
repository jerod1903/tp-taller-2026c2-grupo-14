#ifndef DECORATION_H
#define DECORATION_H

#include "common/farm_dto.h"

class Chest;

// Un mueble puesto en la granja o la cabaña: ocupa una celda y no se pisa.
class Decoration {
public:
    explicit Decoration(ItemType item): item(item) {}

    Decoration(const Decoration&) = delete;
    Decoration& operator=(const Decoration&) = delete;
    Decoration(Decoration&&) = delete;
    Decoration& operator=(Decoration&&) = delete;

    ItemType get_item() const { return item; }

    // Si se puede levantar ahora.
    virtual bool can_remove() const { return true; }

    // El cofre, si este mueble es uno; si no, nullptr.
    virtual Chest* as_chest() { return nullptr; }
    virtual const Chest* as_chest() const { return nullptr; }

    virtual ~Decoration() = default;

private:
    ItemType item;
};

#endif  // DECORATION_H
