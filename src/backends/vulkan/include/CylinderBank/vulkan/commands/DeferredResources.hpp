#ifndef CYLINDERBANK_VULKAN_COMMANDS_DEFERREDRESOURCES_HPP
#define CYLINDERBANK_VULKAN_COMMANDS_DEFERREDRESOURCES_HPP

#include <cstddef>
#include <functional>
#include <optional>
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
    // the resource, as retention may allocate and throw
    template <typename Resource>
        requires std::is_nothrow_move_constructible_v<Resource>
              && std::is_nothrow_destructible_v<Resource>
    void retain(Resource resource)
    {
        _release_fns.emplace_back([owner = std::optional<Resource> {
                                       std::in_place,
                                       std::move(resource),
                                   }]() mutable noexcept { owner.reset(); });
    }

    // Caller must establish that stored resources are no longer in use by
    // the GPU
    void release_resources() noexcept
    {
        for(auto &release_fn : _release_fns)
        {
            release_fn();
        }

        _release_fns.clear();
    }

    [[nodiscard]] auto size() const noexcept
    {
        return _release_fns.size();
    }

  private:
    std::vector<std::move_only_function<void() noexcept>> _release_fns;
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_COMMANDS_DEFERREDRESOURCES_HPP