# Урок C89: отсечение треугольников и UVT

[English](README.md) · [main.c](main.c) · [Справочник mesh](../../../doc/FVM_GRAPHICS_MESH_BUILD.ru.md)

## Сборка и запуск

Из каталога компонента flashVM:

```sh
cmake -S . -B build-mesh -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-mesh --target flashvm_examples_embedding_graphics_mesh_main
ctest --test-dir build-mesh -R '^flashvm_examples_embedding_graphics_mesh_main$' -V
```

## По шагам

1. Четыре вершины задают локальный квадрат 10×10; две индексные тройки имеют противоположный обход.
2. Создать mesh без отсечения с тремя текстурными компонентами на вершину. Вторая площадь отрицательна.
3. В локальной точке (2,3) веса первого треугольника 0.5, 0.2, 0.3. T=0.5+0.4+1.2=2.1; U=0.4/2.1, V=1.2/2.1.
4. Создать контур одинакового обхода и проверить попадание в обе части квадрата.
5. Отсечь отрицательное направление и получить один треугольник. Освободить все собственные результаты.

```text
triangles 2
second area -100
uvt 0.190476 0.571429 2.100000
union 1 1
culled 1
```

## API

| API | Назначение |
|---|---|
| [fvm_graphics_mesh_build, count, get, destroy](../../../doc/FVM_GRAPHICS_MESH_BUILD.ru.md) | Проверка, копирование, исследование и освобождение треугольников. |
| [fvm_graphics_mesh_sample](../../../doc/FVM_GRAPHICS_MESH_SAMPLE.ru.md) | Барицентрическое покрытие и UVT. |
| [fvm_graphics_mesh_outline](../../../doc/FVM_GRAPHICS_MESH_OUTLINE.ru.md) | Контур одноцветного объединения. |
| [fvm_path_hit_test, fvm_path_destroy](../../../include/flashvm/path.h) | Проверить и освободить путь. |

Контекст, графическое устройство, метод AS3 или воспроизведение Stage3D не требуются.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:62](../../../include/flashvm/graphics_mesh.h#L62) |
| `fvm_graphics_mesh_outline` | function | [include/flashvm/graphics_mesh.h:84](../../../include/flashvm/graphics_mesh.h#L84) |
| `fvm_graphics_mesh_sample` | function | [include/flashvm/graphics_mesh.h:77](../../../include/flashvm/graphics_mesh.h#L77) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../../../include/flashvm/path.h#L64) |
| `fvm_path_hit_test` | function | [include/flashvm/path.h:103](../../../include/flashvm/path.h#L103) |
<!-- source-links:end -->
