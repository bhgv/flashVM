# Снимки собственных курсоров контекста (R10)

[English](AVM2_CURSOR_IMAGE.md) · [Стандартные формы](AVM2_MOUSE_CURSOR.ru.md) · [Урок C](../examples/embedding/cursor_image/README.ru.md)

Контекст хранит копии RGBA8 независимо от SDL, интерпретатора, JIT и
GC. С FP10.2 (SWF 11) AS3 выбирает зарегистрированное хостом имя.
Чтение возвращает управляемую строку, не память реестра.

## C API

[flashvm/cursor_image.h](../include/flashvm/cursor_image.h)

| API | Контракт |
| --- | --- |
| [`fvm_input_register_cursor`](../include/flashvm/cursor_image.h#L59) | Копирует кадры, атомарно вставляет или заменяет счётное имя. |
| [`fvm_input_unregister_cursor`](../include/flashvm/cursor_image.h#L65) | Удаляет имя; если выбрано, запрашивает AUTO. |
| [`fvm_input_select_cursor`](../include/flashvm/cursor_image.h#L72) | Выбирает имя без изменения видимости/capability. |
| [`fvm_input_get_cursor_name`](../include/flashvm/cursor_image.h#L79) | Запрашивает счётное имя; копирует с завершающим NUL. |
| [`fvm_input_get_cursor_image`](../include/flashvm/cursor_image.h#L88) | Читает размеры, горячую точку, частоту, число кадров, revision; для стандартной формы NOT_FOUND. |
| [`fvm_input_copy_cursor_frame`](../include/flashvm/cursor_image.h#L89) | Копирует кадр текущего revision; устаревший revision — NOT_FOUND. |
| [`fvm_input_set_cursor_native`](../include/flashvm/cursor_image.h#L95), [`fvm_input_get_cursor_native`](../include/flashvm/cursor_image.h#L96) | Независимая декларация нативного показа собственных курсоров; начально false. |

Вызовы только в потоке владельца. Кадры плотного прямого RGBA8 идут
по строкам сверху слева без padding, все одного размера. Нулевая
частота — первый кадр; положительная — метаданные, а не таймер VM.
Горячая точка — целая координата внутри изображения. Счётные UTF-8/WTF-8
имена сравниваются как UTF-16, включая NUL и одиночные суррогаты;
стандартные имена зарезервированы. Нет общего владения между
контекстами, дескрипторов ОС или указателей внутрь VM. При замене
выбор сохранён, revision контекста увеличивается, видимость неизменна.
Ошибочная проверка или нехватка памяти оставляют прежний снимок.
Копируется только текущий revision.

Границы реализации, не исторического Flash Player: 32×32 на кадр,
64 кадра, 64 имени, 255 байтов имени и 8 МиБ удерживаемых пикселей
на контекст (или меньший ненулевой лимит памяти конфигурации).
При замене временно выделяются новые пиксели до освобождения старых.

## AS3 и хосты

`Vector.<BitmapData>` имеет собственный точный nullable тип элементов
и полное имя класса, а не псевдоним вектора Object. Он используется в [MouseCursorData](AVM2_CURSOR_DATA.ru.md);
AMF-сериализация данного вектора не добавлена.

С FP10.2 `Mouse.supportsNativeCursor` читает явную декларацию хоста,
независимую от supportsCursor, которая не запрещает операции реестра.
[SDL-адаптер](AVM2_CURSOR_SDL.ru.md) проверяет нативную цветную поддержку
и использует снимки для анимации объектов SDL. При AUTO, потере фокуса
или недоступной презентации возвращает владение. Физические устройства
и AUTO по цели остаются следующими работами.

## Повторить

В каталоге сборки CMake вне исходников с примерами и тестами:

```sh
cmake --build . --target flashvm_examples_embedding_cursor_image_main
./flashvm_examples_embedding_cursor_image_main
cmake --build . --target flashvm_tests_avm2_cursor
ctest -R '^flashvm_tests_avm2_cursor$' -V
```

Пример C90 проверяет собственность копии, Unicode, отказ замены,
revision, границы, GC и изоляцию контекстов. Собираемый из исходников
AS3 проверяет типизированный вектор и выбор собственного курсора обоими
движками; старые профили отклоняют выбор. Готовых SWF в Git нет.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_copy_cursor_frame` | function | [include/flashvm/cursor_image.h:89](../include/flashvm/cursor_image.h#L89) |
| `fvm_input_get_cursor_image` | function | [include/flashvm/cursor_image.h:88](../include/flashvm/cursor_image.h#L88) |
| `fvm_input_get_cursor_name` | function | [include/flashvm/cursor_image.h:79](../include/flashvm/cursor_image.h#L79) |
| `fvm_input_get_cursor_native` | function | [include/flashvm/cursor_image.h:96](../include/flashvm/cursor_image.h#L96) |
| `fvm_input_register_cursor` | function | [include/flashvm/cursor_image.h:59](../include/flashvm/cursor_image.h#L59) |
| `fvm_input_select_cursor` | function | [include/flashvm/cursor_image.h:72](../include/flashvm/cursor_image.h#L72) |
| `fvm_input_set_cursor_native` | function | [include/flashvm/cursor_image.h:95](../include/flashvm/cursor_image.h#L95) |
| `fvm_input_unregister_cursor` | function | [include/flashvm/cursor_image.h:65](../include/flashvm/cursor_image.h#L65) |
<!-- source-links:end -->
