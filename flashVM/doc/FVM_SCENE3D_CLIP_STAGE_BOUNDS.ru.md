# fvm_scene3d_clip_stage_bounds

[English](FVM_SCENE3D_CLIP_STAGE_BOUNDS.md) · [Клипы](SCENE3D_CLIP.ru.md) · [Урок C89](../examples/embedding/scene3d_bounds/README.ru.md)

## Назначение

Объединить границы клипа и его потомков в пикселях сцены. Для каждого пространственного узла отдельно спроецировать локальные прямоугольники геометрии, используя ближайшую камеру и текущую позу предков. Полностью плоская цепочка сохраняет прежний double affine-путь.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_stage_bounds(FVM_Context *context, FVM_Object *clip, int stroke,
                                         FVM_PathBounds *out, int *has_geometry);
```

[Объявление](../include/flashvm/scene3d.h#L477) · [Реализация C API](../src/capi/scene3d_bounds.cpp#L13) · [Нативный тест](../tests/avm2_scene3d_bounds.cpp)

Библиотека FlashVM; C89 ABI, ядро C++98; начиная с 0.2519. Графическое устройство не требуется.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой контекст-владелец; поток-владелец. |
| clip | Удерживаемый нативный клип/Stage того же контекста. |
| stroke | 0 — без толщины обводки; 1 — с её локальной областью. |
| out, has_geometry | Ненулевые доступные для записи непересекающиеся указатели; [FVM_PathBounds](../include/flashvm/path.h#L50) и int. |

## Результат и владение

[FVM_OK](../include/flashvm/flashvm.h#L44): записать границы (x_min, y_min, x_max, y_max) и 1 при наличии видимой области; пустая/целиком скрытая геометрия даёт нули и 0. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверные параметры, чужой объект, неверное дерево или пересечение глаза (неограниченный прямоугольник без отсечения). [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) и ошибки callback передаются без изменения выходов. Нативный барьер GC сохраняет состояние во время чтений свойств; явные побочные эффекты callback не откатываются.

## Ограничения

Границы кривых и наклонённых обводок консервативны: проецируется локальный AABB, а не точные экстремумы рациональной кривой. scrollRect использует существующую семантику прямоугольника. Hairline, необычный режим масштабирования обводки, пиксельная привязка, Scale9, маски, эффекты и точные границы видимого растра не сертифицированы. Это запрос геометрии, а не depth-buffer.

[Числовая проекция](FVM_SCENE3D_PROJECT_BOUNDS.ru.md) · [API AS3](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.ru.md) · [Проверка формы](FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md)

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
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_stage_bounds` | function | [include/flashvm/scene3d.h:477](../include/flashvm/scene3d.h#L477) |
<!-- source-links:end -->
