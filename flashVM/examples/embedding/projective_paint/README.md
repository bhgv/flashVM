# C89: prepare and sample an inverse projection

[Русский](README.ru.md) · [main.c](main.c) · [C API](../../../doc/FVM_PROJECTIVE_PAINT.md)

From the flashVM component directory:

```sh
cmake -S . -B build-paint -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-paint --target flashvm_examples_embedding_projective_paint_main
ctest --test-dir build-paint -R '^flashvm_examples_embedding_projective_paint_main$' -V
```

1. World z=x, focal=100. Local (25,25) maps to (20,20) on Stage.
2. Host affine multiplies by (1.5,1.25) and adds (8,7); resulting coordinate (38,32).
3. Prepare the copied map and invert this point. Sampling at x=200 is past the horizon (original plane has no visible local point).
4. No allocation, VM or graphics backend is required. The map can be reused with a bitmap or gradient style; use the independently projected path as coverage.

```text
local point 25.00 25.00
horizon rejected
```

- [fvm_projective_paint_map_prepare and sample](../../../doc/FVM_PROJECTIVE_PAINT.md): inverse device map and visibility.
- [fvm_scene3d_project_fill_path_device](../../../doc/FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md): project and clip a path.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_projective_paint_map_prepare` | function | [include/flashvm/projective_paint.h:33](../../../include/flashvm/projective_paint.h#L33) |
| `fvm_scene3d_project_fill_path_device` | function | [include/flashvm/scene3d.h:580](../../../include/flashvm/scene3d.h#L580) |
<!-- source-links:end -->
