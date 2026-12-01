#include "server/game/world/world.h"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "common/map/CabinInterior.h"
#include "server/config/server_config.h"
#include "server/game/characters/enemies/skeleton.h"
#include "server/game/characters/player.h"
#include "server/game/snapshot_builder.h"
#include "server/game/world/dungeon/dungeon.h"
#include "server/game/world/farm/farm.h"
#include "server/game/world/town/town.h"
#include "tests/world_helpers.h"

namespace {

const Position CABIN_POS{4, 4};  // Puerta de la cabaña, en la granja.
const Position DOOR_POS{0, 4};   // Puerta de salida, dentro de la cabaña.

// `beds`: los lugares para camas de la cabaña (para spawn_player)
std::unique_ptr<World> make_world(std::vector<Position> beds = {}) {
    auto cabin = std::make_unique<Cabin>("cabin", make_grid(), DOOR_POS, std::move(beds));
    auto farm = std::make_unique<Farm>("farm", make_grid(), DoorCells{CABIN_POS}, std::move(cabin));
    auto market = std::make_unique<Interior>("market", make_grid(), DOOR_POS);
    auto community_center = std::make_unique<Interior>("community_center", make_grid(), DOOR_POS);
    auto town = std::make_unique<Town>("town", make_grid(), DoorCells{CABIN_POS}, std::move(market),
                                       DoorCells{Position{1, 1}}, std::move(community_center));
    std::vector<std::unique_ptr<DungeonLevel>> levels;
    for (int depth = 0; depth < Dungeon::LEVEL_COUNT; ++depth) {
        levels.push_back(std::make_unique<DungeonLevel>("level", make_grid(), depth));
    }
    return std::make_unique<World>(std::move(farm), std::move(town), Dungeon(std::move(levels)));
}

class WorldTest: public ::testing::Test {
protected:
    // Lo deja caminando al lado de la puerta de la cabaña y la usa.
    void walk_into_the_cabin() {
        player.relocate(farm(), Position{3, 4});
        player.set_direction(Direction::RIGHT);
        world->get_movement().enter_portal(1);
    }

    Farm& farm() { return world->get_farm(); }
    Cabin& cabin() { return world->get_cabin(); }

    std::unique_ptr<World> world = make_world();
    Player& player = world->add_player(std::make_unique<Player>(
            1, Position{0, 0}, world->get_farm(), "jero", 100, 1.0f, 0, 100));
};

TEST_F(WorldTest, FarmLinksBothCabinDoors) {
    ASSERT_TRUE(farm().portal_at(CABIN_POS).has_value());
    EXPECT_EQ(farm().portal_at(CABIN_POS)->target, &cabin());
    ASSERT_TRUE(cabin().portal_at(DOOR_POS).has_value());
    EXPECT_EQ(cabin().portal_at(DOOR_POS)->target, &farm());
}

TEST_F(WorldTest, AddPlayerRegistersItInItsLocation) {
    ASSERT_EQ(farm().get_entities().size(), 1u);
    EXPECT_EQ(farm().get_entities()[0], &player);
    EXPECT_EQ(&world->location_of(1), &farm());
}

TEST_F(WorldTest, RemovePlayerUnregistersIt) {
    world->remove_player(1);
    EXPECT_TRUE(farm().get_entities().empty());
    EXPECT_TRUE(world->get_players().empty());
    world->update(1.0f);
}

TEST_F(WorldTest, UpdateMovesThePlayers) {
    player.set_direction(Direction::DOWN);
    world->update(1.0f);
    EXPECT_EQ(player.get_position(), (Position{0, 1}));
}

TEST_F(WorldTest, FarmUpdateAlsoUpdatesTheCabin) {
    walk_into_the_cabin();
    player.set_direction(Direction::UP);
    world->update(1.0f);
    EXPECT_EQ(player.get_position(), (Position{0, 3}));
}

TEST_F(WorldTest, EnteringTheDoorTravelsToTheCabin) {
    walk_into_the_cabin();
    EXPECT_EQ(&player.get_location(), &cabin());
    EXPECT_EQ(player.get_position(), DOOR_POS);
    EXPECT_TRUE(farm().get_entities().empty());
    EXPECT_EQ(cabin().get_entities().size(), 1u);
}

TEST_F(WorldTest, ArrivingThroughADoorStopsThePlayer) {
    walk_into_the_cabin();
    EXPECT_EQ(player.get_direction(), Direction::NONE);
    world->update(1.0f);
    EXPECT_EQ(&player.get_location(), &cabin());
}

TEST_F(WorldTest, UsingTheCabinDoorReturnsToTheFarm) {
    walk_into_the_cabin();
    world->get_movement().enter_portal(1);
    EXPECT_EQ(&player.get_location(), &farm());
    EXPECT_EQ(player.get_position(), (Position{CABIN_POS.x, CABIN_POS.y + 2}));
}

// --- Pelea: el jugador en (1, 1) del primer nivel, un esqueleto en (2, 1) ---

// Los esqueletos de estos tests no ven a nadie: solo reciben golpes
const std::vector<Creature*> NO_VISITORS;

class CombatTest: public WorldTest {
protected:
    CombatTest() {
        player.relocate(level(), Position{1, 1});
        auto placed = std::make_unique<Skeleton>(1000, Position{2, 1}, level(), NO_VISITORS, 0);
        skeleton = placed.get();
        level().spawn(std::move(placed));
    }

