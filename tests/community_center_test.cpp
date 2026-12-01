#include "server/game/community/community_center.h"

#include <memory>
#include <string>
#include <vector>
#include <variant>
#include <cmath>

#include <gtest/gtest.h>

#include "common/game_dto.h"
#include "common/map/persistence/MapRepository.h"
#include "server/config/server_config.h"
#include "server/consts.h"
#include "server/game/characters/animals/animal_kind.h"
#include "server/game/characters/player.h"
#include "server/game/commerce/market.h"
#include "server/game/world/world.h"
#include "server/game/world/world_builder.h"
#include "tests/fake_game_context.h"
#include "server/game/characters/enemies/orc.h"
#include "server/game/characters/enemies/skeleton.h"
#include "server/game/characters/enemies/skull.h"
#include "server/game/characters/enemies/vampire.h"


namespace {

namespace maps = stardew::maps;

maps::MapDefinition valid_map() {
    maps::TomlMapRepository repo;
    return repo.loadMap(TALLER_MAPS_DIR "/examples/basic_valid.toml");
}

class CommunityCenterTest: public ::testing::Test {
protected:
    maps::MapDefinition map = valid_map();
    std::unique_ptr<World> world = build_world(map);
    Market market = build_market(map, *world);
    FakeGameContext context;
    CommunityCenter center = build_community_center(*world, market, context);

    Player& spawn_in_center(uint32_t id, const std::string& name, const Position& cell) {
        world->spawn_player(id, name);
        Player* player = world->find_player(id);
        Interior& interior = world->get_town().get_community_center();
        player->relocate(interior, cell);
        player->place_at(center_of(cell));
        return *player;
    }

    std::string last_system_message_to(uint32_t player_id) const {
        for (auto it = context.sent.rbegin(); it != context.sent.rend(); ++it) {
            if (it->first == player_id) {
                if (const auto* chat = std::get_if<ChatMessage>(&it->second)) {
                    if (chat->kind == ChatKind::System) {
                        return chat->text;
                    }
                }
            }
        }
        return "";
    }
};

}  // namespace

TEST_F(CommunityCenterTest, MissingItemsReportsWhatIsNeededAndDoesNotConsume) {
    // Puesto de metales en (12, 4)
    Player& p = spawn_in_center(1, "santi", Position{12, 6});
    p.receive(ItemType::Coal, 6);

    center.donate(p).apply(p, context, server_config().energy.talk);

    EXPECT_FALSE(center.is_completed(BundleId::Metals));
    EXPECT_EQ(p.count(ItemType::Coal), 6);
    std::string msg = last_system_message_to(1);
    EXPECT_NE(msg.find("4 carbón"), std::string::npos);
    EXPECT_NE(msg.find("7 lapislázuli"), std::string::npos);
}

TEST_F(CommunityCenterTest, MetalsBundleCompletesAndAwardsConfiguredGold) {
    Player& p = spawn_in_center(1, "santi", Position{12, 6});
    const auto& cfg = server_config().community;
    int initial_gold = p.get_gold();
    p.receive(ItemType::Coal, static_cast<uint8_t>(cfg.coal));
    p.receive(ItemType::Lapis, static_cast<uint8_t>(cfg.lapis));
    p.receive(ItemType::Silver, static_cast<uint8_t>(cfg.silver));
    p.receive(ItemType::GoldOre, static_cast<uint8_t>(cfg.gold_ore));

    center.donate(p).apply(p, context, server_config().energy.talk);

    EXPECT_TRUE(center.is_completed(BundleId::Metals));
    EXPECT_EQ(p.count(ItemType::Coal), 0);
    EXPECT_EQ(p.get_gold(), initial_gold + cfg.metals_gold);
}

