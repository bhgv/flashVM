# One AGAL program, no GPU

[Русский](README.ru.md) · [Concept](../../../doc/GRAPHICS_PROGRAM.md) · [Source](main.c)

This example makes one MOV instruction per stage from the wire fields, so no
compiled shader is required. Use the same common native device API that is
being prepared for Stage3D. A C compiler and CMake 3.10 are sufficient for
the normal minimal profile; see the project build help for its dependencies.

From the repository root:

```sh
ROOT="$PWD"
mkdir -p build/graphics-program
cd build/graphics-program
cmake "$ROOT/flashVM" -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build . --target flashvm_examples_embedding_graphics_program_main
./flashvm_examples_embedding_graphics_program_main
```

Expected output: `AGAL color: 0.25 0.50 0.75 1.00`.

1. `make_mov` emits the header and stage marker, an all-lane output
   destination and constant-register zero. Unused bytes stay zero.
2. Initialize the exact-size input and output structures, filling constant
   zero with four finite values. Device defaults establish a finite budget.
3. Create a CPU device and [program](../../../doc/FVM_GRAPHICS_PROGRAM_CREATE.md).
   [Upload](../../../doc/FVM_GRAPHICS_PROGRAM_UPLOAD.md) copies decoded plans,
   links varying lanes and does not retain the stack byte arrays.
4. [Run](../../../doc/FVM_GRAPHICS_PROGRAM_RUN.md) the fragment invocation,
   reading constant zero. This returns numerical color, not a rendered pixel.
5. After the optional bound invocation below, [dispose](../../../doc/FVM_GRAPHICS_PROGRAM_DISPOSE.md) invalidates the
   program token. Destroy the device on both success and failure, which
   releases any outstanding resources. An error returns nonzero.

The example does not need a configured surface. No sampling, shader-driver
compilation or drawing occurs. The C90 test target is
`flashvm_tests_graphics_program`; it generates a much larger corpus.


## Context bank

The example also [binds](../../../doc/FVM_GRAPHICS_PROGRAM_BIND.md)
the program, [copies](../../../doc/FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.md)
one fc0 register, clears the caller's constants and
[runs](../../../doc/FVM_GRAPHICS_PROGRAM_RUN_BOUND.md) the fragment
against the device bank. Second output line:
`Bound AGAL color: 0.25 0.50 0.75 1.00`. Independent vc/fc banks,
invalid writes, selection, disposal and loss are tested in the C90 test.
This is not drawing or uploading constants into a driver.

## Independent GLSL test (optional)

After building `flashvm_tests_graphics_program_glsl`, use the host-only
Mesa EGL/GLES libraries (no new runtime dependency). All generated files go
into the ignored build directory:

```sh
cmake --build . --target flashvm_tests_graphics_program_glsl
mkdir -p shaders
./flashvm_tests_graphics_program_glsl shaders/v120.vert shaders/f120.frag shaders/all120.frag shaders/v100.vert shaders/f100.frag shaders/all100.frag shaders/rel120.vert shaders/rel100.vert
python3 "$ROOT/flashVM/tests/graphics_program_mesa.py" shaders/v120.vert shaders/f120.frag shaders/all120.frag shaders/v100.vert shaders/f100.frag shaders/all100.frag shaders/rel120.vert shaders/rel100.vert
```

The C test verifies exact size, short-buffer rollback and deterministic text.
Mesa compiles the full expression corpus and draws one triangle through each
dialect, both direct and relative vertex constants (including matrix rows). A pixel of RGBA (64, 96, 128, 255) matches a CPU invocation.
See [fvm_graphics_program_glsl](../../../doc/FVM_GRAPHICS_PROGRAM_GLSL.md).
No physical GPU or in-player rendering is involved.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_glsl` | function | [include/flashvm/graphics_program.h:221](../../../include/flashvm/graphics_program.h#L221) |
<!-- source-links:end -->
