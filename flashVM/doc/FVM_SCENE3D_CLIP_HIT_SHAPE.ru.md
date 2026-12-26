# fvm_scene3d_clip_hit_shape

[English](FVM_SCENE3D_CLIP_HIT_SHAPE.md) · [Руководство клипов](SCENE3D_CLIP.ru.md) · [Урок C89](../examples/embedding/scene3d_hit/README.ru.md)

## Проверить нативную геометрию в пикселе сцены

Проверить форму клипа и его потомков. Для каждого узла пространственной цепочки прочитать мировую матрицу и камеру, подготовить локальную плоскость z=0 и пересечь её лучом сцены. Заливки и обычные обводки положительной толщины проверять прежней геометрией локального контура. Полностью аффинная цепочка сохраняет исходный мировой double-путь. Проверки масок скрипта, масок таймлайна и полуоткрытых областей scrollRect используют тот же пространственный режим. Скрытая или вырожденная локальная плоскость не исключает попадания отдельно преобразованного потомка.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_hit_shape(FVM_Context *context, FVM_Object *clip,
                                     double x, double y, int *out);
```

[Объявление](../include/flashvm/scene3d.h#L445) · [Реализация C ABI](../src/capi/scene3d_hit.cpp#L49) · [Подготовка луча](../src/standard/movieclip_spatial_hit.inc) · [Нативный обход](../src/standard/movieclip.cpp)

Библиотека FlashVM, C89 ABI, ядро C++98, с 0.2518. Графическое устройство не требуется.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой контекст-владелец, поток-владелец. |
| clip | Удерживаемый нативный объект сцены или Stage того же контекста. |
| x, y | Конечные пиксели сцены, не физические пиксели viewport/устройства. |
| out | Ненулевой доступный для записи int; получит 0 (промах) или 1 (попадание). |

## Результат и ошибки

- [FVM_OK](../include/flashvm/flashvm.h#L44): публикует 0 или 1. Скрытая или вырожденная локальная плоскость даёт промах.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный указатель, владелец/состояние, нечисловые координаты или неверное дерево.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) или отказ чтения свойства/callback: передаётся без изменения out.

Все ошибки сохраняют out; явные побочные эффекты callback не откатываются.

## Владение и GC

Вызывающий удерживает клип во время вызова. Нативный барьер защищает состояние при чтениях свойств и выделении; чтения могут выполнять гостевой код. Вызов не удерживает указатель вызывающего или числовой выход. Обход живого дерева не является неизменяемым снимком при реентерабельной модификации.

## Ограничения и пример

Заливка и обычная обводка ненулевой толщины без pixelHinting проверяются локальной геометрией. Hairline, pixelHinting и необычные режимы масштабирования обводки временно используют прежний affine-путь. Пространственная Scale9, специальные проверки текста/битмапов, границы объектов, альфа/эффекты, перспективная растеризация и маршрутизация указателя не сертифицированы этим вызовом. Проверки перекрытия буфером глубины нет: тестируется геометрия, а не видимые физические пиксели.

[Урок C89](../examples/embedding/scene3d_hit/README.ru.md) проверяет те же две точки до и после проекции. [Справка AS3](AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) описывает проверку версии и логический запрос формы.


Для выбора интерактивной цели используйте [собственные контуры](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.ru.md) с отдельной проверкой масок; для координат указателя — [обратное преобразование](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_hit_shape` | function | [include/flashvm/scene3d.h:445](../include/flashvm/scene3d.h#L445) |
<!-- source-links:end -->
