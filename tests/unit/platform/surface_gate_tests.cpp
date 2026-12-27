#include "SurfaceGate.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <future>
#include <stdexcept>
#include <thread>

namespace cb::sandbox
{

// ================================================================================================
TEST(SurfaceGateTests, StartsClosed)
{
    SurfaceGate gate;

    EXPECT_FALSE(gate.ready());
    EXPECT_FALSE(gate.try_acquire());
}

// ================================================================================================
TEST(SurfaceGateTests, OpenAllowsOneLease)
{
    SurfaceGate gate;
    gate.open();

    EXPECT_TRUE(gate.ready());

    SurfaceLease const first { gate };
    ASSERT_TRUE(static_cast<bool>(first));

    {
        SurfaceLease const second { gate };
        EXPECT_FALSE(static_cast<bool>(second));
    }

    // Destruction of an unsuccessful lease must not release the first lease.
    SurfaceLease const third { gate };
    EXPECT_FALSE(static_cast<bool>(third));
}

// ================================================================================================
TEST(SurfaceGateTests, LeaseReleasesOnScopeExit)
{
    SurfaceGate gate;
    gate.open();

    {
        SurfaceLease const lease { gate };
        ASSERT_TRUE(static_cast<bool>(lease));
    }

    SurfaceLease const next { gate };
    EXPECT_TRUE(static_cast<bool>(next));
}

// ================================================================================================
TEST(SurfaceGateTests, LeaseReleasesWhenExceptionUnwinds)
{
    SurfaceGate gate;
    gate.open();

    EXPECT_THROW(
        {
            SurfaceLease const lease { gate };
            EXPECT_TRUE(static_cast<bool>(lease));

            throw std::runtime_error { "Simulated rendering failure" };
        },
        std::runtime_error);

    SurfaceLease const next { gate };
    EXPECT_TRUE(static_cast<bool>(next));
}

// ================================================================================================
TEST(SurfaceGateTests, ClosePreventsNewLeases)
{
    SurfaceGate gate;
    gate.open();

    ASSERT_TRUE(gate.ready());

    gate.close_and_wait();

    EXPECT_FALSE(gate.ready());

    SurfaceLease const lease { gate };
    EXPECT_FALSE(static_cast<bool>(lease));
}

// ================================================================================================
TEST(SurfaceGateTests, DestructionWaitsForOutstandingLease)
{
    using namespace std::chrono_literals;

    for(auto iteration = 0U; iteration < 5U; ++iteration)
    {
        SCOPED_TRACE(iteration);

        SurfaceGate gate;
        gate.open();

        std::promise<void> close_completed;
        auto const completion = close_completed.get_future();

        std::jthread closer;

        {
            SurfaceLease const lease { gate };
            ASSERT_TRUE(static_cast<bool>(lease));

            closer = std::jthread { [&gate, &close_completed]
                                    {
                                        gate.close_and_wait();
                                        close_completed.set_value();
                                    } };

            // Wait for the closing thread to revoke admission.
            auto const deadline = std::chrono::steady_clock::now() + 2s;

            while(gate.ready() && std::chrono::steady_clock::now() < deadline)
            {
                std::this_thread::yield();
            }

            EXPECT_FALSE(gate.ready());

            // Closure must not complete while the renderer owns a lease.
            EXPECT_EQ(completion.wait_for(50ms), std::future_status::timeout);

            SurfaceLease const rejected { gate };
            EXPECT_FALSE(static_cast<bool>(rejected));

        } // Outstanding lease released here.

        EXPECT_EQ(completion.wait_for(2s), std::future_status::ready);

        closer.join();

        EXPECT_FALSE(gate.ready());

        SurfaceLease const rejected { gate };
        EXPECT_FALSE(static_cast<bool>(rejected));
    }
}

// ================================================================================================
TEST(SurfaceGateTests, CanReopenAfterClose)
{
    SurfaceGate gate;

    for(auto generation = 0U; generation < 3U; ++generation)
    {
        SCOPED_TRACE(generation);

        gate.open();
        ASSERT_TRUE(gate.ready());

        {
            SurfaceLease const lease { gate };
            ASSERT_TRUE(static_cast<bool>(lease));
        }

        gate.close_and_wait();

        EXPECT_FALSE(gate.ready());

        SurfaceLease const rejected { gate };
        EXPECT_FALSE(static_cast<bool>(rejected));
    }
}

} // namespace cb::sandbox