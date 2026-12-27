#include "CylinderBank/vulkan/debug_messenger.hpp"
#include "CylinderBank/vulkan/DiagCollector.hpp"

#include <gtest/gtest.h>
#include <string>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

TEST(DebugMessenger, ForwardsDiagnosticToCollector)
{
    DiagCollector collector;

    vk::DebugUtilsMessengerCallbackDataEXT const data {
        .pMessageIdName = "CBTests",
        .pMessage = "Callback test message",
    };

    auto const result = debug_messenger_callback(
       vk::DebugUtilsMessageSeverityFlagBitsEXT::eError,
       vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation,
       &data,
       &collector
    );

    EXPECT_EQ(result, vk::False);

    auto const messages = collector.snapshot();

    ASSERT_EQ(messages.size(), 1U);
    EXPECT_EQ(messages.front().id, "CBTests");
    EXPECT_EQ(messages.front().text, "Callback test message");
    EXPECT_EQ(messages.front().severity,
              vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
    EXPECT_EQ(messages.front().types,
              vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
}

TEST(DebugMessenger, CallbackOwnsCopiedString)
{
    DiagCollector collector;
    std::string msg_text { "Original message." };

    vk::DebugUtilsMessengerCallbackDataEXT const data {
        .pMessage = msg_text.c_str(),
    };

    debug_messenger_callback(
        vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning,
        vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral,
        &data,
        &collector
    );

    msg_text[0] = 'X';

    auto const messages = collector.snapshot();
    ASSERT_EQ(messages.size(), 1U);
    EXPECT_EQ(messages.front().text, "Original message.");
}

TEST(DebugMessenger, NullUserDataIsTolerated)
{
    vk::DebugUtilsMessengerCallbackDataEXT const data {
        .pMessage = "Test message",
    };

    auto const result = debug_messenger_callback(
        vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning,
        vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral,
        &data,
        nullptr
    );

    EXPECT_EQ(result, vk::False);
}

TEST(DebugMessenger, MissingCallbackDataIsCounted)
{
    DiagCollector collector;

    debug_messenger_callback(
        vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning,
        vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral,
        nullptr,
        &collector
    );

    EXPECT_EQ(collector.dropped_messages_count(), 1U);
    EXPECT_TRUE(collector.snapshot().empty());
}

TEST(DebugMessenger, CountsDroppedMessages)
{
    DiagCollector collector;
    EXPECT_EQ(collector.dropped_messages_count(), 0U);

    collector.note_dropped_message();
    EXPECT_EQ(collector.dropped_messages_count(), 1U);

    collector.note_dropped_message();
    EXPECT_EQ(collector.dropped_messages_count(), 2U);
}

// TEST(DebugMessenger, RequestsWarningAndErrorSeverity)
// {
//     DiagCollector collector;
//
//     auto const info = make_debug_messenger_info(collector);
//
//     auto const expected_severities =
//         vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning
//         | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError;
//
//     EXPECT_EQ(info.messageSeverity, expected_severities);
// }

TEST(DebugMessenger, RequestsAllMessageTypes)
{
    DiagCollector collector;

    auto const info = make_debug_messenger_info(collector);

    auto const expected_types =
        vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral
        | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
        | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance;

    EXPECT_EQ(info.messageType, expected_types);
}

TEST(DebugMessenger, ConnectsCallbackAndUserData)
{
    DiagCollector collector;
    auto const info = make_debug_messenger_info(collector);

    EXPECT_EQ(info.pfnUserCallback, &debug_messenger_callback);

    EXPECT_EQ(info.pUserData, static_cast<void *>(&collector));
}

} // cb::vulkan