TEST_F(CommunityCenterTest, CropsBundleAcceptsMixedIncredibleAndPerfectQualities) {
    // Puesto de cultivos en (4, 4). 4 herramientas + 5 slots libres = 5 pilas exactas.
    Player& p = spawn_in_center(1, "santi", Position{4, 5});
    p.receive(ItemType::Strawberry, 2, ItemQuality::Incredible);
    p.receive(ItemType::Strawberry, 1, ItemQuality::Perfect);
    p.receive(ItemType::Scallion, 3, ItemQuality::Incredible);
    p.receive(ItemType::Potato, 3, ItemQuality::Perfect);
    p.receive(ItemType::Pumpkin, 3, ItemQuality::Incredible);

    center.donate(p).apply(p, context, server_config().energy.talk);

    EXPECT_TRUE(center.is_completed(BundleId::Crops));
    EXPECT_EQ(p.count(ItemType::Strawberry, ItemQuality::Incredible), 0);
    EXPECT_EQ(p.count(ItemType::Strawberry, ItemQuality::Perfect), 0);
    const uint8_t reward = static_cast<uint8_t>(server_config().community.seeds_reward);
    EXPECT_EQ(p.count(ItemType::StrawberrySeeds), reward);
    EXPECT_EQ(p.count(ItemType::ScallionSeeds), reward);
    EXPECT_EQ(p.count(ItemType::PotatoSeeds), reward);
    EXPECT_EQ(p.count(ItemType::PumpkinSeeds), reward);
}

TEST_F(CommunityCenterTest, CropsBundleSendsOverflowSeedsToRewardPackWhenInventoryIsFull) {
    Player& p1 = spawn_in_center(1, "santi", Position{4, 5});
    p1.receive(ItemType::Strawberry, 3, ItemQuality::Perfect);
    p1.receive(ItemType::Scallion, 3, ItemQuality::Perfect);
    p1.receive(ItemType::Potato, 3, ItemQuality::Perfect);
    p1.receive(ItemType::Pumpkin, 3, ItemQuality::Perfect);

    world->spawn_player(2, "jero");
    Player* p2 = world->find_player(2);
    ASSERT_NE(p2, nullptr);
    // 4 herramientas + 4 ítems distintos = 8 slots ocupados; queda 1 solo slot libre
    p2->receive(ItemType::Milk, 1);
    p2->receive(ItemType::Egg, 1);
    p2->receive(ItemType::Coal, 1);
    p2->receive(ItemType::Lapis, 1);

    center.donate(p1).apply(p1, context, server_config().energy.talk);

    EXPECT_TRUE(center.is_completed(BundleId::Crops));
    const uint8_t reward = static_cast<uint8_t>(server_config().community.seeds_reward);
    EXPECT_EQ(p2->count(ItemType::StrawberrySeeds), reward);
    EXPECT_EQ(p2->reward_pack().count(ItemType::StrawberrySeeds), 0);
    EXPECT_EQ(p2->reward_pack().count(ItemType::ScallionSeeds), reward);
    EXPECT_EQ(p2->reward_pack().count(ItemType::PotatoSeeds), reward);
    EXPECT_EQ(p2->reward_pack().count(ItemType::PumpkinSeeds), reward);
}

TEST_F(CommunityCenterTest, MoneyBundleRequiresStrictlyMoreThanTenThousandGold) {
    // Puesto de dinero en (16, 8)
    Player& p = spawn_in_center(1, "santi", Position{15, 8});
    const int req = server_config().community.money;

    // 9.999 -> rechaza
    p.add_gold(9999 - p.get_gold());
    center.donate(p).apply(p, context, server_config().energy.talk);
    EXPECT_FALSE(center.is_completed(BundleId::Money));
    EXPECT_EQ(p.get_gold(), 9999);

    // 10.000 exactos -> rechaza (tiene que tener MÁS de 10.000)
    p.add_gold(1);
    ASSERT_EQ(p.get_gold(), req);
    center.donate(p).apply(p, context, server_config().energy.talk);
    EXPECT_FALSE(center.is_completed(BundleId::Money));
    EXPECT_EQ(p.get_gold(), req);

    // 10.001 -> acepta y deja 1 moneda
    p.add_gold(1);
    center.donate(p).apply(p, context, server_config().energy.talk);
    EXPECT_TRUE(center.is_completed(BundleId::Money));
    EXPECT_EQ(p.get_gold(), 1);
}

