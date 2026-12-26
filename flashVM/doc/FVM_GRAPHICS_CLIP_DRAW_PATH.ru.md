# fvm_graphics_clip_draw_path и fvm_graphics_clip_append_path

[English](FVM_GRAPHICS_CLIP_DRAW_PATH.md) · [Численный декодер](FVM_GRAPHICS_PATH_BUILD.ru.md) · [Интеграция AS3](AVM2_GRAPHICS_DRAWPATH.ru.md) · [Урок C89](../examples/embedding/graphics_path/README.ru.md)

## Назначение

Опубликовать отдельный сохраняемый путь рисования в нативном MovieClip с текущими стилями заливки и обводки. Интерпретатор, JIT и хост используют одну реализацию; скриптовый callback или повторный вход в VM не требуется.

```c
#include <flashvm/graphics_path.h>

FVM_Result fvm_graphics_clip_append_path(
    FVM_Context *context, FVM_Object *clip,
    const FVM_Path *path, unsigned int winding);

FVM_Result fvm_graphics_clip_draw_path(
    FVM_Context *context, FVM_Object *clip,
    const long *commands, size_t command_count,
    const double *coordinates, size_t coordinate_count,
    unsigned int winding, unsigned int swf_version);
```

| Функция | Объявление | Реализация |
|---|---|---|
| append_path | [заголовок](../include/flashvm/graphics_path.h#L46) | [исходник](../src/capi/graphics_path_clip.cpp#L270) |
| draw_path | [заголовок](../include/flashvm/graphics_path.h#L51) | [исходник](../src/capi/graphics_path_clip.cpp#L304) |

## Параметры

| Параметр | Контракт |
|---|---|
| context, clip | Существующий контекст и принадлежащий ему нативный клип рисования. Вызывать на потоке-владельце VM; при необходимости удерживать клип корнем GC. |
| path | Заимствованный корректный нативный путь, первая команда непустого пути — MOVE. Функция его копирует. |
| commands, command_count, coordinates, coordinate_count, swf_version | Как в [декодере](FVM_GRAPHICS_PATH_BUILD.ru.md); вместо отдельного параметра пера используется текущее перо клипа. |
| winding | [`FVM_GRAPHICS_PATH_NONZERO`](../include/flashvm/graphics_path.h#L24) (0) либо [`FVM_GRAPHICS_PATH_EVEN_ODD`](../include/flashvm/graphics_path.h#L25) (1). |

При успехе новый сохраняемый путь и конечный курсор публикуются вместе; пустой вход не меняет рисование. Исходный путь после append можно освободить или использовать повторно. Селекторы текущих стилей копируются по существующим правилам владения; это не снимок изменяемых пикселей BitmapData. При ошибке частичные команды не публикуются, перо сохраняется. Неопубликованные выделения впоследствии освобождает GC.

Результаты: [`FVM_OK`](../include/flashvm/flashvm.h#L44), [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) (некорректный вход, чужой владелец, контекст или winding), [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) (версия декодера), [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) (выделение памяти или лимит сохраняемого хранилища). Максимум 4 096 путей и 65 536 команд в одном сохраняемом пути. ABI C90, ядро C++98.

## Ограничения

Каждый вызов публикует отдельную сохраняемую часть. [GraphicsPath](AVM2_SWF10_GRAPHICS_PATH_OBJECT.ru.md) и [drawGraphicsData](FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md) реализованы. Объединение заливки между вызовами и исторические варианты ошибок аргументов ещё требуют проверки. Действуют прежние ограничения рендерера для градиента, bitmap и пространственных обводок.

[Общий API треугольников](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `fvm_graphics_clip_append_path` | function | [include/flashvm/graphics_path.h:46](../include/flashvm/graphics_path.h#L46) |
| `fvm_graphics_clip_draw_path` | function | [include/flashvm/graphics_path.h:51](../include/flashvm/graphics_path.h#L51) |
| `FVM_GRAPHICS_PATH_EVEN_ODD` | macro / define | [include/flashvm/graphics_path.h:25](../include/flashvm/graphics_path.h#L25) |
| `FVM_GRAPHICS_PATH_NONZERO` | macro / define | [include/flashvm/graphics_path.h:24](../include/flashvm/graphics_path.h#L24) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
