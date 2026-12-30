# 7. Меняем красный и синий в ByteArray

[English](fre-c-bytes.md) · [Курс](fre-c-start.ru.md) · [API](fre-c-api-values.ru.md)

![Синий пиксель RGBA становится оранжевым после обмена байтов 0 и 2 в обработчике на C. Курсор остаётся на позиции 1](images/fre-c-bytes.svg)

Камера прислала пиксели RGBA с перепутанными красным и синим каналами. Исправим сразу весь массив за один вызов на C. Для первой проверки возьмём один непрозрачный синий пиксель `24 80 F5 FF`. После обмена в том же формате RGBA он станет оранжевым, `F5 80 24 FF`. Каждая пара шестнадцатеричных цифр обозначает один байт. Зелёный канал и прозрачность останутся прежними.

Это отдельный проект. Сохраните счётчик из урока 6. Создайте рядом с репозиторием каталог `pixels`. Понадобятся исходники FlashVM, CMake версии 3.10 или новее, компиляторы C и C++ и оболочка POSIX. Опыт можно выполнить без AIR SDK и дисплея.

## Напишите расширение на C

Сохраните код в `pixels.c`. [Зарегистрированная функция](fre-c-api-context.ru.md) принимает ровно один локальный ByteArray AVM2. Упакуйте пиксели подряд по четыре байта, без промежутков и заголовка файла. Если передать весь PNG, обмен испортит его содержимое.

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

## Проследите за одним пикселем

При успехе [FREAcquireByteArray](../../flashVM/doc/FREACQUIREBYTEARRAY.ru.md) даёт обработчику временную изменяемую копию всего массива. Даже при позиции 1 доступен байт 0. Сначала проверьте длину целиком. Иначе при неполном последнем пикселе начало массива уже окажется изменённым.

Для первого пикселя сохраните `24`, запишите `F5` в ячейку 0, затем положите `24` в ячейку 2. Перейдите на четыре байта вперёд. Зелёный канал в ячейке 1 и альфа в ячейке 3 сохранят значения. Пустой массив тоже проходит проверку длины. Его указатель равен NULL, тело цикла не выполняется.

Вызовите [FREReleaseByteArray](../../flashVM/doc/FRERELEASEBYTEARRAY.ru.md) с исходным токеном даже для пустого массива или неполного пикселя. В приведённом условии C выполняет освобождение до проверки `!complete`. Если поменять проверки местами, для неполного пикселя освобождение пропустится. При успехе адаптер запишет байты обратно, а указатель потеряет силу. Теперь можно вернуть исходный токен.

## Запустите без ролика

Сохраните код в `check.cpp`. Только тестовый хост использует [внутреннюю функцию C++98](../../flashVM/src/avm2/byte_array.hpp) для создания ByteArray AVM2. В приложении скрипт передаёт свой ByteArray в полученную от хоста Function. Само расширение работает через [открытый заголовок C](../../flashVM/include/flashvm/fre.h).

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

При [поиске функции](../../flashVM/doc/FVM_FRE_CONTEXT_FUNCTION.ru.md) хост считает шесть байтов имени `swapRB` без конечного нуля. На время проверки [закрепляем объект](../../flashVM/include/flashvm/gc.h) и сравниваем и саму ссылку, и содержимое. Позиция 1 поможет заметить случайное чтение с курсора. Если байты не изменились или обработчик вернул другой объект, проверка не пройдёт.

## Соберите и проверьте

Сохраните этот код в `CMakeLists.txt` рядом с обоими исходниками.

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

Выполните команды из корня репозитория.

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

Ожидайте код выхода 0 и строку `F5 80 24 FF   position=1`. Для дополнительной проверки выполните обмен дважды. Должны вернуться исходные байты. Чтобы проверить неполный пиксель, уберите последний байт только из `input`. Прежняя проверка теперь должна напечатать `pixel check failed`. Для проверки самого отказа сравните `out.type` с `FVM_VALUE_NULL`, а неизменённый массив с укороченным `input` по его новой длине.

## Если захват не удался

Сначала прочитайте другие аргументы. Пока захват активен, все операции FRE в этом потоке, кроме освобождения, возвращают `FRE_ILLEGAL_STATE`. В захвате также откажут для общей памяти Worker и внутренних буферов потоков данных. При нехватке [бюджета вызова](../../flashVM/doc/FRE_ADAPTER.ru.md#byte-array) получите `FRE_INSUFFICIENT_MEMORY`. После отказа освобождение не требуется. Если выйти после успешного захвата без освобождения, вызов завершится ошибкой, а изменения копии потеряются. Не сохраняйте указатель для рабочего потока или следующего вызова.

[Регрессионный тест AIR SWF 51](../../flashVM/tests/fre_byte_array.cpp) вызывает API из байткода ActionScript и проверяет устаревшие токены, ошибочные освобождения и восстановление после отказа. В каталоге сборки из урока 1 соберите и запустите `flashvm_tests_fre_byte_array`.

[Назад](fre-c-dispose.ru.md) · [Дальше](fre-c-api-context.ru.md)
