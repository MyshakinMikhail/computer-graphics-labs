#include "shadow_maps.hpp"
#include <stdexcept>

namespace lab4 {
namespace {
constexpr VkImageSubresourceRange depth_range{VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1};
constexpr VkPipelineStageFlags depth_tests =
    VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
constexpr auto attachment = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
constexpr auto sampled = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
void transition(VkCommandBuffer cmd, ShadowMap& map, VkImageLayout next) {
    VkPipelineStageFlags source_stage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    VkAccessFlags source_access = 0;
    if (map.layout == attachment) {
        source_stage = depth_tests;
        source_access = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    } else if (map.layout == sampled) {
        source_stage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        source_access = VK_ACCESS_SHADER_READ_BIT;
    }
    constexpr VkPipelineStageFlags fragment = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    constexpr VkAccessFlags shader_read = VK_ACCESS_SHADER_READ_BIT;
    const VkAccessFlags depth_access = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
                                       VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    const VkImageMemoryBarrier barrier{
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask = source_access,
        .dstAccessMask = next == attachment ? depth_access : shader_read,
        .oldLayout = map.layout, .newLayout = next,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = map.image, .subresourceRange = depth_range};
    vkCmdPipelineBarrier(cmd, source_stage, next == attachment ? depth_tests : fragment,
                         0, 0, nullptr, 0, nullptr, 1, &barrier);
    map.layout = next;
}
}
void ShadowMaps::create() {
    const auto& ctx = graphics::internal::context;
    constexpr auto required = VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT |
        VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_DEPTH_COMPARISON_BIT;
    for (auto candidate : {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D16_UNORM}) {
        VkFormatProperties3 flags{.sType = VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
        VkFormatProperties2 props{.sType = VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, .pNext = &flags};
        vkGetPhysicalDeviceFormatProperties2(ctx.physical_device, candidate, &props);
        if ((flags.optimalTilingFeatures & required) == required) {
            format = candidate;
            break;
        }
    }
    if (format == VK_FORMAT_UNDEFINED) throw std::runtime_error("No sampled shadow depth format");
    const VkImageCreateInfo image_info{.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D, .format = format, .extent = {resolution,resolution,1},
        .mipLevels = 1, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE};
    const VmaAllocationCreateInfo allocation{.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
    for (auto& map : maps) {
        if (vmaCreateImage(ctx.allocator, &image_info, &allocation, &map.image, &map.allocation, nullptr) != VK_SUCCESS)
            throw std::runtime_error("Cannot allocate shadow map");
        const VkImageViewCreateInfo view{.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = map.image, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = format, .subresourceRange = depth_range};
        if (vkCreateImageView(ctx.device, &view, nullptr, &map.view) != VK_SUCCESS)
            throw std::runtime_error("Cannot create shadow map view");
    }
    const VkSamplerCreateInfo info{.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = VK_FILTER_NEAREST, .minFilter = VK_FILTER_NEAREST, .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER, .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER, .compareEnable = VK_TRUE,
        .compareOp = VK_COMPARE_OP_LESS, .borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE};
    if (vkCreateSampler(ctx.device, &info, nullptr, &sampler) != VK_SUCCESS)
        throw std::runtime_error("Cannot create depth comparison sampler");
}
void ShadowMaps::begin(VkCommandBuffer cmd, size_t index) {
    auto& map = maps[index];
    transition(cmd, map, attachment);
    const VkRenderingAttachmentInfo depth{.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView = map.view, .imageLayout = attachment, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .clearValue = {.depthStencil = {1.0f, 0}}};
    const VkRect2D area{{0,0}, {resolution,resolution}};
    const VkRenderingInfo rendering{.sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = area,
        .layerCount = 1, .pDepthAttachment = &depth};
    vkCmdBeginRendering(cmd, &rendering);
    const VkViewport viewport{0,0,float(resolution),float(resolution),0,1};
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdSetScissor(cmd, 0, 1, &area);
}
void ShadowMaps::end(VkCommandBuffer cmd, size_t index) {
    vkCmdEndRendering(cmd);
    transition(cmd, maps[index], sampled);
}
void ShadowMaps::destroy() {
    const auto& ctx = graphics::internal::context;
    vkDestroySampler(ctx.device, sampler, nullptr);
    for (auto& map : maps) {
        vkDestroyImageView(ctx.device, map.view, nullptr);
        if (map.image) vmaDestroyImage(ctx.allocator, map.image, map.allocation);
    }
    *this = {};
}
} // namespace lab4
