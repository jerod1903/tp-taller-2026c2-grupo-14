#include "client/audio/sonidos_combate.h"

#include <set>
#include <vector>

#include <gtest/gtest.h>

namespace {
constexpr uint32_t PROPIO = 7;
const char* const AREA = "mina-1";

EntityState entidad(EntityType tipo, uint32_t id, EntityAction accion, const char* area = AREA) {
    return EntityState{id, tipo, area, 0, 0, 0, 0, Emote::None, accion};
}
}  // namespace

TEST(SonidosCombateTest, PegarConLaEspadaSuenaElEspadazo) {
    std::vector<EntityState> antes = {entidad(EntityType::Player, PROPIO, EntityAction::None)};
    std::vector<EntityState> despues = {
            entidad(EntityType::Player, PROPIO, EntityAction::Attacking)};
    EXPECT_EQ(sonidos_combate(antes, despues, AREA, PROPIO, ItemType::Sword),
              std::set<Sonido>{Sonido::Espadazo});
}

TEST(SonidosCombateTest, PicarSuenaElPico) {
    std::vector<EntityState> antes = {entidad(EntityType::Player, PROPIO, EntityAction::None)};
    std::vector<EntityState> despues = {
            entidad(EntityType::Player, PROPIO, EntityAction::Attacking)};
    EXPECT_EQ(sonidos_combate(antes, despues, AREA, PROPIO, ItemType::Pickaxe),
              std::set<Sonido>{Sonido::Pico});
}

TEST(SonidosCombateTest, UnEnemigoHeridoYUnoMuertoSuenanDistinto) {
    std::vector<EntityState> antes = {entidad(EntityType::Orc, 1, EntityAction::None),
                                      entidad(EntityType::Skeleton, 2, EntityAction::Hurt)};
    std::vector<EntityState> despues = {entidad(EntityType::Orc, 1, EntityAction::Hurt),
                                        entidad(EntityType::Skeleton, 2, EntityAction::Dead)};
    EXPECT_EQ(sonidos_combate(antes, despues, AREA, PROPIO, ItemType::Sword),
              (std::set<Sonido>{Sonido::GolpeAcierta, Sonido::MuereEnemigo}));
}

TEST(SonidosCombateTest, UnEsqueletoQueReviveGrune) {
    std::vector<EntityState> antes = {entidad(EntityType::Skeleton, 2, EntityAction::Dead)};
    std::vector<EntityState> despues = {entidad(EntityType::Skeleton, 2, EntityAction::None)};
    EXPECT_EQ(sonidos_combate(antes, despues, AREA, PROPIO, ItemType::Sword),
              std::set<Sonido>{Sonido::Grunido});
}

TEST(SonidosCombateTest, UnaLlamaNuevaSuena) {
    std::vector<EntityState> despues = {entidad(EntityType::Flame, 9, EntityAction::None)};
    EXPECT_EQ(sonidos_combate({}, despues, AREA, PROPIO, ItemType::Sword),
              std::set<Sonido>{Sonido::Llama});
}

TEST(SonidosCombateTest, LoDeOtraAreaYDeOtroJugadorNoSuena) {
    std::vector<EntityState> antes = {entidad(EntityType::Player, 3, EntityAction::None),
                                      entidad(EntityType::Orc, 1, EntityAction::None, "mina-2")};
    std::vector<EntityState> despues = {entidad(EntityType::Player, 3, EntityAction::Hurt),
                                        entidad(EntityType::Orc, 1, EntityAction::Dead, "mina-2")};
    EXPECT_TRUE(sonidos_combate(antes, despues, AREA, PROPIO, ItemType::Sword).empty());
}

TEST(SonidosCombateTest, UnaVetaQueDesapareceSeRompio) {
    DungeonState antes{AREA, {OreDeposit{2, 3, ItemType::Coal}, OreDeposit{5, 5, ItemType::Lapis}}};
    DungeonState despues{AREA, {OreDeposit{5, 5, ItemType::Lapis}}};
    EXPECT_TRUE(se_rompio_una_veta(antes, despues));
}

TEST(SonidosCombateTest, UnaVetaGolpeadaNoSeRompio) {
    DungeonState antes{AREA, {OreDeposit{2, 3, ItemType::Coal}}};
    DungeonState despues{AREA, {OreDeposit{2, 3, ItemType::Coal, 1}}};
    EXPECT_FALSE(se_rompio_una_veta(antes, despues));
}
