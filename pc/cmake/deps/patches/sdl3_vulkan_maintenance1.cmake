set(SDL_VULKAN_SRC "${SDL3_SOURCE_DIR}/src/gpu/vulkan/SDL_gpu_vulkan.c")

file(READ "${SDL_VULKAN_SRC}" content)

set(OLD_STR "    allExtensionsSupported = CheckDeviceExtensions(
        availableExtensions,
        extensionCount,
        physicalDeviceExtensions);

    if (features->usesCustomVulkanOptions) {")

set(NEW_STR "    allExtensionsSupported = CheckDeviceExtensions(
        availableExtensions,
        extensionCount,
        physicalDeviceExtensions);

    if (!physicalDeviceExtensions->KHR_maintenance1) {
        VkPhysicalDeviceProperties props;
        renderer->vkGetPhysicalDeviceProperties(physicalDevice, &props);
        if (props.apiVersion >= VK_API_VERSION_1_1) {
            physicalDeviceExtensions->KHR_maintenance1 = 1;
            allExtensionsSupported = physicalDeviceExtensions->KHR_swapchain;
        }
    }

    if (features->usesCustomVulkanOptions) {")

if(content MATCHES "physicalDeviceExtensions->KHR_maintenance1 = 1;")
    message(STATUS "SDL3 Vulkan maintenance1 patch: already applied, skipping.")
else()
    string(REPLACE "${OLD_STR}" "${NEW_STR}" content "${content}")
    file(WRITE "${SDL_VULKAN_SRC}" "${content}")
    message(STATUS "SDL3 Vulkan maintenance1 patch: applied.")
endif()
