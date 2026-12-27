// Which Vulkan device the renderer uses. Included by gpu/vk_renderer.cpp.
#pragma once

#include <vulkan/vulkan.h>

#include <cstdio>
#include <vector>

// The device the renderer uses: the first discrete GPU, else the first device.
//
// On macOS, MoltenVK wherever the loader lists it. Homebrew's Mesa registers two more drivers
// (KosmicKrisp and llvmpipe), and with Mesa 26.3.2 KosmicKrisp came first. It has no
// VK_KHR_portability_subset, which this renderer enables on every Mac, so vkCreateDevice
// failed with -7 and the window stayed blank. VK_DRIVER_FILES still chooses: a list without
// MoltenVK keeps the pick by order. `devices` must not be empty.
inline VkPhysicalDevice PickPhysicalDevice(const std::vector<VkPhysicalDevice>& devices)
{
    VkPhysicalDevice pick = devices[0];
    for (VkPhysicalDevice d : devices)
    {
        VkPhysicalDeviceProperties p{};
        vkGetPhysicalDeviceProperties(d, &p);
        if (p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
        {
            pick = d;
            break;
        }
    }
#if defined(__APPLE__)
    for (VkPhysicalDevice d : devices)
    {
        VkPhysicalDeviceDriverProperties drv{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES
        };
        VkPhysicalDeviceProperties2 p2{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 };
        p2.pNext = &drv;
        vkGetPhysicalDeviceProperties2(d, &p2);
        if (drv.driverID == VK_DRIVER_ID_MOLTENVK)
        {
            if (d != pick)
                fprintf(stderr, "[vk] %zu devices listed, MoltenVK not first: picked it over "
                                "the loader's order\n", devices.size());
            pick = d;
            break;
        }
    }
#endif
    return pick;
}
