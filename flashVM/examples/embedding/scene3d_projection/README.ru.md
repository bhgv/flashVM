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
| [fvm_config_init](../../../include/flashvm/flashvm.h) | Заполнить память вызывающего. |
| [fvm_runtime_create](../../../include/flashvm/flashvm.h) | Создать владеющий runtime. |
| [fvm_context_create](../../../include/flashvm/flashvm.h) | Создать владеющий контекст. |
| [fvm_standard_install](../../../include/flashvm/standard.h) | Установить нативные методы. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h) | Создать управляемый клип. |
| [fvm_gc_pin](../../../include/flashvm/gc.h) | Удержать родителя. |
| [fvm_value_string](../../../include/flashvm/value.h) | Заимствовать имя. |
| [fvm_value_number](../../../include/flashvm/value.h) | Задать глубину. |
| [fvm_object_call](../../../include/flashvm/value.h) | Создать потомка, удерживаемого родителем. |
| [fvm_gc_unpin](../../../include/flashvm/gc.h) | Снять закрепление. |
| [fvm_context_destroy](../../../include/flashvm/flashvm.h) | Уничтожить контекст. |
| [fvm_runtime_destroy](../../../include/flashvm/flashvm.h) | Уничтожить runtime. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) | Копировать или удалить локальные параметры. |
| [fvm_scene3d_clip_get_projection](../../../doc/FVM_SCENE3D_CLIP_GET_PROJECTION.ru.md) | Копировать локальные параметры и ширину; NOT_FOUND при отсутствии. |
| [fvm_scene3d_clip_resolve_projection](../../../doc/FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.ru.md) | Найти ближайшую камеру, без перевода координат. |
| [fvm_scene3d_projection_to_camera](../../../doc/FVM_SCENE3D_PROJECTION_TO_CAMERA.ru.md) | Вычислить числовой фокус и центр. |
| [fvm_scene3d_projection_from_focal](../../../doc/FVM_SCENE3D_PROJECTION_FROM_FOCAL.ru.md) | Вычислить угол по ширине и фокусу. |

Только поток-владелец, без callback скрипта для функций камеры. Пример не меняет вывод, преобразования точек или попадания. См. также [GC](../../../doc/GC_NATIVE_ROOTS.md).
