#ifndef CHEST_H
#define CHEST_H

#include <algorithm>
#include <vector>

#include "server/consts.h"
#include "server/game/storage/inventory.h"
#include "server/game/world/farm/decoration.h"

// Un cofre puesto en la granja o la cabaña: guarda su propio inventario de CHEST_SIZE slots.
class Chest: public Decoration {
public:
    Chest(): Decoration(ItemType::Chest), inventory(ServerConstants::CHEST_SIZE) {}

    Inventory& get_inventory() { return inventory; }
    const Inventory& get_inventory() const { return inventory; }
    ChestState state() const { return ChestState{true, inventory.get_state().slots}; }

    bool is_empty() const {
        const std::vector<InventorySlot> slots = inventory.get_state().slots;
        return std::all_of(slots.begin(), slots.end(),
                           [](const InventorySlot& slot) { return slot.item == ItemType::Empty; });
    }

    // Solo vacío: lo que tiene adentro no entra en el inventario de quien lo levanta.
    bool can_remove() const override { return is_empty(); }

    Chest* as_chest() override { return this; }
    const Chest* as_chest() const override { return this; }

private:
    Inventory inventory;
};

#endif  // CHEST_H
