// The Vulkan bring-up decisions of runtime/gpu/vk_bringup.h, without a window or a game.
//
// WHY IT EXISTS. With synchronization checks asked for and no validation layer installed, the
// retry without the layer kept an extension that only the layer has, so the renderer did not
// start at all. The path runs only on a machine WITHOUT the layer, which no developer has.
//
// Part 1 plays a loader that lacks chosen pieces. Part 2 asks the real loader, with
// VK_LAYER_PATH at a folder that holds no layer, and first shows that the old retry's request
// is still refused there. It then prints the devices and the pick; tools/ and docs do not
// assume which drivers are installed, but on macOS a listed MoltenVK must be the one picked.
//
// Exit 1 = a check failed.
#include "vk_bringup.h"

#include <cstdlib>
#include <cstring>
#include <string>

static int g_bad = 0;
static void Check(bool ok, const std::string& what)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    g_bad += !ok;
}

static bool g_hasLayer, g_hasSync, g_hasNames;
static int g_calls;
static bool Has(const VkInstanceCreateInfo* i, const char* ext)
{
    for (uint32_t k = 0; k < i->enabledExtensionCount; k++)
        if (!strcmp(i->ppEnabledExtensionNames[k], ext))
            return true;
    return false;
}
static bool Chained(const void* pNext, VkStructureType type)
{
    for (auto* p = static_cast<const VkBaseInStructure*>(pNext); p; p = p->pNext)
        if (p->sType == type)
            return true;
    return false;
}
static VKAPI_ATTR VkResult VKAPI_CALL FakeCreate(const VkInstanceCreateInfo* i,
                                                 const VkAllocationCallbacks*, VkInstance* out)
{
    g_calls++;
    if (i->enabledLayerCount && !g_hasLayer)
        return VK_ERROR_LAYER_NOT_PRESENT;
    if (Has(i, VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME) &&
        !(i->enabledLayerCount && g_hasSync))
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    if (Has(i, VK_EXT_DEBUG_UTILS_EXTENSION_NAME) && !g_hasNames)
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    // The caller's own extension must survive every retry, and the feature struct must be
    // chained exactly when its extension is asked for.
    if (!Has(i, "own_extension") ||
        Has(i, VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME) !=
            Chained(i->pNext, VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT))
        return VK_ERROR_UNKNOWN;
    *out = reinterpret_cast<VkInstance>(uintptr_t(1));
    return VK_SUCCESS;
}

static void Fake(const char* what, bool layer, bool sync, bool names, bool wantSync,
                 bool expLayer, bool expSync, bool expNames)
{
    g_hasLayer = layer, g_hasSync = sync, g_hasNames = names, g_calls = 0;
    VkInstanceCreateInfo ici{ VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
    // The renderer's own declaration (MetalFX's, on a Mac): validation must not drop it.
    const VkBaseInStructure own{ VK_STRUCTURE_TYPE_APPLICATION_INFO, nullptr };
    ici.pNext = &own;
    ValidationRequest req;
    VkInstance inst = VK_NULL_HANDLE;
    const VkResult r =
        CreateInstanceWithValidation(FakeCreate, ici, { "own_extension" }, wantSync, req, &inst);
    Check(Chained(ici.pNext, own.sType), std::string(what) + ": the caller's own pNext structure is still there");
    Check(r == VK_SUCCESS && inst && req.layer == expLayer && req.sync == expSync &&
              req.names == expNames,
          std::string(what) + (wantSync ? ", sync wanted" : "") + ": result " +
              std::to_string(int(r)) + " after " + std::to_string(g_calls) + " tries");
}

int main()
{
    Fake("everything present", true, true, true, false, true, false, true);
    Fake("everything present", true, true, true, true, true, true, true);
    Fake("no layer", false, false, true, false, false, false, false);
    Fake("no layer", false, false, true, true, false, false, false);
    Fake("no layer, no names", false, false, false, true, false, false, false);
    Fake("layer without names", true, true, false, false, true, false, false);
    Fake("layer without names", true, true, false, true, true, true, false);
    Fake("layer without sync", true, false, true, true, true, false, true);
    Fake("layer without either", true, false, false, true, true, false, false);

    // The real loader. An empty name is not "no layers", so point it at a folder with none.
#if defined(_WIN32)
    _putenv_s("VK_LAYER_PATH", "vk_bringup_test_no_layers");
#else
    setenv("VK_LAYER_PATH", "/nonexistent/vk_bringup_test", 1);
#endif
    VkApplicationInfo app{ VK_STRUCTURE_TYPE_APPLICATION_INFO };
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{ VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
    ici.pApplicationInfo = &app;
    std::vector<const char*> base;
#if defined(__APPLE__)
    base.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
    ici.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
#endif
    VkInstance inst = VK_NULL_HANDLE;
    ValidationRequest old;
    old.sync = old.names = true; // what the old retry sent: no layer, its extensions kept
    old.Apply(ici, base);
    const VkResult was = vkCreateInstance(&ici, nullptr, &inst);
    Check(was == VK_ERROR_EXTENSION_NOT_PRESENT,
          "real loader, control: the old retry is refused (" + std::to_string(int(was)) + ")");
    for (const bool sync : { false, true })
    {
        ValidationRequest req;
        inst = VK_NULL_HANDLE;
        const VkResult r =
            CreateInstanceWithValidation(vkCreateInstance, ici, base, sync, req, &inst);
        Check(r == VK_SUCCESS && !req.layer,
              std::string("real loader, no layer installed") + (sync ? ", sync wanted" : "") +
                  ": result " + std::to_string(int(r)));
        if (r != VK_SUCCESS)
            continue;
        uint32_t n = 0;
        vkEnumeratePhysicalDevices(inst, &n, nullptr);
        std::vector<VkPhysicalDevice> devices(n);
        vkEnumeratePhysicalDevices(inst, &n, devices.data());
        if (sync && n)
        {
            const VkPhysicalDevice pick = PickPhysicalDevice(devices);
            bool molten = false, pickIsMolten = false;
            for (VkPhysicalDevice d : devices)
            {
                VkPhysicalDeviceDriverProperties drv{
                    VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES
                };
                VkPhysicalDeviceProperties2 p2{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 };
                p2.pNext = &drv;
                vkGetPhysicalDeviceProperties2(d, &p2);
                printf("     %s %s%s\n", drv.driverName, drv.driverInfo,
                       d == pick ? "  <- picked" : "");
                molten |= drv.driverID == VK_DRIVER_ID_MOLTENVK;
                pickIsMolten |= d == pick && drv.driverID == VK_DRIVER_ID_MOLTENVK;
            }
#if defined(__APPLE__)
            Check(!molten || pickIsMolten, "a listed MoltenVK is the device picked");
#else
            (void)molten, (void)pickIsMolten;
#endif
        }
        vkDestroyInstance(inst, nullptr);
    }
    printf(g_bad ? "%d FAILED\n" : "all passed\n", g_bad);
    return g_bad != 0;
}
