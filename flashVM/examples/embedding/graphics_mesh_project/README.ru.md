# Урок C89: пространственный UVT mesh

[English](README.md) · [main.c](main.c) · [API](../../../doc/FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md)

Из каталога компонента flashVM:

```sh
cmake -S . -B build-mesh -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-mesh --target flashvm_examples_embedding_graphics_mesh_project_main
ctest --test-dir build-mesh -R '^flashvm_examples_embedding_graphics_mesh_project_main$' -V
```

1. Создать локальный треугольник с тремя UVT-тройками. Исходные веса 1, 2, 1.
2. При глубине z=x и фокусе 100 локальная точка (25,25) проецируется в (20,20) сцены. Affine хоста даёт (38,32).
3. Отсечь по заданному viewport. Найти точку в веере результата и сверить UV=(0,40;0,20). Локальные веса до UVT равны (0,50;0,25;0,25); после умножения на T нормировать на 1,25.
4. Освободить оба независимо принадлежащих вызывающему mesh.

Ожидаемый вывод: `projected UV 0.40 0.20`.

| API | Назначение |
|---|---|
| [fvm_graphics_mesh_build и destroy](../../../doc/FVM_GRAPHICS_MESH_BUILD.ru.md) | Копирование локальной геометрии и владение. |
| [fvm_graphics_mesh_project_device](../../../doc/FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md) | Проекция, отсечение и композиция глубины. |
| [fvm_graphics_mesh_sample](../../../doc/FVM_GRAPHICS_MESH_SAMPLE.ru.md) | Выборка интерполированных текстурных координат. |

Вычислению не нужны графический backend, интерпретатор или JIT.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:66](../../../include/flashvm/graphics_mesh.h#L66) |
| `fvm_graphics_mesh_project_device` | function | [include/flashvm/graphics_mesh.h:121](../../../include/flashvm/graphics_mesh.h#L121) |
| `fvm_graphics_mesh_sample` | function | [include/flashvm/graphics_mesh.h:81](../../../include/flashvm/graphics_mesh.h#L81) |
<!-- source-links:end -->
