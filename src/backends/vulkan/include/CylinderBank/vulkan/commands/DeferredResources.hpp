#ifndef CYLINDERBANK_VULKAN_COMMANDS_DEFERREDRESOURCES_HPP
#define CYLINDERBANK_VULKAN_COMMANDS_DEFERREDRESOURCES_HPP

#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace cb::vulkan
{

class DeferredResources final
{
public:
    DeferredResources() = default;
    ~DeferredResources() noexcept = default;

    DeferredResources(DeferredResources const &) = delete;
    DeferredResources(DeferredResources &&) = delete;

    DeferredResources &operator=(DeferredResources const &) = delete;
    DeferredResources &operator=(DeferredResources &&) = delete;

    // Ownership must be retained before submitting GPU work that references
    // the resource, as retention may allocate and throw.
    template <typename Resource>
        requires std::is_nothrow_move_constructible_v<Resource>
              && std::is_nothrow_destructible_v<Resource>
    void retain(Resource resource)
    {
        _resources.emplace_back(
            std::make_unique<RetainedResource<Resource>>(std::move(resource)));
    }

    // Caller must establish that stored resources are no longer in use by
    // the GPU.
    void release_resources() noexcept
    {
        for(auto &resource : _resources)
        {
            resource.reset();
        }

        _resources.clear();
    }

    [[nodiscard]] auto size() const noexcept
    {
        return _resources.size();
    }

private:
    struct RetainedResourceBase
    {
        virtual ~RetainedResourceBase() noexcept = default;
    };

    template <typename Resource>
    struct RetainedResource final : RetainedResourceBase
    {
        explicit RetainedResource(Resource &&value) noexcept
            : resource { std::move(value) }
        {
        }

        Resource resource;
    };

    std::vector<std::unique_ptr<RetainedResourceBase>> _resources;
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_COMMANDS_DEFERREDRESOURCES_HPP