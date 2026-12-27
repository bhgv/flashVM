# Run a PBJ grid in C90

[Русский](README.ru.md) · [API](../../../doc/FVM_PBJ_FLOAT_GRID_RUN.md)

[main.c](main.c) writes records for a finite constant 2.0, opens them
with the PBJ decoder, creates an independent plan and frees the
directory. Then it executes four samples with no coordinate input.
The output vector contains four values of 2.0.

```sh
mkdir -p build/pbj-grid
cd build/pbj-grid
cmake ../../flashVM -DFVM_BUILD_EXAMPLES=ON
cmake --build . --target flashvm_examples_embedding_pbj_grid_main
./flashvm_examples_embedding_pbj_grid_main
```

Expected: `PBJ grid: 2.0 2.0 2.0 2.0`.
Use the [grid guide](../../../doc/PBJ_GRID.md) for coordinates, capacity,
cancellation and whole-target staging.

The same grid is then executed in [two ranges](../../../doc/FVM_PBJ_NUMBER_GRID_RUN_RANGE.md): first/count 0/2 and 2/2. Before the second call the tail remains -1; completed advances from 2 to 4. The second line `PBJ range: 2.0 2.0 2.0 2.0` must match the first. The plan is reused and the buffer is published only after successful comparison.
