#include "server/game/interactions/go_to_sleep.h"

#include <gtest/gtest.h>

#include "tests/fake_game_context.h"

TEST(GoToSleepTest, WhenItCanSleepTheInteractionIsDone) {
    FakeGameContext context;
    context.can_sleep = true;
    GoToSleep go_to_sleep;
    EXPECT_TRUE(go_to_sleep.try_with(context.player, context)
                        .apply(context.player, context, go_to_sleep.energy_cost()));
    EXPECT_EQ(context.sleep_attempts, 1);
}

TEST(GoToSleepTest, WhenItCannotSleepTheNextInteractionIsTried) {
    FakeGameContext context;
    GoToSleep go_to_sleep;
    EXPECT_FALSE(go_to_sleep.try_with(context.player, context)
                         .apply(context.player, context, go_to_sleep.energy_cost()));
}
