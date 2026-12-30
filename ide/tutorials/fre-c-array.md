# 9. Append to an Array or Vector

[Русский](fre-c-array.ru.md) · [Course / Курс](fre-c-start.md) · [API](fre-c-api-values.md)

![Array 2 → 3](images/fre-c-array.svg)

Suppose script passes an Array of length two with both cells empty. The C callback appends 42 at index 2. The holes remain empty. The same callback can append to a variable-length Vector.<int>. Create a collection-lab directory beside the repository.

## Extension

Save pixels.c. Registration follows earlier lessons. First read length, then create a temporary number token and assign to the first position after the end. Unlike an acquired raster, assignment updates the collection immediately; subsequent failures do not automatically roll back earlier successful assignments.

```c
#include "flashvm/fre.h"

/* EN: Append 42; accept sparse Array or compatible numeric Vector.
 * RU: Добавить 42; принимать Array или совместимый числовой Vector. */
static FREObject append(FREContext ctx, void *data,
    uint32_t argc, FREObject argv[])
{
    uint32_t length;
    FREObject item;
    (void)ctx;
    (void)data;
    if (argc != 1 || FREGetArrayLength(argv[0], &length) != FRE_OK ||
        FRENewObjectFromInt32(42, &item) != FRE_OK ||
        FRESetArrayElementAt(argv[0], length, item) != FRE_OK)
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
        (const uint8_t *)"append", NULL, append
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

## Test host

Save check.cpp. The host builds an ordinary Array of length two and roots it through the call, then checks the identity of the returned object, length three and both holes. The extension itself does not depend on host-private structures.

```cpp
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "src/standard/base_state.hpp"
#include <cstdio>

extern "C" void pixel_init(void **, FREContextInitializer *,
    FREContextFinalizer *);

static bool check(FVM_Context *owner, FVM_Object *fn)
{
    FVM_Object *array = 0;
    FVM_Value arg, out;
    if (fvm_array_create_like(owner, 0, 2, &array, true) != FVM_OK ||
        fvm_gc_pin(owner, array) != FVM_OK)
    {
        return false;
    }
    fvm_value_undefined(&arg);
    arg.type = FVM_VALUE_OBJECT;
    arg.object = array;
    bool ok = fvm_function_invoke(owner, fn, 0, 1, &arg, &out) == FVM_OK &&
        out.type == FVM_VALUE_OBJECT && out.object == array &&
        array->resource_result.number == 3;
    const FVM_Value *item = array->indexed.get(2);
    ok = ok && item && item->type == FVM_VALUE_NUMBER && item->number == 42 &&
        !array->indexed.get(0) && !array->indexed.get(1);
    return fvm_gc_unpin(owner, array) == FVM_OK && ok;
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
        fvm_fre_context_function(ctx, "append", 6, &fn) == FVM_OK)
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
    std::puts(ok ? "holes 0,1 | index 2 = 42" : "pixel check failed");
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
mkdir -p ../collection-lab/out
cd ../collection-lab/out
cmake -DFLASHVM_SRC="$ROOT/flashVM" \
  -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_BUILD_TESTS=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_BUILD_STEPCODE=OFF \
  -DFVM_BUILD_MODELIO=OFF ..
cmake --build . --target pixels
./pixels
```

Build using the recipe below, starting from the repository root. Expect holes 0,1 | index 2 = 42. Replacing the Array with a fixed Vector would reject append. Run flashvm_tests_fre_collections for additional cases.

[FREGetArrayLength](../../flashVM/doc/FREGETARRAYLENGTH.md) · [FREGetArrayElementAt](../../flashVM/doc/FREGETARRAYELEMENTAT.md) · [FRESetArrayLength](../../flashVM/doc/FRESETARRAYLENGTH.md) · [FRESetArrayElementAt](../../flashVM/doc/FRESETARRAYELEMENTAT.md) · [Tests / Проверки](../../flashVM/tests/fre_collections.cpp)

[Previous / Назад](fre-c-bitmap.md) · [Next / Далее](fre-c-api-context.md)
