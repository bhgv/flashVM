# Урок C89: пространственное попадание

[English](README.md) · [main.c](main.c) · [Справка](../../../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md)

## Сборка и запуск

Из каталога компонента flashVM:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_hit_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_hit_main$' -V
```

## По шагам

1. Создать контекст, установить стандартную библиотеку, создать и удержать clip.
2. Стандартными методами объекта нарисовать квадрат 100×100. Установить affine (220,270) и камеру.
3. Задать Z=250; проверить попадания в (180,230) и (240,300) через общий C API.
4. Удалить пространственную позу, проверить те же точки. Освободить pin, контекст и runtime.

## Ожидаемый вывод

```text
projected 1 0
flat 0 1
```

## API

| Функция | Назначение |
|---|---|
| [fvm_scene3d_clip_hit_shape](../../../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md) | Запрос формы, выход 0/1. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) | Камера. |
| [fvm_scene3d_clip_set_translation](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.ru.md) | Глубина. |
| [fvm_scene3d_clip_set_transform](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) | Удалить позу. |
| [fvm_movieclip_create и set_matrix](../../../include/flashvm/movieclip.h) | Создание и affine. |
| [fvm_standard_install](../../../include/flashvm/standard.h#L23) | Нативные методы рисования. |
| [fvm_config_init, runtime/context_create и destroy](../../../include/flashvm/flashvm.h) | Контекст и время жизни. |
| [fvm_object_call](../../../include/flashvm/value.h#L184), [fvm_value_number](../../../include/flashvm/value.h#L50) | Вызовы объектов и числовые аргументы. |
| [fvm_gc_pin, fvm_gc_unpin](../../../include/flashvm/gc.h) | Удержание клипа. |

Поток-владелец. Не создаётся графическое устройство. [Ограничения](../../../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md) действуют и для AS3.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_config_init` | function | [include/flashvm/flashvm.h:70](../../../include/flashvm/flashvm.h#L70) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_gc_unpin` | function | [include/flashvm/gc.h:70](../../../include/flashvm/gc.h#L70) |
| `fvm_movieclip_create` | function | [include/flashvm/movieclip.h:121](../../../include/flashvm/movieclip.h#L121) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../../../include/flashvm/value.h#L184) |
| `fvm_scene3d_clip_hit_shape` | function | [include/flashvm/scene3d.h:445](../../../include/flashvm/scene3d.h#L445) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../../../include/flashvm/scene3d.h#L315) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../../../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../../../include/flashvm/scene3d.h#L258) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../../../include/flashvm/standard.h#L23) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../../../include/flashvm/value.h#L50) |
<!-- source-links:end -->
