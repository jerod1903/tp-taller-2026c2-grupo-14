#include "server/game/world/farm/cabin.h"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/map/CabinInterior.h"
#include "server/game/characters/player.h"

Cabin::Cabin(std::string name, Grid grid, const Position& door_pos,
             std::vector<Position> bed_slots):
        Interior(std::move(name), std::move(grid), door_pos), bed_slots(std::move(bed_slots)) {}

const Position& Cabin::assign_bed(uint32_t player_id) {
    auto bed = beds.find(player_id);
    if (bed != beds.end()) {
        return bed->second;
    }
    // Las camas no se liberan, así que la próxima libre es la que sigue a las ya asignadas.
    if (beds.size() >= bed_slots.size()) {
        throw std::logic_error("no quedan lugares para camas en la cabaña");
    }
    return beds.emplace(player_id, bed_slots[beds.size()]).first->second;
}

SpawnPoint Cabin::bed_spawn(uint32_t player_id) {
    const Position& bed = assign_bed(player_id);
    constexpr float CELL_CENTER = 0.5f;
    return SpawnPoint{*this, Point{bed.x + stardew::maps::BED_WIDTH / 2.0f,
                                   bed.y + stardew::maps::BED_HEAD_HEIGHT + CELL_CENTER}};
}

const std::map<uint32_t, Position>& Cabin::get_beds() const { return beds; }

bool Cabin::is_in_bed(const Player& player) const {
    auto bed = beds.find(player.get_id());
    if (&player.get_location() != this || bed == beds.end()) {
        return false;
    }
    const Position& corner = bed->second;
    const Position& pos = player.get_position();
    // Sobre la frazada: la fila de arriba de la cabecera se camina, pero es pasar por detrás
    return pos.x >= corner.x && pos.x < corner.x + stardew::maps::BED_WIDTH &&
           pos.y >= corner.y + stardew::maps::BED_HEAD_HEIGHT &&
           pos.y < corner.y + stardew::maps::BED_HEIGHT;
}

std::size_t Cabin::bed_slot_count() const { return bed_slots.size(); }

bool Cabin::place_decoration(const Position& cell,
                             ItemType item) {
    bool placed = decorations.place(cell, item);
    changed |= placed;
    return placed;
}

std::optional<ItemType> Cabin::remove_decoration(const Position& cell) {
    std::optional<ItemType> removed = decorations.remove(cell);
    changed |= removed.has_value();
    return removed;
}

void Cabin::clear_decorations() {
    decorations.clear();
    changed = true;
}

bool Cabin::has_decoration(const Position& cell) const { return decorations.contains(cell); }

bool Cabin::has_plot(const Position&) const { return false; }

bool Cabin::has_bed(const Position& cell) const {
    return std::any_of(bed_slots.begin(), bed_slots.end(), [&cell](const Position& corner) {
        return cell.x >= corner.x && cell.x < corner.x + stardew::maps::BED_WIDTH &&
               cell.y >= corner.y && cell.y < corner.y + stardew::maps::BED_HEIGHT;
    });
}

Chest* Cabin::chest_at(const Position& cell) { return decorations.chest_at(cell); }

std::map<Position, const Chest*> Cabin::get_chests() const { return decorations.get_chests(); }

const Decorations& Cabin::get_decorations() const { return decorations; }

bool Cabin::is_walkable(const Position& pos) const {
    return Location::is_walkable(pos) && !is_bed_head(pos) && !decorations.contains(pos);
}

bool Cabin::is_bed_head(const Position& pos) const {
    return std::any_of(beds.begin(), beds.end(), [&pos](const auto& bed) {
        const Position& corner = bed.second;
        // Solo la fila de la almohada: por la de arriba se pasa por detras de la cabecera
        return pos.x >= corner.x && pos.x < corner.x + stardew::maps::BED_WIDTH &&
               pos.y == corner.y + stardew::maps::BED_HEAD_HEIGHT - 1;
    });
}
