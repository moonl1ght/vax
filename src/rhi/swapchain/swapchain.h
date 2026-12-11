#pragma once

#include <vector>

#include "device.h"
#include "logger.h"
#include "pixelFormat.h"
#include "size.h"
#include "swapchainConfig.h"
#include "vkUtils.h"
#include "vulkanCommon.h"

namespace vax::rhi {

class Swapchain final {
  public:
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    std::vector<VkImage> swapchainImages;
    std::vector<VkImageView> swapchainImageViews;
    VkFormat swapchainImageFormat = VK_FORMAT_UNDEFINED;
    VkExtent2D swapchainExtent = {0, 0};

    VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;

    explicit Swapchain(const vax::rhi::Device& device, VkSurfaceKHR surface, vax::math::SizeUI size)
        : _surface(surface)
        , _size(size)
        , _device(device) {};

    Swapchain(const Swapchain& other) = delete;
    Swapchain(Swapchain&& other) = delete;
    Swapchain& operator=(const Swapchain& other) = delete;
    Swapchain& operator=(Swapchain&& other) = delete;

    bool setup(VkPresentModeKHR presentMode, const SwapchainConfig& config);

    void cleanup();

    bool recreate() { return _recreate(_requestedPresentMode); }

  private:
    dev::Logger _logger = dev::Logger("Swapchain");
    vax::math::SizeUI _size;
    VkPresentModeKHR _requestedPresentMode = VK_PRESENT_MODE_FIFO_KHR;

    std::reference_wrapper<const vax::rhi::Device> _device;
    VkSurfaceKHR _surface = VK_NULL_HANDLE;

    SwapchainConfig _config = SwapchainConfig{
        .preferredFormat = PixelFormat{PixelFormat::Format::RGBA8_SRGB},
        .fallbackFormat = PixelFormat{PixelFormat::Format::RGBA8_UNORM},
    };

    bool _createSwapchain(VkPresentModeKHR requestedPresentMode, const SwapchainConfig& config);

    bool _createImageViews();

    bool _recreate(VkPresentModeKHR presentMode);

    VkSurfaceFormatKHR
    _chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats, const SwapchainConfig& config);
    VkExtent2D _chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities);
    VkPresentModeKHR _choosePresentMode(
        VkPresentModeKHR requestedPresentMode, const std::vector<VkPresentModeKHR>& availablePresentModes
    );
};

} // namespace vax::rhi