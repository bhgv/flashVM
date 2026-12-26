# fvm_scene3d_project_fill_path

[English](FVM_SCENE3D_PROJECT_FILL_PATH.md) · [Числовой API](SCENE3D_MATH.ru.md) · [Урок C89](../examples/embedding/scene3d_path/README.ru.md)

## Назначение

Спроецировать контуры заливки локальной плоскости z=0, включая квадратичные и кубические кривые Безье. Отсечь в однородных локальных координатах до деления на глубину; вернуть независимо принадлежащий вызывающему путь сцены из прямых рёбер, пригодный для существующих API заливки и маски.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_project_fill_path(const FVM_Scene3DMatrix *world,
                                         const FVM_Scene3DCamera *camera,
                                         const FVM_Path *local,
                                         const FVM_PathBounds *viewport,
                                         double near_depth, double tolerance,
                                         unsigned long max_work, FVM_Path **out);
```

[Объявление](../include/flashvm/scene3d.h#L565) · [C-реализация](../src/capi/scene3d.cpp#L233) · [Геометрическая реализация](../src/avm2/scene3d_path.cpp#L419) · [Нативный тест](../tests/avm2_scene3d_path.cpp)

C89 ABI, ядро C++98. Не требует VM-контекста, графического устройства или GC. Использует динамическую память для временных контуров и результата.

## Параметры

| Параметр | Контракт |
|---|---|
| world | Конечная column-major матрица local-to-world с однородным W. |
| camera | Конечный центр и положительный фокус. |
| local | Ненулевой [FVM_Path](../src/capi/path_c.cpp#L33); не изменяется. |
| viewport | Упорядоченная область сцены, строго положительные ширина и высота, в пределах +/- 1 000 000 единиц пути. |
| near_depth | Конечный положительный порог W + Z/focal. |
| tolerance | Конечная положительная оценка отклонения хорды по каждой оси сцены в видимой области. |
| max_work | От 1 до [FVM_SCENE3D_PROJECTED_PATH_MAX_WORK](../include/flashvm/scene3d.h#L542) (262144); ограничивает разбиение, отсечение и вывод, а не время в секундах. |
| out | Ненулевой доступный для записи слот указателя. При успехе получает новый путь, который вызывающий обязан освободить. |

## Результат

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): новый путь только с командами MOVE, LINE и CLOSE. Пустой путь означает отсутствие видимого контура заливки. Каждый контур замыкается независимо. Вызывающий сохраняет исходное правило заливки (even-odd или nonzero).
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): неверные параметры либо численно ненадёжное отсечение/проекция.
- [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48): исчерпана глубина разбиения или бюджет работы.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46): ошибка выделения памяти.

При любой ошибке исходный путь и слот out остаются прежними. Освобождать результат через [fvm_path_destroy](../include/flashvm/path.h#L64). Не передавать занятый слот, если замена указателя приведёт к утечке.

## Алгоритм и ограничения

Адаптивное разбиение де Кастельжо ограничивает отклонение проецируемой хорды с помощью вариаций однородных числителей и глубины. Оболочку контрольных точек целиком вне одной полуплоскости можно заменить хордой без создания видимых рёбер. Каждый линеаризованный контур отсекается по глубине и четырём краям сцены, затем проецируется. Пересечение near/viewport с криволинейной границей приближённое; детали порядка tolerance могут исчезнуть. Явно и неявно замкнутые контуры сохраняют обход при проекции (отражение согласованно меняет его знак).

API проецирует **геометрию заливки**, а не обводку, координаты текстур, выборку градиента, экранные стили линий, z-буфер или рендеринг display list. Совместимость с границей Flash Player не утверждается. См. [отсечение прямоугольника](FVM_SCENE3D_CLIP_RECT.ru.md) и [ABI пути](../include/flashvm/path.h).

С 0.2523 [пространственный вывод одноцветных заливок](AVM2_SPATIAL_RENDER.ru.md) подключён к прямому растру и записи кадра через [C ABI проекции в устройство](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md). Пространственные контуры масок и viewport используют тот же путь; обводки, bitmap/gradient, текст и BitmapData.draw пока остаются affine.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../include/flashvm/path.h#L64) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_project_fill_path` | function | [include/flashvm/scene3d.h:565](../include/flashvm/scene3d.h#L565) |
| `FVM_SCENE3D_PROJECTED_PATH_MAX_WORK` | macro / define | [include/flashvm/scene3d.h:542](../include/flashvm/scene3d.h#L542) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