TEST_F(CommunityCenterTest, AnimalsBundleGrantsAnimalsOrGoldIfFarmIsFull) {
    // Puesto de animales en (1, 8)
    Player& p = spawn_in_center(1, "santi", Position{2, 8});
    const auto& cfg = server_config().community;
    p.receive(ItemType::Milk, static_cast<uint8_t>(cfg.milk));
    p.receive(ItemType::Egg, static_cast<uint8_t>(cfg.eggs));

    int cows_before = world->get_farm().count_animals(AnimalKind::Cow);
    int chickens_before = world->get_farm().count_animals(AnimalKind::Chicken);

    center.donate(p).apply(p, context, server_config().energy.talk);

    EXPECT_TRUE(center.is_completed(BundleId::Animals));
    EXPECT_EQ(world->get_farm().count_animals(AnimalKind::Cow), cows_before + 1);
    EXPECT_EQ(world->get_farm().count_animals(AnimalKind::Chicken), chickens_before + 2);
}

TEST_F(CommunityCenterTest, AnimalsBundlePaysPurchasePriceWhenFarmAtMaxCapacity) {
    Farm& farm = world->get_farm();
    while (farm.add_animal(AnimalKind::Cow, Position{0, 0})) {}
    while (farm.add_animal(AnimalKind::Chicken, Position{0, 0})) {}

    Player& p = spawn_in_center(1, "santi", Position{2, 8});
    const auto& cfg = server_config().community;
    int gold_before = p.get_gold();
    p.receive(ItemType::Milk, static_cast<uint8_t>(cfg.milk));
    p.receive(ItemType::Egg, static_cast<uint8_t>(cfg.eggs));

    center.donate(p).apply(p, context, server_config().energy.talk);

    int expected_gold = gold_before + server_config().animals.cow.price +
                        2 * server_config().animals.chicken.price;
    EXPECT_EQ(p.get_gold(), expected_gold);
}

TEST_F(CommunityCenterTest, DisconnectedPlayerReceivesRewardUponRejoining) {
    Player& p1 = spawn_in_center(1, "santi", Position{12, 6});
    world->spawn_player(2, "jero");
    world->remove_player(2);  // pasa a away

    const auto& cfg = server_config().community;
    p1.receive(ItemType::Coal, static_cast<uint8_t>(cfg.coal));
    p1.receive(ItemType::Lapis, static_cast<uint8_t>(cfg.lapis));
    p1.receive(ItemType::Silver, static_cast<uint8_t>(cfg.silver));
    p1.receive(ItemType::GoldOre, static_cast<uint8_t>(cfg.gold_ore));

    center.donate(p1).apply(p1, context, server_config().energy.talk);

    // Reconectamos al jugador 2 y cobramos pendientes (como hace el tick de Game)
    world->spawn_player(2, "jero");
    Player* p2 = world->find_player(2);
    ASSERT_NE(p2, nullptr);
    int gold_before_claim = p2->get_gold();
    EXPECT_TRUE(p2->has_pending());

    center.claim_pending(*p2);

    EXPECT_FALSE(p2->has_pending());
    EXPECT_EQ(p2->get_gold(), gold_before_claim + cfg.metals_gold);
}

TEST_F(CommunityCenterTest, CompleteBundleAwardsOnceAndCompletingAllBroadcastsGameCompleted) {
    world->spawn_player(1, "santi");
    Player* p = world->find_player(1);
    ASSERT_NE(p, nullptr);

    EXPECT_TRUE(center.complete_bundle(*p, BundleId::Metals));
    EXPECT_FALSE(center.complete_bundle(*p, BundleId::Metals));

    for (BundleId id: {BundleId::Crops, BundleId::Animals, BundleId::Money, BundleId::Combat}) {
        EXPECT_TRUE(center.complete_bundle(*p, id));
    }
    EXPECT_TRUE(center.is_all_completed());

    int game_completed_count = 0;
    for (const GameMessage& msg: context.broadcasted) {
        if (std::holds_alternative<GameCompleted>(msg)) {
            ++game_completed_count;
        }
    }
    EXPECT_EQ(game_completed_count, 1);
}

