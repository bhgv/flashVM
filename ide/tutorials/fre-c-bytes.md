# 7. Swap red and blue in a ByteArray

[Русский](fre-c-bytes.ru.md) · [Course](fre-c-start.md) · [API](fre-c-api-values.md)

![A blue RGBA pixel becomes orange when the C callback exchanges bytes zero and two. The cursor stays at one](images/fre-c-bytes.svg)

A camera sent you RGBA pixels with red and blue reversed. Fix every pixel in a single native call. For a first check use one opaque blue pixel, `24 80 F5 FF`. Interpreting the edited bytes as RGBA should give orange, `F5 80 24 FF`. Each pair of hexadecimal digits represents one byte. Green and opacity stay unchanged.

This is a separate project. Keep the counter from lesson 6. Create a directory called `pixels` beside the repository. You need the FlashVM source tree, CMake 3.10 or newer, C and C++ compilers and a POSIX shell. The lab runs without the AIR SDK or a display.

## Write the C extension

Save this as `pixels.c`. The [registered function](fre-c-api-context.md) accepts exactly one local AVM2 ByteArray. The caller supplies pixels packed four bytes each with no padding or file header. Passing a whole PNG would corrupt its contents.

```c
#include "flashvm/fre.h"

/* EN: Return the edited array, or AS null for incomplete pixels.
 * RU: Вернуть изменённый массив, а при неполном пикселе вернуть null AS. */
static FREObject swap_rb(FREContext ctx, void *data,
    uint32_t argc, FREObject argv[])
{
    FREByteArray view;
    uint32_t i;
    int complete;
    (void)ctx;
    (void)data;
    if (argc != 1 || FREAcquireByteArray(argv[0], &view) != FRE_OK)
    {
        return NULL;
    }
    complete = (view.length % 4 == 0);
    if (complete)
    {
        for (i = 0; i < view.length; i += 4)
        {
            uint8_t red = view.bytes[i];
            view.bytes[i] = view.bytes[i + 2];
            view.bytes[i + 2] = red;
        }
    }
    if (FREReleaseByteArray(argv[0]) != FRE_OK || !complete)
    {
        return NULL;
    }
    return argv[0];
}

/* EN: Publish a single method. Its table stays live after return.
 * RU: Опубликовать один метод. Таблица доступна после возврата. */
static void start(void *data, const uint8_t *type, FREContext ctx,
    uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction entry = {
        (const uint8_t *)"swapRB", NULL, swap_rb
    };
    (void)data;
    (void)type;
    (void)ctx;
    *count = 1;
    *table = &entry;
}

/* EN: No native state to finalize. RU: Нативных данных для очистки нет. */
void pixel_init(void **data, FREContextInitializer *init,
    FREContextFinalizer *finish)
{
    *data = NULL;
    *init = start;
    *finish = NULL;
}
```

## Follow one pixel

On success [FREAcquireByteArray](../../flashVM/doc/FREACQUIREBYTEARRAY.md) lends the callback a writable copy of the entire array. A cursor at 1 still gives you byte 0. Check the full length before writing. Otherwise a truncated last pixel could leave earlier pixels changed.

For the first pixel, save `24`, write `F5` into slot 0, then put `24` into slot 2. Advance four bytes. The green byte in slot 1 and alpha in slot 3 keep their original values. An empty array also passes the length check. Its pointer is NULL and the loop never runs.

Call [FREReleaseByteArray](../../flashVM/doc/FRERELEASEBYTEARRAY.md) with the original token even for an empty or malformed input. In the condition above, C evaluates the release before testing `!complete`. Reversing those checks would skip release on malformed input. Successful release copies the bytes back and invalidates the pointer. The callback can now return the original token.

## Run without a movie

Save this as `check.cpp`. Only the test host uses the [private C++98 helper](../../flashVM/src/avm2/byte_array.hpp) to make an AVM2 ByteArray. In an application, script passes its ByteArray to the Function supplied by the host. The extension itself uses the [public C header](../../flashVM/include/flashvm/fre.h).

