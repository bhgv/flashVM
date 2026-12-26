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
5. Удалить пространственную позу. require_pose=1 теперь возвращает [FVM_NOT_FOUND](../../../include/flashvm/flashvm.h#L49), выбирается прежний 2D-путь.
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

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_config_init` | function | [include/flashvm/flashvm.h:70](../../../include/flashvm/flashvm.h#L70) |
| `fvm_context_create` | function | [include/flashvm/flashvm.h:82](../../../include/flashvm/flashvm.h#L82) |
| `fvm_context_destroy` | function | [include/flashvm/flashvm.h:86](../../../include/flashvm/flashvm.h#L86) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_gc_unpin` | function | [include/flashvm/gc.h:70](../../../include/flashvm/gc.h#L70) |
| `fvm_movieclip_create` | function | [include/flashvm/movieclip.h:121](../../../include/flashvm/movieclip.h#L121) |
| `fvm_movieclip_set_matrix` | function | [include/flashvm/movieclip.h:145](../../../include/flashvm/movieclip.h#L145) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../../../include/flashvm/flashvm.h#L49) |
| `fvm_runtime_create` | function | [include/flashvm/flashvm.h:74](../../../include/flashvm/flashvm.h#L74) |
| `fvm_runtime_destroy` | function | [include/flashvm/flashvm.h:78](../../../include/flashvm/flashvm.h#L78) |
| `fvm_scene3d_clip_projection_state` | function | [include/flashvm/scene3d.h:348](../../../include/flashvm/scene3d.h#L348) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../../../include/flashvm/scene3d.h#L315) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../../../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../../../include/flashvm/scene3d.h#L258) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../../../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../../../include/flashvm/scene3d.h#L111) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../../../include/flashvm/standard.h#L23) |
<!-- source-links:end -->
