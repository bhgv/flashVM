/* Copyright (c) 2026 bhgv
 * EN: Native module loading for Win32 and POSIX, not a virtual filesystem API.
 * RU: Загрузка модулей Win32 и POSIX, не API виртуальной файловой системы.
 */
#include "native_module_platform.hpp"
#if defined(_WIN32)
#include <windows.h>
#include "../details/vector.hpp"
#include <new>
#elif defined(__unix__) || defined(__APPLE__) || defined(__ANDROID__)
#include <dlfcn.h>
#endif

namespace fvm_native_module_platform
{

/* EN/RU: See native_module_platform.hpp. / См. native_module_platform.hpp. */
FVM_Result open(const char *path, void *&handle)
{
    if (!path || !*path)
    {
        return FVM_INVALID_ARGUMENT;
    }
#if defined(_WIN32)
    const bool drive = ((path[0] >= 'A' && path[0] <= 'Z') ||
        (path[0] >= 'a' && path[0] <= 'z')) && path[1] == ':' &&
        (path[2] == '\\' || path[2] == '/');
    const bool unc = path[0] == '\\' && path[1] == '\\';
    if (!drive && !unc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, 0, 0);
    if (!length)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        fvm_detail::vector<wchar_t> wide(length);
        if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide.begin(), length))
        {
            return FVM_INVALID_ARGUMENT;
        }
        handle = LoadLibraryExW(wide.begin(), 0, LOAD_WITH_ALTERED_SEARCH_PATH);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
#elif defined(__unix__) || defined(__APPLE__) || defined(__ANDROID__)
    if (path[0] != '/')
    {
        return FVM_INVALID_ARGUMENT;
    }
    handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
#else
    (void)handle;
    return FVM_UNSUPPORTED;
#endif
    return handle ? FVM_OK : FVM_NOT_FOUND;
}


/* EN/RU: See native_module_platform.hpp. / См. native_module_platform.hpp. */
const FVM_NativeModuleDescriptorV1 *descriptor(void *handle)
{
#if defined(_WIN32)
    return reinterpret_cast<const FVM_NativeModuleDescriptorV1 *>(
        GetProcAddress(static_cast<HMODULE>(handle), FVM_NATIVE_MODULE_SYMBOL_V1));
#elif defined(__unix__) || defined(__APPLE__) || defined(__ANDROID__)
    return static_cast<const FVM_NativeModuleDescriptorV1 *>(dlsym(handle, FVM_NATIVE_MODULE_SYMBOL_V1));
#else
    (void)handle;
    return 0;
#endif
}


/* EN/RU: See native_module_platform.hpp. / См. native_module_platform.hpp. */
const FVM_NativeModuleDescriptorV2 *stack_descriptor(void *handle)
{
#if defined(_WIN32)
    return reinterpret_cast<const FVM_NativeModuleDescriptorV2 *>(
        GetProcAddress(static_cast<HMODULE>(handle), FVM_NATIVE_MODULE_SYMBOL_V2));
#elif defined(__unix__) || defined(__APPLE__) || defined(__ANDROID__)
    return static_cast<const FVM_NativeModuleDescriptorV2 *>(dlsym(handle,FVM_NATIVE_MODULE_SYMBOL_V2));
#else
    (void)handle;
    return 0;
#endif
}


/* EN/RU: See native_module_platform.hpp. / См. native_module_platform.hpp. */
FVM_Result close(void *handle)
{
#if defined(_WIN32)
    return FreeLibrary(static_cast<HMODULE>(handle)) ? FVM_OK : FVM_ERROR;
#elif defined(__unix__) || defined(__APPLE__) || defined(__ANDROID__)
    return dlclose(handle) == 0 ? FVM_OK : FVM_ERROR;
#else
    (void)handle;
    return FVM_UNSUPPORTED;
#endif
}
}