TEST_F(CommunityCenterTest, SendStateAndCompletionDeliverIndividualCommunityStateViaSendTo) {
    Player& p1 = spawn_in_center(1, "santi", Position{12, 6});
    world->spawn_player(2, "jero");

    center.send_state(1);
    ASSERT_FALSE(context.sent.empty());
    ASSERT_TRUE(std::holds_alternative<CommunityState>(context.sent.back().second));
    const auto& initial = std::get<CommunityState>(context.sent.back().second);
    ASSERT_EQ(initial.bundles.size(), 5u);
    EXPECT_FALSE(initial.bundles[0].completed);

    context.sent.clear();
    EXPECT_TRUE(center.complete_bundle(p1, BundleId::Metals));

    int received_by_p1 = 0;
    int received_by_p2 = 0;
    for (const auto& [target_id, msg]: context.sent) {
        if (const auto* state = std::get_if<CommunityState>(&msg)) {
            EXPECT_TRUE(state->bundles[static_cast<std::size_t>(BundleId::Metals)].completed);
            EXPECT_FALSE(state->bundles[static_cast<std::size_t>(BundleId::Crops)].completed);
            if (target_id == 1) {
                ++received_by_p1;
            } else if (target_id == 2) {
                ++received_by_p2;
            }
        }
    }
    EXPECT_EQ(received_by_p1, 1);
    EXPECT_EQ(received_by_p2, 1);
}

TEST_F(CommunityCenterTest, CropsOverflowSpawnsParcelAtCabinDoorAndPickUpMovesToInventory) {
    Player& p = spawn_in_center(1, "santi", Position{12, 6});
    const uint8_t max_stack = server_config().inventory.max_stack;
    const int seeds_reward = server_config().community.seeds_reward;
    const uint8_t last_slot = static_cast<uint8_t>(ServerConstants::PLAYER_INVENTORY_SIZE - 1);

    // Llenar todos los slots disponibles (descontando herramientas iniciales) y liberar 1 al final.
    while (p.receive(ItemType::Milk, max_stack) == 0) {}
    p.select_inventory_slot(last_slot);
    p.remove_selected(max_stack);

    ASSERT_TRUE(center.complete_bundle(p, BundleId::Crops));

    // 1er tipo de semilla entra en el slot libre; los otros 3 quedan en el paquete de la granja.
    EXPECT_EQ(p.count(ItemType::StrawberrySeeds), seeds_reward);
    EXPECT_EQ(p.count(ItemType::ScallionSeeds), 0);
    EXPECT_EQ(p.count(ItemType::PotatoSeeds), 0);
    EXPECT_EQ(p.count(ItemType::PumpkinSeeds), 0);
    EXPECT_EQ(p.reward_pack().count(ItemType::ScallionSeeds), seeds_reward);
    EXPECT_EQ(p.reward_pack().count(ItemType::PotatoSeeds), seeds_reward);
    EXPECT_EQ(p.reward_pack().count(ItemType::PumpkinSeeds), seeds_reward);

    const Position parcel_cell = world->get_farm().reward_parcel_cell();
    auto last_parcel_sent = [&]() -> std::optional<RewardParcelState> {
        for (auto it = context.sent.rbegin(); it != context.sent.rend(); ++it) {
            if (it->first == 1) {
                if (const auto* parcel = std::get_if<RewardParcelState>(&it->second)) {
                    return *parcel;
                }
            }
        }
        return std::nullopt;
    };

    std::optional<RewardParcelState> parcel = last_parcel_sent();
    ASSERT_TRUE(parcel.has_value());
    EXPECT_TRUE(parcel->present);
    EXPECT_EQ(parcel->areaId, world->get_farm().get_name());
    EXPECT_EQ(parcel->x, static_cast<uint16_t>(parcel_cell.x));
    EXPECT_EQ(parcel->y, static_cast<uint16_t>(parcel_cell.y));

    // Parar al jugador junto al paquete en la granja.
    p.relocate(world->get_farm(), parcel_cell);
    p.place_at(center_of(parcel_cell));

    // Sin espacio libre: avisa que no entra, no mueve nada y mantiene el paquete.
    EXPECT_TRUE(center.pick_up_parcel(p).apply(p, context, 0));
    EXPECT_EQ(last_system_message_to(1), ServerConstants::REWARD_PARCEL_NO_ROOM);
    EXPECT_EQ(p.count(ItemType::ScallionSeeds), 0);
    EXPECT_EQ(p.reward_pack().count(ItemType::ScallionSeeds), seeds_reward);

    // Liberar 1 slot: retiro parcial de un tipo de semilla, avisa que queda resto y sigue presente.
    p.select_inventory_slot(last_slot);
    p.remove_selected(max_stack);
    EXPECT_TRUE(center.pick_up_parcel(p).apply(p, context, 0));
    EXPECT_EQ(last_system_message_to(1), ServerConstants::REWARD_PARCEL_PARTIAL);
    EXPECT_EQ(p.count(ItemType::ScallionSeeds), seeds_reward);
    EXPECT_EQ(p.reward_pack().count(ItemType::ScallionSeeds), 0);
    EXPECT_EQ(p.reward_pack().count(ItemType::PotatoSeeds), seeds_reward);
    EXPECT_EQ(p.reward_pack().count(ItemType::PumpkinSeeds), seeds_reward);
    parcel = last_parcel_sent();
    ASSERT_TRUE(parcel.has_value());
    EXPECT_TRUE(parcel->present);

    // Liberar 2 slots más: retira las semillas restantes y desaparece el paquete.
    p.select_inventory_slot(static_cast<uint8_t>(last_slot - 1));
    p.remove_selected(max_stack);
    p.select_inventory_slot(static_cast<uint8_t>(last_slot - 2));
    p.remove_selected(max_stack);
    EXPECT_TRUE(center.pick_up_parcel(p).apply(p, context, 0));
    EXPECT_EQ(p.count(ItemType::PotatoSeeds), seeds_reward);
    EXPECT_EQ(p.count(ItemType::PumpkinSeeds), seeds_reward);
    EXPECT_EQ(p.reward_pack().count(ItemType::PotatoSeeds), 0);
    EXPECT_EQ(p.reward_pack().count(ItemType::PumpkinSeeds), 0);

    parcel = last_parcel_sent();
    ASSERT_TRUE(parcel.has_value());
    EXPECT_FALSE(parcel->present);
}

