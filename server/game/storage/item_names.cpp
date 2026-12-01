#include "server/game/storage/item_names.h"

#include <map>
#include <string>

std::string item_name(ItemType item) {
    static const std::map<ItemType, std::string> names = {
            {ItemType::Pickaxe, "pico"},
            {ItemType::WateringCan, "regadera"},
            {ItemType::Shovel, "pala"},
            {ItemType::Sword, "espada"},
            {ItemType::Milk, "leche"},
            {ItemType::StrawberrySeeds, "semillas de frutilla"},
            {ItemType::ScallionSeeds, "semillas de cebolla de verdeo"},
            {ItemType::PotatoSeeds, "semillas de papa"},
            {ItemType::PumpkinSeeds, "semillas de calabaza"},
            {ItemType::Strawberry, "frutilla"},
            {ItemType::Scallion, "cebolla de verdeo"},
            {ItemType::Potato, "papa"},
            {ItemType::Pumpkin, "calabaza"},
            {ItemType::Egg, "huevo"},
            {ItemType::Coal, "carbón"},
            {ItemType::Lapis, "lapislázuli"},
            {ItemType::Silver, "plata"},
            {ItemType::GoldOre, "oro"},
            {ItemType::Chest, "cofre"},
            {ItemType::Barrel, "barril"},
            {ItemType::Crate, "canasto"},
            {ItemType::Statue, "estatua"},
            {ItemType::Lamp, "lámpara"},
            {ItemType::Flowers, "flores"},
            {ItemType::Torch, "antorcha"},
            {ItemType::Well, "pozo"},
            {ItemType::Fence, "cerco"},
            {ItemType::Bush, "arbusto"},
            {ItemType::Plant, "planta"},
            {ItemType::Shelf, "estante"},
            {ItemType::Tv, "tele"},
            {ItemType::Fireplace, "chimenea"},
    };
    auto it = names.find(item);
    return it != names.end() ? it->second : "objeto";
}
