# Урок C89: копирование пространственного Transform

[English](README.md) · [main.c](main.c) · [Справочник](../../../doc/FVM_SCENE3D_CLIP_COPY_TRANSFORM.ru.md)

Пример создаёт два нативных клипа без SWF, сохраняет локальную 3D-позу и alpha, копирует их через тот же открытый ABI, что используют интерпретатор и JIT.

## Сборка и запуск

Из каталога flashVM, нужны CMake и компиляторы C/C++:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_copy_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_copy_main$' -V
```

## По шагам

1. Создать runtime и контекст, установить стандартную библиотеку, создать два клипа и удержать оба.
2. Задать источнику affine (10,20), Z=80, scaleX=-2 и alpha=37%. У цели независимая камера с центром (77,88).
3. Вызвать fvm_scene3d_clip_copy_transform. Заимствовать обе живые Matrix3D, убедиться, что они разные. Проверить параметры позы и alpha цели.
4. Изменить Z источника до 160. Цель остаётся на Z=80, её камера сохраняется.
5. Установить источнику affine (7,9), скопировать её в цель. Поза отсутствует, Z=0; прежние Matrix3D больше не заимствуем.
6. Снять оба pin и уничтожить контекст/runtime, также при ошибке.

## Ожидаемый вывод

```text
copy z 80 scale -2 alpha 37
independent z 80 camera 77
flat 7 9 0
```

## Демонстрируемые функции

| Функция | Назначение, владение |
|---|---|
| [fvm_scene3d_clip_copy_transform](../../../doc/FVM_SCENE3D_CLIP_COPY_TRANSFORM.ru.md) | Атомарная независимая копия позы и цвета. |
| [fvm_scene3d_clip_set_translation](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.ru.md) | Задать локальный Z в пикселях. |
| [fvm_scene3d_clip_get_translation](../../../doc/FVM_SCENE3D_CLIP_GET_TRANSLATION.ru.md) | Прочитать локальный Z в память вызывающего. |
| [fvm_scene3d_clip_set_scale](../../../doc/FVM_SCENE3D_CLIP_SET_SCALE.ru.md) | Задать масштаб со знаком. |
| [fvm_scene3d_clip_get_scale](../../../doc/FVM_SCENE3D_CLIP_GET_SCALE.ru.md) | Прочитать масштаб со знаком. |
| [fvm_scene3d_clip_get_matrix3d](../../../doc/FVM_SCENE3D_CLIP_GET_MATRIX3D.ru.md) | Заимствовать живую матрицу, пока её удерживает клип. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) | Задать независимую камеру назначения. |
| [fvm_scene3d_clip_get_projection](../../../doc/FVM_SCENE3D_CLIP_GET_PROJECTION.ru.md) | Копировать камеру в память вызывающего. |
| [fvm_scene3d_clip_set_transform](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) | Задать affine и отвязать позу. |
| [fvm_config_init](../../../include/flashvm/flashvm.h) | Инициализация памяти вызывающего. |
| [fvm_runtime_create](../../../include/flashvm/flashvm.h) | Создать владеющий runtime. |
| [fvm_context_create](../../../include/flashvm/flashvm.h) | Создать владеющий контекст. |
| [fvm_standard_install](../../../include/flashvm/standard.h) | Установить нативные методы. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h) | Создать управляемый клип. |
| [fvm_gc_pin](../../../include/flashvm/gc.h) | Удержать клип. |
| [fvm_gc_unpin](../../../include/flashvm/gc.h) | Снять закрепление. |
| [fvm_movieclip_set_matrix](../../../include/flashvm/movieclip.h) | Копировать локальную affine. |
| [fvm_movieclip_get_matrix](../../../include/flashvm/movieclip.h) | Копировать affine в память вызывающего. |
| [fvm_value_number](../../../include/flashvm/value.h) | Записать Number. |
| [fvm_object_set](../../../include/flashvm/value.h) | Задать alpha; возможен callback. |
| [fvm_object_get](../../../include/flashvm/value.h) | Прочитать alpha. |
| [fvm_context_destroy](../../../include/flashvm/flashvm.h) | Уничтожить контекст. |
| [fvm_runtime_destroy](../../../include/flashvm/flashvm.h) | Уничтожить runtime. |

Только поток-владелец. Числовые копии принадлежат вызывающему; заимствованные Matrix3D требуют корней, если удерживаются через GC. Полное перспективное отображение не выполняется.
