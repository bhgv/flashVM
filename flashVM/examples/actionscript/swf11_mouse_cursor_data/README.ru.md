# SWF 11–12 · MouseCursorData

[English](README.md) · [API](../../../doc/AVM2_CURSOR_DATA.ru.md) · [Исходник](CursorDataMovie.as)

Создайте два BitmapData размером 2×2, заполните `Vector.<BitmapData>`,
задайте горячую точку (1,0) и частоту 12.5. Вызовите `Mouse.registerCursor`,
затем выберите имя через Mouse.cursor. Измените первый BitmapData,
удалите второй и очистите вектор: зарегистрированные пиксели
независимы. Не требуется поддержка системного указателя.

```sh
cmake --build . --target flashvm_tests_avm2_cursor_data
ctest -R '^flashvm_tests_avm2_cursor_data$' -V
```

При настройке укажите `-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`. Тест
собирает SWF 9–12 во временном каталоге, проверяет 96 комбинаций
(два режима ASC, шесть профилей, два движка, четыре контейнера).
Предыдущее имя сохраняется при неверной замене; удаление выбранного
имени возвращает AUTO. Реестр проверяется через C API после GC.
[Снимки C API](../../../doc/AVM2_CURSOR_IMAGE.ru.md).

Для нативной анимации и исходника настоящего плеера см. [урок SDL](../../../doc/AVM2_CURSOR_SDL.ru.md).
