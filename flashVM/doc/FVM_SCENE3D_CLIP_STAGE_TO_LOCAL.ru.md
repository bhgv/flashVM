# fvm_scene3d_clip_stage_to_local

[English](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md) · [Пространственная геометрия](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) · [Урок C89](../examples/embedding/scene3d_input/README.ru.md)

Преобразовать точку сцены в локальные пиксели нативного клипа. Если в цепочке есть пространственная поза, использовать общий снимок мировой матрицы и камеры и пересечь луч с локальной плоскостью z=0. В полностью 2D-цепочке сохранить исходный порядок double-вычислений ввода.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_stage_to_local(FVM_Context *context, FVM_Object *clip,
                                           double x, double y, double *out_x, double *out_y);
```

[Объявление](../include/flashvm/scene3d.h#L536) · [Реализация](../src/capi/scene3d_input.cpp#L27) · [Нативный тест](../tests/avm2_scene3d_hit.cpp)

| Параметр | Контракт |
|---|---|
| context, clip | Живые контекст-владелец и удерживаемый клип; поток-владелец. |
| x, y | Конечная точка в логических пикселях сцены. |
| out_x, out_y | Разные ненулевые доступные указатели double. |

FVM_OK записывает две конечные координаты. FVM_NOT_FOUND при скрытом, вырожденном или численно ненадёжном обратном пересечении. FVM_INVALID_ARGUMENT при неверных параметрах/владельце/состоянии. Другие ошибки передаются. При отказе выходы неизменны. Чтения свойств могут вызвать callback; нативный барьер защищает состояние GC. Указатели не удерживаются.

Для MouseEvent адаптер AS3 преобразует NOT_FOUND в NaN. Функция не применяет маски и не выбирает цель; это геометрия координат.

[Проверка собственных контуров](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.ru.md) · [Ввод AS3](AVM2_SPATIAL_INPUT.ru.md)
