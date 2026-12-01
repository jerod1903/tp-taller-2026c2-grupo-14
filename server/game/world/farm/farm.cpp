#include "server/game/world/farm/farm.h"

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "server/config/server_config.h"
#include "server/game/characters/animals/chicken/chicken.h"
#include "server/game/characters/animals/cow/cow.h"
#include "server/game/characters/player.h"
#include "server/game/interactions/outcome.h"

Farm::Farm(std::string name, Grid grid, const DoorCells& cabin_door, std::unique_ptr<Cabin> cabin,
           const std::set<Position>& tilled):
        Location(std::move(name), std::move(grid)),
        cabin_door(cabin_door),
        cabin(std::move(cabin)) {
    this->cabin->link_to(*this, cabin_door);
    for (const Position& pos: tilled) {
        plots.emplace(pos, Plot{SoilType::Tilled, Crop{}});
    }
}

const DoorCells& Farm::get_cabin_door() const { return cabin_door; }

Cabin& Farm::get_cabin() { return *cabin; }

const Cabin& Farm::get_cabin() const { return *cabin; }

SpawnPoint Farm::bed_spawn(uint32_t player_id) { return cabin->bed_spawn(player_id); }

bool Farm::place_decoration(const Position& cell,
                             ItemType item) {
    bool placed = decorations.place(cell, item);
    changed |= placed;
    return placed;
}

std::optional<ItemType> Farm::remove_decoration(const Position& cell) {
    std::optional<ItemType> removed = decorations.remove(cell);
    changed |= removed.has_value();
    return removed;
}

void Farm::clear_decorations() {
    decorations.clear();
    changed = true;
}

bool Farm::has_decoration(const Position& cell) const { return decorations.contains(cell); }

bool Farm::has_plot(const Position& cell) const { return plots.contains(cell); }

bool Farm::has_bed(const Position&) const { return false; }

Chest* Farm::chest_at(const Position& cell) { return decorations.chest_at(cell); }

std::map<Position, const Chest*> Farm::get_chests() const { return decorations.get_chests(); }

const Decorations& Farm::get_decorations() const { return decorations; }

bool Farm::is_walkable(const Position& pos) const {
    return Location::is_walkable(pos) && !decorations.contains(pos);
}

bool Farm::add_animal(AnimalKind kind, const Position& pos) {
    const ServerConfig::Animals& config = server_config().animals;
    switch (kind) {
        case AnimalKind::Cow:
            if (count_animals(kind) >= config.cow.max_per_farm) {
                return false;
            }
            animals.push_back(std::make_unique<Cow>(next_animal_id++, pos, *this));
            break;
        case AnimalKind::Chicken:
            if (count_animals(kind) >= config.chicken.max_per_farm) {
                return false;
            }
            animals.push_back(std::make_unique<Chicken>(next_animal_id++, pos, *this));
            break;
    }
    add_entity(*animals.back());
    return true;
}

const std::vector<std::unique_ptr<Animal>>& Farm::get_animals() const { return animals; }

SavedFarm Farm::saved() const {
    SavedFarm saved{{}, ground_items, {}, {}, std::vector<SavedDecoration>{}};
    for (const auto& [pos, plot]: plots) {
        saved.plots.emplace(pos, SavedPlot{plot.soil, plot.crop.saved()});
    }
    for (const std::unique_ptr<Animal>& animal: animals) {
        saved.animals.push_back(animal->saved());
    }
    for (const auto& [area_name, area]:
         {std::pair<const std::string&, const DecoratedArea&>{name, *this},
          {cabin->get_name(), *cabin}}) {
        for (const auto& [cell, chest]: area.get_chests()) {
            saved.chests.push_back(
                    SavedChest{area_name, cell, chest->get_inventory().get_state().slots});
        }
        for (const auto& [cell, decoration]: area.get_decorations().get()) {
            saved.decorations->push_back(SavedDecoration{area_name, cell, decoration->get_item()});
        }
    }
    return saved;
}

void Farm::restore(const SavedFarm& saved) {
    plots.clear();
    for (const auto& [pos, plot]: saved.plots) {
        plots.emplace(pos, Plot{plot.soil, Crop(plot.crop)});
    }
    ground_items = saved.ground_items;
    for (const std::unique_ptr<Animal>& animal: animals) {
        remove_entity(*animal);
    }
    animals.clear();
    for (const SavedAnimal& animal: saved.animals) {
        if (add_animal(animal.kind, animal.cell)) {
            animals.back()->restore(animal);
        }
    }
    if (saved.decorations) {
        clear_decorations();
        cabin->clear_decorations();
        for (const SavedDecoration& decoration: *saved.decorations) {
            if (DecoratedArea* area = decorated_area_named(decoration.area)) {
                area->place_decoration(decoration.cell, decoration.item);
            }
        }
    }
    for (const SavedChest& saved_chest: saved.chests) {
        DecoratedArea* area_decorations = decorated_area_named(saved_chest.area);
        // Un cofre que ya no está en el mapa (o de un área desconocida) se ignora
        Chest* chest = area_decorations ? area_decorations->chest_at(saved_chest.cell) : nullptr;
        if (chest) {
            chest->get_inventory().restore(InventoryState{0, saved_chest.slots});
        }
    }
    changed = true;
}