    DungeonLevel& level() { return world->get_dungeon().level(0); }
    int sword_damage() const { return server_config().player.sword_damage; }

    Skeleton* skeleton;
};

// Las monedas que suelta son de quien le dio el último golpe, y se sueltan una sola vez
TEST_F(CombatTest, TheKillingHitTakesTheGoldOfTheEnemy) {
    skeleton->take_damage(skeleton->get_health() - 1);
    int gold = player.get_gold();
    EXPECT_TRUE(world->attack(player, Position{2, 1}));
    EXPECT_FALSE(skeleton->is_alive());
    EXPECT_GE(player.get_gold(), gold);
    EXPECT_LE(player.get_gold(), gold + server_config().enemies.skeleton.loot.gold_max);
}

TEST_F(CombatTest, SnapshotsHaveWhatThePlayerIsDoing) {
    world->attack(player, Position{2, 1});
    Snapshot snapshot = SnapshotBuilder::build(0, *world);
    auto found = std::find_if(snapshot.entities.begin(), snapshot.entities.end(),
                              [](const EntityState& e) { return e.type == EntityType::Player; });
    ASSERT_NE(found, snapshot.entities.end());
    EXPECT_EQ(found->action, EntityAction::Attacking);
}

}  // namespace

namespace {

Cabin make_cabin_with_beds(std::vector<Position> slots) {
    return Cabin("cabin", make_grid(), DOOR_POS, std::move(slots));
}

TEST(CabinBedsTest, BedsAreGivenInTheOrderOfTheSlots) {
    Cabin cabin = make_cabin_with_beds({Position{1, 1}, Position{3, 1}});
    EXPECT_EQ(cabin.assign_bed(5), (Position{1, 1}));
    EXPECT_EQ(cabin.assign_bed(2), (Position{3, 1}));
    EXPECT_EQ(cabin.get_beds().size(), 2u);
}

TEST(CabinBedsTest, APlayerThatComesBackKeepsItsBed) {
    Cabin cabin = make_cabin_with_beds({Position{1, 1}, Position{3, 1}});
    cabin.assign_bed(5);
    cabin.assign_bed(2);
    EXPECT_EQ(cabin.assign_bed(5), (Position{1, 1}));
    EXPECT_EQ(cabin.get_beds().size(), 2u);
}

TEST(CabinBedsTest, WithoutFreeSlotsAssigningABedThrows) {
    Cabin cabin = make_cabin_with_beds({Position{1, 1}});
    cabin.assign_bed(5);
    EXPECT_THROW(cabin.assign_bed(6), std::logic_error);
}

// --- Los que se van y vuelven ---

// Mundo con dos camas, sin jugadores: entran con spawn_player.
class ReturningPlayerTest: public ::testing::Test {
protected:
    std::unique_ptr<World> world = make_world({Position{1, 1}, Position{3, 1}});

