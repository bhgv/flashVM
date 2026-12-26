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
| out | Доступный [FVM_PathBounds](../include/flashvm/path.h#L50); допустимо совпадение с local. |

[FVM_OK](../include/flashvm/flashvm.h#L44) — все углы надёжно перед глазом, выход — их AABB. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — все углы за глазом или на его плоскости. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверные числа, матрица, камера или переход через глаз/неустойчивая проекция. При отказе выход не изменяется. Без выделения памяти, без контекста, без callback.

Это границы прямоугольника, не отсечение по viewport и не обратное преобразование. Для неоднократного обратного запроса используйте подготовленную плоскость.

[Границы клипа](FVM_SCENE3D_CLIP_STAGE_BOUNDS.ru.md)


Для конечных границ при переходе через глаз используйте [отсечение](FVM_SCENE3D_CLIP_RECT.ru.md) с явным порогом и viewport.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_project_bounds` | function | [include/flashvm/scene3d.h:457](../include/flashvm/scene3d.h#L457) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