```cpp
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "src/avm2/byte_array.hpp"
#include <cstdio>
#include <cstring>

extern "C" void pixel_init(void **, FREContextInitializer *,
    FREContextFinalizer *);

/* [GC:] EN: Keep the test array alive through the call and comparison.
 * RU: Удержать тестовый массив до конца вызова и проверки. */
static bool check(FVM_Context *owner, FVM_Object *fn)
{
    const uint8_t input[] = {0x24, 0x80, 0xf5, 0xff};
    const uint8_t expected[] = {0xf5, 0x80, 0x24, 0xff};
    FVM_Value arg, out;
    if (fvm_avm2::new_byte_array(owner, 3, arg) != FVM_OK)
    {
        return false;
    }
    fvm_avm2::ByteArray *a = fvm_avm2::byte_array(owner, arg);
    if (!a)
    {
        return false;
    }
    a->data.assign(input, input + sizeof(input));
    a->position = 1;
    if (fvm_gc_pin(owner, arg.object) != FVM_OK)
    {
        return false;
    }
    bool ok = fvm_function_invoke(owner, fn, 0, 1, &arg, &out) == FVM_OK &&
        out.type == FVM_VALUE_OBJECT && out.object == arg.object &&
        a->position == 1 && a->data.size() == sizeof(expected) &&
        std::memcmp(a->data.begin(), expected, sizeof(expected)) == 0;
    return fvm_gc_unpin(owner, arg.object) == FVM_OK && ok;
}

/* EN: Release every successful acquisition in reverse order.
 * RU: Освободить полученные ресурсы в обратном порядке. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *owner = 0;
    FVM_FREExtension *ext = 0;
    FVM_FREContext *ctx = 0;
    FVM_Object *fn = 0;
    bool ok = false;
    if (fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &owner) == FVM_OK &&
        fvm_fre_extension_open(owner, pixel_init, 0, &ext) == FVM_OK &&
        fvm_fre_context_create(ext, 0, &ctx) == FVM_OK &&
        fvm_fre_context_function(ctx, "swapRB", 6, &fn) == FVM_OK)
    {
        try
        {
            ok = check(owner, fn);
        }
        catch (...)
        {
            ok = false;
        }
    }
    if (ctx && fvm_fre_context_dispose(ctx) != FVM_OK)
    {
        ok = false;
    }
    if (ext && fvm_fre_extension_close(ext) != FVM_OK)
    {
        ok = false;
    }
    if (owner)
    {
        fvm_context_destroy(owner);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    std::puts(ok ? "F5 80 24 FF   position=1" : "pixel check failed");
    return ok ? 0 : 1;
}
```

The [host lookup](../../flashVM/doc/FVM_FRE_CONTEXT_FUNCTION.md) counts six bytes of `swapRB` without its terminator. The test [pins the object](../../flashVM/include/flashvm/gc.h) while checking both its identity and its bytes. Setting position to 1 catches accidental reads from the cursor. An unchanged copy or a different result object fails this check.

## Build and check

Save this as `CMakeLists.txt` next to the two sources.

```cmake
cmake_minimum_required(VERSION 3.10)
project(Pixels C CXX)
add_subdirectory("${FLASHVM_SRC}" vm)
add_executable(pixels pixels.c check.cpp)
target_include_directories(pixels PRIVATE "${FLASHVM_SRC}")
target_link_libraries(pixels PRIVATE flashvm)
set_target_properties(pixels PROPERTIES C_STANDARD 90 C_EXTENSIONS OFF
    CXX_STANDARD 98 CXX_EXTENSIONS OFF)
```

Start at the repository root and run these commands.

```sh
ROOT="$PWD"
mkdir -p ../pixels/out
cd ../pixels/out
cmake -DFLASHVM_SRC="$ROOT/flashVM" \
  -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_BUILD_TESTS=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_BUILD_STEPCODE=OFF \
  -DFVM_BUILD_MODELIO=OFF ..
cmake --build . --target pixels
./pixels
```

Expect exit code zero and `F5 80 24 FF   position=1`. For an extra check apply the same swap twice. The original bytes should return. To see the incomplete-pixel case, remove the last byte of `input` only. The existing check should now print `pixel check failed`. To verify that refusal, compare `out.type` with `FVM_VALUE_NULL` and the unmodified array with the shortened `input` using its own size.

## When acquisition fails

Read other arguments first. While holding a view, all other FRE operations except release on this thread return `FRE_ILLEGAL_STATE`. Shared Worker storage and private stream buffers also reject acquisition. Running out of the [call budget](../../flashVM/doc/FRE_ADAPTER.md#byte-array) gives `FRE_INSUFFICIENT_MEMORY`. A failed acquisition needs no release. Leaving a successful one open fails the invocation and discards pending edits. Never keep the pointer for a worker or for a later callback.

The [AIR SWF 51 regression test](../../flashVM/tests/fre_byte_array.cpp) exercises this API from compiled ActionScript bytecode, including stale handles, failed releases and recovery. In the build directory from lesson 1, build and run `flashvm_tests_fre_byte_array`.

[Previous](fre-c-dispose.md) · [Next](fre-c-api-context.md)
