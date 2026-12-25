# Урок: проекция и выбор пространственной плоскости на C89

[English](README.md) · [main.c](main.c) · [Контракт API](../../../doc/SCENE3D_MATH.ru.md)

Локальная плоскость наклонена вокруг Y и помещена в смещённый родитель. Пример использует исходные числовые координаты (25,10,0), составляет матрицы, восстанавливает матрицу относительно родителя, проецирует точку и пересекает луч той же плоскостью. Проверяются восстановленные локальные координаты.

## Шаги и ожидаемые значения

1. Преобразовать аффинный перенос родителя (10,20) и установить глубину 100. Для дочернего объекта создать единичное преобразование.
2. Ввести коэффициенты поворота 0.6/0.8. Мировые координаты выбранной точки X≈25, Y=30, Z≈80.
3. Камера с центром (100,50) и фокусом 100 даёт проекцию около (58.333,38.889).
4. Выполнить обратное пересечение плоскости. Ожидаемый вывод:

```text
stage 58.333 38.889
local 25.000 10.000
```

Переменные находятся на стеке вызывающего. Вызовы синхронные, не требуют VM, GC, callback, устройства и не удерживают указатели. Ветки ошибки возвращают ненулевое значение. Явная очистка не нужна.

## Сборка и запуск

Из отдельного компонента FlashVM, с CMake и компиляторами C/C++:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_pick_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_pick_main$' -V
```

## Используемые API

| API | Роль и владение |
|---|---|
| [`fvm_scene3d_from_affine`](../../../include/flashvm/scene3d.h#L43) ([справка](../../../doc/FVM_SCENE3D_FROM_AFFINE.ru.md)) | Преобразование двух матриц вызывающего в пространственные, проверяемое приведение. |
| [`fvm_scene3d_compose`](../../../include/flashvm/scene3d.h#L50) ([справка](../../../doc/FVM_SCENE3D_COMPOSE.ru.md)) | Произведение parent * local в независимый результат. |
| [`fvm_scene3d_relative`](../../../include/flashvm/scene3d.h#L60) ([справка](../../../doc/FVM_SCENE3D_RELATIVE.ru.md)) | Восстановление source относительно родителя, требуется обратимая матрица родителя. |
| [`fvm_scene3d_project`](../../../include/flashvm/scene3d.h#L72) ([справка](../../../doc/FVM_SCENE3D_PROJECT.ru.md)) | Проекция точки локальной плоскости в два выхода вызывающего. |
| [`fvm_scene3d_unproject`](../../../include/flashvm/scene3d.h#L84) ([справка](../../../doc/FVM_SCENE3D_UNPROJECT.ru.md)) | Восстановление координат плоскости, отказ при скрытии/вырождении. |

Все функции сохраняют выходы при отказе. См. [полные контракты](../../../doc/SCENE3D_MATH.ru.md#контракты-api) и [публичный заголовок](../../../include/flashvm/scene3d.h). Пример проверяет числовую геометрию. Отображение, устройство ввода и приёмка SWF/Stage3D отсутствуют.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:50](../../../include/flashvm/scene3d.h#L50) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:43](../../../include/flashvm/scene3d.h#L43) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:72](../../../include/flashvm/scene3d.h#L72) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:60](../../../include/flashvm/scene3d.h#L60) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:84](../../../include/flashvm/scene3d.h#L84) |
<!-- source-links:end -->
