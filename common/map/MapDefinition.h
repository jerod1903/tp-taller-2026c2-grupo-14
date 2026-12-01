#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace stardew::maps {

enum class AreaType { Farm, Village, DungeonLevel, CabinArea, MarketArea, CommunityCenterArea };

enum class ElementType {
    Cabin,
    Bed,
    BedBlanket,  // La cama se divide en dos elementos para dar ilusión de profundidad.
    Market,
    CommunityCenter,
    DungeonEntrance,
    MerchantMarnie,
    MerchantClint,
    MerchantPierre,
    MerchantRobin,
    Rock,
    Door,
    Exit,
    Stairs,
    AnimalSpawn,  // donde arrancan los animales de la granja; el jugador aparece en su cama
    Tree,
    Bush,
    // Decoracion del exterior y de la mina: la pone el editor y choca
    Fence,
    Well,
    Statue,
    Barrel,
    Crate,
    Flowers,
    Lamp,
    Torch,
    // Muebles del interior de la cabaña
    Fireplace,
    Chest,
    Window,
    Shelf,
    Tv,
    Kitchen,
    Rug,
    RugLeft,  // la alfombra espejada: va a la izquierda de Rug
    Plant,
    HouseDoor,  // la puerta de salida de un interior: se ve y se pisa para salir
    // Muebles del interior del mercado
    MarketCounter,
    MarketShelf,
    // Interior del centro comunitario: donde se entrega cada set (bundle)
    CropsBundle,
    MetalsBundle,
    AnimalBundle,
    MoneyBundle,
    CombatBundle,
};

enum class ElementLayer {
    Structure,
    Object,
    Npc,
};

enum class TileType {
    Grass,
    Dirt,
    TilledSoil,
    Water,
    Path,
    Stone,
    CaveFloor,
    CaveWall,
    WoodFloor,
    Sand,
    Sleepable,  // donde va la cama de un jugador: se camina hasta que aparece la cama.
    HouseFloor,
    WallTop,
    WallUpper,
    Wall,
    WallBase,
    WallLeft,
    WallRight,
    WallBottom,
    WallBottomLeft,
    WallBottomRight,
    CorridorLeft,
    CorridorRight,
    WallDivider,
    Void,
};

// Cada valor de un enum con su nombre en los .toml: las tablas de abajo, y lo que las recorre
template <typename Enum, std::size_t N>
std::optional<Enum> fromName(const std::pair<Enum, std::string_view> (&names)[N],
                             std::string_view name) {
    for (const auto& [value, valueName]: names) {
        if (valueName == name) {
            return value;
        }
    }
    return std::nullopt;
}

template <typename Enum, std::size_t N>
std::string_view nameOf(const std::pair<Enum, std::string_view> (&names)[N], Enum value) {
    for (const auto& [candidate, name]: names) {
        if (candidate == value) {
            return name;
        }
    }
    return "unknown";
}

inline constexpr std::pair<TileType, std::string_view> TILE_NAMES[] = {
        {TileType::Grass, "grass"},
        {TileType::Dirt, "dirt"},
        {TileType::TilledSoil, "tilled_soil"},
        {TileType::Water, "water"},
        {TileType::Path, "path"},
        {TileType::Stone, "stone"},
        {TileType::CaveFloor, "cave_floor"},
        {TileType::CaveWall, "cave_wall"},
        {TileType::WoodFloor, "wood_floor"},
        {TileType::Sand, "sand"},
        {TileType::Sleepable, "sleepable"},
        {TileType::HouseFloor, "house_floor"},
        {TileType::WallTop, "wall_top"},
        {TileType::WallUpper, "wall_upper"},
        {TileType::Wall, "wall"},
        {TileType::WallBase, "wall_base"},
        {TileType::WallLeft, "wall_left"},
        {TileType::WallRight, "wall_right"},
        {TileType::WallBottom, "wall_bottom"},
        {TileType::WallBottomLeft, "wall_bottom_left"},
        {TileType::WallBottomRight, "wall_bottom_right"},
        {TileType::CorridorLeft, "corridor_left"},
        {TileType::CorridorRight, "corridor_right"},
        {TileType::WallDivider, "wall_divider"},
        {TileType::Void, "void"}};

inline std::optional<TileType> tileTypeFromString(std::string_view value) {
    return fromName(TILE_NAMES, value);
}
inline std::string_view toString(TileType type) { return nameOf(TILE_NAMES, type); }

