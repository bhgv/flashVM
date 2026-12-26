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
| append_path | [заголовок](../include/flashvm/graphics_path.h#L46) | [исходник](../src/capi/graphics_path_clip.cpp#L91) |
| draw_path | [заголовок](../include/flashvm/graphics_path.h#L51) | [исходник](../src/capi/graphics_path_clip.cpp#L189) |

## Параметры

| Параметр | Контракт |
|---|---|
| context, clip | Существующий контекст и принадлежащий ему нативный клип рисования. Вызывать на потоке-владельце VM; при необходимости удерживать клип корнем GC. |
| path | Заимствованный корректный нативный путь, первая команда непустого пути — MOVE. Функция его копирует. |
| commands, command_count, coordinates, coordinate_count, swf_version | Как в [декодере](FVM_GRAPHICS_PATH_BUILD.ru.md); вместо отдельного параметра пера используется текущее перо клипа. |
| winding | `FVM_GRAPHICS_PATH_NONZERO` (0) либо `FVM_GRAPHICS_PATH_EVEN_ODD` (1). |

При успехе новый сохраняемый путь и конечный курсор публикуются вместе; пустой вход не меняет рисование. Исходный путь после append можно освободить или использовать повторно. Селекторы текущих стилей копируются по существующим правилам владения; это не снимок изменяемых пикселей BitmapData. При ошибке частичные команды не публикуются, перо сохраняется. Неопубликованные выделения впоследствии освобождает GC.

Результаты: `FVM_OK`, `FVM_INVALID_ARGUMENT` (некорректный вход, чужой владелец, контекст или winding), `FVM_UNSUPPORTED` (версия декодера), `FVM_OUT_OF_MEMORY` (выделение памяти или лимит сохраняемого хранилища). Максимум 4 096 путей и 65 536 команд в одном сохраняемом пути. ABI C90, ядро C++98.

## Ограничения

Каждый вызов публикует отдельную сохраняемую часть. Объединение заливки между разными вызовами, объекты GraphicsPath, drawGraphicsData, drawTriangles, UVT и все исторические варианты ошибок аргументов — отдельная работа по совместимости. Действуют прежние ограничения рендерера для градиента, bitmap и пространственных обводок.