TEST_F(CommunityCenterTest, CombatMilestonesCompleteBundleAndResendLocationData) {
    Player& p = spawn_in_center(1, "santi", Position{12, 6});
    context.tracked_player = &p;
    const int base_hp = p.get_max_health();
    const int base_en = p.get_max_energy();

    // 1. 3 esqueletos en salas seguidas (pisos 0, 1 y 2)
    for (int depth = 0; depth < 3; ++depth) {
        DungeonLevel& level = world->get_dungeon().level(depth);
        Position cell{5, 5};
        p.relocate(level, cell);
        p.place_at(center_of(cell));
        center.update_combat();

        level.spawn(std::make_unique<Skeleton>(level.new_enemy_id(), cell, level,
                                               level.get_visitors(), 42));
        while (world->attack(p, cell)) {
            p.update(server_config().player.attack_cooldown + 0.1f);
        }
        for (const World::EnemyKill& kill: world->drain_kills()) {
            center.on_enemy_killed(kill);
        }
    }
    EXPECT_FALSE(center.is_completed(BundleId::Combat));

    // 2. 2 vampiros de una pareja
    {
        DungeonLevel& level = world->get_dungeon().level(3);
        Position cell{6, 6};
        p.relocate(level, cell);
        p.place_at(center_of(cell));
        center.update_combat();

        auto vamp = std::make_unique<Vampire>(level.new_enemy_id(), cell, level,
                                              level.get_visitors(), VampireKind::Vampire, 1);
        auto vampiress = std::make_unique<Vampire>(level.new_enemy_id(), cell, level,
                                                   level.get_visitors(), VampireKind::Vampiress, 2);
        vamp->pair_with(*vampiress);
        level.spawn(std::move(vamp));
        level.spawn(std::move(vampiress));

        for (int i = 0; i < 2; ++i) {
            while (world->attack(p, cell)) {
                p.update(server_config().player.attack_cooldown + 0.1f);
            }
            for (const World::EnemyKill& kill: world->drain_kills()) {
                center.on_enemy_killed(kill);
            }
        }
    }
    EXPECT_FALSE(center.is_completed(BundleId::Combat));

    // 3. 4 orcos de un grupo
    {
        DungeonLevel& level = world->get_dungeon().level(4);
        Position cell{7, 7};
        p.relocate(level, cell);
        p.place_at(center_of(cell));
        center.update_combat();

        const uint32_t gid = level.new_group_id();
        for (int i = 0; i < 4; ++i) {
            auto orc = std::make_unique<Orc>(level.new_enemy_id(), cell, level,
                                             level.get_visitors(), static_cast<uint32_t>(10 + i));
            orc->set_group_id(gid);
            level.spawn(std::move(orc));
        }
        for (int i = 0; i < 4; ++i) {
            while (world->attack(p, cell)) {
                p.update(server_config().player.attack_cooldown + 0.1f);
            }
            for (const World::EnemyKill& kill: world->drain_kills()) {
                center.on_enemy_killed(kill);
            }
        }
    }
    EXPECT_FALSE(center.is_completed(BundleId::Combat));

    // 4. Sobrevivir a sala con calavera sin daño
    {
        DungeonLevel& level = world->get_dungeon().level(5);
        Position cell{8, 8};
        level.spawn(std::make_unique<Skull>(level.new_enemy_id(), Position{10, 8}, level,
                                            level.get_visitors(), FlameKind::Blue, 99));
        p.relocate(level, cell);
        p.place_at(center_of(cell));
        center.update_combat();

        DungeonLevel& next = world->get_dungeon().level(6);
        p.relocate(next, cell);
        p.place_at(center_of(cell));
        center.update_combat();
    }

    EXPECT_TRUE(center.is_completed(BundleId::Combat));
    EXPECT_EQ(p.get_max_health(), static_cast<int>(std::lround(base_hp * 1.25f)));
    EXPECT_EQ(p.get_max_energy(), static_cast<int>(std::lround(base_en * 1.25f)));

    std::optional<LocationData> loc;
    for (const auto& [id, msg]: context.sent) {
        if (id == 1) {
            if (const auto* l = std::get_if<LocationData>(&msg)) {
                loc = *l;
            }
        }
    }
    ASSERT_TRUE(loc.has_value());
    EXPECT_EQ(loc->maxHealth, static_cast<uint16_t>(p.get_max_health()));
    EXPECT_EQ(loc->maxEnergy, static_cast<uint16_t>(p.get_max_energy()));
}

