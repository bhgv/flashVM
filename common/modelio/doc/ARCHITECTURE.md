# ModelIO architecture and evolutionary format plan

[Русский](ARCHITECTURE.ru.md) · [ModelIO](../README.md) · [Graphics providers](../../../flashVM/doc/GRAPHICS_BACKEND_CHOICES.md) · [R01–R55](../../../flashVM/doc/SWF13_3D_ROADMAP.md)

## Why an independent model layer

Import/export is a data operation, not a graphics API. It should work
headless, without requiring the same GPU, window or driver on the machine
that reads, edits or exports an asset. Store CPU-side data, then upload a
derived representation to whichever validated graphics provider is active.
Recreating a graphics context should not require reopening the model.
Keep external resource resolution, ownership, budgets and I/O in the host.
Do not expose GPU handles or native C++ objects to ActionScript or Limbo.

There are three different data layers. The first is a polygon/point mesh:
positions, indices, normals, texture coordinates, per-vertex attributes and
material references. The second is a scene: hierarchy/instances, transforms,
materials/textures, cameras, lights, morph targets, skeletons and animation.
The third is exact CAD geometry: units, analytic/NURBS curves and surfaces,
boundary topology (B-rep), solids and assembly instances. A CAD display mesh
is a derived, toleranced tessellation, not the only copy of the solid.
Neither STL nor glTF contains a complete native editor's design history.
Do not use the triangle-only STL boundary as the final model/scene/CAD ABI.

## Planned format admission

| Format | Read | Write | Intended coverage |
| --- | --- | --- | --- |
| STL ASCII/binary | Implemented | Implemented | One triangle mesh; preserve input positions, winding and normals, but not a scene. |
| OBJ/MTL | OBJ and bounded MTL subset implemented | OBJ and bounded MTL subset implemented | [Indexed polygons](OBJ.md), relative indices, preserved group/material directives and [planar triangulation](modelio_obj_triangulate.md); [MTL read, lookup and export](MTL.md). Typed common map options implemented. Historical extensions and resource resolution remain open. |
| glTF 2.0/GLB | [Container](GLB.md), [one embedded triangle primitive](GLTF.md), [static hierarchy](modelio_gltf_decode_scene.md), [GLB cameras](modelio_gltf_decode_camera.md), [Core GLB PBR material metadata](modelio_gltf_decode_material.md), [GLB texture and sampler metadata](modelio_gltf_decode_texture.md), [primitive with PBR maps](modelio_gltf_decode_surface.md) | [Container](GLB.md), [single indexed mesh](modelio_gltf_encode_mesh.md) | Hierarchy, instance references and matrices implemented; scene mesh assembly, texture loading, PBR shading, skins and animation remain open; extensions explicitly supported or rejected. [Static instance baking](modelio_gltf_bake_mesh.md) transforms world coordinates and reflected winding, without scene merge. [Borrowed embedded GLB image bytes](modelio_gltf_view_image.md) — PNG/JPEG declared type and bounded BIN range; no URI resolution or pixel decoding. |
| PLY | Bounded subset | Bounded subset | [ASCII and binary LE/BE](PLY.md), polygons/points, XYZ, normals, RGBA, vertex/corner UV, face normals/RGBA, explicit colored edges; arbitrary attributes and mesh conversion remain open. |
| STEP/STP | Trusted-memory exchange | Trusted-memory exchange | Four pinned schemas; C probe, bounded output and native reference resolution. Units, assemblies, tessellation and guest isolation remain open. |
| 3MF | Later | Later | Print-oriented mesh and build/material metadata, with bounded package expansion. |
| COLLADA/DAE | Later | Later | Scene/animation interchange; XML budgets and relative resources. |
| FBX | Evaluate | Evaluate | Broad animated-model interchange if a suitable self-contained licensed codec exists. |

