#include "server/persistence/toml_saves.h"

#include <memory>

#include <gtest/gtest.h>

#include "common/game_dto.h"
#include "common/map/persistence/MapRepository.h"
#include "server/game/characters/player.h"
#include "server/game/commands/player_community.h"
#include "server/game/world/world.h"
#include "server/game/world/world_builder.h"

namespace {

SavedGame sample_game() {
    SavedGame game;
    game.day = 4;
    game.completed_bundles = bundle_bit(BundleId::Metals) | bundle_bit(BundleId::Combat);
    game.combat[1] = SavedCombat{2, false, true, false, true};
    SavedPlayer player;
    player.gold = 120;
    player.health = 90;
    player.energy = 80;
    player.pending = bundle_bit(BundleId::Crops);
    player.reward_pack = {{ItemType::PotatoSeeds, 5}, {ItemType::PumpkinSeeds, 5}};
    player.max_health = 125;
    player.max_energy = 250;
    game.players[1] = player;
    return game;
}

}  // namespace

TEST(TomlSavesTest, CommunityFieldsSurviveARoundTrip) {
    SavedGame game = sample_game();
    EXPECT_EQ(saved_game_from_toml(saved_game_to_toml(game)), game);
}

TEST(TomlSavesTest, OldSaveWithoutCommunityFieldsLoadsWithDefaults) {
    toml::table table = saved_game_to_toml(sample_game());
    table.erase("completed_bundles");
    table.erase("combat");
    toml::table* player = table["players"].as_array()->front().as_table();
    player->erase("pending");
    player->erase("reward_pack");
    player->erase("max_health");
    player->erase("max_energy");

    SavedGame loaded = saved_game_from_toml(table);

    EXPECT_EQ(loaded.completed_bundles, 0u);
    EXPECT_TRUE(loaded.combat.empty());
    const SavedPlayer& restored = loaded.players.at(1);
    EXPECT_EQ(restored.pending, 0u);
    EXPECT_TRUE(restored.reward_pack.empty());
    EXPECT_EQ(restored.max_health, 0);
    EXPECT_EQ(restored.max_energy, 0);
    EXPECT_EQ(restored.gold, 120);
}

TEST(TomlSavesTest, PlayerStatsPendingAndRewardPackSurviveSaveAndLoadOfAWorld) {
    stardew::maps::TomlMapRepository repo;
    stardew::maps::MapDefinition map = repo.loadMap(TALLER_MAPS_DIR "/examples/basic_valid.toml");

    std::unique_ptr<World> world = build_world(map);
    world->spawn_player(1, "santi");
    Player* player = world->find_player(1);
    ASSERT_NE(player, nullptr);
    player->boost_max_stats(0.25f);
    player->add_pending(bundle_bit(BundleId::Crops));
    player->reward_pack().add(ItemType::PotatoSeeds, 3);
    const int max_health = player->get_max_health();
    const int max_energy = player->get_max_energy();

    SavedGame loaded = saved_game_from_toml(saved_game_to_toml(world->saved()));

    std::unique_ptr<World> reloaded = build_world(map);
    reloaded->restore(loaded);
    reloaded->spawn_player(1, "santi");
    Player* back = reloaded->find_player(1);
    ASSERT_NE(back, nullptr);
    EXPECT_EQ(back->get_max_health(), max_health);
    EXPECT_EQ(back->get_max_energy(), max_energy);
    EXPECT_TRUE(back->has_pending());
    EXPECT_EQ(back->reward_pack().count(ItemType::PotatoSeeds), 3);
}
