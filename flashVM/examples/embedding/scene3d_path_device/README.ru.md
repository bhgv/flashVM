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

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_path_add` | function | [include/flashvm/path.h:68](../../../include/flashvm/path.h#L68) |
| `fvm_path_bounds` | function | [include/flashvm/path.h:97](../../../include/flashvm/path.h#L97) |
| `fvm_path_count` | function | [include/flashvm/path.h:72](../../../include/flashvm/path.h#L72) |
| `fvm_path_create` | function | [include/flashvm/path.h:60](../../../include/flashvm/path.h#L60) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../../../include/flashvm/path.h#L64) |
| `fvm_path_hit_test` | function | [include/flashvm/path.h:103](../../../include/flashvm/path.h#L103) |
| `fvm_scene3d_project_fill_path_device` | function | [include/flashvm/scene3d.h:580](../../../include/flashvm/scene3d.h#L580) |
<!-- source-links:end -->
