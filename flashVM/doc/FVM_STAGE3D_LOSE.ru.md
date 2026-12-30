# fvm_stage3d_lose

[English](FVM_STAGE3D_LOSE.md) · [Stage3D](AVM2_STAGE3D.ru.md) · [Нативная потеря устройства](FVM_GRAPHICS_DEVICE_LOSE.ru.md)

Сообщить VM о потере живого графического устройства одной управляемой плоскости. Это C-расширение хоста для моделирования потери программного устройства или будущего адаптера аппаратного драйвера; не гостевой ActionScript API.

## Синтаксис

```c
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_lose(FVM_Context *context, unsigned int index);
```

Библиотека: flashvm.

## Параметры, порядок и владение

- context: живой заимствованный контекст; только поток владельца вне исполнения, импорта, продвижения, GC, рендер- и provider-callback.
- index: от нуля до текущего числа плоскостей минус один; см. [настройку](FVM_STAGE3D_CONFIGURE.ru.md). При нуле плоскостей любой индекс недопустим.

Если устройство существует, запросить перерисовку, выполнить [fvm_graphics_device_lose](FVM_GRAPHICS_DEVICE_LOSE.ru.md), освободить нативное устройство и его поверхности, программы, текстуры, буферы и привязки. Прежняя обёртка Context3D и связанные ресурсы остаются устаревшими, даже если на них есть AS3-ссылки. Идентичность Stage3D, x/y, visible и политика хоста сохраняются. Остальные плоскости не затрагиваются.

В текущем поколении отменяются ожидающие запросы; вместо них ставится один запрос пересоздания. Код гостя не выполняется синхронно. Владелец VM позднее вызывает [fvm_stage_prepare_render](FVM_STAGE_PREPARE_RENDER.ru.md); в очереди по кругу будет создан новый независимый пустой Context3D и доставлен context3DCreate, либо error при отказе выделения. AS3 заново настраивает поверхности и загружает ресурсы. До этого [fvm_stage3d_info](FVM_STAGE3D_INFO.ru.md) и [fvm_stage3d_readback](FVM_STAGE3D_READBACK.ru.md) сообщают об отсутствии текущего контекста.

## Результаты

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): потеря обработана, пересоздание запланировано.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): нулевой контекст, неверный индекс либо запрещённая фаза.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49): живого устройства нет; очередь пересоздания не изменяется. Повторный вызов до создания нового устройства не добавляет событие.
- Другие нативные ошибки передаются вызывающему; запрос перерисовки может остаться.

## Пример C90

```c
/* EN: On the VM owner, not inside a GPU callback.
 * RU: У владельца VM, не в callback GPU. */
FVM_Result status = fvm_stage3d_lose(context, 0U);
if (status == FVM_OK)
{
    /* EN: A later owner render boundary delivers creation.
     * RU: Новое создание доставляется на следующей границе вывода. */
}
```

[Реальный SWF и раннер](../examples/actionscript/swf13_stage3d/README.ru.md) позволяют испытать потерю между двумя событиями, отклонение устаревших объектов и новое создание в интерпретаторе/JIT. В текущем этапе только CPU; физический драйвер должен доставлять уведомления владельцу отдельно, не входить в VM с произвольного потока и не вызывать это API напрямую из provider callback. [Реализация](../src/capi/stage3d_c.cpp) · [Жизненный цикл](../src/avm2/stage3d_objects.cpp).

### Нагрузочная проверка двух независимых слоёв

В дополнительном сценарии `Stage3DDrawMovie.as` хост настраивает три плоскости. Нижняя выводит синий front один раз, верхняя выводит красный и активирует RTT 4×4 с D24S8; третья не создаёт устройство. Хост 16 раз теряет только верхнюю плоскость. Проверяются точные RGBA, прежняя идентичность Stage3D и позиция верхней, отказ старого Context3D и Texture на новом поколении, неизменность нижней плоскости, учёт живых ресурсов после GC и ровно одно событие восстановления за цикл. Перезагрузка при активной RTT также удаляет старые front. Это стресс CPU-владельца, не параллельный GPU-драйвер.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `fvm_graphics_device_lose` | function | [include/flashvm/graphics_device.h:197](../include/flashvm/graphics_device.h#L197) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_info` | function | [include/flashvm/stage3d.h:20](../include/flashvm/stage3d.h#L20) |
| `fvm_stage3d_lose` | function | [include/flashvm/stage3d.h:110](../include/flashvm/stage3d.h#L110) |
| `fvm_stage3d_readback` | function | [include/flashvm/stage3d.h:34](../include/flashvm/stage3d.h#L34) |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:128](../include/flashvm/stage.h#L128) |
<!-- source-links:end -->
