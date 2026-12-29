// Two decisions of the Vulkan bring-up that can be wrong without a game running, kept apart
// so tools/vk_bringup_test.cpp can check them: how to go on when the validation layer asked
// for is not there, and which device to use. Included by gpu/vk_renderer.cpp.
#pragma once

#include <vulkan/vulkan.h>

#include <cstdio>
#include <vector>

// What a create info points at while validation is on. It must outlive every later
// vkCreateInstance made with the same create info.
struct ValidationRequest
{
    bool layer = false; // VK_LAYER_KHRONOS_validation
    bool sync = false;  // its synchronization checks (VK_EXT_validation_features)
    bool names = false; // object names in its messages (VK_EXT_debug_utils)

    const char* layers[1] = { "VK_LAYER_KHRONOS_validation" };
    VkValidationFeatureEnableEXT enables[1] = {
        VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT
    };
    VkValidationFeaturesEXT features{ VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT };
    std::vector<const char*> exts;
    const void* next = nullptr; // the caller's own pNext chain, kept on every try

    // Everything is rebuilt from the caller's own extensions on each try. The earlier code
    // took entries off the end of one list, and that is how a try kept an extension that
    // only the missing layer provides.
    void Apply(VkInstanceCreateInfo& ici, const std::vector<const char*>& base)
    {
        exts = base;
        if (names)
            exts.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        if (sync)
            exts.push_back(VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME);
        features.enabledValidationFeatureCount = 1;
        features.pEnabledValidationFeatures = enables;
        features.pNext = const_cast<void*>(next);
        ici.pNext = sync ? &features : next;
        ici.enabledLayerCount = layer ? 1 : 0;
        ici.ppEnabledLayerNames = layer ? layers : nullptr;
        ici.enabledExtensionCount = uint32_t(exts.size());
        ici.ppEnabledExtensionNames = exts.empty() ? nullptr : exts.data();
    }
};

// Create the instance with the validation layer, and without whatever part of it is absent.
// Asking for a missing layer must not cost the renderer, and the log says what is on.
// `create` is vkCreateInstance, or a stand-in in the test. A chain already in
// `ici.pNext` stays: MetalFX declares there that it exports the Metal device.
inline VkResult CreateInstanceWithValidation(PFN_vkCreateInstance create,
                                             VkInstanceCreateInfo& ici,
                                             const std::vector<const char*>& base,
                                             bool wantSync, ValidationRequest& req,
                                             VkInstance* out)
{
    struct Try { bool sync, names; };
    static constexpr Try kTries[] = { { true, true }, { true, false },
                                      { false, true }, { false, false } };
    VkResult r = VK_ERROR_EXTENSION_NOT_PRESENT;
    req.layer = true;
    req.next = ici.pNext;
    for (const Try& t : kTries)
    {
        if (t.sync && !wantSync)
            continue;
        req.sync = t.sync;
        req.names = t.names;
        req.Apply(ici, base);
        r = create(&ici, nullptr, out);
        if (r != VK_ERROR_EXTENSION_NOT_PRESENT)
            break;
    }
    if (r == VK_SUCCESS)
    {
        fprintf(stderr, "[vk] validation layer ON; synchronization checks %s; object names %s\n",
                req.sync ? "on" : wantSync ? "NOT AVAILABLE in this layer" : "off",
                req.names ? "on" : "not available");
        return r;
    }
    if (r != VK_ERROR_LAYER_NOT_PRESENT && r != VK_ERROR_EXTENSION_NOT_PRESENT)
        return r;

    // The layer is absent, or its manifest is there and the library does not load. Its
    // extensions go with it: VK_EXT_validation_features comes from the layer alone.
    if (r == VK_ERROR_LAYER_NOT_PRESENT)
        fprintf(stderr, "[vk] VK_LAYER_KHRONOS_validation is NOT INSTALLED or did not load: "
                        "continuing WITHOUT validation (%s)\n",
#if defined(__APPLE__)
                "brew install vulkan-validationlayers, then set "
                "VK_LAYER_PATH=/opt/homebrew/share/vulkan/explicit_layer.d and "
                "DYLD_FALLBACK_LIBRARY_PATH=/opt/homebrew/lib"
#else
                "Fedora: sudo dnf install vulkan-validation-layers"
#endif
        );
    req.layer = req.sync = req.names = false;
    req.Apply(ici, base);
    return create(&ici, nullptr, out);
}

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
