# fvm_scene3d_project_bounds

[English](FVM_SCENE3D_PROJECT_BOUNDS.md) · [Подготовленная плоскость](FVM_SCENE3D_PLANE_PREPARE.ru.md)

Прямая проекция локального прямоугольника z=0. В отличие от подготовки обратимого луча, допускает вырожденную видимую плоскость (в т.ч. проекцию на линию).

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_project_bounds(const FVM_Scene3DMatrix *world,
                                      const FVM_Scene3DCamera *camera,
                                      const FVM_PathBounds *local, FVM_PathBounds *out);
```

[Объявление](../include/flashvm/scene3d.h#L457) · [Реализация](../src/capi/scene3d.cpp#L193) · [Тест](../tests/avm2_scene3d_plane.cpp)

| Параметр | Контракт |
|---|---|
| world | Конечная матрица 4×4 column-major. |
| camera | Конечные центр и положительное фокусное расстояние. |
| local | Конечные упорядоченные границы локального прямоугольника. |
| out | Доступный FVM_PathBounds; допустимо совпадение с local. |

FVM_OK — все углы надёжно перед глазом, выход — их AABB. FVM_NOT_FOUND — все углы за глазом или на его плоскости. FVM_INVALID_ARGUMENT — неверные числа, матрица, камера или переход через глаз/неустойчивая проекция. При отказе выход не изменяется. Без выделения памяти, без контекста, без callback.

Это границы прямоугольника, не отсечение по viewport и не обратное преобразование. Для неоднократного обратного запроса используйте подготовленную плоскость.

[Границы клипа](FVM_SCENE3D_CLIP_STAGE_BOUNDS.ru.md)
