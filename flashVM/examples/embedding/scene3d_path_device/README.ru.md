# Урок C89: перспективный путь в координатах хоста

[English](README.md) · [main.c](main.c) · [Справочник](../../../doc/FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md)

## Сборка и запуск

Из каталога компонента flashVM:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_path_device_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_path_device_main$' -V
```

## Шаги

1. Создать локальный контур из [урока проекции](../scene3d_path/README.ru.md).
2. Задать преобразование устройства x'=2*x+7, y'=3*y+11; преобразовать viewport в [7,8]–[13,14].
3. Вычислить отсечённый путь и проверить попадание (11,11); не изменять исходный путь.
4. Освободить оба пути.

```text
vertices 6
device 10.000 8.000 13.000 14.000
hit 1
```

## API

| API | Назначение |
|---|---|
| [fvm_scene3d_project_fill_path_device](../../../doc/FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md) | Перспектива и affine хоста с отсечением в device space. |
| [fvm_path_create, fvm_path_add, fvm_path_count](../../../include/flashvm/path.h) | Путь и его команды. |
| [fvm_path_bounds, fvm_path_hit_test, fvm_path_destroy](../../../include/flashvm/path.h) | Границы, попадания и освобождение. |

Без VM, графического устройства и изменения камеры из AS3.
