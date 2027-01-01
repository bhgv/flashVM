# glTF 2.0 embedded triangle extraction

[Embedded GLB animation](modelio_gltf_decode_motion.md)

[Русский](GLTF.ru.md) · [Architecture](ARCHITECTURE.md) · [GLB container](GLB.md) · [Tutorial](../examples/gltf_primitive/README.md)

ModelIO has a graphics-independent host reader for one selected mesh-local triangle primitive in a complete GLB 2.0 asset. This is a geometry layer, not a scene loader. It uses the [pinned cgltf reader](../vendor/cgltf/README.md) to resolve metadata indexes, while ModelIO validates the GLB and reads bounded little-endian BIN ranges itself. See the [glTF 2.0 specification](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html).

- [modelio_gltf_decode_primitive](modelio_gltf_decode_primitive.md): synchronous extraction with caller-selected memory budget.
- [modelio_gltf_encode_mesh](modelio_gltf_encode_mesh.md): write a local indexed mesh as self-contained GLB.
- [modelio_gltf_free](modelio_gltf_free.md): release the result.

The selected primitive must have mode TRIANGLES (default 4). It must have a finite float32 VEC3 POSITION accessor; optional NORMAL (float32 VEC3) and TEXCOORD_0 (float32 VEC2) share that vertex count. All selected accessors use the first embedded BIN buffer with no URI. Explicit vertex strides are multiples of four, 4–252 bytes and at least the element width; offsets, complete ranges and index values are checked. Optional unsigned byte/short/int scalar indices are packed without stride. Nonindexed primitives get sequential indices; the index count is nonzero and divisible by three. Reserved maximum index values are rejected even if a vertex count could represent them. Output arrays own their contents, with zero-filled missing normal/UV and explicit presence flags. An optional material index is retained, not its material properties. Coordinate transforms, normal renormalization and UV flips are not applied.

The host passes stable memory. No resource URI, file or URL is opened. Unknown nonempty extension declarations/objects, sparse accessors and morph targets are declined conservatively throughout metadata; unsupported selected attributes or compressed data are not silently dropped. The reader does not certify complete glTF schema semantics (including duplicate JSON members, all unrelated fields, declared bounds, topology, node/scene transforms, skinning, PBR, image payloads or animations), and it is **only for trusted host inputs**, not an arbitrary untrusted guest loader. The geometry-integer preflight conservatively accepts raw nonnegative decimal integers up to INT_MAX−1 in the recognized fields (skips extras); JSON syntax and nesting depth are checked first. The parser's signed token arithmetic bounds JSON size to (INT_MAX−1)/2 bytes and the token allocation must fit size_t. The budget counts peak live temporary parser and owned output bytes, including bridge allocation headers but not malloc overhead or borrowed input. No fixed model vertex cap is added. IEEE binary32 host floats are required.

The C99 bridge compiles the vendored reader with prefixed symbols and no bgfx, C++ or meshoptimizer dependency. It uses one call-local tracking arena and a C-only allocation-failure escape because upstream teardown may dereference a partial array. This path does not cross a C++ frame. Full glTF JSON/external-buffer support and writing arbitrary scenes, meshoptimizer, scene/material/texture/animation evaluation, guest isolation, CAD and the AS viewer remain separate work.

[Native regression](../tests/gltf_test.c) · [Limits](../../../docs/LIMITS.md).

## Primitive with material and embedded maps

[Surface extraction](modelio_gltf_decode_surface.md) connects a selected mesh primitive to its material and maps in one GLB parse. The host chooses the mesh from the [static scene](modelio_gltf_decode_scene.md) and applies the node matrix. The mesh owns its vertex and index arrays. Each bound map carries sampler metadata and an image range borrowed from the original GLB. [Tutorial](../examples/gltf_surface/README.md).

## Static scene metadata (0.2753)

[Scene extraction](modelio_gltf_decode_scene.md) selects an explicit/default scene and returns reachable nodes in breadth-first order, original mesh/camera references, parent output indices and local/world affine matrices. Budget covers parser, two size_t arrays over all document nodes and exact reachable output. JSON-only GLB, TRS and explicit matrices, negative/zero scale admitted. Not full scene assembly or material/animation evaluation; no guest admission. [Example](../examples/gltf_scene/README.md) · [Regression](../tests/gltf_scene_test.c) · [Release](modelio_gltf_scene_free.md).

## Export

The [single-mesh writer](modelio_gltf_encode_mesh.md) creates one scene, identity node, packed accessors, POSITION min/max and smallest legal index width. It writes BIN directly into the final allocation; rejects material references. Caller supplies unit normals if present. BIN cap INT_MAX−1 bytes matches the reader, max_bytes bounds the full GLB length. This is not an arbitrary scene writer or cgltf_write. [Export tutorial](../examples/gltf_mesh_export/README.md) · [Separate cgltf validation path](../tests/gltf_validate_test.c).

## GLB cameras

[GLB cameras](modelio_gltf_decode_camera.md) copy a selected camera and [projection matrices](modelio_gltf_camera_projection.md) support finite/infinite perspective and orthographic projection without a GPU. Camera world-transform inversion and backend depth adaptation remain viewer tasks.

## Core GLB PBR material metadata

[Core GLB PBR material metadata](modelio_gltf_decode_material.md) — Core defaults, five texture references, strict preflight and caller-owned output; no image loading or rendering. [Example / Пример](../examples/gltf_material/README.md).

## GLB texture and sampler metadata

[GLB texture and sampler metadata](modelio_gltf_decode_texture.md) — Image and sampler indices, exact filters and U/V wrapping, without resource loading. [Example / Пример](../examples/gltf_texture/README.md).

## Borrowed embedded GLB image bytes

[Borrowed embedded GLB image bytes](modelio_gltf_view_image.md) — PNG/JPEG declared type and bounded BIN range; no URI resolution or pixel decoding.
