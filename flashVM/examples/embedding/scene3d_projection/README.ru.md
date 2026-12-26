# Урок C89: локальная и ближайшая камера

[English](README.md) · [main.c](main.c) · [Справочник](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md)

Создаём нативное дерево без SWF и графического backend. Параметры камеры можно получить через тот же C ABI, который используется AVM2/JIT.

## Сборка и запуск

Из каталога flashVM, с CMake и компиляторами C/C++:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_projection_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_projection_main$' -V
```

## По шагам

1. Создать runtime и контекст, установить стандартную библиотеку, создать и закрепить родителя. Получить потомка через createEmptyMovieClip.
2. Записать родителю угол 90° и центр (12,34); изменить исходную структуру. Чтение собственной камеры потомка даёт NOT_FOUND, а поиск ближайшей — копию родительской камеры. Без SWF ширина 500, следовательно фокус 250 пикселей.
3. Вычислить из фокуса 250 угол 90°, задать потомку центр (50,60). Теперь поиск возвращает эту камеру.
4. Удалить локальную камеру потомка: поиск снова возвращает родительскую. Удалить и её: поиск даёт NOT_FOUND.
5. Снять pin, уничтожить контекст и runtime даже при ошибке.

## Ожидаемый вывод

```text
inherited 12 34 focal 250
override 50 60 angle 90
clear: inherited then absent
```

## Демонстрируемые функции

| Функция | Назначение, владение |
|---|---|
| [fvm_config_init](../../../include/flashvm/flashvm.h#L70) | Заполнить память вызывающего. |
| [fvm_runtime_create](../../../include/flashvm/flashvm.h#L74) | Создать владеющий runtime. |
| [fvm_context_create](../../../include/flashvm/flashvm.h#L82) | Создать владеющий контекст. |
| [fvm_standard_install](../../../include/flashvm/standard.h#L23) | Установить нативные методы. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h#L121) | Создать управляемый клип. |
| [fvm_gc_pin](../../../include/flashvm/gc.h#L60) | Удержать родителя. |
| [fvm_value_string](../../../include/flashvm/value.h#L58) | Заимствовать имя. |
| [fvm_value_number](../../../include/flashvm/value.h#L50) | Задать глубину. |
| [fvm_object_call](../../../include/flashvm/value.h#L184) | Создать потомка, удерживаемого родителем. |
| [fvm_gc_unpin](../../../include/flashvm/gc.h#L70) | Снять закрепление. |
| [fvm_context_destroy](../../../include/flashvm/flashvm.h#L86) | Уничтожить контекст. |
| [fvm_runtime_destroy](../../../include/flashvm/flashvm.h#L78) | Уничтожить runtime. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) | Копировать или удалить локальные параметры. |
| [fvm_scene3d_clip_get_projection](../../../doc/FVM_SCENE3D_CLIP_GET_PROJECTION.ru.md) | Копировать локальные параметры и ширину; NOT_FOUND при отсутствии. |
| [fvm_scene3d_clip_resolve_projection](../../../doc/FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.ru.md) | Найти ближайшую камеру, без перевода координат. |
| [fvm_scene3d_projection_to_camera](../../../doc/FVM_SCENE3D_PROJECTION_TO_CAMERA.ru.md) | Вычислить числовой фокус и центр. |
| [fvm_scene3d_projection_from_focal](../../../doc/FVM_SCENE3D_PROJECTION_FROM_FOCAL.ru.md) | Вычислить угол по ширине и фокусу. |

Только поток-владелец, без callback скрипта для функций камеры. Пример не меняет вывод, преобразования точек или попадания. См. также [GC](../../../doc/GC_NATIVE_ROOTS.md).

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
| `fvm_object_call` | function | [include/flashvm/value.h:184](../../../include/flashvm/value.h#L184) |
| `fvm_runtime_create` | function | [include/flashvm/flashvm.h:74](../../../include/flashvm/flashvm.h#L74) |
| `fvm_runtime_destroy` | function | [include/flashvm/flashvm.h:78](../../../include/flashvm/flashvm.h#L78) |
| `fvm_scene3d_clip_get_projection` | function | [include/flashvm/scene3d.h:289](../../../include/flashvm/scene3d.h#L289) |
| `fvm_scene3d_clip_resolve_projection` | function | [include/flashvm/scene3d.h:311](../../../include/flashvm/scene3d.h#L311) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:299](../../../include/flashvm/scene3d.h#L299) |
| `fvm_scene3d_projection_from_focal` | function | [include/flashvm/scene3d.h:61](../../../include/flashvm/scene3d.h#L61) |
| `fvm_scene3d_projection_to_camera` | function | [include/flashvm/scene3d.h:53](../../../include/flashvm/scene3d.h#L53) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../../../include/flashvm/standard.h#L23) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../../../include/flashvm/value.h#L50) |
| `fvm_value_string` | function | [include/flashvm/value.h:58](../../../include/flashvm/value.h#L58) |
<!-- source-links:end -->
