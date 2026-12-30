# 9. Добавление элемента в Array и Vector

[English](fre-c-array.md) · [Course / Курс](fre-c-start.ru.md) · [API](fre-c-api-values.ru.md)

![Array 2 → 3](images/fre-c-array.svg)

Пусть сценарий передал Array длины два с пустыми ячейками. C-функция допишет 42 в индекс 2. Существующие пропуски сохраняются. Этот же обработчик принимает изменяемый Vector.<int> с числовыми ячейками. Создайте каталог collection-lab рядом с репозиторием.

## Расширение

Сохраните pixels.c. Регистрация такая же, как в предыдущих уроках. Сначала получаем длину, затем создаём временный токен числа и записываем в первую свободную позицию после конца. В отличие от захвата растра, прямое присваивание сразу меняет коллекцию; при дальнейшей ошибке нет автоматического отката уже выполненных присваиваний.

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

## Тестовый хост

Сохраните check.cpp. Хост создаёт обычный Array длины два, удерживает его до вызова, затем проверяет возвращённый объект, длину три и обе пустые ячейки. Сам обработчик не зависит от приватных структур хоста.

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

## Сборка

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

Соберите по рецепту ниже из корня репозитория. Ожидается holes 0,1 | index 2 = 42. Если заменить Array на фиксированный Vector, добавление будет отклонено. Для дополнительных проверок запустите flashvm_tests_fre_collections.

[FREGetArrayLength](../../flashVM/doc/FREGETARRAYLENGTH.ru.md) · [FREGetArrayElementAt](../../flashVM/doc/FREGETARRAYELEMENTAT.ru.md) · [FRESetArrayLength](../../flashVM/doc/FRESETARRAYLENGTH.ru.md) · [FRESetArrayElementAt](../../flashVM/doc/FRESETARRAYELEMENTAT.ru.md) · [Tests / Проверки](../../flashVM/tests/fre_collections.cpp)

[Previous / Назад](fre-c-bitmap.ru.md) · [Next / Далее](fre-c-api-context.ru.md)
