#include "CylinderBank/vulkan/DiagCollector.hpp"

#include <algorithm>
#include <atomic>
#include <mutex>
#include <utility>
#include <vector>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

// =============================================================================
void DiagCollector::record(DiagMessage message)
{
    std::scoped_lock const lock(_messages_mutex);
    _messages.push_back(std::move(message));
}

// =============================================================================
void DiagCollector::note_dropped_message() noexcept
{
    _dropped_messages.fetch_add(1U, std::memory_order_relaxed);
}

// =============================================================================
std::vector<DiagMessage> DiagCollector::snapshot() const
{
    std::scoped_lock const lock(_messages_mutex);
    return _messages;
}

// =============================================================================
bool DiagCollector::has_errors() const
{
    std::scoped_lock const lock(_messages_mutex);
    return std::ranges::any_of(
        _messages,
        [](const auto& message)
        {
            return message.severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError;
        }
    );
}

// =============================================================================
bool DiagCollector::has_warnings() const
{
    std::scoped_lock const lock(_messages_mutex);
    return std::ranges::any_of(
        _messages,
        [](const auto& message)
        {
            return message.severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning;
        }
    );
}

} // namespace cb::vulkanK