// Agua, paredes de cueva, piedra y las paredes de los interiores no se pueden pisar. Lo usan el
// servidor y el validador.
inline bool isWalkableTerrain(TileType type) {
    switch (type) {
        case TileType::Water:
        case TileType::CaveWall:
        case TileType::Stone:
        case TileType::WallTop:
        case TileType::WallUpper:
        case TileType::Wall:
        case TileType::WallBase:
        case TileType::WallLeft:
        case TileType::WallRight:
        case TileType::WallBottom:
        case TileType::WallBottomLeft:
        case TileType::WallBottomRight:
        case TileType::CorridorLeft:
        case TileType::CorridorRight:
        case TileType::WallDivider:
        case TileType::Void:
            return false;
        default:
            return true;
    }
}

inline constexpr std::pair<AreaType, std::string_view> AREA_NAMES[] = {
        {AreaType::Farm, "farm"},
        {AreaType::Village, "village"},
        {AreaType::DungeonLevel, "dungeon_level"},
        {AreaType::CabinArea, "cabin_area"},
        {AreaType::MarketArea, "market_area"},
        {AreaType::CommunityCenterArea, "community_center_area"}};

inline std::optional<AreaType> areaTypeFromString(std::string_view value) {
    return fromName(AREA_NAMES, value);
}
inline std::string_view toString(AreaType type) { return nameOf(AREA_NAMES, type); }

inline constexpr std::pair<ElementType, std::string_view> ELEMENT_NAMES[] = {
        {ElementType::Cabin, "cabin"},
        {ElementType::Bed, "bed"},
        {ElementType::BedBlanket, "bed_blanket"},
        {ElementType::Market, "market"},
        {ElementType::CommunityCenter, "community_center"},
        {ElementType::DungeonEntrance, "dungeon_entrance"},
        {ElementType::MerchantMarnie, "merchant_marnie"},
        {ElementType::MerchantClint, "merchant_clint"},
        {ElementType::MerchantPierre, "merchant_pierre"},
        {ElementType::MerchantRobin, "merchant_robin"},
        {ElementType::Rock, "rock"},
        {ElementType::Door, "door"},
        {ElementType::Exit, "exit"},
        {ElementType::Stairs, "stairs"},
        {ElementType::AnimalSpawn, "animal_spawn"},
        {ElementType::Tree, "tree"},
        {ElementType::Bush, "bush"},
        {ElementType::Fence, "fence"},
        {ElementType::Well, "well"},
        {ElementType::Statue, "statue"},
        {ElementType::Barrel, "barrel"},
        {ElementType::Crate, "crate"},
        {ElementType::Flowers, "flowers"},
        {ElementType::Lamp, "lamp"},
        {ElementType::Torch, "torch"},
        {ElementType::Fireplace, "fireplace"},
        {ElementType::Chest, "chest"},
        {ElementType::Window, "window"},
        {ElementType::Shelf, "shelf"},
        {ElementType::Tv, "tv"},
        {ElementType::Kitchen, "kitchen"},
        {ElementType::Rug, "rug"},
        {ElementType::RugLeft, "rug_left"},
        {ElementType::Plant, "plant"},
        {ElementType::HouseDoor, "house_door"},
        {ElementType::MarketCounter, "market_counter"},
        {ElementType::MarketShelf, "market_shelf"},
        {ElementType::CropsBundle, "crops_bundle"},
        {ElementType::MetalsBundle, "metals_bundle"},
        {ElementType::AnimalBundle, "animal_bundle"},
        {ElementType::MoneyBundle, "money_bundle"},
        {ElementType::CombatBundle, "combat_bundle"}};

inline std::optional<ElementType> elementTypeFromString(std::string_view value) {
    return fromName(ELEMENT_NAMES, value);
}
inline std::string_view toString(ElementType type) { return nameOf(ELEMENT_NAMES, type); }

inline constexpr std::pair<ElementLayer, std::string_view> LAYER_NAMES[] = {
        {ElementLayer::Structure, "structure"},
        {ElementLayer::Object, "object"},
        {ElementLayer::Npc, "npc"}};

inline std::optional<ElementLayer> elementLayerFromString(std::string_view value) {
    return fromName(LAYER_NAMES, value);
}
inline std::string_view toString(ElementLayer layer) { return nameOf(LAYER_NAMES, layer); }

// Lo que el juego sabe de cada tipo de elemento, mas alla de las reglas del mapa
struct ElementTraits {
    // Edificio al que se entra: la puerta esta en la fila de abajo (ver doorCells)
    bool hasDoor;
    // Se pisa para ir a otra area: dispara una transicion
    bool travel;
    // Donde esta la puerta en el dibujo: empieza doorShift columnas a la derecha de la del centro
    // (x + width / 2) y mide doorWidth. La del mercado y la del centro comunitario son dobles.
    int doorShift = 0;
    int doorWidth = 1;
};

