# Урок C89: сохраняемые индексированные треугольники

[English](README.md) · [main.c](main.c) · [Численный API](../../../doc/FVM_GRAPHICS_MESH_BUILD.ru.md) · [API клипа](../../../doc/FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.ru.md)

## Сборка и запуск

Из каталога компонента flashVM (компиляторы C/C++ и CMake):

```sh
cmake -S . -B build-graphics -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-graphics --target flashvm_examples_embedding_graphics_triangles_main
ctest --test-dir build-graphics -R '^flashvm_examples_embedding_graphics_triangles_main$' -V
```

## По шагам

1. Построить два индексированных треугольника с противоположным обходом в отдельном нативном mesh.
2. Установить стандартные нативные типы, создать и закрепить два MovieClip. Применить beginFill к обоим.
3. Добавить mesh в первый клип. Декодировать те же массивы во второй с positive culling.
4. Отклонить чужой контекст, неверный индекс и SWF 9; пустые индексы ничего не рисуют.
5. Освободить нативный mesh, изменить массивы, выполнить GC и сравнить две внутренние точки.

```text
both 1 1
culled 0 1
preserved 1
```

## API

| API | Назначение |
|---|---|
| [fvm_graphics_mesh_build, fvm_graphics_mesh_destroy](../../../doc/FVM_GRAPHICS_MESH_BUILD.ru.md) | Создать и освободить независимый численный mesh. |
| [fvm_graphics_clip_append_mesh, fvm_graphics_clip_draw_triangles](../../../doc/FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.ru.md) | Копировать либо декодировать и публиковать треугольники. |
| [fvm_scene3d_clip_hit_shape](../../../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md) | Проверять точную сохраняемую геометрию. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h#L121) | Создать нативный клип. |
| [fvm_gc_pin, fvm_gc_collect](../../../include/flashvm/gc.h) | Удержать управляемые объекты и собрать мусор. |

Скрипт и графическое устройство не нужны. [Эквивалентный урок AS3](../../actionscript/swf10_graphics_triangles/README.ru.md).
