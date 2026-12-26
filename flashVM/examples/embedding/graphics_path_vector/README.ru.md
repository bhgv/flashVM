# Внутренний урок C++98: живые векторы GraphicsPath

[English](README.md) · [Исходник](main.cpp) · [C ABI добавления и проверки](../../../doc/FVM_GRAPHICS_PATH_VECTOR_APPEND.ru.md) · [Декодер](../../../doc/FVM_GRAPHICS_PATH_BUILD.ru.md)

## Запуск

Из каталога компонента flashVM:

```sh
cmake -S . -B build-path -G Ninja -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-path --target flashvm_examples_embedding_graphics_path_vector_main
ctest --test-dir build-path -R '^flashvm_examples_embedding_graphics_path_vector_main$' -V
```

## Шаги

1. Создать runtime и контекст, затем два точных типизированных вектора AVM2. Удержать их корнями через GC API.
2. Добавить MOVE_TO и LINE_TO через общий C ABI. Входные координаты копируются.
3. Изменить исходный массив и вызвать GC. Отклонить кривую с недостаточным количеством операндов, сохранив оба живых списка.
4. Прочитать сохранённые элементы, собрать отдельный владеющий путь, проверить конечную точку (12, 8), затем освободить путь и контекст.

```text
commands 2, coordinates 4, endpoint 12 8
```

| API | Назначение |
|---|---|
| [new_vector, vector_value](../../../src/avm2/vector_value.hpp) | Внутреннее создание и чтение векторов; не стабильный ABI встраивания. |
| [fvm_gc_pin, fvm_gc_collect](../../../include/flashvm/gc.h) | Удержать векторы корнями и вызвать GC. |
| [fvm_graphics_path_vector_append, fvm_graphics_path_validate_command](../../../doc/FVM_GRAPHICS_PATH_VECTOR_APPEND.ru.md) | Проверка и добавление в оба живых вектора. |
| [fvm_graphics_path_build](../../../doc/FVM_GRAPHICS_PATH_BUILD.ru.md) | Декодировать весь поток. |
| [fvm_path_count, fvm_path_get, fvm_path_destroy](../../../include/flashvm/path.h) | Проверить и освободить отдельный путь. |

Исполняемый внутренний пример использует C++98 для создания тестовых объектов AVM2. Растр, воспроизведение SWF и класс AS3 GraphicsPath не требуются.