// Sin default, para que el compilador avise si se agrega un tipo y no se decide aca.
inline ElementTraits elementTraits(ElementType type) {
    switch (type) {
        case ElementType::Cabin:
            return {.hasDoor = true, .travel = false};
        case ElementType::Market:
            return {.hasDoor = true, .travel = false, .doorShift = 0, .doorWidth = 2};
        case ElementType::CommunityCenter:
            return {.hasDoor = true, .travel = false, .doorShift = -1, .doorWidth = 2};
        case ElementType::DungeonEntrance:
        case ElementType::Door:
        case ElementType::Exit:
        case ElementType::Stairs:
        case ElementType::HouseDoor:
            return {.hasDoor = false, .travel = true};
        case ElementType::Bed:
        case ElementType::BedBlanket:
        case ElementType::MerchantMarnie:
        case ElementType::MerchantClint:
        case ElementType::MerchantPierre:
        case ElementType::MerchantRobin:
        case ElementType::Rock:
        case ElementType::AnimalSpawn:
        case ElementType::Tree:
        case ElementType::Bush:
        case ElementType::Fence:
        case ElementType::Well:
        case ElementType::Statue:
        case ElementType::Barrel:
        case ElementType::Crate:
        case ElementType::Flowers:
        case ElementType::Lamp:
        case ElementType::Torch:
        case ElementType::Fireplace:
        case ElementType::Chest:
        case ElementType::Window:
        case ElementType::Shelf:
        case ElementType::Tv:
        case ElementType::Kitchen:
        case ElementType::Rug:
        case ElementType::RugLeft:
        case ElementType::Plant:
        case ElementType::MarketCounter:
        case ElementType::MarketShelf:
        case ElementType::CropsBundle:
        case ElementType::MetalsBundle:
        case ElementType::AnimalBundle:
        case ElementType::MoneyBundle:
        case ElementType::CombatBundle:
            return {.hasDoor = false, .travel = false};
    }
    return {.hasDoor = false, .travel = false};
}

struct MapArea {
    std::string id;
    std::optional<AreaType> type;
    int width = 0;
    int height = 0;
    std::optional<int> levelNumber;
    std::vector<std::vector<TileType>> tiles;
    // Posicion del area en el mapa general, en casillas. La usan el editor y el minimapa: el
    // servidor la ignora.
    int offsetX = 0;
    int offsetY = 0;

    bool operator==(const MapArea&) const = default;
};

struct MapElement {
    std::string id;
    std::string areaId;
    std::optional<ElementType> type;
    std::optional<ElementLayer> layer;
    int x = 0;
    int y = 0;
    int width = 1;
    int height = 1;

    bool operator==(const MapElement&) const = default;
};

struct MapCell {
    int x;
    int y;
};

// Las celdas de la puerta del edificio, de izquierda a derecha, en su fila de abajo (solo tiene
// sentido si su tipo tiene puerta). Las que caerian fuera del edificio no van.
inline std::vector<MapCell> doorCells(const MapElement& building) {
    if (!building.type) {
        return {};
    }
    const ElementTraits traits = elementTraits(*building.type);
    const int first = building.x + building.width / 2 + traits.doorShift;
    std::vector<MapCell> cells;
    for (int x = first; x < first + traits.doorWidth; ++x) {
        if (x >= building.x && x < building.x + building.width) {
            cells.push_back({x, building.y + building.height - 1});
        }
    }
    return cells;
}

// Las estructuras (edificios, arboles, rocas) y los NPCs tapan sus celdas; los objetos no
inline bool isSolid(const MapElement& element) {
    return element.layer == ElementLayer::Structure || element.layer == ElementLayer::Npc;
}

struct MapTransition {
    // Una transicion dirigida conecta un elemento activador con una celda de otra area.
    std::string id;
    std::string fromAreaId;
    std::string triggerElementId;
    std::string toAreaId;
    int targetX = 0;
    int targetY = 0;

    bool operator==(const MapTransition&) const = default;
};

struct MapDefinition {
    std::optional<int> formatVersion;
    std::string name;
    std::vector<MapArea> areas;
    std::vector<MapElement> elements;
    std::vector<MapTransition> transitions;

    bool operator==(const MapDefinition&) const = default;
};

}  // namespace stardew::maps
