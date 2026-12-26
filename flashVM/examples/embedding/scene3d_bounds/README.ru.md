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
