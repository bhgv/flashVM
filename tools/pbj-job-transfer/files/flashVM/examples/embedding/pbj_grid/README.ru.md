# Исполнение сетки PBJ на C90

[English](README.md) · [API](../../../doc/FVM_PBJ_FLOAT_GRID_RUN.ru.md)

[main.c](main.c) записывает команды конечной константы 2.0, открывает
C-декодером PBJ, строит независимый план и освобождает каталог.
Затем выполняет четыре отсчёта без координатного входа. На выходе
четыре значения 2.0.

```sh
cmake -S flashVM -B build -DFVM_BUILD_EXAMPLES=ON
cmake --build build --target flashvm_examples_embedding_pbj_grid_main
./build/flashvm_examples_embedding_pbj_grid_main
```

Ожидается: `PBJ grid: 2.0 2.0 2.0 2.0`.
См. [руководство](../../../doc/PBJ_GRID.ru.md) по координатам,
ёмкости, отмене и промежуточному буферу всей цели.
