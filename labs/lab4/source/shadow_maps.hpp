#pragma once
#include "graphics_internal.hpp"
#include <array>
#include <cstddef>

namespace lab4 {
struct ShadowMap {
    VkImage image{};
    VmaAllocation allocation{};
    VkImageView view{};
    VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
};
struct ShadowMaps {
    static constexpr uint32_t resolution = 1024;
    std::array<ShadowMap, 2> maps{};
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkSampler sampler{};

    void create();
    void destroy();
    void begin(VkCommandBuffer cmd, std::size_t index);
    void end(VkCommandBuffer cmd, std::size_t index);
};
} // namespace lab4
