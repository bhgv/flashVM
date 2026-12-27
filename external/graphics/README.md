# Optional graphics source group

[Русский](README.ru.md) · [Shared Cogl design](../../flashVM/doc/GRAPHICS_BACKEND_CHOICES.md)

The common builder remains CMake 3.10. The directly included interface subset
uses compatible revisions of bgfx, bx and bimg from
[bgfx.cmake bde764cb5c705241fb9cb1bab22cc9e7327e61cb](https://github.com/bkaradzic/bgfx.cmake/blob/bde764cb5c705241fb9cb1bab22cc9e7327e61cb/CMakeLists.txt).
That upstream CMake recipe requires CMake 3.21 and C++20 and is not used.
An optional standalone static Noop core can now link; no GPU provider is
connected to the FlashVM runtime.

| Source path | Exact upstream commit and inventory | License |
| --- | --- | --- |
| [bgfx/upstream](bgfx/upstream/) | [991098b5e9bd56d09c09c8d97ed144b098557d86](bgfx/UPSTREAM.txt) | [BSD-2-Clause](bgfx/upstream/LICENSE) |
| [bx/upstream](bx/upstream/) | [48c6256c69b6e365357ff5d7c05dbafe91ad7b9a](bx/UPSTREAM.txt) | [BSD-2-Clause](bx/upstream/LICENSE) |
| [bimg/upstream](bimg/upstream/) | [8ac8ecf85671fb4923bf8e4ca53c1af38563298a](bimg/UPSTREAM.txt) | [BSD-2-Clause](bimg/upstream/LICENSE) |

## Direct vendoring: source core and C99 interface

The group is regular FlashVM Git text, with no submodule or LFS filter.
The per-library inventories record the exact original revisions and
SHA-256 values without prohibiting local edits. Current scope:

| Library | Files | MB (uncompressed) |
| --- | ---: | ---: |
| bgfx renderer source, public declarations, all 30 core shader headers, Khronos and RenderDoc headers | 184 | 10.71 |
| bx runtime source and public/compatibility declarations | 161 | 2.71 |
| bimg texture core, WIC linkage stubs/implementation and ASTC source | 42 | 1.31 |
| Total | 387 | 14.74 |

The upstream shader `.bin.h` files are printable C/C++ header text.
They contain shader payload representations (not standalone binary files);
the user explicitly authorizes retaining these needed headers with their
original readable shader sources and licenses. No DXCompiler/D3DCompiler,
bin2c, GENie, Ninja, upstream examples, tests, demo media or model
conversion tools are carried. Shader authoring tools, unrelated bimg image
format parsers/encoders and additional backend dependencies are not
included until actually needed. The Khronos headers provide GL/GLES/EGL
and Vulkan declarations used by the planned providers; they do not
provide GPU drivers. Native platform driver/SDK interfaces remain a
platform boundary.

## Size audit of the original upstream revisions (before selection)

Uncompressed tracked-file sizes, decimal MB. The first two rows are ordinary text headers (not binary files); the last
three groups are actual binary files. The first row is now included.

| Group | Files | MB |
| --- | ---: | ---: |
| bgfx core compiled shader headers | 30 | 2.40 |
| bgfx example and tool compiled shader headers | 53 | 4.35 |
| bgfx example binary resources | 2486 | 112.13 |
| bgfx binary tools/libraries | 6 | 58.99 |
| bx binary tools | 9 | 3.36 |
| Actual binary files only | 2501 | 174.48 |
| Text headers and actual binaries combined | 2584 | 181.22 |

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

## Compile and link the optional Noop core

```sh
mkdir -p build/bgfx-core
(cd build/bgfx-core && cmake -DFVM_BUILD_BGFX_CORE=ON ../../external/graphics)
cmake --build build/bgfx-core --target fvm_graphics_bgfx_noop_test
./build/bgfx-core/fvm_graphics_bgfx_noop_test
```

This opt-in core builds static bx, bimg and bgfx libraries in isolated C++20
targets, and links a C99 lifecycle smoke test. The selected upstream x86
profile requires SSE4.2 (not a general FlashVM requirement). Noop does not
render pixels or demonstrate hardware support. Only Linux x64 is verified
here; platform-specific GPU builds and runtime capability selection remain
future work. The same option is available in the main FlashVM CMake entry
point. Noop must not be selected as a FlashVM software renderer.

## Next build admission

- Extend the isolated core build to actual selected renderers and test them
  before exposing them to Cogl or Stage3D. Do not make C++20 or SSE4.2
  mandatory for the VM, C ABI or independent C libraries.
- Keep the original text shader headers and shader sources. Include only
  necessary source compiler dependencies if shader generation is later
  needed; use a small Python binary-to-header converter rather than bin2c.
  Do not import precompiled compiler libraries or example media.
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
