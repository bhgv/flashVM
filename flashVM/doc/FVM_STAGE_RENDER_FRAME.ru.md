# fvm_stage_render_frame

[English](FVM_STAGE_RENDER_FRAME.md) · [Stage3D](AVM2_STAGE3D.ru.md) · [StageVideo](FVM_STAGE_VIDEO_COMPOSITE.ru.md)

Нарисовать полный кадр активного SWF для автономного хоста: фон, видео, 3D и обычный список отображения 2D. Это общий C ABI для SDL, будущего интерфейса DisVM и других хостов; функция не выводит кадр в физическое окно, не создаёт GPU и не зависит от GTK.

## Синтаксис

```c
#include <flashvm/path.h>
#include <flashvm/stage.h>
FVM_Result fvm_stage_render_frame(FVM_Context *context, FVM_Object *clip,
    FVM_RasterSurface *dst, const FVM_Affine *view, FVM_RasterColor fallback);
```

Библиотека: flashvm.

## Параметры и время жизни

- context: живой заимствованный контекст; поток владельца вне исполнения, импорта, продвижения, GC и разрушения.
- clip: текущий корень SWF именно этого контекста. Изолированный клип рисовать через [`fvm_movieclip_render_view`](../include/flashvm/movieclip.h#L189), без глобальных видео/3D-плоскостей. Хост отвечает за время жизни корня.
- dst: записываемый RGBA8 straight-alpha растр хоста, от 1 до 4096 пикселей на сторону, stride не менее width × 4, выделено не менее stride × height байт. Padding строк не очищается.
- view: конечная обратимая affine из логических пикселей Stage в пиксели назначения. Все слои используют одно преобразование.
- fallback: копируемый RGBA8 цвет при отсутствии фона Stage. Явная настройка или SWF background имеет приоритет; см. [`fvm_stage_get_background`](../include/flashvm/stage.h#L87) и [`fvm_stage_set_background`](../include/flashvm/stage.h#L92).

Указатели не удерживаются. Функция очищает растр, накладывает video, затем [Stage3D](FVM_STAGE3D_COMPOSITE.ru.md), затем обычную сцену через существующий 2D-рендерер. Она не продвигает таймлайн, не снимает флаг redraw и не вызывает prepare_render вместо хоста. Обход 2D может вызывать существующие getter/callback и возвращать их ошибки. Не вызывать из таких callback.

## Результаты и ошибки

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): кадр готов к передаче оконному, встроенному или удалённому хосту.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): неверный контекст, корень, фаза, растр или affine. Первичная проверка не меняет назначение.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46), [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48), [`FVM_EXCEPTION`](../include/flashvm/flashvm.h#L50) и прочие ошибки слоя возвращаются без продолжения. После начала отрисовки возможен неполный кадр: хост не должен показывать его. Общей транзакции цвета всех слоёв нет, поэтому не требуется дополнительная копия целого viewport.

## Пример C90: один новый кадр

```c
/* EN: Owner context, current root, valid target and view already supplied.
 * RU: Контекст владельца, текущий корень, растр и view уже получены. */
FVM_RasterColor white = {255, 255, 255, 255};
FVM_Result status = fvm_stage_prepare_render(context);
if (status == FVM_OK)
{
    /* EN: Paint all layers once. RU: Нарисовать все слои один раз. */
    status = fvm_stage_render_frame(context, root, &target, &view, white);
}
/* EN: Present only on success. RU: Показывать только при успехе. */
return status;
```

При изменении размера хоста выделить новый растр и пересчитать view; [`fvm_stage_set_viewport`](../include/flashvm/stage.h#L44) передаёт логические размеры Stage и его события отдельно. [Реализация](../src/capi/stage_video_composite.cpp) · [SDL2-хост](../frontend/common/player_impl/presentation.inc) · [Тест SWF видео + 3D + HUD](../examples/actionscript/swf13_stage3d_draw/README.ru.md). Проверка 2D требует сборки AGG или Cairo. Физические GPU и оконные хосты проверяются отдельно.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_EXCEPTION` | enum constant | [include/flashvm/flashvm.h:50](../include/flashvm/flashvm.h#L50) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_render_view` | function | [include/flashvm/movieclip.h:189](../include/flashvm/movieclip.h#L189) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_RasterColor` | struct | [include/flashvm/raster.h:33](../include/flashvm/raster.h#L33) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_get_background` | function | [include/flashvm/stage.h:87](../include/flashvm/stage.h#L87) |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:128](../include/flashvm/stage.h#L128) |
| `fvm_stage_render_frame` | function | [include/flashvm/stage.h:144](../include/flashvm/stage.h#L144) |
| `fvm_stage_set_background` | function | [include/flashvm/stage.h:92](../include/flashvm/stage.h#L92) |
| `fvm_stage_set_viewport` | function | [include/flashvm/stage.h:44](../include/flashvm/stage.h#L44) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
