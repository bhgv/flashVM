# Урок C89: пространственные координаты указателя

[English](README.md) · [main.c](main.c) · [Справочник](../../../doc/FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.ru.md)

## Сборка и запуск

Из каталога компонента flashVM:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_input_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_input_main$' -V
```

## Шаги

1. Создать контекст, установить стандартную библиотеку, создать/закрепить клип.
2. Нарисовать квадрат 100×100 в положении (220,270), установить камеру и Z=250.
3. Проверить собственную форму в точке сцены (180,230), найти локальную точку.
4. Сбросить позу и повторить запрос для (240,300); снять pin, освободить контекст/runtime.

## Ожидаемый вывод

```text
projected 1 40.000 40.000
flat 1 20.000 30.000
```

## API

| API | Назначение |
|---|---|
| [fvm_scene3d_clip_hit_own_shape](../../../doc/FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.ru.md) | Собственные контуры. |
| [fvm_scene3d_clip_stage_to_local](../../../doc/FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.ru.md) | Локальная точка. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) | Камера. |
| [fvm_scene3d_clip_set_translation](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.ru.md) | Глубина. |
| [fvm_scene3d_clip_set_transform](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) | Сброс позы. |
| [fvm_movieclip_create / set_matrix](../../../include/flashvm/movieclip.h) | Создание, affine. |
| [fvm_object_call](../../../include/flashvm/value.h#L184), [fvm_value_number](../../../include/flashvm/value.h#L50) | Вызовы методов рисования. |
| [fvm_gc_pin, fvm_gc_unpin](../../../include/flashvm/gc.h) | Удержание клипа. |

Поток-владелец. Графическое устройство не требуется.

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
| `fvm_scene3d_clip_hit_own_shape` | function | [include/flashvm/scene3d.h:524](../../../include/flashvm/scene3d.h#L524) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../../../include/flashvm/scene3d.h#L315) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../../../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../../../include/flashvm/scene3d.h#L258) |
| `fvm_scene3d_clip_stage_to_local` | function | [include/flashvm/scene3d.h:536](../../../include/flashvm/scene3d.h#L536) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../../../include/flashvm/value.h#L50) |
<!-- source-links:end -->
