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
| [fvm_standard_install](../../../include/flashvm/standard.h) | Нативные методы рисования. |
| [fvm_config_init, runtime/context_create и destroy](../../../include/flashvm/flashvm.h) | Контекст и время жизни. |
| [fvm_object_call](../../../include/flashvm/value.h#L184), [fvm_value_number](../../../include/flashvm/value.h#L50) | Вызовы объектов и числовые аргументы. |
| [fvm_gc_pin, fvm_gc_unpin](../../../include/flashvm/gc.h) | Удержание клипа. |

Поток-владелец. Не создаётся графическое устройство. [Ограничения](../../../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md) действуют и для AS3.
