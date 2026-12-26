# Урок C89: пространственные координаты

[English](README.md) · [main.c](main.c) · [Справка](../../../doc/FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md)

Создаём нативный клип без SWF. Проецируем точку через снимок камеры и пересекаем обратный луч с локальной плоскостью.

## Сборка и запуск

Из каталога flashVM, нужны CMake и компиляторы C/C++:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_points_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_points_main$' -V
```

## Пошагово

1. Создать runtime и контекст, установить стандартную библиотеку, создать и закрепить клип.
2. Задать affine (220,270) и Z=250; камера (90°, центр 100,150) даёт фокус 250 без SWF.
3. Скопировать мировую матрицу и камеру. Проекция (40,-20,0) даёт (180,200), обратный луч возвращает (40,-20).
4. Спроецировать (0,0,250) той же копией. Получаем (140,190).
5. Удалить пространственную позу. require_pose=1 теперь возвращает FVM_NOT_FOUND, выбирается прежний 2D-путь.
6. Снять закрепление, освободить контекст/runtime.

## Ожидаемый вывод

```text
screen 180 200
local 40 -20
deeper 140 190
flat gate
```

## Функции API

| Функция | Назначение |
|---|---|
| [fvm_scene3d_clip_projection_state](../../../doc/FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) | Получить снимок мировой матрицы и камеры. |
| [fvm_scene3d_project](../../../doc/FVM_SCENE3D_PROJECT.ru.md) | Спроецировать xyz в пиксели сцены. |
| [fvm_scene3d_unproject](../../../doc/FVM_SCENE3D_UNPROJECT.ru.md) | Пересечь луч сцены с локальной z=0. |
| [fvm_scene3d_clip_set_translation](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.ru.md) | Задать локальную глубину в пикселях. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) | Задать камеру клипа. |
| [fvm_scene3d_clip_set_transform](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) | Восстановить affine и удалить позу. |
| [fvm_config_init](../../../include/flashvm/flashvm.h#L70) | Инициализация памяти вызывающего. |
| [fvm_runtime_create](../../../include/flashvm/flashvm.h#L74) | Создать владеющий runtime. |
| [fvm_context_create](../../../include/flashvm/flashvm.h#L82) | Создать владеющий контекст. |
| [fvm_standard_install](../../../include/flashvm/standard.h#L23) | Установить нативные методы. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h#L121) | Создать управляемый клип. |
| [fvm_gc_pin](../../../include/flashvm/gc.h#L60) | Удержать клип. |
| [fvm_gc_unpin](../../../include/flashvm/gc.h#L70) | Снять закрепление. |
| [fvm_movieclip_set_matrix](../../../include/flashvm/movieclip.h#L145) | Копировать локальную affine. |
| [fvm_context_destroy](../../../include/flashvm/flashvm.h#L86) | Уничтожить контекст. |
| [fvm_runtime_destroy](../../../include/flashvm/flashvm.h#L78) | Уничтожить runtime. |

Поток-владелец; числовые копии принадлежат вызывающему. GPU, перспективная растеризация и выбор объектов не используются.
