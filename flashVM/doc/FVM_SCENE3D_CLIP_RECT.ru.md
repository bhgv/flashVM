# fvm_scene3d_clip_rect

[English](FVM_SCENE3D_CLIP_RECT.md) · [Числовой API](SCENE3D_MATH.ru.md) · [Урок C89](../examples/embedding/scene3d_clip_rect/README.ru.md)

## Назначение

Отсечь локальный прямоугольник z=0 по положительной однородной глубине и четырём краям логической сцены до перспективного деления. Линейные неравенства в локальной плоскости сохраняют выпуклый многоугольник и исходное направление обхода. Каждый результат содержит локальную и экранную точки, а также глубину для последующей перспективно-корректной интерполяции.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_rect(const FVM_Scene3DMatrix *world,
                                 const FVM_Scene3DCamera *camera,
                                 const FVM_PathBounds *local,
                                 const FVM_PathBounds *viewport, double near_depth,
                                 FVM_Scene3DClippedRect *out);
```

[Объявление](../include/flashvm/scene3d.h#L511) · [C-реализация](../src/capi/scene3d.cpp#L212) · [Нативный тест](../tests/avm2_scene3d_clip_rect.cpp)

C89 ABI, ядро C++98. Не требует контекста, памяти динамического выделения, GC, callback или графического устройства.

## Параметры

| Параметр | Контракт |
|---|---|
| world | Конечная column-major матрица 4×4. Обратимость не требуется. |
| camera | Конечные центр и положительный фокус. |
| local | Упорядоченные конечные границы локального прямоугольника. |
| viewport | Замкнутые конечные края области сцены; положительная ширина и высота. |
| near_depth | Положительный порог в единицах W + Z/focal (не пиксели). |
| out | Ненулевой доступный для записи [FVM_Scene3DClippedRect](../include/flashvm/scene3d.h#L492). |

## Результат

[FVM_OK](../include/flashvm/flashvm.h#L44): count от 0 до [FVM_SCENE3D_CLIPPED_RECT_MAX_VERTICES](../include/flashvm/scene3d.h#L482) (9). Ноль означает пустой многоугольник. Вершины идут по границе в исходном локальном направлении. Вырожденная плоскость может иметь нулевую площадь проекции; локально вырожденный прямоугольник может иметь меньше трёх вершин. stage_x и stage_y находятся внутри viewport. Незначительный выход за край вследствие округления ограничивается границей. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверных входах или численно ненадёжном пересечении; весь out остаётся прежним.

## Математика и область поддержки

Используются пять проходов отсечения Сазерленда–Ходжмана: d >= near_depth, X - left*d >= 0, right*d - X >= 0, Y - top*d >= 0, bottom*d - Y >= 0. Здесь d=W+Z/focal, X и Y — числители перспективы. Лишь после отсечения выполняется деление. Это основа для вывода ограниченных прямоугольников, а не законченная растеризация кривых, треугольников, текстур и масок. Порог near_depth выбирает вызывающая сторона, совместимость границы Flash Player пока не утверждается.

[Границы без отсечения](FVM_SCENE3D_PROJECT_BOUNDS.ru.md) · [Проекция точки](FVM_SCENE3D_PROJECT.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_rect` | function | [include/flashvm/scene3d.h:511](../include/flashvm/scene3d.h#L511) |
| `FVM_SCENE3D_CLIPPED_RECT_MAX_VERTICES` | macro / define | [include/flashvm/scene3d.h:482](../include/flashvm/scene3d.h#L482) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DClippedRect` | struct | [include/flashvm/scene3d.h:492](../include/flashvm/scene3d.h#L492) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
