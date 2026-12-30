# C 1. Вызов функции из FlashVM

[English](native-c-start.md)

Допустим, инструменту рисования нужно масштабировать отрезок. Расчёт уже написан на C. Дадим ему имя `scale` в виртуальной машине. Тогда вызывающему коду для `scale(6, 7)` не понадобится адрес функции в памяти. Начнём с маленькой программы, которая создаёт ВМ, устанавливает функцию и проверяет результат. Окно и SWF пока не нужны.

![Хост передаёт 6 и 7. Обработчик кладёт 42 на стек. Единица выбирает этот результат.](images/native-c-start.svg)

**Выбираем способ вызова.** У Lua заимствован приём работы с аргументами на временном стеке и возвратом числа результатов. Значения, объекты и среда исполнения принадлежат FlashVM. Готовая двоичная библиотека Lua сюда не подойдёт. Стек удобен для встроенных функций с именем, в том числе для AVM1 ActionCallFunction. В уроках 2–4 разберём ошибки, свойства и версии API. В уроках 5–6 перенесём расчёт в библиотеку, которую можно закрыть, даже если у ActionScript 3 остался объект Function.

Для расширения AIR с ExtensionContext и FREObject откройте [курс C для Flash/Flex](fre-c-start.ru.md). Если кнопка уже принимает объект Function, загляните в [урок про C и DisVM](external-functions.ru.md).

## 1. Готовим хост

Понадобятся полное дерево проекта, компилятор C89, инструменты сборки C++ для FlashVM, Python 3 и CMake 3.10 или новее. Команды рассчитаны на Linux. В корне репозитория рядом с `flashVM` создайте папку `native-lab`. Сохраните этот файл как `native-lab/main.c`.

```c
/* Copyright (c) 2026 bhgv
 * EN: Host a C callback. RU: Вызов функции C из хоста.
 */
#include "flashvm/native_api.h"
#include <stdio.h>


/* EN: Multiply two borrowed arguments. Return one result or an error.
 * RU: Умножить два аргумента стека. Вернуть один результат либо ошибку. */
static int scale(FVM_Stack *s)
{
    double x;
    double factor;
    FVM_Result rc;
    if (fvm_stack_size(s) != 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    rc = fvm_stack_checknumber(s, 1, &x);
    if (rc == FVM_OK)
    {
        rc = fvm_stack_checknumber(s, 2, &factor);
    }
    if (rc == FVM_OK)
    {
        rc = fvm_stack_pushnumber(s, x * factor);
    }
    return rc == FVM_OK ? 1 : rc;
}


/* EN: Bind scale for the life of vm. RU: Связать scale на время жизни vm. */
static FVM_Result install(FVM_Context *vm)
{
    return fvm_stack_register_cfunction(vm, "scale", scale, NULL);
}


/* EN: Verify the call in the owning thread. Return zero on success.
 * RU: Проверить вызов в потоке владельца. При успехе вернуть ноль. */
int main(void)
{
    FVM_Config cfg;
    FVM_Runtime *rt = NULL;
    FVM_Context *vm = NULL;
    FVM_Value args[2];
    FVM_Value result;
    int failed = 1;
    if (fvm_config_init(&cfg) != FVM_OK ||
        fvm_runtime_create(&cfg, &rt) != FVM_OK)
    {
        return 1;
    }
    if (fvm_context_create(rt, &vm) == FVM_OK)
    {
        fvm_value_number(&args[0], 6);
        fvm_value_number(&args[1], 7);
        if (install(vm) == FVM_OK &&
            fvm_call(vm, "scale", 2, args, &result) == FVM_OK &&
            result.type == FVM_VALUE_NUMBER && result.number == 42)
        {
            printf("scale(6, 7) = %.0f\n", result.number);
            failed = 0;
        }
        fvm_context_destroy(vm);
    }
    fvm_runtime_destroy(rt);
    return failed;
}
```

**Начните чтение с main.** Конфигурация задаёт исходные настройки. В среде исполнения создаём контекст, в котором будет видно имя функции. Два вызова `fvm_value_number` заполняют обычный массив C типизированными значениями, начиная с нулевого элемента. При ошибке проверка обрывается до чтения результата. Контекст освобождаем раньше среды исполнения, в том числе при неудачной проверке.

**Теперь прочитайте обработчик сверху вниз.** Последний NULL в `install` означает отсутствие захваченного объекта. При входе в ячейке 1 лежит длина, в ячейке 2 множитель. Сначала проверяем число аргументов. Каждый следующий шаг выполняем при успехе предыдущего. Последняя операция кладёт на вершину 42. Функция C возвращает количество результатов, то есть 1. Если там вернуть 42, получится запрос на 42 результата.

## 2. Собираем программу

Сохраните `native-lab/CMakeLists.txt`. Цель `flashvm` из подкаталога ВМ подключает заголовки и зависимые библиотеки. Пример компилируем как C90, а линковку поручаем инструментам C++ для подключения среды исполнения. Переменная LESSON позволит сменить исходник хоста в шестом уроке.

```cmake
# Copyright (c) 2026 bhgv
# EN: Build one C lesson. RU: Собрать урок на C.
cmake_minimum_required(VERSION 3.10)
project(NativeLesson C CXX)
set(LESSON main.c CACHE STRING "Host source")
add_subdirectory("${VM_SOURCE}" vm EXCLUDE_FROM_ALL)
add_executable(native-lesson "${LESSON}")
set_target_properties(native-lesson PROPERTIES C_STANDARD 90
    C_EXTENSIONS OFF LINKER_LANGUAGE CXX)
target_link_libraries(native-lesson PRIVATE flashvm)
```

Запустите из корня репозитория. Минимальный профиль выбирает ВМ без окна, шрифтов, графических кодеков и мультимедиа. Остальные параметры отключают сборку настольного интерфейса, примеров, тестов и библиотек моделей, снимают требование растрового вывода. Файлы сборки останутся в отдельной папке.

```sh
mkdir -p native-lab/build
cd native-lab/build
cmake -DVM_SOURCE="$PWD/../../flashVM" -DFVM_BUILD_TESTS=OFF \
 -DFVM_ENABLE_RENDER=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF \
 -DFVM_BUILD_EXAMPLES=OFF -DFVM_BUILD_MODELIO=OFF \
 -DFVM_BUILD_STEPCODE=OFF \
 -DFVM_DEFS_FILE="$PWD/../../flashVM/cmake/profiles/minimal-jit.defs" \
 -DLESSON=main.c ..
cmake --build . --target native-lesson
./native-lesson
```

**Проверка.** Ожидается `scale(6, 7) = 42` и код завершения 0. Если CMake просит FFmpeg, проверьте путь к minimal-jit.defs и настройте сборку в чистом каталоге. При коде 1 отдельно проверьте регистрацию и статус вызова, прежде чем читать число. Для уроков 2–4 оставьте терминал в `native-lab/build`.

[Дальше · Ошибочные аргументы](native-c-stack.ru.md) · [API · Регистрация](native-c-api-callback.ru.md) · [Модель стека](../../flashVM/doc/LUA_STYLE_API.ru.md) · [Готовый пример проекта](../../flashVM/examples/extending/lua_style/main.c) · [Значения хоста](../../flashVM/include/flashvm/value.h) · [Реализация](../../flashVM/src/capi/stack_c.cpp)
