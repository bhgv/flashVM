# 6. Запускаем счётчик и отзываем Function

[English](fre-c-dispose.md) · [Курс](fre-c-start.ru.md) · [API](fre-c-api-context.ru.md)

![Хост удерживает объект, пока закрытие контекста отзывает возможность вызова](images/fre-c-dispose.svg)

Добавьте точку входа в конец `meter.c`. Теперь в файле должны идти `add`, `start`, `initialize`, `run` и `main` в таком порядке.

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

## Зачем ещё один вызов

Адаптер удерживает Function до [освобождения контекста](../../flashVM/doc/FVM_FRE_CONTEXT_DISPOSE.ru.md). Дополнительное [закрепление для GC](../../flashVM/include/flashvm/gc.h) позволяет после этого безопасно проверить сохранённую ссылку. Вызов работающего `add` без аргументов дал бы `FVM_OK` и null. Ответ `FVM_NOT_FOUND` показывает, что управление до метода уже не дошло. Закрепление объекта не возвращает право вызова.

Снимите своё закрепление, пока VM существует. Закройте расширение после контекста. Если есть рабочие потоки, остановите их и дождитесь завершения до освобождения доступных им данных и кода.

## Сборка из корня репозитория

Сохраните следующий текст как `../meter/CMakeLists.txt` рядом с `meter.c`. Цель CMake подтянет заголовки VM, среду выполнения C++ и зависимые библиотеки. Исходный текст приложения остаётся на C.

```cmake
cmake_minimum_required(VERSION 3.10)
project(Meter C CXX)
add_subdirectory("${FLASHVM_SRC}" vm)
add_executable(meter meter.c)
target_link_libraries(meter PRIVATE flashvm)
set_target_properties(meter PROPERTIES C_STANDARD 90 C_EXTENSIONS OFF)
```

Откройте оболочку POSIX в корне репозитория и выполните команды. При смене профиля используйте пустой каталог `out`.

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

Успешная программа завершится с кодом 0 и выведет четыре строки.

```text
meter.ready info
add(7) = 7
add(5) = 12
revoked
```

При сообщении `meter failed` проверьте, пришло ли уведомление о готовности. Если нет второй суммы, проверьте приращение и сохранность контекста. Если обе суммы выведены, проверьте освобождение контекста и последний вызов. Сравните с [готовым счётчиком](../../flashVM/tests/fre_example.c). Следующий опыт можно провести с [кнопкой AS3](external-functions.ru.md). Перед закрытием снимите обработчик кнопки.

[Назад](fre-c-notify.ru.md) · [Дальше](fre-c-api-context.ru.md)
