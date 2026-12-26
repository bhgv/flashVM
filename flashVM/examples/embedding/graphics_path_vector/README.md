# Internal C++98 tutorial: live GraphicsPath vectors

[Русский](README.ru.md) · [Source](main.cpp) · [Append and validation C ABI](../../../doc/FVM_GRAPHICS_PATH_VECTOR_APPEND.md) · [Decoder](../../../doc/FVM_GRAPHICS_PATH_BUILD.md)

## Run

From the flashVM component directory:

```sh
cmake -S . -B build-path -G Ninja -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-path --target flashvm_examples_embedding_graphics_path_vector_main
ctest --test-dir build-path -R '^flashvm_examples_embedding_graphics_path_vector_main$' -V
```

## Walkthrough

1. Create a runtime and context, then two exact typed AVM2 vectors. Root them using the GC API.
2. Append MOVE_TO and LINE_TO through the common C ABI. The input coordinates are copied.
3. Change the original input array and collect garbage. Reject a curve with too few operands, leaving the two live lists unchanged.
4. Read the stored elements and build a separate owned path; verify endpoint (12, 8), then release the path and context.

```text
commands 2, coordinates 4, endpoint 12 8
```

| API | Purpose |
|---|---|
| [new_vector, vector_value](../../../src/avm2/vector_value.hpp) | Internal vector creation and inspection; not a stable embedding ABI. |
| [fvm_gc_pin, fvm_gc_collect](../../../include/flashvm/gc.h) | Root vectors and collect GC. |
| [fvm_graphics_path_vector_append, fvm_graphics_path_validate_command](../../../doc/FVM_GRAPHICS_PATH_VECTOR_APPEND.md) | Validate and append into both live vectors. |
| [fvm_graphics_path_build](../../../doc/FVM_GRAPHICS_PATH_BUILD.md) | Decode the full stream. |
| [fvm_path_count, fvm_path_get, fvm_path_destroy](../../../include/flashvm/path.h) | Verify and release the owned path. |

This runnable internal example uses C++98 to create AVM2 test objects. No raster, SWF playback or AS3 GraphicsPath class is needed.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_gc_collect` | function | [include/flashvm/gc.h:54](../../../include/flashvm/gc.h#L54) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_graphics_path_build` | function | [include/flashvm/graphics_path.h:37](../../../include/flashvm/graphics_path.h#L37) |
| `fvm_graphics_path_validate_command` | function | [include/flashvm/graphics_path.h:59](../../../include/flashvm/graphics_path.h#L59) |
| `fvm_graphics_path_vector_append` | function | [include/flashvm/graphics_path.h:70](../../../include/flashvm/graphics_path.h#L70) |
| `fvm_path_count` | function | [include/flashvm/path.h:72](../../../include/flashvm/path.h#L72) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../../../include/flashvm/path.h#L64) |
| `fvm_path_get` | function | [include/flashvm/path.h:76](../../../include/flashvm/path.h#L76) |
<!-- source-links:end -->