DecoratedArea* Farm::decorated_area_named(const std::string& area) {
    if (area == name) {
        return this;
    }
    if (area == cabin->get_name()) {
        return cabin.get();
    }
    return nullptr;
}

void Farm::start_new_day() {
    for (const std::unique_ptr<Animal>& animal: animals) {
        animal->start_new_day();
    }
    collect_drops();
    minute = 0.0f;
    for (auto& [pos, plot]: plots) {
        if (plot.crop.is_planted()) {
            plot.crop.grow();
            changed = true;
        }
    }
}

void Farm::collect_drops() {
    for (const std::unique_ptr<Animal>& animal: animals) {
        if (std::optional<ItemType> dropped = animal->take_drop()) {
            // Si la celda ya tiene algo, el nuevo se pierde
            drop(animal->get_position(), *dropped);
        }
    }
}

int Farm::count_animals(AnimalKind kind) const {
    return static_cast<int>(
            std::count_if(animals.begin(), animals.end(),
                          [kind](const auto& animal) { return animal->get_kind() == kind; }));
}

bool Farm::dig(const Position& pos) {
    auto plot = plots.find(pos);
    if (plot != plots.end()) {
        if (plot->second.soil != SoilType::Dirt) {
            return false;
        }
        plot->second.soil = SoilType::Tilled;
        changed = true;
        return true;
    }
    if (!grid.in_bounds(pos) || !is_walkable(pos)) {
        return false;
    }
    switch (grid.at(pos).get_type()) {
        case TileType::Grass:
            plots.emplace(pos, Plot{SoilType::Dirt, Crop{}});
            break;
        case TileType::Dirt:
            plots.emplace(pos, Plot{SoilType::Tilled, Crop{}});
            break;
        default:
            return false;
    }
    changed = true;
    return true;
}

bool Farm::plant(const Position& pos, CropType type) {
    auto plot = plots.find(pos);
    if (type == CropType::None || plot == plots.end() || plot->second.soil != SoilType::Tilled ||
        plot->second.crop.is_planted()) {
        return false;
    }
    plot->second.crop = Crop{type, minute};
    changed = true;
    return true;
}

const Outcome& Farm::harvest(const Position& pos, Player& player) {
    auto plot = plots.find(pos);
    if (plot == plots.end() || !plot->second.crop.is_ready()) {
        return Outcome::not_here();
    }
    Crop& crop = plot->second.crop;
    const ServerConfig::Quality& config = server_config().crops.quality;
    std::uniform_real_distribution<float> luck(config.luck_min, config.luck_max);
    if (player.receive(crop.product(), 1, crop.quality(minute, luck(rng))) > 0) {
        return Outcome::inventory_full();
    }
    crop.harvested();
    changed = true;
    return Outcome::done();
}

bool Farm::water(const Position& pos) {
    auto plot = plots.find(pos);
    if (plot == plots.end() || !plot->second.crop.water(minute)) {
        return false;
    }
    changed = true;
    return true;
}

void Farm::update_time(float minute_of_day) {
    minute = minute_of_day;
    for (auto& [pos, plot]: plots) {
        changed |= plot.crop.update_time(minute);
    }
}

const std::map<Position, Plot>& Farm::get_plots() const { return plots; }


void Farm::remove_animals(AnimalKind kind, int quantity) {
    if (count_animals(kind) < quantity) {
        throw std::invalid_argument("not enough animals in the farm");
    }
    for (auto it = animals.begin(); it != animals.end() && quantity > 0;) {
        if ((*it)->get_kind() != kind) {
            ++it;
            continue;
        }
        remove_entity(**it);
        it = animals.erase(it);
        --quantity;
    }
}

void Farm::update(float dt) {
    update_entities(dt);
    collect_drops();
    cabin->update(dt);
}

Position Farm::reward_parcel_cell() const {
    if (cabin_door.empty()) {
        return Position{0, 0};
    }
    const Position& left_door = cabin_door.front();
    const Position& right_door = cabin_door.back();
    const std::vector<Position> preferred = {
            Position{left_door.x - 1, left_door.y + 1},
            Position{right_door.x + 1, right_door.y + 1},
            Position{left_door.x - 1, left_door.y},
            Position{right_door.x + 1, right_door.y},
            Position{left_door.x, left_door.y + 1},
    };
    for (const Position& candidate: preferred) {
        if (grid.in_bounds(candidate) && is_walkable(candidate)) {
            return candidate;
        }
    }
    for (const Position& door: cabin_door) {
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                Position candidate{door.x + dx, door.y + dy};
                if (grid.in_bounds(candidate) && is_walkable(candidate)) {
                    return candidate;
                }
            }
        }
    }
    return Position{left_door.x, left_door.y + 1};
}