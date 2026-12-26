# C89: expand and project a stroke

[Русский](README.ru.md) · [main.c](main.c) · [C API](../../../doc/FVM_PATH_STROKE_OUTLINE.md)

From the flashVM component directory:

```sh
cmake -S . -B build-stroke -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-stroke --target flashvm_examples_embedding_stroke_outline_main
ctest --test-dir build-stroke -R '^flashvm_examples_embedding_stroke_outline_main$' -V
```

1. Build the centerline from (0,0) to (100,0).
2. Expand to 12 local pixels with a butt start and square end. The stroke outline is an owned path with consistently oriented polygons.
3. Set depth z=x, focal=100 and translate by (40,30) in device pixels. Project the outline and clip it to a 128×80 target.
4. Query projected (70,30) with zero width and nonzero winding. Expect `projected stroke interior: 1`.
5. Destroy all five paths even when an operation fails. No raster SDK is required.

- [fvm_path_stroke_outline](../../../doc/FVM_PATH_STROKE_OUTLINE.md): expand coverage, selectors, bounds, ownership.
- [fvm_scene3d_project_fill_path_device](../../../doc/FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md): project and clip.
- [fvm_path_hit_test](../../../include/flashvm/path.h#L103): point query (zero width for fill).

Project the original centerline with [fvm_scene3d_project_centerline_device](../../../doc/FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.md), then expand a screen-width pen. At (80,35) the projected local half-width is 3.6 versus six device pixels for the screen pen. Expect `normal/screen edge: 0/1`. Both additional handles are destroyed on all exits.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_path_hit_test` | function | [include/flashvm/path.h:103](../../../include/flashvm/path.h#L103) |
| `fvm_path_stroke_outline` | function | [include/flashvm/stroke_outline.h:48](../../../include/flashvm/stroke_outline.h#L48) |
| `fvm_scene3d_project_centerline_device` | function | [include/flashvm/scene3d.h:601](../../../include/flashvm/scene3d.h#L601) |
| `fvm_scene3d_project_fill_path_device` | function | [include/flashvm/scene3d.h:580](../../../include/flashvm/scene3d.h#L580) |
<!-- source-links:end -->
