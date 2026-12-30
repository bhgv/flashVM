# C 6. Вызов Function после закрытия

[English](native-c-lifetime.md)

Нам нужны две независимые гарантии. Хост должен удержать сохранённую Function, пока ею пользуется. Загрузчик должен пресечь вход через эту Function в код закрытой библиотеки. Проверим оба правила одним опытом. Между закрытием и повторным вызовом запустим сборку мусора.

![Закреплённая Function переживает сборку мусора. Закрытие модуля отзывает обработчик.](images/native-c-lifetime.svg)

## 1. Сохраняем отдельную Function

Создайте `native-lab/client.c` рядом с `module.c`. Перед началом убедитесь, что ваша проверенная `scale.so` из урока 5 лежит в `native-lab/build`.

```c
/* Copyright (c) 2026 bhgv
 * [GC:] EN: Test a trusted library. RU: Проверить доверенную библиотеку.
 */
#include "flashvm/native_module.h"
#include <stdio.h>
#include <string.h>


/* [GC:] EN: Test and close *module in vm. Leave a failed close for main.
 * RU: Проверить и закрыть *module в vm. При отказе закрытие повторит main. */
static int run(FVM_Context *vm, FVM_NativeModule *module[])
{
    FVM_Object *fn;
    FVM_Value args[2];
    FVM_Value out;
    const char *name;
    size_t size;
    int ok;
    if (fvm_native_module_export_name(*module, 0, &name, &size) != FVM_OK ||
        size != sizeof("scale") - 1 || memcmp(name, "scale", size) ||
        fvm_native_module_function(*module, 0, NULL, &fn) != FVM_OK ||
        fvm_gc_pin(vm, fn) != FVM_OK)
    {
        return 0;
    }
    fvm_value_number(&args[0], 6);
    fvm_value_number(&args[1], 7);
    ok = fvm_function_invoke(vm, fn, NULL, 2, args, &out) == FVM_OK &&
        out.type == FVM_VALUE_NUMBER && out.number == 42;
    if (fvm_native_module_close(*module) == FVM_OK)
    {
        *module = NULL;
        ok = ok && fvm_gc_collect(vm, NULL) == FVM_OK &&
            fvm_function_invoke(vm, fn, NULL, 2, args, &out) == FVM_NOT_FOUND;
    }
    else
    {
        ok = 0;
    }
    return fvm_gc_unpin(vm, fn) == FVM_OK && ok;
}


/* EN: Supply one absolute path. Exit zero only after both checks.
 * RU: Передать один абсолютный путь. Ноль означает успех обеих проверок. */
int main(int argc, char *argv[])
{
    FVM_Config cfg;
    FVM_Runtime *rt = NULL;
    FVM_Context *vm = NULL;
    FVM_NativeModule *module = NULL;
    int ok = 0;
    if (argc != 2 || fvm_config_init(&cfg) != FVM_OK ||
        fvm_runtime_create(&cfg, &rt) != FVM_OK)
    {
        return 1;
    }
    if (fvm_context_create(rt, &vm) == FVM_OK)
    {
        if (fvm_native_module_open(vm, argv[1], NULL, &module) == FVM_OK)
        {
            ok = run(vm, &module);
        }
        fvm_context_destroy(vm);
    }
    if (module && fvm_native_module_close(module) != FVM_OK)
    {
        fputs("close failed\n", stderr);
    }
    fvm_runtime_destroy(rt);
    puts(ok ? "42 -> FVM_NOT_FOUND" : "FAILED");
    return ok ? 0 : 1;
}
```

**Находим нужный экспорт.** Хост открывает путь из командной строки. В опыте доверенный файл выбираете вы. В рабочем приложении хост обязан сам разрешить загрузку до вызова open. Первый экспорт имеет индекс 0. Сначала сверяем длину имени в байтах, затем вызываем `memcmp`. В конце заимствованного имени может не быть нуля.

**Удерживаем Function.** Передав NULL вместо захваченного объекта, получаем отдельную Function без дополнительной ссылки. Глобальное имя scale не появляется. Сразу закрепляем Function. Для этого расчёта при вызове вместо объекта-получателя можно передать NULL. Проверяем и тип, и само число.

**Отзываем обработчик.** При успешном закрытии дескриптор теряет силу. Обнуляем переменную вызывающего кода, чтобы исключить повторное закрытие. Запускаем сборку мусора и вызываем всё ещё закреплённую Function с теми же аргументами. Ожидаем FVM_NOT_FOUND. После успешного закрепления всегда снимаем его, даже при неудачной проверке. После снятия защиты к сохранённому указателю больше не обращаемся.

При досрочном выходе открытый дескриптор остаётся у хоста. Для уборки уничтожаем контекст и в том же потоке закрываем отсоединённый дескриптор. Если и это не удаётся, выводим сообщение. В длительно работающем хосте сохраните дескриптор для повторного закрытия и оставьте в живых данные приложения. Из самого обработчика выгрузку не запрашивайте.

## 2. Запускаем из корня репозитория

```sh
cd native-lab/build
cmake -DLESSON=client.c ..
cmake --build . --target native-lesson
./native-lesson "$PWD/scale.so"
```

**Проверка.** Ожидается `42 -> FVM_NOT_FOUND`. Попробуйте `./native-lesson ./scale.so`. Относительный путь должен привести к отказу. Для возврата к исходному хосту выполните `cmake -DLESSON=main.c ..` и пересоберите программу.

## 3. Подключаем кнопку AS3

Откройте [урок про кнопку AS3](external-functions.ru.md). В нём хост передаёт объект Function методу setHandler и откладывает вызов до нажатия. Та кнопка передаёт один аргумент, 41. Пример на C прибавляет 100. Наша scale требует два аргумента и отклонит одиночный. Чтобы подключить её к той же кнопке, сначала напишите обёртку с одним аргументом и фиксированным множителем. Тогда обработчик C можно будет заменить функцией DisVM без переделки кнопки.

[Назад · Библиотека](native-c-module.ru.md) · [API · Модуль](native-c-api-module.ru.md) · [API · Function](../../flashVM/doc/FVM_NATIVE_MODULE_FUNCTION.ru.md) · [Закрепление](../../flashVM/doc/GC_NATIVE_ROOTS.ru.md) · [Исходники кнопки](../../flashVM/examples/embedding/lease_button/README.ru.md) · [Загрузчик](../../flashVM/src/capi/native_module.cpp)
