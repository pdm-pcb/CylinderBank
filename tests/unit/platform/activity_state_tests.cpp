#include "ActivityState.hpp"

#include <gtest/gtest.h>

#include <thread>

namespace cb::sandbox
{

TEST(ActivityStateTests, StartsForegroundWithoutPendingWork)
{
    ActivityState state;

    EXPECT_TRUE(state.foreground());
    EXPECT_FALSE(state.retirement_requested());
    EXPECT_FALSE(state.quit_requested());
}

TEST(ActivityStateTests, ResumeDoesNotErasePendingRetirement)
{
    ActivityState state;

    state.enter_background();
    EXPECT_FALSE(state.foreground());
    EXPECT_TRUE(state.retirement_requested());

    state.enter_foreground();
    EXPECT_TRUE(state.foreground());
    EXPECT_TRUE(state.retirement_requested());

    state.acknowledge_retirement();
    EXPECT_FALSE(state.retirement_requested());
}

TEST(ActivityStateTests, AcknowledgingRetirementWhileBackgroundedDoesNotPermitRendering)
{
    ActivityState state;

    state.enter_background();
    state.acknowledge_retirement();

    EXPECT_FALSE(state.foreground());
    EXPECT_TRUE(state.retirement_requested());

    state.enter_foreground();
    EXPECT_TRUE(state.foreground());
    EXPECT_FALSE(state.retirement_requested());
}

TEST(ActivityStateTests, QuitIsStickyAcrossLifecycleTransitions)
{
    ActivityState state;
    state.request_quit();

    state.enter_background();
    state.acknowledge_retirement();
    state.enter_foreground();

    EXPECT_TRUE(state.quit_requested());
}

TEST(ActivityStateTests, ConcurrentQuitAndBackgroundPreserveBothRequests)
{
    ActivityState state;

    std::jthread background { [&state] { state.enter_background(); } };
    std::jthread quit { [&state] { state.request_quit(); } };

    background.join();
    quit.join();

    EXPECT_TRUE(state.quit_requested());
    EXPECT_FALSE(state.foreground());
    EXPECT_TRUE(state.retirement_requested());
}

} // namespace cb::sandbox
