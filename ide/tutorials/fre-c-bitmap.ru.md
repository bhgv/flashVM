# 8. Изменение изображения BitmapData

[English](fre-c-bitmap.md) · [Course / Курс](fre-c-start.ru.md) · [API](fre-c-api-values.ru.md)

![ARGB32, mark and release](images/fre-c-bitmap.svg)

В прошлом уроке мы меняли байты камеры. Теперь принимаем собственный растровый объект FlashVM. Сделаем верхний левый пиксель оранжевым, оставим соседний синим. В C запись не меняет исходный растр до release. Схема показывает два пикселя; даже если копия соседнего изменена, без отметки он не попадёт в растр. Создайте отдельный каталог bitmap-pixels рядом с репозиторием.

## Расширение

Сохраните как pixels.c. Регистрация функции paint полностью повторяет предыдущий урок.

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

Число 0xffe89030 означает альфа FF, красный E8, зелёный 90, синий 30. Строка y начинается с bits32[y * lineStride32]. Этот адаптер не применяет premultiply и возвращает строки сверху вниз. Читайте параметры до захвата. Всегда освобождайте представление до возврата; не запускайте другой код VM во время захвата. Функции `FREAcquireBitmapData2`, `FREInvalidateBitmapDataRect` и `FREReleaseBitmapData` работают только с локальными BitmapData, не с удалёнными объектами. Независимый AIR-тест проверяет также бюджет и исключения.

## Тестовый хост

Сохраните check.cpp. Этот тестовый хост создаёт BitmapData 2 × 1 и вызывает paint через полученную Function, используя приватный помощник VM. Само C-расширение работает через публичный заголовок. Проверяются все восемь байтов исходного растра и идентичность возвращённого объекта.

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

Используйте CMakeLists.txt ниже и запустите команды из корня репозитория. Должна появиться строка `E8 90 30 FF | 00 40 80 FF`. Попробуйте изменить размер отметки на 2 × 1 и дополнительно записать в bits32[1] оранжевый цвет: проверка должна увидеть различие.

[Acquire](../../flashVM/doc/FREACQUIREBITMAPDATA2.ru.md) · [Invalidate](../../flashVM/doc/FREINVALIDATEBITMAPDATARECT.ru.md) · [Release](../../flashVM/doc/FRERELEASEBITMAPDATA.ru.md) · [AIR SWF 51 test](../../flashVM/tests/fre_bitmap_data.cpp)

[Previous / Назад](fre-c-bytes.ru.md) · [Next / Далее](fre-c-api-context.ru.md)
