# Урок C++98: независимый вывод mesh

[English](README.md) · [main.cpp](main.cpp) · [Внутренний C-вход рендерера](../../../doc/FVM_MOVIE_RASTER_MESH.ru.md)

## Сборка и запуск

Из каталога компонента flashVM:

```sh
cmake -S . -B build-mesh -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-mesh --target flashvm_examples_embedding_graphics_mesh_record_main
ctest --test-dir build-mesh -R '^flashvm_examples_embedding_graphics_mesh_record_main$' -V
```

## Пошагово

1. Создать независимую нативную запись 4×4 и индексированный четырёхугольник с UV.
2. Подключить красно-зелёную текстуру 2×1 и записать mesh с учётом бюджета копированных команд.
3. Освободить исходный mesh и стереть исходные пиксели текстуры.
4. Вывести запись в назначение. Проверить все 16 пикселей: красная левая половина и зелёная правая.
5. Освободить запись вместе с собственными копиями.

```text
detached red green after source release
```

| API | Назначение |
|---|---|
| [fvm_graphics_mesh_build, destroy](../../../doc/FVM_GRAPHICS_MESH_BUILD.ru.md) | Владение исходной геометрией. |
| [fvm_movie_raster_mesh](../../../doc/FVM_MOVIE_RASTER_MESH.ru.md) | Снимок геометрии и текстуры. |
| [fvm_movie_raster_create, draw, destroy](../../../src/render/movie_raster.hpp) | Внутренний жизненный цикл независимой записи. |

Используются внутренние заголовки рендерера и графический профиль. Это та же независимая запись нативного рендерера роликов, а не полный пример AS3 drawTriangles.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:64](../../../include/flashvm/graphics_mesh.h#L64) |
| `fvm_movie_raster_create` | function | [src/render/movie_raster.cpp:147](../../../src/render/movie_raster.cpp#L147) |
| `fvm_movie_raster_mesh` | function | [src/render/movie_raster.cpp:287](../../../src/render/movie_raster.cpp#L287) |
<!-- source-links:end -->
