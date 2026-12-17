#include <gtest/gtest.h>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <limits>

TEST(SanitizerTests, DetectsHeapBufferOverflow)
{
    auto const allocation = std::make_unique<int[]>(4);

    volatile std::size_t constexpr index = 4;
    volatile int * const memory = allocation.get();

    memory[index] = 42;
}

TEST(SanitizerTests, DetectsHeapUseAfterFree)
{
    auto allocation = std::make_unique<int[]>(4);

    volatile int * const memory = allocation.get();

    allocation.reset();

    memory[0] = 42;
}

TEST(SanitizerTests, DetectsSignedIntegerOverflow)
{
    volatile int lhs = std::numeric_limits<int>::max();
    volatile int rhs = 1;

    volatile int result = lhs + rhs;

    static_cast<void>(result);
}

TEST(SanitizerTests, DetectsInvalidShift)
{
    volatile unsigned int value = 1;
    volatile int shift = std::numeric_limits<unsigned int>::digits;

    volatile unsigned int result = value << shift;

    static_cast<void>(result);
}

namespace
{

[[gnu::noinline]]
void intentionally_leak_memory()
{
    auto * const allocation = static_cast<volatile char *>(std::malloc(1024));

    if (allocation != nullptr)
    {
        allocation[0] = 42;
    }
}

}

TEST(SanitizerTests, DetectsMemoryLeak)
{
    intentionally_leak_memory();
}

namespace cb::vulkan
{
void sanitizer_backend_probe();
}

TEST(SanitizerTests, DetectsBackendHeapOverflow)
{
    cb::vulkan::sanitizer_backend_probe();
}