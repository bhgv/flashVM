# fvm_stage_prepare_render

[English](FVM_STAGE_PREPARE_RENDER.md) · [Сцена и события](AVM2_SCENES_EVENTS.ru.md)

Вызывайте функцию в потоке владельца перед построением свежего изображения
Stage. После решения хоста начать вывод ActionScript получает возможность
изменить список отображения. Для композиции или сдвига уже готовых пикселей
используйте изображение из кэша напрямую.

```c
#include <flashvm/stage.h>

FVM_Result fvm_stage_prepare_render(FVM_Context *context);
```

`context` — заимствованный контекст, которому принадлежит отображаемый
фильм. Сохраняйте его действительным до возврата функции и выполняйте
операции с контекстом последовательно. Подключите библиотеку FlashVM.
Функция не принимает владение и не возвращает заимствованные указатели.

Функция доставляет ожидающее уведомление fullscreen, затем [доступность StageVideo и renderState плоскостей](AVM2_STAGE_VIDEO_EVENTS.ru.md), затем один запрос создания Context3D, не более одного [асинхронного результата ATF на живую плоскость Stage3D](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md), затем обычные события render. Ожидающие задания ATF повторно выставляют флаг обновления до получения результатов; worker не вызывает VM.

По запросу `Stage.invalidate()` функция собирает действующие слабые
подписки объектов сцены на `Event.RENDER`. Затем снимает запрос и вызывает
слушателей в потоке владельца. Слушатель может изменить список отображения
или запросить рассылку для следующего вывода. Хост получает снимок
обновлённой сцены и может передать растеризацию отдельному потоку.

| Результат | Значение |
| --- | --- |
| [`FVM_OK`](../include/flashvm/flashvm.h#L44) | Рассылка завершилась либо для текущего вывода не было запроса AS3. |
| [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) | Контекст отсутствует, исполняет ActionScript, продвигает SWF, собирает мусор, освобождает ресурсы или уничтожается. |
| [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) | Сбой выделения памяти при подготовке или доставке. |
| Ошибка скрипта или выполнения | Ошибка слушателя или исчерпание бюджета передаётся вызывающему. Начатый запрос рассылки уже снят. |

Для планирования используйте общий флаг перерисовки. При выводе между
кадрами снимите флаг, подготовьте сцену и отрисуйте её. Каждая операция
возвращает свой статус. Если после подготовки вывод завершился ошибкой,
хост может снова запросить перерисовку по своей обычной политике повторов.

```c
#include <flashvm/movieclip.h>
#include <flashvm/stage.h>

FVM_Result refresh(FVM_Context *context, FVM_Object *root, FVM_RasterSurface *surface)
{
    int redraw;
    FVM_Result result = fvm_stage_take_update(context, &redraw);
    if (result != FVM_OK || !redraw)
    {
        return result;
    }
    result = fvm_stage_prepare_render(context);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_render(context, root, surface);
    }
    return result;
}
```

[Объявление](../include/flashvm/stage.h) ·
[Реализация](../src/capi/stage_update_c.cpp) ·
[Проверка в потоке владельца](../tests/avm2_stage_render.cpp)

Для полного кадра после подготовки используйте [общий вывод слоёв](FVM_STAGE_RENDER_FRAME.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_render` | function | [include/flashvm/movieclip.h:183](../include/flashvm/movieclip.h#L183) |
| `FVM_Object` | struct | [src/core/runtime.hpp:232](../src/core/runtime.hpp#L232) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:128](../include/flashvm/stage.h#L128) |
| `fvm_stage_take_update` | function | [include/flashvm/stage.h:121](../include/flashvm/stage.h#L121) |
<!-- source-links:end -->
