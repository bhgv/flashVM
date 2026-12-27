# MouseCursorData и регистрация из AS3 (R10)

[English](AVM2_CURSOR_DATA.md) · [Урок](../examples/actionscript/swf11_mouse_cursor_data/README.ru.md) · [Общий C API](AVM2_CURSOR_IMAGE.ru.md)

С FP10.2 доступен класс flash.ui.MouseCursorData и методы
Mouse.registerCursor/unregisterCursor. Статическое имя класса и
вызов методов проверяются по объявляющему плану. Ссылка `data` —
точный Vector.<BitmapData>, `frameRate` — Number, `hotSpot` — Point.
Новый объект в данной реализации имеет null, 0, Point(0,0).
Прежние профили не получают автоматически новые функции.

При регистрации описатель удерживает вектор и Point, затем
копирует материализованные прямые RGBA8 пиксели через
[`fvm_input_register_cursor`](../include/flashvm/cursor_image.h#L59). Это общий C API для интерпретатора,
JIT, SDL и других хостов; нет собственной копии реестра у AS3.
Изменение BitmapData или Vector после вызова не меняет снимок.
Вектор и Point до регистрации — управляемые ссылки GC.

Проверяются непустое имя, число/размеры кадров, живой BitmapData,
одинаковые размеры, целая горячая точка внутри изображения и
неотрицательная конечная частота. Применяются границы
[переносимого реестра](AVM2_CURSOR_IMAGE.ru.md).
Некорректный снимок отклоняется с ArgumentError 2008,
несоответствие типа поля/описателя — TypeError 1034;
неизвестное имя при удалении — ArgumentError 2008.
Это текущий контракт реализации: точные исторические ошибки,
значения по умолчанию сверх документированной точки (0,0) и
совместимость с ленивыми/нематериализованными BitmapData ещё
требуют сверки с оригинальным плеером. Приведение чужих объектов к
строке имени и проверка final для пользовательских подклассов также
не заявлены как полная историческая совместимость.

Показ нативного указателя остаётся задачей оконного адаптера,
а supportsNativeCursor — независимая декларация хоста. Программный
реестр работает и без окон; [SDL](AVM2_CURSOR_SDL.ru.md) показывает и
анимирует копии кадров; регистрация сама по себе не объявляет
физический курсор. Никаких новых файловых/сетевых разрешений.

[Исторический справочник](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/ui/MouseCursorData.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_register_cursor` | function | [include/flashvm/cursor_image.h:59](../include/flashvm/cursor_image.h#L59) |
<!-- source-links:end -->
