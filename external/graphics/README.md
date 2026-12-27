# Optional graphics source group

[Русский](README.ru.md) · [Shared Cogl design](../../flashVM/doc/GRAPHICS_BACKEND_CHOICES.md)

The common builder remains CMake 3.10. The directly included interface subset
uses compatible revisions of bgfx, bx and bimg from
[bgfx.cmake bde764cb5c705241fb9cb1bab22cc9e7327e61cb](https://github.com/bkaradzic/bgfx.cmake/blob/bde764cb5c705241fb9cb1bab22cc9e7327e61cb/CMakeLists.txt).
That upstream CMake recipe requires CMake 3.21 and C++20 and is not used.
No provider implementation is linked yet.

| Source path | Exact upstream commit and inventory | License |
| --- | --- | --- |
| [bgfx/upstream](bgfx/upstream/) | [991098b5e9bd56d09c09c8d97ed144b098557d86](bgfx/UPSTREAM.txt) | [BSD-2-Clause](bgfx/upstream/LICENSE) |
| [bx/upstream](bx/upstream/) | [48c6256c69b6e365357ff5d7c05dbafe91ad7b9a](bx/UPSTREAM.txt) | [BSD-2-Clause](bx/upstream/LICENSE) |
| [bimg/upstream](bimg/upstream/) | [8ac8ecf85671fb4923bf8e4ca53c1af38563298a](bimg/UPSTREAM.txt) | [BSD-2-Clause](bimg/upstream/LICENSE) |

## Direct vendoring: current admission target

The former three Git links have been replaced with ordinary editable files
for the existing compile-only C99 target: bgfx C99 declarations and defines,
bx platform declarations, and the bimg identity header. Preserve original
copyrights and licenses, the bgfx IDL and relevant C header templates for
future source maintenance. The per-library inventory records original
revision and SHA-256 values for imported files; it is provenance, not a
clean-tree restriction. Edits are tracked in FlashVM itself. No nested Git,
submodule initialization or Git executable is required for this graphics
check. The imported subset is **not the full bgfx/bx/bimg implementation**.
Before enabling renderer linkage, directly include all remaining necessary
implementation and build-tool sources, and regenerate shader arrays in the
ignored build tree.

## Size audit of the selected upstream revisions

Uncompressed tracked-file sizes, decimal MB. Classify `.bin.h` separately
from files containing NUL bytes, not by whether Git stores them as text.

| Group | Files | MB |
| --- | ---: | ---: |
| bgfx core compiled shader headers | 30 | 2.40 |
| bgfx example and tool compiled shader headers | 53 | 4.35 |
| bgfx example binary resources | 2486 | 112.13 |
| bgfx binary tools/libraries | 6 | 58.99 |
| bx binary tools | 9 | 3.36 |
| Total | 2584 | 181.22 |

The bgfx [core shader build recipe](https://github.com/bkaradzic/bgfx/blob/991098b5e9bd56d09c09c8d97ed144b098557d86/src/makefile)
generates headers from shader sources. These cover clear, debug font, mipmap
generation, YUV conversion, blit and resolve. The example content and
prebuilt tools are not required for the C99 check. ANGLE is planned only:
no ANGLE calls, linked library or ANGLE build option is provided at this
stage. Before using it, directly vendor the selected ANGLE implementation
and required transitive source dependencies; a remote dependency must not
be a prerequisite of ordinary configuration or compilation.

## Compile the C interface check

From a normal FlashVM clone or source export:

```sh
mkdir -p build/bgfx-c-api
(cd build/bgfx-c-api && cmake ../../external/graphics)
cmake --build build/bgfx-c-api --target fvm_graphics_bgfx_c_api_check
```

The check requires a C99 compiler and CMake 3.10; it is offline and uses
only the included headers. No installed graphics SDK is searched and no
shader compiler or GPU is called. The target is an object-only declaration
check; it is intentionally not linked to any executable. It tests API
version 178, renderer enumeration/selection and vertex-buffer interfaces.
This does not prove successful bgfx library linkage or execution.

The same check is available from the FlashVM component using
`-DFVM_BUILD_BGFX_C_API_CHECK=ON` at configure time, then the explicit
`fvm_graphics_bgfx_c_api_check` target. This option is OFF by default.
Other component targets retain their C89/C++98 compilation standards.

## Next build admission

- Reuse the common CMake source dependency entry point. Build the bgfx
  implementation and the necessary bx/bimg parts as isolated targets with
  their verified compiler standards; do not make those standards public
  requirements of the VM or C-only libraries.
- Prepare required shader sources, compiler dependencies and host build
  tools, then regenerate generated shader arrays in the build tree. Record
  exact versions, licenses, and local patches. Avoid examples, tools and
  image decoding features not required by the selected provider.
- ANGLE is accepted as an optional EGL/GLES provider. Its implementation, GN/Ninja upstream build and necessary transitive DEPS
  must be directly included as sources before use, orchestrated by CMake 3.10; no automatic downloads during an
  offline build, no required installed ANGLE. It is not imported yet.
- System libraries for device drivers, window systems, kernel interfaces and
  platform runtime frameworks are a different boundary. Bundle declarations
  and portable sources where practical; load real drivers at runtime.
  Record required platform SDKs and never pretend a compiled target proves
  that GPU features are present.

[Local required-file verification](BgfxSources.cmake) ·
[Compile-only C test](tests/bgfx_c99_compile.c) ·
[Shared source dependencies](../README.md)
