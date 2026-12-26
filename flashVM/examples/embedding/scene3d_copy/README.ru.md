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
3. Вызвать [fvm_scene3d_clip_copy_transform](../../../include/flashvm/scene3d.h#L183). Заимствовать обе живые Matrix3D, убедиться, что они разные. Проверить параметры позы и alpha цели.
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
| [fvm_config_init](../../../include/flashvm/flashvm.h#L70) | Инициализация памяти вызывающего. |
| [fvm_runtime_create](../../../include/flashvm/flashvm.h#L74) | Создать владеющий runtime. |
| [fvm_context_create](../../../include/flashvm/flashvm.h#L82) | Создать владеющий контекст. |
| [fvm_standard_install](../../../include/flashvm/standard.h#L23) | Установить нативные методы. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h#L121) | Создать управляемый клип. |
| [fvm_gc_pin](../../../include/flashvm/gc.h#L60) | Удержать клип. |
| [fvm_gc_unpin](../../../include/flashvm/gc.h#L70) | Снять закрепление. |
| [fvm_movieclip_set_matrix](../../../include/flashvm/movieclip.h#L145) | Копировать локальную affine. |
| [fvm_movieclip_get_matrix](../../../include/flashvm/movieclip.h#L141) | Копировать affine в память вызывающего. |
| [fvm_value_number](../../../include/flashvm/value.h#L50) | Записать Number. |
| [fvm_object_set](../../../include/flashvm/value.h#L106) | Задать alpha; возможен callback. |
| [fvm_object_get](../../../include/flashvm/value.h#L102) | Прочитать alpha. |
| [fvm_context_destroy](../../../include/flashvm/flashvm.h#L86) | Уничтожить контекст. |
| [fvm_runtime_destroy](../../../include/flashvm/flashvm.h#L78) | Уничтожить runtime. |

Только поток-владелец. Числовые копии принадлежат вызывающему; заимствованные Matrix3D требуют корней, если удерживаются через GC. Полное перспективное отображение не выполняется.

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
| `fvm_movieclip_get_matrix` | function | [include/flashvm/movieclip.h:141](../../../include/flashvm/movieclip.h#L141) |
| `fvm_movieclip_set_matrix` | function | [include/flashvm/movieclip.h:145](../../../include/flashvm/movieclip.h#L145) |
| `fvm_object_get` | function | [include/flashvm/value.h:102](../../../include/flashvm/value.h#L102) |
| `fvm_object_set` | function | [include/flashvm/value.h:106](../../../include/flashvm/value.h#L106) |
| `fvm_runtime_create` | function | [include/flashvm/flashvm.h:74](../../../include/flashvm/flashvm.h#L74) |
| `fvm_runtime_destroy` | function | [include/flashvm/flashvm.h:78](../../../include/flashvm/flashvm.h#L78) |
| `fvm_scene3d_clip_copy_transform` | function | [include/flashvm/scene3d.h:183](../../../include/flashvm/scene3d.h#L183) |
| `fvm_scene3d_clip_get_matrix3d` | function | [include/flashvm/scene3d.h:208](../../../include/flashvm/scene3d.h#L208) |
| `fvm_scene3d_clip_get_projection` | function | [include/flashvm/scene3d.h:305](../../../include/flashvm/scene3d.h#L305) |
| `fvm_scene3d_clip_get_scale` | function | [include/flashvm/scene3d.h:266](../../../include/flashvm/scene3d.h#L266) |
| `fvm_scene3d_clip_get_translation` | function | [include/flashvm/scene3d.h:242](../../../include/flashvm/scene3d.h#L242) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../../../include/flashvm/scene3d.h#L315) |
| `fvm_scene3d_clip_set_scale` | function | [include/flashvm/scene3d.h:276](../../../include/flashvm/scene3d.h#L276) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../../../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../../../include/flashvm/scene3d.h#L258) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../../../include/flashvm/standard.h#L23) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../../../include/flashvm/value.h#L50) |
<!-- source-links:end -->
