# Урок C89: текстурный растр треугольников

[English](README.md) · [main.c](main.c) · [Draw API](../../../doc/FVM_GRAPHICS_MESH_DRAW.ru.md)

## Сборка и запуск

Из каталога компонента flashVM:

```sh
cmake -S . -B build-mesh -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-mesh --target flashvm_examples_embedding_graphics_mesh_draw_main
ctest --test-dir build-mesh -R '^flashvm_examples_embedding_graphics_mesh_draw_main$' -V
```

## Пошагово

1. Собрать индексированный четырёхугольник 4×4 с нормализованными UV и обоими направлениями обхода.
2. Инициализировать bitmap paint, подключить RGBA-текстуру 2×2, выбрать продолжение края.
3. Рисовать с лимитом 32 проверяемых пикселя. Проверить совпадение каждого квадранта назначения 2×2 с одним текселем, включая общую диагональ.
4. Повторить с лимитом 31. Вызов завершится ошибкой до рисования; сравнить всю активную поверхность.
5. Освободить mesh; текстура и назначение остаются у вызывающего.

```text
quad red green blue yellow
budget 31 preserves 16 pixels
```

## API

| API | Назначение |
|---|---|
| [fvm_graphics_mesh_build, destroy](../../../doc/FVM_GRAPHICS_MESH_BUILD.ru.md) | Проверка, копирование и освобождение геометрии. |
| [fvm_bitmap_paint_init](../../../include/flashvm/bitmap_paint.h#L23) | Инициализация заимствованных параметров текстуры. |
| [fvm_graphics_mesh_draw](../../../doc/FVM_GRAPHICS_MESH_DRAW.ru.md) | Растр устройства, ограниченная транзакция. |

Нужен графический профиль. Это урок C ABI, не пример AS3 drawTriangles или Stage3D.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_bitmap_paint_init` | function | [include/flashvm/bitmap_paint.h:23](../../../include/flashvm/bitmap_paint.h#L23) |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:64](../../../include/flashvm/graphics_mesh.h#L64) |
| `fvm_graphics_mesh_draw` | function | [include/flashvm/graphics_mesh.h:96](../../../include/flashvm/graphics_mesh.h#L96) |
<!-- source-links:end -->
