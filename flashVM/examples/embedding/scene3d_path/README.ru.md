# Урок C89: перспективный путь заливки

[English](README.md) · [main.c](main.c) · [Справочник](../../../doc/FVM_SCENE3D_PROJECT_FILL_PATH.ru.md)

## Сборка и запуск

Из каталога компонента flashVM:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_path_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_path_main$' -V
```

## Шаги

1. Создать локальный открытый прямоугольный контур, который пересекает глаз при x=0.
2. Задать матрицу с глубиной x и координатами сцены 1+2/x и y/x, порог 0.5, viewport [0,-1]–[3,1].
3. Получить новый путь (шесть вершин и CLOSE). Проверить границы и попадание точки (2,0).
4. Освободить оба пути. Можно передать результат в обычный API заливки с прежним fill rule.

## Ожидаемый вывод

```text
vertices 6
stage 1.500 -1.000 3.000 1.000
hit 1
```

## API

| API | Назначение |
|---|---|
| [fvm_scene3d_project_fill_path](../../../doc/FVM_SCENE3D_PROJECT_FILL_PATH.ru.md) | Ограниченное проектирование и отсечение. |
| [fvm_path_create, fvm_path_add, fvm_path_count](../../../include/flashvm/path.h) | Создание и команды пути. |
| [fvm_path_bounds, fvm_path_hit_test, fvm_path_destroy](../../../include/flashvm/path.h) | Границы, попадание, освобождение. |

Без VM-контекста и графического устройства. Кривые можно добавить командами QUADRATIC/CUBIC (см. [тест](../../../tests/avm2_scene3d_path.cpp)); обводка и текстуры не поддерживаются этим API.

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
| `fvm_scene3d_project_fill_path` | function | [include/flashvm/scene3d.h:565](../../../include/flashvm/scene3d.h#L565) |
<!-- source-links:end -->
