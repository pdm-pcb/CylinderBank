#ifndef CYLINDERBANK_VULKAN_INCLUDE_DIAGCOLLECTOR_HPP
#define CYLINDERBANK_VULKAN_INCLUDE_DIAGCOLLECTOR_HPP

#include <vulkan/vulkan_raii.hpp>
#include <mutex>
#include <atomic>
#include <cstddef>
#include <string>
#include <vector>

namespace cb::vulkan
{

struct DiagMessage final
{
    vk::DebugUtilsMessageSeverityFlagBitsEXT severity { };
    vk::DebugUtilsMessageTypeFlagsEXT types { };

    std::string id { };
    std::string text { };
};

class DiagCollector final
{
public:
    DiagCollector() noexcept = default;
    ~DiagCollector() noexcept = default;

    DiagCollector(DiagCollector const &) = delete;
    DiagCollector(DiagCollector &&) = delete;

    DiagCollector & operator=(DiagCollector const &) = delete;
    DiagCollector & operator=(DiagCollector &&) = delete;

    void record(DiagMessage message);

    void note_dropped_message() noexcept;

    [[nodiscard]]
    std::vector<DiagMessage> snapshot() const;

    [[nodiscard]]
    bool has_errors() const;

    [[nodiscard]]
    bool has_warnings() const;

    [[nodiscard]]
    std::size_t dropped_messages_count() const noexcept
    {
        return _dropped_messages.load(std::memory_order::relaxed);
    }

private:
    mutable std::mutex _messages_mutex;
    std::vector<DiagMessage> _messages;

    std::atomic<std::size_t> _dropped_messages { 0U };
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_INCLUDE_DIAGCOLLECTOR_HPP