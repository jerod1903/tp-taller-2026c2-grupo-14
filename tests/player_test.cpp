#include "server/game/characters/player.h"

#include <stdexcept>
#include <vector>

#include <gtest/gtest.h>

#include "server/config/server_config.h"
#include "server/consts.h"
#include "server/game/characters/enemies/skeleton.h"
#include "tests/world_helpers.h"

namespace {

constexpr int GOLD = 100;
constexpr int ENERGY = 50;

class PlayerTest: public ::testing::Test {
protected:
    TestLocation location;
    Player player{1, Position{0, 0}, location, "jero", 100, 1.0f, GOLD, ENERGY};
};

}  // namespace

TEST_F(PlayerTest, TakeRemovesFromItsInventory) {
    player.receive(ItemType::Milk, 4);
    player.take(ItemType::Milk, 3);
    EXPECT_EQ(player.count(ItemType::Milk), 1);
}

TEST_F(PlayerTest, TakeRemovesAnyQuality) {
    player.receive(ItemType::Potato, 2, ItemQuality::Perfect);
    player.receive(ItemType::Potato, 1);
    player.take(ItemType::Potato, 3);
    EXPECT_EQ(player.count(ItemType::Potato), 0);
}

TEST_F(PlayerTest, TakingMoreThanItHasThrows) {
    EXPECT_THROW(player.take(ItemType::Milk, 1), std::invalid_argument);
}

TEST_F(PlayerTest, RoomForComesFromItsInventory) {
    Inventory with_tools(ServerConstants::PLAYER_INVENTORY_SIZE, {{ItemType::Pickaxe, 1},
                                                                  {ItemType::WateringCan, 1},
                                                                  {ItemType::Shovel, 1},
                                                                  {ItemType::Sword, 1}});
    EXPECT_EQ(player.room_for(ItemType::Milk), with_tools.room_for(ItemType::Milk));
}

TEST_F(PlayerTest, ReceivingAHitLeavesItHurtForAWhile) {
    player.take_damage(1);
    EXPECT_EQ(player.action(), EntityAction::Hurt);
    player.update(server_config().player.hurt_time);
    EXPECT_EQ(player.action(), EntityAction::None);
}

TEST_F(PlayerTest, StrikingLeavesItAttackingForAWhile) {
    std::vector<Creature*> nobody;
    Skeleton skeleton(1, Position{1, 0}, location, nobody, 1);
    ASSERT_TRUE(player.strike(skeleton).has_value());
    EXPECT_EQ(player.action(), EntityAction::Attacking);
    player.update(server_config().player.attack_time);
    EXPECT_EQ(player.action(), EntityAction::None);
}

TEST_F(PlayerTest, BeingHurtShowsOverAttacking) {
    std::vector<Creature*> nobody;
    Skeleton skeleton(1, Position{1, 0}, location, nobody, 1);
    player.strike(skeleton);
    player.take_damage(1);
    EXPECT_EQ(player.action(), EntityAction::Hurt);
}

TEST_F(PlayerTest, SpendGoldChecksBalanceAndPositiveAmount) {
    EXPECT_FALSE(player.spend_gold(0));
    EXPECT_FALSE(player.spend_gold(-10));
    EXPECT_FALSE(player.spend_gold(GOLD + 1));
    EXPECT_EQ(player.get_gold(), GOLD);

    EXPECT_TRUE(player.spend_gold(40));
    EXPECT_EQ(player.get_gold(), GOLD - 40);
}

TEST_F(PlayerTest, CountAndTakeByExactQuality) {
    player.receive(ItemType::Strawberry, 2, ItemQuality::Incredible);
    player.receive(ItemType::Strawberry, 1, ItemQuality::Perfect);
    player.receive(ItemType::Strawberry, 4, ItemQuality::Base);

    EXPECT_EQ(player.count(ItemType::Strawberry, ItemQuality::Incredible), 2);
    EXPECT_EQ(player.count(ItemType::Strawberry, ItemQuality::Perfect), 1);
    EXPECT_THROW(player.take(ItemType::Strawberry, ItemQuality::Perfect, 2), std::invalid_argument);

    player.take(ItemType::Strawberry, ItemQuality::Incredible, 2);
    EXPECT_EQ(player.count(ItemType::Strawberry, ItemQuality::Incredible), 0);
    EXPECT_EQ(player.count(ItemType::Strawberry, ItemQuality::Base), 4);
}

TEST_F(PlayerTest, BoostMaxStatsIncreasesMaxAndCurrentByFraction) {
    player.boost_max_stats(0.25f);
    EXPECT_EQ(player.get_max_health(), 125);
    EXPECT_EQ(player.get_health(), 125);
    EXPECT_EQ(player.get_max_energy(), 63);
    EXPECT_EQ(player.get_energy(), 63);
}

TEST_F(PlayerTest, HurtCountIncrementsOnEveryHit) {
    EXPECT_EQ(player.hurt_count(), 0u);
    player.take_damage(1);
    player.take_damage(1);
    EXPECT_EQ(player.hurt_count(), 2u);
}

TEST_F(PlayerTest, PendingRewardsAccumulateAndClearOnTake) {
    EXPECT_FALSE(player.has_pending());
    player.add_pending(0b001);
    player.add_pending(0b100);
    EXPECT_TRUE(player.has_pending());
    EXPECT_EQ(player.take_pending(), 0b101u);
    EXPECT_FALSE(player.has_pending());
    EXPECT_EQ(player.take_pending(), 0u);
}

TEST_F(PlayerTest, ReceiveOrRewardPackOverflowsToRewardPack) {
    // 4 herramientas + 5 slots de 50 = 250 max en inventario
    player.receive_or_reward_pack(ItemType::PotatoSeeds, 253);
    EXPECT_EQ(player.count(ItemType::PotatoSeeds), 250);
    EXPECT_EQ(player.reward_pack().count(ItemType::PotatoSeeds), 3);
}
