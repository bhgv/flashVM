# Convert a PBJ grid to RGBA8

[Русский](README.ru.md)

1. Read [fvm_pbj_float_rgba8](../../../doc/FVM_PBJ_FLOAT_RGBA8.md).
2. Build the FlashVM embedding examples and target `flashvm_examples_embedding_pbj_rgba_main`.
3. Run the target. It prints two RGBA pixels: `255 0 255 255` and `128 255 0 255`.
4. Explore [main.c](main.c), changing each normalized channel and transparency mode. This helper needs neither a VM nor an OS-specific graphics backend.

See the [C grid tutorial](../pbj_grid/README.md) to produce the float values instead of using constants.
