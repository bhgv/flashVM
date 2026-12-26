# fvm_scene3d_clip_hit_own_shape

[English](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) · [Геометрия формы](FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md) · [Урок C89](../examples/embedding/scene3d_input/README.ru.md)

Проверить собственные закрашенные контуры клипа в точке сцены с использованием пространственной плоскости, если она есть. В отличие от hit_shape, не обходит потомков и не применяет внешние маски: их проверяет обход выбора цели. Учитывает собственный scrollRect, обычные заливки и обводку. Для 2D сохраняется прежний путь.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_hit_own_shape(FVM_Context *context, FVM_Object *clip,
                                           double x, double y, int *out);
```

[Объявление](../include/flashvm/scene3d.h#L524) · [Реализация](../src/capi/scene3d_hit.cpp#L57) · [Нативный тест](../tests/avm2_scene3d_hit.cpp)

| Параметр | Контракт |
|---|---|
| context, clip | Живые контекст и удерживаемый клип того же владельца, поток-владелец. |
| x, y | Конечная точка в логических пикселях сцены. |
| out | Ненулевой доступный int. |

[FVM_OK](../include/flashvm/flashvm.h#L44) записывает 1 для попадания или 0 для промаха, в т.ч. при скрытой плоскости или пустых контурах. Неверный владелец, указатели, числа или дерево дают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Ошибки выделения и чтения свойств передаются без изменения out. Нативный барьер GC сохраняет состояние; побочные эффекты callback не откатываются.

Это строительный блок выбора цели, не проверка покрашенных пикселей растра. Screen-dependent strokes, Scale9, кнопки, текст/bitmap и эффекты требуют отдельных проверок.

[Преобразование точки ввода](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.ru.md) · [Ввод AS3](AVM2_SPATIAL_INPUT.ru.md)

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
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_hit_own_shape` | function | [include/flashvm/scene3d.h:524](../include/flashvm/scene3d.h#L524) |
<!-- source-links:end -->
