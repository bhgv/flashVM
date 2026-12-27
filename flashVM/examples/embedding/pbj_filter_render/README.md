# Apply a native Pixel Bender raster filter

[Русский](README.ru.md) · [API reference](../../../doc/FVM_PBJ_FILTER_RENDER_RGBA8.md)

## What this example demonstrates

An application may use FlashVM's C PBJ filter path without constructing a
display list, a ShaderFilter object or a BitmapData. This example compiles
an original one-instruction shader and filters a host-owned RGBA image with
signed output extensions. The same low-level texture, grid and output
conversion services are used by AVM2 ShaderFilter. This is not yet a
display-list filter assignment example.

## Build and run

Enable FlashVM embedding examples in the usual build, and build target
`flashvm_examples_embedding_pbj_filter_render_main`. No Flex/ASC or graphics
backend is required. For a standalone C90 demonstration from the `flashVM`
component directory:

```sh
cc -std=c90 -Iinclude src/capi/pbj*.c \
    examples/embedding/pbj_filter_render/main.c -lm -o /tmp/pbj-filter-render
/tmp/pbj-filter-render
```

## Walkthrough

1. [main.c](main.c) defines original PBJ wire instructions: version 1,
   float2 `_OutCoord` at register 0, float4 output at register 1, texture
   index 7, and nearest sample into register 1.
2. [fvm_pbj_open](../../../doc/PBJ_RECORDS.md) decodes the bytes.
   [fvm_pbj_number_plan_create](../../../doc/PBJ_NUMBER_PLAN.md) compiles
   a sampled CPU plan. The decoder can immediately be released.
3. The native source raster has one RGBA pixel. The destination has three
   pixels and two padding bytes initially filled with 42. A four-float
   texture snapshot and twelve-float output grid supply all temporary storage.
4. The request names source texture index 7 and coordinate offset 0.
   Extensions left/right = 1 put the original source at destination x=1.
   The source texture uses zero outside its extent. Set transparent=1,
   leaving RGB and alpha straight, and run
   [fvm_pbj_filter_render_rgba8](../../../doc/FVM_PBJ_FILTER_RENDER_RGBA8.md).
5. Destroy the compiled plan, check the return status, and print the target.
   The stack buffers need no release.

Expected output:

```text
0 0 0 0
23 45 67 255
0 0 0 0
padding: 42 42
```

Change the scratch output count from 12 to 11: the call returns
[FVM_INVALID_ARGUMENT](../../../include/flashvm/flashvm.h#L47) and the program exits with code 2 before printing.
A program/decoder failure returns 1. The
[native regression](../../../tests/pbj_filter_render.c) also exercises
aliased images, extra texture callbacks and cancellation after all but the
last sample. For general dimensions use
[fvm_pbj_filter_extended_grid](../../../doc/FVM_PBJ_FILTER_EXTENDED_GRID.md)
to derive the output size and verify arithmetic before allocating arrays.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../../../include/flashvm/flashvm.h#L47) |
| `fvm_pbj_filter_extended_grid` | function | [include/flashvm/pbj_filter.h:95](../../../include/flashvm/pbj_filter.h#L95) |
| `fvm_pbj_filter_render_rgba8` | function | [include/flashvm/pbj_filter_render.h:60](../../../include/flashvm/pbj_filter_render.h#L60) |
| `fvm_pbj_number_plan_create` | function | [include/flashvm/pbj_number_plan.h:22](../../../include/flashvm/pbj_number_plan.h#L22) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
<!-- source-links:end -->
