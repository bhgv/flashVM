# Урок C89: сохраняемый графический путь

[English](README.md) · [main.c](main.c) · [Численный API](../../../doc/FVM_GRAPHICS_PATH_BUILD.ru.md) · [API клипа](../../../doc/FVM_GRAPHICS_CLIP_DRAW_PATH.ru.md)

## Сборка и запуск

Из каталога компонента flashVM (компиляторы C/C++ и CMake):

```sh
cmake -S . -B build-graphics -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-graphics --target flashvm_examples_embedding_graphics_path_main
ctest --test-dir build-graphics -R '^flashvm_examples_embedding_graphics_path_main$' -V
```

## По шагам

1. Создать два вложенных прямоугольника одинакового обхода: десять селекторов, двадцать координат. Численный декодер не требует контекста.
2. Создать runtime и контекст, установить стандартные нативные типы и удержать два MovieClip корнями. Применить beginFill к обоим.
3. Скопировать нативный путь в первый клип с evenOdd; декодировать и добавить те же массивы напрямую во второй с nonZero.
4. Освободить исходный путь, выполнить GC и проверить попадание внутри контура и в центре.
5. Отклонить неверный хвост и чужой контекст; пустой поток также сохраняет первый клип.
6. Очистить клипы и сравнить кубическую кривую через массив команд и нативное перо.

```text
commands 10
evenOdd 1 0
nonZero 1 1
preserved 1
cubic 1 0 1 0
```

## API

| API | Назначение |
|---|---|
| [fvm_graphics_path_build](../../../doc/FVM_GRAPHICS_PATH_BUILD.ru.md) | Декодировать в собственный путь. |
| [fvm_graphics_clip_append_path, fvm_graphics_clip_draw_path](../../../doc/FVM_GRAPHICS_CLIP_DRAW_PATH.ru.md) | Копировать либо декодировать и публиковать путь с winding. |
| [fvm_scene3d_clip_hit_shape](../../../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md) | Проверять точную геометрию. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h) | Создать нативный клип рисования. |
| [fvm_gc_pin, fvm_gc_collect](../../../include/flashvm/gc.h) | Удержать клипы и собрать мусор. |
| [fvm_path_count, fvm_path_destroy](../../../include/flashvm/path.h) | Проверить и освободить численный путь. |

Скрипт и графическое устройство не нужны. Сохраняемым состоянием рисования владеет контекст. [Соответствующий урок AS3](../../actionscript/swf10_graphics_path/README.ru.md).