TEST_F(CommunityCenterTest, BrokenSkeletonStreakAndDamagedSkullRoomResetProgress) {
    Player& p = spawn_in_center(1, "santi", Position{12, 6});

    for (int depth: {0, 1, 2}) {
        DungeonLevel& level = world->get_dungeon().level(depth);
        Position cell{5, 5};
        p.relocate(level, cell);
        p.place_at(center_of(cell));
        center.update_combat();
        if (depth != 1) {
            level.spawn(std::make_unique<Skeleton>(level.new_enemy_id(), cell, level,
                                                   level.get_visitors(), 11));
            while (world->attack(p, cell)) {
                p.update(server_config().player.attack_cooldown + 0.1f);
            }
            for (const World::EnemyKill& kill: world->drain_kills()) {
                center.on_enemy_killed(kill);
            }
        }
    }

    auto last_state = [&]() -> std::optional<CommunityState> {
        std::optional<CommunityState> out;
        for (const auto& [id, msg]: context.sent) {
            if (id == 1) {
                if (const auto* s = std::get_if<CommunityState>(&msg)) {
                    out = *s;
                }
            }
        }
        return out;
    };

    std::optional<CommunityState> after_streak = last_state();
    ASSERT_TRUE(after_streak.has_value());
    EXPECT_EQ(after_streak->combat.skeletonStreak, 1);

    DungeonLevel& skull_level = world->get_dungeon().level(3);
    Position cell{6, 6};
    skull_level.spawn(std::make_unique<Skull>(skull_level.new_enemy_id(), Position{8, 6},
                                              skull_level, skull_level.get_visitors(),
                                              FlameKind::Blue, 55));
    p.relocate(skull_level, cell);
    p.place_at(center_of(cell));
    center.update_combat();
    p.take_damage(5);
    center.update_combat();

    DungeonLevel& next_level = world->get_dungeon().level(4);
    p.relocate(next_level, cell);
    p.place_at(center_of(cell));
    center.update_combat();

    std::optional<CommunityState> state = last_state();
    ASSERT_TRUE(state.has_value());
    EXPECT_EQ(state->combat.skeletonStreak, 0);
    EXPECT_FALSE(state->combat.skullSurvived);
    EXPECT_FALSE(center.is_completed(BundleId::Combat));
}