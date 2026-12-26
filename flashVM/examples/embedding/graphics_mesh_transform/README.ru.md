# Урок C89: affine-копия mesh

[English](README.md) · [main.c](main.c) · [API](../../../doc/FVM_GRAPHICS_MESH_COPY_AFFINE.ru.md)

## Сборка и запуск

Из каталога компонента flashVM:

```sh
cmake -S . -B build-mesh -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-mesh --target flashvm_examples_embedding_graphics_mesh_transform_main
ctest --test-dir build-mesh -R '^flashvm_examples_embedding_graphics_mesh_transform_main$' -V
```

## Пошагово

1. Собрать один локальный треугольник по часовой стрелке; negative culling его оставляет.
2. Отразить x и перенести по формуле x' = 6 − x, y' = y + 1. Площадь копии меняется с +16 до −16; треугольник остаётся, поскольку culling не повторяется.
3. В (5,2) локальная точка была (1,1), значит UV=(0.25,0.25).
4. Освободить оба независимых mesh.

```text
mirrored area -16
sample 0.25 0.25
```

| API | Назначение |
|---|---|
| [fvm_graphics_mesh_build, get, destroy](../../../doc/FVM_GRAPHICS_MESH_BUILD.ru.md) | Проверка и получение копий треугольников. |
| [fvm_graphics_mesh_copy_affine](../../../doc/FVM_GRAPHICS_MESH_COPY_AFFINE.ru.md) | Снимок affine, сохранение UVT и индексов. |
| [fvm_graphics_mesh_sample](../../../doc/FVM_GRAPHICS_MESH_SAMPLE.ru.md) | Проверка неизменной текстурной координаты. |

Работает без графики, интерпретатора и JIT.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:64](../../../include/flashvm/graphics_mesh.h#L64) |
| `fvm_graphics_mesh_copy_affine` | function | [include/flashvm/graphics_mesh.h:106](../../../include/flashvm/graphics_mesh.h#L106) |
| `fvm_graphics_mesh_sample` | function | [include/flashvm/graphics_mesh.h:79](../../../include/flashvm/graphics_mesh.h#L79) |
<!-- source-links:end -->
