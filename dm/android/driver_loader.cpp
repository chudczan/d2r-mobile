#include <volk.h>
#include <adrenotools/driver.h>
#include <android/log.h>
#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>
#include <string>

// Select one loader for the lifetime of the process. Do not mix handles or
// function pointers from the stock loader and a custom driver's namespace.
extern "C" int dm_android_driver_initialize(char *error, size_t bytes) {
    static bool initialized = false;
    static void *custom_loader = nullptr;
    if (initialized) return 0;
    const char *directory = getenv("DM_DRIVER_DIRECTORY");
    const char *library = getenv("DM_DRIVER_LIBRARY");
    const char *hooks = getenv("DM_NATIVE_LIB_DIR");
    if (directory && *directory) {
        if (!library || !*library || !hooks || !*hooks) {
            snprintf(error, bytes, "Incomplete custom Vulkan driver configuration");
            return -1;
        }
        std::string dir = std::string(directory) + "/";
        custom_loader = adrenotools_open_libvulkan(RTLD_NOW | RTLD_LOCAL,
            ADRENOTOOLS_DRIVER_CUSTOM, nullptr, hooks, dir.c_str(), library,
            nullptr, nullptr);
        auto get = custom_loader ? reinterpret_cast<PFN_vkGetInstanceProcAddr>(
            dlsym(custom_loader, "vkGetInstanceProcAddr")) : nullptr;
        if (!get) {
            const char *detail = dlerror();
            snprintf(error, bytes, "Custom Vulkan driver could not load: %s",
                detail ? detail : "loader namespace initialization failed");
            return -1; // Never silently fall back to a different driver.
        }
        volkInitializeCustom(get);
        __android_log_print(ANDROID_LOG_INFO, "dm", "Vulkan loader: custom %s", library);
    } else {
        if (volkInitialize() != VK_SUCCESS) {
            snprintf(error, bytes, "System Vulkan loader could not load");
            return -1;
        }
        __android_log_print(ANDROID_LOG_INFO, "dm", "Vulkan loader: system");
    }
    initialized = true;
    return 0;
}
