# ModelIO — shared model exchange

[Embedded glTF buffer](doc/modelio_gltf_embedded_buffer.md)

[Embedded GLB animation](doc/modelio_gltf_decode_motion.md)

[GLB skin and bind pose](doc/modelio_gltf_decode_skin.md)

[Static GLB scene geometry](doc/modelio_gltf_decode_scene_geometry.md): merged vertex and index arrays with material ranges, parsed once.

[Static instance baking](doc/modelio_gltf_bake_mesh.md) converts a decoded primitive to world coordinates, including inverse-transpose normals and reflected winding.

[Borrowed embedded GLB image bytes](doc/modelio_gltf_view_image.md) — PNG/JPEG declared type and bounded BIN range; no URI resolution or pixel decoding.

Use [modelio_gltf_decode_surface](doc/modelio_gltf_decode_surface.md) to inspect a primitive together with its material. One call returns a mesh and up to five PBR maps with borrowed embedded image ranges. [Build and run the example](examples/gltf_surface/README.md).

[Русский](README.ru.md) · [Architecture and format roadmap](doc/ARCHITECTURE.md) · [Global help](../../docs/GLOBAL_HELP.md)

ModelIO is a portable C library for reading and writing 3D geometry. It does
not create a window, graphics context, shader or GPU buffer. A model may be
decoded once by a host, displayed through FlashVM, DisVM or Clutter3D, edited
on the CPU and exported independently of its renderer. Hosts supply bytes from
their own filesystem, network or virtual-resource services; the codec itself
does not open files or URLs.

The C99 core supports bounded STL ASCII/binary import/export and a pure C
structural STEP Part 21 probe. Optional `modelio_step` wraps the vendored
STEPcode runtime behind a C89-callable ABI: select AP203/AP203e2/AP214/AP242
by FILE_SCHEMA, read trusted memory, resolve entity references, validate and
serialize back to memory. This is precise entity exchange, not a CAD editor,
scene import or tessellator. [Format architecture](doc/ARCHITECTURE.md).

[OBJ polygon read/write](doc/OBJ.md) supports independent indices, relative addressing and face-related material/group metadata. [Bounded triangulation](doc/modelio_obj_triangulate.md) derives indexed triangles from simple planar concave faces. [Bounded MTL read/write and exact material lookup](doc/MTL.md) preserve classic properties, typed map options and opaque map paths. [Bounded PLY ASCII/binary LE/BE read/write](doc/PLY.md) supports polygons, point clouds, normals, RGBA and independent vertex/corner UV, independent face normals/RGBA and explicit colored edges. [GLB 2.0 container read/write](doc/GLB.md) validates framing and UTF-8 JSON syntax, not the asset schema. [Embedded GLB triangle extraction](doc/GLTF.md) uses cgltf, checked BIN ranges and an allocation budget; trusted host only. [Single indexed GLB mesh export](doc/modelio_gltf_encode_mesh.md) writes a self-contained node/scene, POSITION bounds and smallest legal indices. [Static GLB scene metadata](doc/modelio_gltf_decode_scene.md) preserves hierarchy, mesh/camera references and local/world matrices. [Example](examples/gltf_scene/README.md). [GLB cameras](doc/modelio_gltf_decode_camera.md) provide perspective/orthographic parameters and [projection matrices](doc/modelio_gltf_camera_projection.md) without a renderer. Arbitrary PLY properties, remaining historical map options, cross-library resource resolution, complete glTF scene semantics (materials/textures/animation), guest bindings and a viewer remain open.

[Core GLB PBR material metadata](doc/modelio_gltf_decode_material.md) — Core defaults, five texture references, strict preflight and caller-owned output; no image loading or rendering.

[GLB texture and sampler metadata](doc/modelio_gltf_decode_texture.md) — Image and sampler indices, exact filters and U/V wrapping, without resource loading.

## Build and exercise

Standalone C-only ModelIO (STL, OBJ, MTL, PLY, GLB container/primitive and STEP probe) needs CMake 3.10, C99 and the
standard math library, without C++, installed importers or network access.

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio
(cd build/modelio && ctest --output-on-failure)
```

To add native STEP read/write to the standalone library, configure with
`-DMODELIO_STEPCODE_SOURCE=/absolute/path/to/external/stepcode`. It enables
C++11 only for the STEPcode native adapter/runtime. FlashVM enables both ModelIO
and STEPcode by default and links their CMake targets; explicit
`-DFVM_BUILD_STEPCODE=OFF` excludes native STEP and leaves the C probe, OBJ and STL.
`-DFVM_BUILD_MODELIO=OFF` excludes the ModelIO facade entirely. For a smaller
build choose `-DFVM_STEPCODE_SCHEMAS=ap242` or a quoted semicolon list.
`MODELIO_BUILD_TESTS=OFF` omits tests. Build `modelio_step_test` and run CTest
in `bundled/modelio` from the FlashVM build. [STEPcode options and cross build](../../external/stepcode/README.md).

The regression exercises ASCII/binary read/write, independent hand-specified
wire bytes, binary headers beginning with `solid`, float extremes, signed zeros,
empty models, malformed numbers, truncated or extra binary data, nonzero
vendor attributes, nonfinite values, limits and failure-atomic outputs.
Validated on Linux x64 with GCC 14.2 and CMake 3.10.3. Other platforms and
actual visualization remain to be tested. ASan/UBSan passed; LeakSanitizer
could not run under tracing in this environment, so leak detection was not exercised.

## STEP API and ownership

Include [modelio/step.h](include/modelio/step.h). Link `modelio` for the C-only
[modelio_step_probe](doc/modelio_step_probe.md), or `modelio_step` for native
[modelio_step_profile_enabled](doc/modelio_step_profile_enabled.md),
[modelio_step_transcode](doc/modelio_step_transcode.md) and
[modelio_step_free](doc/modelio_step_free.md).
The probe enforces exact section syntax, one pinned schema name, resource
limits and a closed nonduplicate ID graph. The native adapter parses twice
from the same memory without opening/reopening a pathname, uses a bounded
output stream, verifies STEPcode diagnostics and output metadata. The host
retains ownership of input; output is independently allocated. Only trusted
host input is supported: structural bounds are not a complete hard memory or
CPU sandbox or EXPRESS semantic validator. No guest AS binding yet.

## STL API and ownership

Include [modelio/stl.h](include/modelio/stl.h) and link the `modelio` target.
The declarations are C89/C++98 callable; the implementation is C99.

- [modelio_stl_decode](doc/modelio_stl_decode.md): bounded read from memory.
- [modelio_stl_encode](doc/modelio_stl_encode.md): bounded export to memory.
- [modelio_stl_free](doc/modelio_stl_free.md): release allocated results.

A synchronous caller supplies stable input and its actual accessible length.
Set the per-call triangle/output limit according to the host's sandbox
budget. Do not retain large results merely because the parse succeeded. No
global model state, graphics handle or filesystem permission is involved.
The library does not check watertightness, repair meshes, preserve opaque STL
names/headers or support vendor binary color fields; nonzero facet attributes
are rejected rather than silently discarded.

[OBJ C API](doc/OBJ.md) · [OBJ tutorial](examples/obj_roundtrip/README.md).

Native STEP memory exchange preserves the authored FILE_NAME record, including
its timestamp. The adapter uses STEPcode's HEADER and DATA writers but does not
replace the recorded time with the wall clock. Repeated exchange is independent of launch time.
