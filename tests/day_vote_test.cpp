#include "server/game/day_vote.h"

#include <gtest/gtest.h>

namespace {

TEST(DayVoteTest, EndsWhenEveryoneIsReady) {
    DayVote vote({1, 2});
    EXPECT_FALSE(vote.is_done());
    EXPECT_TRUE(vote.vote(1));
    EXPECT_FALSE(vote.is_done());
    EXPECT_EQ(vote.ready_count(), 1);
    EXPECT_EQ(vote.total(), 2);
    EXPECT_TRUE(vote.vote(2));
    EXPECT_TRUE(vote.is_done());
}

TEST(DayVoteTest, WhoLeavesStopsCounting) {
    DayVote vote({1, 2});
    vote.vote(1);
    EXPECT_TRUE(vote.sync({1}));
    EXPECT_TRUE(vote.is_done());
    EXPECT_EQ(vote.total(), 1);
}

}  // namespace
