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
5. [Dispose](../../../doc/FVM_GRAPHICS_PROGRAM_DISPOSE.md) invalidates the
   program token. Destroy the device on both success and failure, which
   releases any outstanding resources. An error returns nonzero.

The example does not need a configured surface. No sampling, shader-driver
compilation or drawing occurs. The C90 test target is
`flashvm_tests_graphics_program`; it generates a much larger corpus.
