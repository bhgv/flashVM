# SWF 10–12 · Запрос стандартного курсора

[English](README.md) · [API](../../../doc/AVM2_MOUSE_CURSOR.ru.md) · [Исходник](CursorMovie.as)

Пример читает константы MouseCursor, задаёт hand и ibeam, скрывает
курсор и проверяет, что ошибочная строка не меняет форму.
Хост теста явно включает и выключает наличие постоянного указателя.
Физическая иконка не требуется для проверки.

Настройте сборку с тестами и `-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`:

```sh
cmake --build . --target flashvm_tests_avm2_cursor
ctest -R '^flashvm_tests_avm2_cursor$' -V
```

Проверяются 192 случая: 4 версии SWF, 6 профилей, 2 декларации хоста,
2 движка, 2 режима ASC. Старые профили отклоняют статические имена.
Сборка SWF — во временном каталоге, бинарники в Git не добавляются.
API: Mouse.cursor, Mouse.hide, Mouse.supportsCursor, Mouse.supportsNativeCursor,
MouseCursor, [общий C API](../../../doc/AVM2_MOUSE_CURSOR.ru.md).

Хост регистрирует имя `demo` через [C API снимков](../../../doc/AVM2_CURSOR_IMAGE.ru.md).
Фильм проверяет выбор и время жизни строки с FP10.2, отказ старых профилей,
точный `Vector.<BitmapData>` и TypeError при ошибочной записи.

## Настоящий SDL-плеер

[CursorHostMovie.as](CursorHostMovie.as) проверяет декларацию хоста до
первого кадра: стандартные и цветные — X11 true, dummy false.
Исходник регистрирует два кадра и выбирает своё имя. Сборка происходит во временном
каталоге, оба режима проверяются через настоящий player с нулевым fallback.
[Как запустить SDL-регрессию](../../../doc/AVM2_CURSOR_SDL.ru.md).
