# Additional textures in a native PBJ filter

[Русский](README.ru.md) · [Binding API](../../../doc/FVM_PBJ_FILTER_TEXTURE_SET_INIT.md) · [Callback API](../../../doc/FVM_PBJ_FILTER_TEXTURE_SET_SAMPLE.md)

## Introduction

A shader may sample a separate image instead of the isolated layer's primary
RGBA source. An owner that already has packed float cells can bind all
secondary textures by their PBJ wire indices, then pass the common C callback
to the raster service. The callback uses no VM; it can be used by a detached
renderer or C host. The owner of every borrowed buffer must keep it immutable
until execution completes.

## Build and run

From the repository root, use a C90 compiler, the FlashVM PBJ C sources and
libm on Linux:

```sh
gcc -std=c90 -pedantic-errors -Wall -Wextra -Werror \
    -IflashVM/include flashVM/src/capi/pbj*.c \
    flashVM/examples/embedding/pbj_filter_textures/main.c \
    -lm -o /tmp/pbj-filter-textures
/tmp/pbj-filter-textures
```

With a preconfigured FlashVM build, CMake 3.10 also registers the
`flashvm_examples_embedding_pbj_filter_textures_main` target.

## Walkthrough

[main.c](main.c) emits PBJ version 1 with parametric _OutCoord, four-cell
output and texture declarations at indices 7 and 2. SAMPLE_NEAREST selects
index 2; it does not read the green primary pixel.

Open the PBJ, compile the sampled profile and close the decoder; the
immutable plan owns its compiled representation. Set up a two-pixel red/blue
float view, then initialize the lookup with this view as the only binding
and index 7 as the primary. This checks coverage and arity without taking
ownership of the view.

The render request expands the one-pixel source two pixels to the right,
provides implicit coordinate cell 0 and installs the set's sample callback.
The primary snapshot has four float cells and the output has 12. All buffers
are local and remain alive until the call returns. The additional texture
uses ZERO border and the C service publishes the entire clipped result only
when every sample succeeds.

Expected RGBA8 rows:

```text
255,0,0,255
0,0,255,255
0,0,0,0
```

The program releases the plan on success and failure after compilation.
No binary, GPU or fonts are needed. The [regression](../../../tests/pbj_filter_textures.c)
also rejects duplicate, missing, wrong-shape and primary bindings, checks
zero border and linear sampling, and verifies that a failed initialization
does not overwrite the previous table. The [native layer regression](../../../tests/display_shader_filter.cpp)
checks the same code with changed detached texture pixels, exact cache
identity and recording budget.

## Current boundaries

The internal renderer admits additional owned packed textures in 0.2622;
since 0.2623 the [managed setter](../../actionscript/swf10_shader_filter_layer_textures/README.md)
also captures such inputs. This C API introduces no GPU support or historical
Player guarantee.
