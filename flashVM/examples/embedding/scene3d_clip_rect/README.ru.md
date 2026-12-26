# Урок C89: отсечение перед перспективным делением

[English](README.md) · [main.c](main.c) · [Справочник](../../../doc/FVM_SCENE3D_CLIP_RECT.ru.md)

## Сборка и запуск

Из каталога компонента flashVM:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_clip_rect_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_clip_rect_main$' -V
```

## Шаги

1. Задать матрицу, для которой глубина равна локальному x, а координаты сцены равны 1+2/x и y/x. Прямоугольник пересекает глаз при x=0.
2. Задать near_depth=0.5 и viewport [0,-1]–[3,1]. При отсечении остаётся шестиугольник.
3. Получить минимум и максимум координат шести вершин сцены, проверить численно.

## Ожидаемый вывод

```text
vertices 6
stage 1.500 -1.000 3.000 1.000
```

## API

| API | Назначение |
|---|---|
| [fvm_scene3d_clip_rect](../../../doc/FVM_SCENE3D_CLIP_RECT.ru.md) | Отсечение по пяти полуплоскостям. |
| [FVM_Scene3DMatrix, FVM_Scene3DCamera, FVM_Scene3DClippedRect](../../../include/flashvm/scene3d.h) | Входная матрица, камера и локальный/экранный многоугольник. |

Без VM-контекста, устройства и выделений. Урок демонстрирует геометрию, не готовый raster output.