The pinned bgfx [geometryc source](https://github.com/bkaradzic/bgfx/blob/991098b5e9bd56d09c09c8d97ed144b098557d86/tools/geometryc/geometryc.cpp)
reads OBJ, glTF and GLB; it also optimizes geometry and writes bgfx-specific
records, not general model files in all these formats. Reuse its relevant OBJ
ideas/code with provenance, not its CLI and output format as the universal
model layer. For glTF, use the bundled upstream
[cgltf reader and writer](https://github.com/bkaradzic/bgfx/tree/991098b5e9bd56d09c09c8d97ed144b098557d86/3rdparty/cgltf)
(C, MIT), plus [meshoptimizer](https://github.com/bkaradzic/bgfx/tree/991098b5e9bd56d09c09c8d97ed144b098557d86/3rdparty/meshoptimizer)
where compression/optimization is needed. The [pinned cgltf reader](../vendor/cgltf/README.md) is now vendored unchanged and used by the bounded primitive reader. The writer and meshoptimizer remain deferred. Sources of the originally planned two dependencies occupy about 0.91 MB combined. Isolate optional C++ acceleration behind a C ABI;
preserve a C-only build independent of bgfx and meshoptimizer. Build with
CMake 3.10 from directly vendored source and licenses, not submodules,
downloads, precompiled tools or mandatory installed model libraries.

See the [glTF specification](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html).
File URI resolution must use host callbacks with resource limits and relative
paths restricted by the guest's capabilities. External assets, compressed
extensions and unknown required extensions cannot be silently ignored.

## STEP is a distinct CAD problem

A STEP reader must handle entity references, units and topology as well as
numerical geometry. [STEPcode](../../../external/stepcode/README.md) is
included and enabled by default with four EXPRESS profiles. ModelIO provides
[a C structural probe](modelio_step_probe.md) and [trusted-memory read/write](modelio_step_transcode.md)
with explicit bounds and no input file reopening. The schema generator emits
C99 descriptor images and small C++ runtime bindings. This is not a CAD
modeler, complete EXPRESS conformance, a secure guest API or a scene importer.

**Optional CAD kernel: OCCT (Open CASCADE Technology)** is now included
as a selected source subset in [external/occt](../../../external/occt/README.md).
The [native stack module](../../../flashVM/doc/CAD_MODULE.md) performs exact
BRep geometry, solid modeling, Boolean, fillet/chamfer and tessellation.
No upstream GUI, samples, tools or binary builds are included. STEPcode
performs exchange but does not replace the geometry kernel; converting its
STEP entities into precise OCCT shapes remains a separate task.

A hand-written Part 21 syntax parser alone would not implement a geometric
modeler or certified STEP export. Select an explicit interchange profile
before promising broader coverage; add independent tests for units,
assemblies and precise solids. Keep the original precise solid in an opaque CAD handle, generate a
display mesh to a user-defined tolerance, and export the precise geometry.
If only a triangle mesh was imported, refuse to claim exact reconstructed
CAD surfaces or design-feature history. A faceted STEP export, if supported
later, must be described as such.

## ActionScript model viewer and future editor

Build a small **ActionScript 3 application executed by FlashVM**, not the
upstream C++ geometryv viewer and not a separate native UI. It is an original
example in the ActionScript examples tree, with native compiler/run steps.
Use the same model ABI from optional VM extensions (not invented historical
Flash Player APIs) and feed Stage3D through existing device abstractions.
The initial viewer should load a guest-authorized model, display its
bounds and triangle count, fit the camera, orbit/pan/zoom/reset, toggle
mesh/wireframe, and report errors; add materials, hierarchy, animation and
export as the shared implementation gains them. Use pointer and touch
controls and an explicit fallback when Stage3D is unavailable. Test actual
SWF interpreter/JIT paths with generated original fixtures; no checked-in
SWF/GLB/binary STL or demo model bundles. A source text fixture is allowed.

The [IDE viewer](../../../ide/tutorials/viewer-3d.md) can display text OBJ triangles from an editor
tab and two built-in examples. SWF 9 supports fitting, yaw, pitch, zoom, reset and wireframe.
A [separate SWF 13 check](../../../ide/tutorials/flash-3d-api-host.md) draws both meshes with depth.
The native ModelIO ABI bridge, source bounds display, panning, hierarchy and scene editing
remain open.

For a later editor, store editable model/scene and CAD objects independently
of draw buffers, with stable IDs, selection, units, reversible operations
(undo/redo), resource limits and geometry validation. Keep import/export
separate from the editor project format so lossy formats cannot silently
become the authoritative editable project. Do not choose that project format
or CAD dependency without evaluating the required modeling operations.
