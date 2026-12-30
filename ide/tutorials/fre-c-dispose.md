# 6. Run the counter and revoke the Function

[Русский](fre-c-dispose.ru.md) · [Course](fre-c-start.md) · [API](fre-c-api-context.md)

![The host pin keeps the object alive while disposal revokes the call](images/fre-c-dispose.svg)

Append the entry point to `meter.c`. The file should now contain `add`, `start`, `initialize`, `run` and `main` in this order.

```c
/* [GC:] EN: Keep the old Function alive only to test revocation.
 * RU: Удержать старую Function для проверки отзыва. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_Context *owner = NULL;
    FVM_FREExtension *ext = NULL;
    FVM_FREContext *ctx = NULL;
    FVM_Object *fn = NULL;
    FVM_Value out;
    int pinned = 0, ok = 0;
    if (fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &owner) == FVM_OK &&
        fvm_fre_extension_open(owner, initialize, NULL, &ext) == FVM_OK &&
        fvm_fre_context_create(ext, NULL, &ctx) == FVM_OK &&
        fvm_fre_context_function(ctx, "add", 3, &fn) == FVM_OK &&
        fvm_gc_pin(owner, fn) == FVM_OK)
    {
        pinned = 1;
        ok = run(owner, ctx, fn);
    }
    if (ctx && fvm_fre_context_dispose(ctx) != FVM_OK)
    {
        ok = 0;
    }
    if (pinned)
    {
        if (fvm_function_invoke(owner, fn, NULL, 0, NULL, &out) != FVM_NOT_FOUND)
        {
            ok = 0;
        }
        if (fvm_gc_unpin(owner, fn) != FVM_OK)
        {
            ok = 0;
        }
    }
    if (ext && fvm_fre_extension_close(ext) != FVM_OK)
    {
        ok = 0;
    }
    if (owner)
    {
        fvm_context_destroy(owner);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    puts(ok ? "revoked" : "meter failed");
    return ok ? 0 : 1;
}
```

## Why make one last call?

The adapter already keeps the Function alive until [disposal](../../flashVM/doc/FVM_FRE_CONTEXT_DISPOSE.md). An extra [GC pin](../../flashVM/include/flashvm/gc.h) lets the host safely test a saved reference afterwards. Passing zero arguments to a live `add` would give `FVM_OK` and null. Getting `FVM_NOT_FOUND` proves the method is no longer entered. A pin cannot restore permission to call it.

Release that extra pin while the VM exists. Close the extension after the context. In an extension with workers, arrange for shutdown and join the workers before releasing any data or code they can touch.

## Build from the repository root

Save the following as `../meter/CMakeLists.txt` alongside `meter.c`. Linking to the CMake target brings in the VM's include directory, C++ runtime and dependent libraries. The application source stays in C.

```cmake
cmake_minimum_required(VERSION 3.10)
project(Meter C CXX)
add_subdirectory("${FLASHVM_SRC}" vm)
add_executable(meter meter.c)
target_link_libraries(meter PRIVATE flashvm)
set_target_properties(meter PROPERTIES C_STANDARD 90 C_EXTENSIONS OFF)
```

Open a POSIX shell at the repository root and run these commands. Use an empty `out` directory when changing the profile.

```sh
ROOT="$PWD"
mkdir -p ../meter/out
cd ../meter/out
cmake -DFLASHVM_SRC="$ROOT/flashVM" \
  -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_BUILD_TESTS=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_BUILD_STEPCODE=OFF \
  -DFVM_BUILD_MODELIO=OFF ..
cmake --build . --target meter
./meter
```

A successful run ends with exit code zero and prints these lines.

```text
meter.ready info
add(7) = 7
add(5) = 12
revoked
```

If `meter failed` appears, first check whether the ready message arrived. A missing second sum suggests the wrong increment or a lost context. If both sums printed, inspect disposal and the last invocation. Compare with the [repository counter](../../flashVM/tests/fre_example.c). For the next experiment connect the Function to an [AS3 button](external-functions.md) and clear the button handler before closing.

[Previous](fre-c-notify.md) · [Next](fre-c-api-context.md)
