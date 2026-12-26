# fvm_pbj_float_rgba8

[Русский](FVM_PBJ_FLOAT_RGBA8.ru.md) · [PBJ grid](PBJ_GRID.md) · [Example](../examples/embedding/pbj_rgba/README.md)

Header: [flashvm/pbj_rgba.h](../include/flashvm/pbj_rgba.h).

Convert a packed finite float grid with three (RGB) or four (RGBA) channels to straight RGBA8. Provide positive sample_count, exactly sample_count × channels input cells and exactly sample_count × 4 destination bytes. Source and destination must not overlap. transparent=0 forces an opaque result; RGB always uses alpha 255.

Each finite cell is clamped to [0,1] and quantized to the nearest byte, halfway upward. Invalid shape, overflow or a nonfinite cell returns FVM_INVALID_ARGUMENT before changing the destination. No allocation, VM, rendering backend or operating system dependency. A BitmapData adapter applies its existing alpha-rounding and presentation rules separately.

See [implementation](../src/capi/pbj_rgba.c), [native tests](../tests/pbj_rgba.c) and [SWF 10 ShaderJob](AVM2_SWF10_SHADER_JOB.md). PBJ/GPU rounding and premultiplied-alpha compatibility are not claimed for arbitrary historical programs.
