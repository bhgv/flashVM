# fvm_stage3d_composite

[English](FVM_STAGE3D_COMPOSITE.md) · [AS3 Stage3D](AVM2_STAGE3D.ru.md) · [Композиция StageVideo](FVM_STAGE_VIDEO_COMPOSITE.ru.md)

```c
#include <flashvm/path.h>
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_composite(FVM_Context *context,
    FVM_RasterSurface *dst, const FVM_Affine *view);
```

Линковать flashvm. После завершения исполнения гостя и подготовки события render поток владельца накладывает последние показанные программные плоскости Stage3D на существующий RGBA8-растр хоста. Контекст, назначение и affine заимствуются на время вызова; указатели не сохраняются. Назначение — straight alpha, 1..4096 пикселей на сторону, stride не менее width × 4 байт; память stride × height принадлежит вызывающему. Конечная обратимая affine из пикселей Stage в растр; масштаб, перенос, поворот и shear используют те же отсечение и обратную выборку центров пикселей, что StageVideo.

Читается только front, не активный back и не выбранная текстура. Разместить по x/y плоскости гостя в логических пикселях Stage, с настроенными размерами front; nearest, сохранение padding и прочих пикселей. От нуля до четырёх плоскостей; больший индекс спереди. По умолчанию цвет front закрывает нижние слои (выходная альфа 255); [настройка](FVM_STAGE3D_CONFIGURE.ru.md) позволяет source-over для автономного хоста. Readback всегда сохраняет исходную альфу. Нет живого контекста, скрыта или не настроена плоскость, нет present, нечисловое положение либо нет пересечения — успешный пропуск. Без кода гостя и повторного входа провайдера. Для каждой пересекающейся плоскости выделяется ограниченный приватный снимок после проверки геометрии; все снимки проверяются до первой записи растра и освобождаются до возврата. Не читает GPU и не изменяет target, depth, pipeline, номер present и политику перерисовки.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) — успех/пропуск. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверный контекст/растр/view или непредставимые границы преобразования. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) — не выделена память снимка. Другие ошибки чтения возвращаются без изменений растра. Хост владеет кадром: очистить фон, наложить видео, наложить 3D, нарисовать обычные объекты 2D сверху. При ошибке остановить последовательность; общей транзакции разных операций нет.

См. [desktop-вывод](../frontend/common/player_impl/presentation.inc), [общий композитор плоскостей](../src/capi/stage_video_composite.cpp), [пиксельный тест настоящего SWF](../tests/avm2_stage3d_draw.cpp), [исходник фильма](../examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as). Это эталон CPU, без заявлений о физическом GPU и попиксельной эквивалентности Adobe. Порядок индексов — договор FlashVM, не проверенный эталон Adobe.

Для полного кадра хоста используйте [единый вызов](FVM_STAGE_RENDER_FRAME.ru.md), в котором определён порядок фона, видео, 3D и обычной 2D-сцены.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_composite` | function | [include/flashvm/stage3d.h:44](../include/flashvm/stage3d.h#L44) |
<!-- source-links:end -->
