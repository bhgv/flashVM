# Исполнение сетки PBJ на C90

[English](README.md) · [API](../../../doc/FVM_PBJ_FLOAT_GRID_RUN.ru.md)

[main.c](main.c) записывает команды конечной константы 2.0, открывает
C-декодером PBJ, строит независимый план и освобождает каталог.
Затем выполняет четыре отсчёта без координатного входа. На выходе
четыре значения 2.0.

```sh
mkdir -p build/pbj-grid
cd build/pbj-grid
cmake ../../flashVM -DFVM_BUILD_EXAMPLES=ON
cmake --build . --target flashvm_examples_embedding_pbj_grid_main
./flashvm_examples_embedding_pbj_grid_main
```

Ожидается: `PBJ grid: 2.0 2.0 2.0 2.0`.
См. [руководство](../../../doc/PBJ_GRID.ru.md) по координатам,
ёмкости, отмене и промежуточному буферу всей цели.

Затем выполняется та же сетка [двумя интервалами](../../../doc/FVM_PBJ_NUMBER_GRID_RUN_RANGE.ru.md): first/count 0/2 и 2/2. До второго вызова хвост остаётся -1; completed продвигается с 2 до 4. Вторая строка `PBJ range: 2.0 2.0 2.0 2.0` должна совпасть с первой. Исходный план используется повторно, буфер выдаётся после успешного сравнения.
