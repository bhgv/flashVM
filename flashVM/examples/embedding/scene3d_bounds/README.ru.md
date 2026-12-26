# Урок C89: пространственные границы сцены

[English](README.md) · [main.c](main.c) · [Справочник](../../../doc/FVM_SCENE3D_CLIP_STAGE_BOUNDS.ru.md)

## Сборка и запуск

Из каталога компонента flashVM:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_bounds_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_bounds_main$' -V
```

## Шаги

1. Создать контекст, установить стандартную библиотеку, создать и закрепить клип.
2. Нарисовать локальный квадрат 100×100, установить affine-позицию (220,270) и камеру.
3. Задать Z=250; запросить общие границы в системе координат сцены.
4. Сбросить позу, повторить запрос, снять pin и освободить контекст/runtime.

## Ожидаемый вывод

```text
projected 160.000 210.000 210.000 260.000
flat 220.000 270.000 320.000 370.000
```

## API

| Функция | Назначение |
|---|---|
| [fvm_scene3d_clip_stage_bounds](../../../doc/FVM_SCENE3D_CLIP_STAGE_BOUNDS.ru.md) | Четыре края сцены и флаг геометрии. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) | Камера. |
| [fvm_scene3d_clip_set_translation](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.ru.md) | Глубина. |
| [fvm_scene3d_clip_set_transform](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) | Сброс позы. |
| [fvm_movieclip_create / set_matrix](../../../include/flashvm/movieclip.h) | Создание, affine. |
| [fvm_object_call](../../../include/flashvm/value.h#L184), [fvm_value_number](../../../include/flashvm/value.h#L50) | Вызовы методов рисования. |
| [fvm_gc_pin, fvm_gc_unpin](../../../include/flashvm/gc.h) | Удержание клипа. |

Работа в потоке-владельце; не создаёт графическое устройство.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_gc_unpin` | function | [include/flashvm/gc.h:70](../../../include/flashvm/gc.h#L70) |
| `fvm_movieclip_create` | function | [include/flashvm/movieclip.h:121](../../../include/flashvm/movieclip.h#L121) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../../../include/flashvm/value.h#L184) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../../../include/flashvm/scene3d.h#L315) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../../../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../../../include/flashvm/scene3d.h#L258) |
| `fvm_scene3d_clip_stage_bounds` | function | [include/flashvm/scene3d.h:477](../../../include/flashvm/scene3d.h#L477) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../../../include/flashvm/value.h#L50) |
<!-- source-links:end -->