    Player& player() { return *world->find_player(1); }
    // Termina el día y arranca el siguiente: despiertan todos
    void end_the_day() {
        world->update(world->get_clock().get_day_seconds() + 1);
        world->start_new_day();
    }
};

TEST_F(ReturningPlayerTest, OnlyOnTheBlanketIsInBedNotBehindTheHeadboard) {
    world->spawn_player(1, "jero");
    Cabin& cabin = world->get_cabin();
    player().relocate(cabin, Position{1, 1 + stardew::maps::BED_HEAD_HEIGHT});
    EXPECT_TRUE(cabin.is_in_bed(player()));
    player().relocate(cabin, Position{1, 1});
    EXPECT_FALSE(cabin.is_in_bed(player()));
}

TEST_F(ReturningPlayerTest, WhoComesBackKeepsWhatItHadAndWakesInItsBed) {
    world->spawn_player(1, "jero");
    player().add_gold(30);
    player().receive(ItemType::Egg, 3);
    int gold = player().get_gold();
    player().relocate(world->get_farm(), Position{1, 1});
    world->remove_player(1);
    world->spawn_player(1, "jero");
    ASSERT_NE(world->find_player(1), nullptr);
    EXPECT_EQ(player().get_gold(), gold);
    EXPECT_EQ(player().count(ItemType::Egg), 3);
    EXPECT_EQ(&player().get_location(), &world->get_cabin());
    EXPECT_EQ(world->get_cabin().get_entities().size(), 1u);
}

// --- Guardar y retomar la partida ---

TEST_F(ReturningPlayerTest, TheSavedGameHasTheDayAndEveryoneWhoPlayed) {
    world->spawn_player(1, "jero");
    player().add_gold(10);
    int gold = player().get_gold();
    world->remove_player(1);
    end_the_day();
    SavedGame saved = world->saved();
    EXPECT_EQ(saved.day, 2);
    ASSERT_EQ(saved.players.count(1), 1u);
    EXPECT_EQ(saved.players.at(1).gold, gold);
}

TEST_F(ReturningPlayerTest, UpdateTellsWhenTheDayEndsAndTheNextOneWaits) {
    EXPECT_FALSE(world->update(1.0f));
    EXPECT_TRUE(world->update(world->get_clock().get_day_seconds()));
    // Queda en las 2:00 del mismo día hasta start_new_day
    EXPECT_EQ(world->get_clock().get_day(), 1);
    EXPECT_FLOAT_EQ(world->get_clock().get_minute_of_day(), 1200.0f);
    world->start_new_day();
    EXPECT_EQ(world->get_clock().get_day(), 2);
    EXPECT_FLOAT_EQ(world->get_clock().get_minute_of_day(), 0.0f);
}


TEST(PendingRewardTest, AppliesToConnectedAwayAndStoredPlayersButNotLaterJoiners) {
    auto custom_world =
            make_world({Position{1, 1}, Position{3, 1}, Position{5, 1}, Position{7, 1}});
    SavedPlayer stored_player{200, 100, 100, {}};
    custom_world->restore(SavedGame{1, custom_world->get_farm().saved(), {{4, stored_player}}});

    custom_world->spawn_player(1, "jero");   // conectado
    custom_world->spawn_player(2, "martu");  // se desconecta antes del premio
    custom_world->remove_player(2);

    custom_world->add_pending_reward(0b10);

    // 1. Conectado al momento del premio
    ASSERT_NE(custom_world->find_player(1), nullptr);
    EXPECT_TRUE(custom_world->find_player(1)->has_pending());
    EXPECT_EQ(custom_world->find_player(1)->take_pending(), 0b10u);

    // 2. Desconectado (away) al momento del premio: lo cobra al volver
    custom_world->spawn_player(2, "martu");
    ASSERT_NE(custom_world->find_player(2), nullptr);
    EXPECT_TRUE(custom_world->find_player(2)->has_pending());
    EXPECT_EQ(custom_world->find_player(2)->take_pending(), 0b10u);

    // 3. Guardado (stored) que todavía no había entrado: lo cobra al entrar
    custom_world->spawn_player(4, "sofi");
    ASSERT_NE(custom_world->find_player(4), nullptr);
    EXPECT_TRUE(custom_world->find_player(4)->has_pending());
    EXPECT_EQ(custom_world->find_player(4)->take_pending(), 0b10u);

    // 4. Jugador nuevo que entra después de completarse el set: no cobra
    custom_world->spawn_player(3, "pato");
    ASSERT_NE(custom_world->find_player(3), nullptr);
    EXPECT_FALSE(custom_world->find_player(3)->has_pending());
    EXPECT_EQ(custom_world->find_player(3)->take_pending(), 0u);
}

}  // namespace
