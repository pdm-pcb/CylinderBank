#ifndef CYLINDERBANK_MAKE_TRIANGLE_PIPELINE_HPP
#define CYLINDERBANK_MAKE_TRIANGLE_PIPELINE_HPP

#include "rendering/make_test_pipeline.hpp"

namespace cb::vulkan::test
{

// [[nodiscard]] inline
// GraphicsPipeline make_triangle_pipeline(LogicalDevice const &logical_device,
//                                         vk::Format const color_format)
// {
//     return make_test_pipeline(logical_device,
//                               color_format,
//                               vk::Format::eUndefined,
//                               "01triangle.vert.spv",
//                               "01triangle.frag.spv",
//                               { }, { }, { }, { });
// }

} // namespace cb::vulkan::test

#endif // CYLINDERBANK_MAKE_TRIANGLE_PIPELINE_HPP
