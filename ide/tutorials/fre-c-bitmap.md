# 8. Edit an image with BitmapData

[Русский](fre-c-bitmap.ru.md) · [Course / Курс](fre-c-start.md) · [API](fre-c-api-values.md)

![ARGB32, mark and release](images/fre-c-bitmap.svg)

In the previous lesson we edited camera bytes. Now accept a FlashVM raster object. Turn the top-left pixel orange and leave the next pixel blue. C writes do not reach the image until release. The diagram shows two pixels; even a modified neighbour in the copy will not reach the original without a mark. Create a separate bitmap-pixels directory beside the repository.

## Extension

Save as pixels.c. Registration of paint follows the preceding lesson.

```c
#include "flashvm/fre.h"

static FREObject paint(FREContext ctx, void *data,
    uint32_t argc, FREObject argv[])
{
    FREBitmapData2 view;
    (void)ctx;
    (void)data;
    if (!argc || FREAcquireBitmapData2(argv[0], &view) != FRE_OK)
    {
        return NULL;
    }
    view.bits32[0] = 0xffe89030U;
    if (FREInvalidateBitmapDataRect(argv[0], 0, 0, 1, 1) != FRE_OK)
    {
        FREReleaseBitmapData(argv[0]);
        return NULL;
    }
    return FREReleaseBitmapData(argv[0]) == FRE_OK ? argv[0] : NULL;
}

/* EN: Publish a single method. Its table stays live after return.
 * RU: Опубликовать один метод. Таблица доступна после возврата. */
static void start(void *data, const uint8_t *type, FREContext ctx,
    uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction entry = {
        (const uint8_t *)"paint", NULL, paint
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

The value 0xffe89030 is alpha FF, red E8, green 90, blue 30. Row y begins at bits32[y * lineStride32]. This adapter does not premultiply and returns rows top-first. Read arguments before acquiring. Always release before return; do not run other VM code while holding a view. These functions work on local BitmapData, not remote objects. The independent AIR test also checks budgets and exceptions.

## Test host

Save check.cpp. This test host creates a 2 × 1 BitmapData and invokes paint through the returned Function, using a private VM helper. The C extension uses only the public header. All eight raster bytes and the returned object identity are checked.

```cpp
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "src/standard/bitmap_state.hpp"
#include <cstdio>

extern "C" void pixel_init(void **, FREContextInitializer *,
    FREContextFinalizer *);

static bool check(FVM_Context *owner, FVM_Object *fn)
{
    FVM_Value arg, out;
    const unsigned char initial[] = {0, 0x40, 0x80, 0xff, 0, 0x40, 0x80, 0xff};
    fvm_detail::vector<unsigned char> data;
    data.assign(initial, initial + sizeof(initial));
    if (fvm_bitmap_create_pixels(owner, 2, 1, true, data, &arg) != FVM_OK ||
        !arg.object || fvm_gc_pin(owner, arg.object) != FVM_OK)
    {
        return false;
    }
    const FVM_BitmapState *state = fvm_bitmap_pixels(arg.object);
    bool ok = state && fvm_function_invoke(owner, fn, 0, 1, &arg, &out) == FVM_OK &&
        out.type == FVM_VALUE_OBJECT && out.object == arg.object &&
        state->pixels.size() == 8 &&
        state->pixels[0] == 0xe8 && state->pixels[1] == 0x90 &&
        state->pixels[2] == 0x30 && state->pixels[3] == 0xff &&
        state->pixels[4] == 0 && state->pixels[5] == 0x40 &&
        state->pixels[6] == 0x80 && state->pixels[7] == 0xff;
    return fvm_gc_unpin(owner, arg.object) == FVM_OK && ok;
}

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
        fvm_fre_context_function(ctx, "paint", 5, &fn) == FVM_OK)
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
    std::puts(ok ? "E8 90 30 FF | 00 40 80 FF" : "pixel check failed");
    return ok ? 0 : 1;
}
```

## Build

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

```sh
ROOT="$PWD"
mkdir -p ../bitmap-pixels/out
cd ../bitmap-pixels/out
cmake -DFLASHVM_SRC="$ROOT/flashVM" \
  -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_BUILD_TESTS=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_BUILD_STEPCODE=OFF \
  -DFVM_BUILD_MODELIO=OFF ..
cmake --build . --target pixels
./pixels
```

Use this CMakeLists.txt and run the commands from the repository root. Expect `E8 90 30 FF | 00 40 80 FF`. Try marking 2 × 1 and also writing orange into bits32[1]: the check should detect the difference.

[Acquire](../../flashVM/doc/FREACQUIREBITMAPDATA2.md) · [Invalidate](../../flashVM/doc/FREINVALIDATEBITMAPDATARECT.md) · [Release](../../flashVM/doc/FRERELEASEBITMAPDATA.md) · [AIR SWF 51 test](../../flashVM/tests/fre_bitmap_data.cpp)

[Previous / Назад](fre-c-bytes.md) · [Next / Далее](fre-c-api-context.md)
