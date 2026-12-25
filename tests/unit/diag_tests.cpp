#include "CylinderBank/vulkan/DiagCollector.hpp"

#include <gtest/gtest.h>
#include <thread>
#include <type_traits>
#include <cstddef>
#include <vector>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

static_assert(std::is_nothrow_default_constructible_v<DiagCollector>);
static_assert(!std::is_copy_constructible_v<DiagCollector>);
static_assert(!std::is_constructible_v<DiagCollector, DiagCollector &>);
static_assert(!std::is_constructible_v<DiagCollector, DiagCollector const &&>);
static_assert(!std::is_copy_assignable_v<DiagCollector>);
static_assert(!std::is_assignable_v<DiagCollector &, DiagCollector &>);
static_assert(!std::is_assignable_v<DiagCollector &, DiagCollector const &&>);
static_assert(!std::is_move_constructible_v<DiagCollector>);
static_assert(!std::is_move_assignable_v<DiagCollector>);
static_assert(std::is_nothrow_destructible_v<DiagCollector>);

TEST(DiagCollector, InitiallyEmpty)
{
    DiagCollector const collector;

    EXPECT_TRUE(collector.snapshot().empty());
}

TEST(DiagCollector, RecordsMessages)
{
    DiagCollector collector;

    collector.record({
        .severity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning,
        .types = vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation,
        .id = "CBTest",
        .text = "First message",
    });

    collector.record({
        .severity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning,
        .types = vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation,
        .id = "CBTest",
        .text = "Second message",
    });

    auto const messages = collector.snapshot();

    ASSERT_EQ(messages.size(), 2U);
    ASSERT_EQ(messages[0].id, "CBTest");
    ASSERT_EQ(messages[0].text, "First message");
    ASSERT_EQ(messages[1].id, "CBTest");
    ASSERT_EQ(messages[1].text, "Second message");
}

TEST(DiagCollector, RecognizesSeverityTypes)
{
    DiagCollector collector;

    collector.record({
        .severity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo,
        .types = vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation,
        .id = "CBTest",
        .text = "Informational",
    });

    EXPECT_FALSE(collector.has_errors());
    EXPECT_FALSE(collector.has_warnings());

    collector.record({
        .severity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning,
        .types = vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation,
        .id = "CBTest",
        .text = "Just a warning",
    });

    EXPECT_FALSE(collector.has_errors());
    EXPECT_TRUE(collector.has_warnings());

    collector.record({
        .severity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eError,
        .types = vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation,
        .id = "CBTest",
        .text = "Totally an error",
    });

    EXPECT_TRUE(collector.has_errors());
    EXPECT_TRUE(collector.has_warnings());
}

TEST(DiagCollector, AcceptsConcurrentMessages)
{
    DiagCollector collector;

    constexpr std::size_t thread_count = 4U;
    constexpr std::size_t messages_per_thread = 100U;
    constexpr auto total_count = thread_count * messages_per_thread;

    {
        std::vector<std::jthread> threads(thread_count);

        for (std::size_t i = 0U; i < thread_count; ++i)
        {
            threads.emplace_back(
                [&collector]
                {
                    for (std::size_t j = 0U; j < messages_per_thread; ++j)
                    {
                        collector.record({
                            .text = "Concurrency!",
                        });
                    }
                }

            );
        }
    }

    EXPECT_EQ(collector.snapshot().size(), total_count);
}

} // namespace cb::vulkan