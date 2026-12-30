# fvm_native_module_open

[Русский](native-c-api-module.ru.md)

Load a trusted local C library, check its exported descriptor and negotiate the host API. Opening returns a handle. The host chooses which exports to publish in a separate step.

```c
#include "flashvm/native_module.h"

FVM_Result fvm_native_module_open(FVM_Context *context,
    const char *absolute_path, void *userdata,
    FVM_NativeModule * *out);
```

Link the host with `flashvm`. The loader has POSIX and Win32 implementations. The course exercises Linux. Call on the owner thread outside collection and teardown. Opening is synchronous and may block in the OS loader or library initialization. No cancellation, timeout or flags. Never destroy the owner during an operation.

![The OS first opens the file. The loader then checks its descriptor. No functions are registered by open.](images/native-c-api-module.svg)

## Parameters

**context** — live owning VM context. The caller must authorize the local library and its dependencies. Initialization can run before compatibility checks. The API does not sandbox library code.

**absolute_path** — absolute, NUL-terminated UTF-8 filesystem path valid for this call. On POSIX start with a slash. On Windows use a rooted drive or UNC path. The path is local to the host, independent of the DisVM virtual filesystem.

**userdata** — optional application pointer or NULL, visible as `call->userdata` inside the module. The loader neither traces nor frees it. Keep it valid through successful close, even if the context is destroyed first.

**out** — writable handle slot owned by the caller. Unchanged on failure. The library must provide `flashvm_native_module_v1` with exact descriptor size, version 1 and compatible core ABI and v3 table. Individual exports are checked when accessed.

## Status and cleanup

**FVM_OK** returns a handle with no registered callbacks. Check the export index and counted name before choosing `fvm_native_module_register` for a name or `fvm_native_module_function` for a private Function.

**FVM_INVALID_ARGUMENT** covers unavailable contexts, missing input or output pointers and invalid path forms. **FVM_NOT_FOUND** means OS loading failed, including missing dependencies. **FVM_UNSUPPORTED** covers an unavailable backend, missing or incompatible descriptor, ABI or table version. **FVM_OUT_OF_MEMORY** indicates allocation failure.

Stop external calls and threads before `fvm_native_module_close`. A running callback prevents group revocation. A failed OS unload leaves registrations revoked and permits only another close. On success discard the handle. If the owner was destroyed first, the host must still close the detached handle on the original thread.

## Example

In lesson 6, `run` examines export 0 and closes the module. The caller retains any non-null handle for cleanup.

```c
if (fvm_native_module_open(vm, argv[1], NULL, &module) == FVM_OK)
{
    ok = run(vm, &module);
}
```

[Build the module](native-c-module.md) · [Complete host](native-c-lifetime.md) · [API · Function](../../flashVM/doc/FVM_NATIVE_MODULE_FUNCTION.md) · [ABI](../../flashVM/include/flashvm/native_module.h) · [Loader](../../flashVM/src/capi/native_module.cpp) · [OS adapter](../../flashVM/src/capi/native_module_platform.cpp)
