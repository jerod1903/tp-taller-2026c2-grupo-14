#ifndef CABIN_H
#define CABIN_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "server/game/world/farm/decorated_area.h"
#include "server/game/world/farm/decorations.h"
#include "server/game/world/interior.h"
#include "server/game/world/position.h"
#include "server/game/world/spawn_point.h"

class Player;

// El interior de la cabaña, con las camas. Vive dentro de la Farm.
class Cabin: public Interior, public DecoratedArea {
public:
    // bed_slots: los tiles sleepable, en el orden en que se ocupan.
    Cabin(std::string name, Grid grid, const Position& door_pos,
          std::vector<Position> bed_slots = {});

    // La cama del jugador: la primera libre la primera vez, después siempre la misma (aunque se
    // vaya y vuelva). Lanza std::logic_error si no queda ningún lugar.
    const Position& assign_bed(uint32_t player_id);
    // Donde aparece el jugador: acostado en el medio de su cama, con la frazada encima. Le asigna
    // una si no tenia.
    SpawnPoint bed_spawn(uint32_t player_id);
    // Las camas que ya tienen dueño, por player_id.
    const std::map<uint32_t, Position>& get_beds() const;
    // Si está parado sobre la frazada de su propia cama (no detrás de la cabecera).
    bool is_in_bed(const Player& player) const;
    std::size_t bed_slot_count() const;

    bool place_decoration(const Position& cell, ItemType item) override;
    std::optional<ItemType> remove_decoration(const Position& cell) override;
    void clear_decorations() override;
    bool has_decoration(const Position& cell) const override;
    bool has_plot(const Position& cell) const override;
    bool has_bed(const Position& cell) const override;
    Chest* chest_at(const Position& cell) override;
    std::map<Position, const Chest*> get_chests() const override;
    const Decorations& get_decorations() const override;

    // Como cualquier Location, pero no se pisa la cabecera de una cama con dueño ni un mueble.
    bool is_walkable(const Position& pos) const override;

private:
    Decorations decorations;
    std::vector<Position> bed_slots;
    std::map<uint32_t, Position> beds;

    bool is_bed_head(const Position& pos) const;
};

#endif  // CABIN_H
