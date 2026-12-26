#include "CylinderBank/vulkan/commands/DeferredResources.hpp"

#include <cstdint>

namespace
{

struct LifetimeProbe final
{
    std::uint32_t &destruction_count;

    ~LifetimeProbe() noexcept
    {
        ++destruction_count;
    }
};

}

namespace cb::vulkan
{

TEST(DeferredResourcesTests, RetainsOwnedResourceUntilRelease)
{
    std::uint32_t destruction_count = 0U;
    auto resource = std::make_unique<LifetimeProbe>(destruction_count);

    DeferredResources deferred_resources;
    deferred_resources.retain(std::move(resource));

    EXPECT_EQ(resource, nullptr);
    EXPECT_EQ(destruction_count, 0U);
    EXPECT_EQ(deferred_resources.size(), 1U);

    deferred_resources.release_resources();

    EXPECT_EQ(destruction_count, 1U);
    EXPECT_EQ(deferred_resources.size(), 0U);
}

// Releasing a batch must destroy every resource exactly once
TEST(DeferredResourcesTests, RetainsMultipleResources)
{
    std::uint32_t destruction_count = 0U;
    std::uint32_t constexpr total_resource_count = 10U;

    DeferredResources deferred_resources;

    for(std::uint32_t i = 0U; i < total_resource_count; ++i)
    {
        auto resource = std::make_unique<LifetimeProbe>(destruction_count);
        deferred_resources.retain(std::move(resource));
        EXPECT_EQ(resource, nullptr);
    }

    EXPECT_EQ(destruction_count, 0U);
    EXPECT_EQ(deferred_resources.size(), total_resource_count);

    deferred_resources.release_resources();

    EXPECT_EQ(destruction_count, total_resource_count);
    EXPECT_EQ(deferred_resources.size(), 0U);
}

// Demonstrates the utility of type erasure
TEST(DeferredResourcesTests, ReleasesDifferentResourceTypes)
{
    std::uint32_t destruction_count = 0U;
    auto a = std::make_unique<LifetimeProbe>(destruction_count);
    auto b = std::make_shared<LifetimeProbe>(destruction_count);

    DeferredResources deferred_resources;
    deferred_resources.retain(std::move(a));
    deferred_resources.retain(std::move(b));

    EXPECT_EQ(a, nullptr);
    EXPECT_EQ(b, nullptr);  // Because explicitly moving the shared ptr still moves ownership
    EXPECT_EQ(destruction_count, 0U);
    EXPECT_EQ(deferred_resources.size(), 2U);

    deferred_resources.release_resources();

    EXPECT_EQ(destruction_count, 2U);
    EXPECT_EQ(deferred_resources.size(), 0U);
}

// Recycling an unused frame must be safe
TEST(DeferredResourcesTests, ReleasesEmptyCollection)
{
    DeferredResources deferred_resources;
    EXPECT_EQ(deferred_resources.size(), 0U);

    deferred_resources.release_resources();
    EXPECT_EQ(deferred_resources.size(), 0U);
}

// Frame slots will undergo repeated retention and release cycles
TEST(DeferredResourcesTests, CanBeReusedAfterRelease)
{
    std::uint32_t destruction_count = 0U;
    std::uint32_t constexpr resource_count = 10U;

    DeferredResources deferred_resources;

    for(std::uint32_t i = 0U; i < resource_count; ++i)
    {
        auto resource = std::make_unique<LifetimeProbe>(destruction_count);
        deferred_resources.retain(std::move(resource));
        EXPECT_EQ(resource, nullptr);
    }

    EXPECT_EQ(destruction_count, 0U);
    EXPECT_EQ(deferred_resources.size(), resource_count);

    deferred_resources.release_resources();

    EXPECT_EQ(destruction_count, resource_count);
    EXPECT_EQ(deferred_resources.size(), 0U);

    for(std::uint32_t i = 0U; i < resource_count; ++i)
    {
        auto new_resource = std::make_unique<LifetimeProbe>(destruction_count);
        deferred_resources.retain(std::move(new_resource));
        EXPECT_EQ(new_resource, nullptr);
    }

    EXPECT_EQ(destruction_count, resource_count);
    EXPECT_EQ(deferred_resources.size(), resource_count);

    deferred_resources.release_resources();

    EXPECT_EQ(destruction_count, resource_count * 2U);
    EXPECT_EQ(deferred_resources.size(), 0U);
}

// Preserves ordinary RAII semantics, assuming the caller has established GPU completion
TEST(DeferredResourcesTests, DestroysOwnedResourcesOnDestruction)
{
    std::uint32_t destruction_count = 0U;
    auto resource = std::make_unique<LifetimeProbe>(destruction_count);

    {
        DeferredResources deferred_resources;
        deferred_resources.retain(std::move(resource));

        EXPECT_EQ(resource, nullptr);
        EXPECT_EQ(destruction_count, 0U);
        EXPECT_EQ(deferred_resources.size(), 1U);
    }

    EXPECT_EQ(resource, nullptr);
    EXPECT_EQ(destruction_count, 1U);
}

} // namespace cb::vulkan

