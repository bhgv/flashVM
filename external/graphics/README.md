# Optional graphics source group

[Русский](README.ru.md) · [Shared Cogl design](../../flashVM/doc/GRAPHICS_BACKEND_CHOICES.md)

The common project builder remains CMake 3.10. The optional checked-in
Git links select the compatible bgfx, bx and bimg source group used by
[bgfx.cmake bde764cb5c705241fb9cb1bab22cc9e7327e61cb](https://github.com/bkaradzic/bgfx.cmake/blob/bde764cb5c705241fb9cb1bab22cc9e7327e61cb/CMakeLists.txt).
The upstream CMake recipe itself requires CMake 3.21 and C++20 and is **not**
used by FlashVM. The source group is not admitted as a linked GPU library yet.

| Source path | Exact upstream commit | License |
| --- | --- | --- |
| [bgfx/upstream](https://github.com/bkaradzic/bgfx/tree/991098b5e9bd56d09c09c8d97ed144b098557d86) | 991098b5e9bd56d09c09c8d97ed144b098557d86 | BSD-2-Clause, upstream notices |
| [bx/upstream](https://github.com/bkaradzic/bx/tree/48c6256c69b6e365357ff5d7c05dbafe91ad7b9a) | 48c6256c69b6e365357ff5d7c05dbafe91ad7b9a | BSD-2-Clause, upstream notices |
| [bimg/upstream](https://github.com/bkaradzic/bimg/tree/8ac8ecf85671fb4923bf8e4ca53c1af38563298a) | 8ac8ecf85671fb4923bf8e4ca53c1af38563298a | BSD-2-Clause, upstream notices |

These Git links store revisions, not copied binaries. The normal VM build
does not initialize or compile the group. Upstream contains generated
shader arrays; the future real provider build must generate the required
shader data from checked-in shader sources into ignored build directories,
rather than rely on bundled generated payloads. Do not copy upstream binary
tools, shaders, libraries or sample executables into this repository.

## Direct vendoring policy (next import)

Replace the three temporary Git links with regular editable source files
under the same directories. Preserve the upstream revision, copyright,
licenses and notices for all included third-party code. Record the original
source inventory, omitted material and local modifications. Import the
needed renderer, dependencies and source build tools, not upstream binary
tools, sample assets or compiled shader arrays. Before dropping Git links,
verify that the imported files form a complete source-only dependency set
for the selected targets; regenerate required shaders in the build tree.
Remove the nested Git checkout/clean-tree requirement for vendored files:
local edits are tracked and reviewed in FlashVM itself. An ordinary clone
or source export must then suffice for the graphics group, with CMake 3.10
orchestration and no network access at configure or build time. Preserve
the C99 interface check and keep the real provider opt-in. The current
Git links and clean-checkout requirement remain until this migration is
complete; the instructions below describe the current implementation.

## Prepare and compile the C interface check

From the repository root, initialize only the selected source group once:

```sh
git submodule update --init external/graphics/bgfx/upstream external/graphics/bx/upstream external/graphics/bimg/upstream
mkdir -p build/bgfx-c-api
(cd build/bgfx-c-api && cmake ../../external/graphics)
cmake --build build/bgfx-c-api --target fvm_graphics_bgfx_c_api_check
```

Preparation requires Git and source access. The compile step is offline,
requires a C99 compiler, CMake 3.10 and a clean pinned checkout, and uses
only those headers. No installed graphics SDK is searched and no shader
compiler or GPU is called. The target is an object-only declaration check;
it is intentionally not linked to any executable. It tests API version 178,
renderer enumeration/selection and vertex-buffer interfaces. No claim of
successful bgfx library linkage or execution follows from this test.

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
- ANGLE is accepted as an optional EGL/GLES provider. Its GN/Ninja upstream
  build and transitive DEPS must be pinned in a source-only preparation
  step and orchestrated by CMake 3.10; no automatic downloads during an
  offline build, no required installed ANGLE. It is not imported yet.
- System libraries for device drivers, window systems, kernel interfaces and
  platform runtime frameworks are a different boundary. Bundle declarations
  and portable sources where practical; load real drivers at runtime.
  Record required platform SDKs and never pretend a compiled target proves
  that GPU features are present.

[Source pin verification](BgfxSources.cmake) ·
[Compile-only C test](tests/bgfx_c99_compile.c) ·
[Shared source dependencies](../README.md)
