# Урок C89: подготовленная проекция плоскости

[English](README.md) · [main.c](main.c) · [Справка](../../../doc/FVM_SCENE3D_PLANE_PREPARE.ru.md)

Без создания ВМ построим повторно используемую проекцию наклонной локальной плоскости. Одной копии достаточно для вычисления границ прямоугольника, прямого отображения и обратного луча.

## Сборка и запуск

Из каталога компонента flashVM с CMake и компиляторами C/C++:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_plane_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_plane_main$' -V
```

## По шагам

1. Задать матрицу по столбцам: X=220+x, Y=270+y, Z=250+0.5*x, W=1. Локальная ось Z сжата, но плоскость невырожденная.
2. Камера: центр (100,150), фокус 250 пикселей. Подготовить [FVM_Scene3DPlane](../../../include/flashvm/scene3d.h#L375) один раз.
3. Для прямоугольника (0,0)–(100,50) вычислить границы на сцене. Делитель 2+x/500 положителен во всех углах.
4. Спроецировать (40,20) и пересечь обратный луч. Проверить, что локальная точка снова (40,20).
5. При любом отказе прекратить работу с результатом; менять подготовленную копию вручную не следует.

## Ожидаемый вывод

```text
stage bounds 160.000 204.545 200.000 235.000
stage point 176.923 217.308
local point 40.000 20.000
```

## Используемый API

| Функция | Назначение |
|---|---|
| [fvm_scene3d_plane_prepare](../../../doc/FVM_SCENE3D_PLANE_PREPARE.ru.md) | Вычислить независимые коэффициенты проекции. |
| [fvm_scene3d_plane_bounds](../../../doc/FVM_SCENE3D_PLANE_BOUNDS.ru.md) | Найти границы видимого прямоугольника. |
| [fvm_scene3d_plane_project](../../../doc/FVM_SCENE3D_PLANE_PROJECT.ru.md) | Отобразить локальную точку на сцену. |
| [fvm_scene3d_plane_unproject](../../../doc/FVM_SCENE3D_PLANE_UNPROJECT.ru.md) | Найти точку бесконечной плоскости по лучу сцены. |

Контекст, выделение памяти, callback, GC и GPU не нужны. При пересечении глазом конечные границы не гарантируются: код возвращает отказ. Пример не выполняет растеризацию, отсечение viewport или hit-test фигур.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_scene3d_plane_bounds` | function | [include/flashvm/scene3d.h:427](../../../include/flashvm/scene3d.h#L427) |
| `fvm_scene3d_plane_prepare` | function | [include/flashvm/scene3d.h:390](../../../include/flashvm/scene3d.h#L390) |
| `fvm_scene3d_plane_project` | function | [include/flashvm/scene3d.h:401](../../../include/flashvm/scene3d.h#L401) |
| `fvm_scene3d_plane_unproject` | function | [include/flashvm/scene3d.h:411](../../../include/flashvm/scene3d.h#L411) |
| `FVM_Scene3DPlane` | struct | [include/flashvm/scene3d.h:375](../../../include/flashvm/scene3d.h#L375) |
<!-- source-links:end -->
