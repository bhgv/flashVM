# Run a PBJ grid in C90

[Русский](README.ru.md) · [API](../../../doc/FVM_PBJ_FLOAT_GRID_RUN.md)

[main.c](main.c) writes records for a finite constant 2.0, opens them
with the PBJ decoder, creates an independent plan and frees the
directory. Then it executes four samples with no coordinate input.
The output vector contains four values of 2.0.

```sh
cmake -S flashVM -B build -DFVM_BUILD_EXAMPLES=ON
cmake --build build --target flashvm_examples_embedding_pbj_grid_main
./build/flashvm_examples_embedding_pbj_grid_main
```

Expected: `PBJ grid: 2.0 2.0 2.0 2.0`.
Use the [grid guide](../../../doc/PBJ_GRID.md) for coordinates, capacity,
cancellation and whole-target staging.
