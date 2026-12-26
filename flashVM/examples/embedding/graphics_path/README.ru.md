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
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h#L121) | Создать нативный клип рисования. |
| [fvm_gc_pin, fvm_gc_collect](../../../include/flashvm/gc.h) | Удержать клипы и собрать мусор. |
| [fvm_path_count, fvm_path_destroy](../../../include/flashvm/path.h) | Проверить и освободить численный путь. |

Скрипт и графическое устройство не нужны. Сохраняемым состоянием рисования владеет контекст. [Соответствующий урок AS3](../../actionscript/swf10_graphics_path/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_gc_collect` | function | [include/flashvm/gc.h:54](../../../include/flashvm/gc.h#L54) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_graphics_clip_append_path` | function | [include/flashvm/graphics_path.h:46](../../../include/flashvm/graphics_path.h#L46) |
| `fvm_graphics_clip_draw_path` | function | [include/flashvm/graphics_path.h:51](../../../include/flashvm/graphics_path.h#L51) |
| `fvm_graphics_path_build` | function | [include/flashvm/graphics_path.h:37](../../../include/flashvm/graphics_path.h#L37) |
| `fvm_movieclip_create` | function | [include/flashvm/movieclip.h:121](../../../include/flashvm/movieclip.h#L121) |
| `fvm_path_count` | function | [include/flashvm/path.h:72](../../../include/flashvm/path.h#L72) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../../../include/flashvm/path.h#L64) |
| `fvm_scene3d_clip_hit_shape` | function | [include/flashvm/scene3d.h:445](../../../include/flashvm/scene3d.h#L445) |
<!-- source-links:end -->
