# FlashVM: SWF 10–24, Stage3D and Flash Player 13 roadmap

[Русский](SWF13_3D_ROADMAP.ru.md) · [Current progress](SWF13_3D_PROGRESS.md)

Approved development direction, based on FlashVM 0.2493, 2026-12-25.
This extends rather than replaces the [SWF 9 plan](SWF9_COMPLETION.md).
A container number does not establish full player compatibility. ActionScript
3.0 is the language, ABC the bytecode format, and AVM2 the execution engine.

| SWF | Flash Player |
| --- | --- |
| 1–8 | 1–8 (AVM1) |
| 9 | 9 (AVM1 and AVM2) |
| 10 | 10.0, 10.1 |
| 11–12 | 10.2, 10.3 |
| 13 | 11.0 |
| 14–17 | 11.1–11.4 |
| 18–22 | 11.5–11.9 |
| 23–24 | 12, 13 |

## Series and acceptance gates

Individual series must contain tests, documentation and reproducible evidence.
Publish tested changes to master without force; keep a backup patch.
Keep portable C90/C++98 at the core, C99/Coco/R for compilers, and existing
AVM1/AVM2, debugger, GC, Limbo/Dis and host extensions. The Russian plan contains
the expanded scope and historical reference links.

| Series | Work | Acceptance evidence |
| --- | --- | --- |
| R01 | Audit SWF 1–9, API coverage, builds, JIT, historical gaps, traces and frame baselines. | Reproducible tests; physical-device checks separate. |
| R02 | SWF container level, versioned player API catalogue, platform capabilities; historical playerglobal comparison. | No accidental newer API exposure; mixed Loader coverage. |
| R03 | SWF 10 tags and resources: DefineFont4, DefineBitsJPEG4, PlaceObject3 changes, StartSound2, sound and metadata. | Actual decoding, playback and transactional negative tests. |
| R04 | Vector specializations and generic types, TypeName/applytype, coercion, fixed length, AMF3; Dictionary weak keys, ByteArray and domainMemory/ABC memory operations. | ABC, independent compiler, interpreter/JIT and GC parity. |
| R05 | Vector3D, Matrix3D, PerspectiveProjection, Utils3D, Orientation3D; matrices, projection, decomposition and inversion. | Numeric references, singular cases, fractional coordinates. |
| R06 | DisplayObject z/scaleZ/rotations, 3D Transform, parent matrices, projection and inverse hit testing. | Unchanged 2D path; nested displays and input tests. |
| R07 | Graphics paths, drawTriangles, GraphicsPath/IGraphicsData, UV/UVT, culling, bitmap/mask integration; version-gated cubic curves. | Index, clipping, winding and pixel tests. |
| R08 | FTE text, bidi, shaping, CFF/DefineFont4; Pixel Bender PBJ and Shader; remaining Player 10 APIs. | FTE/PBJ corpus and explicit host limitations. |
| R09 | Player 10.1 input/gestures, media buffers, H.264 and API semantics. | 10.0/10.1 distinctions and hardware checks. |
| R10 | SWF 11–12, StageVideo, viewport, native mouse and enhanced microphone/AEC when available. | Composition, timing, resize and fallback tests. |
| R11 | SWF 13 ZWS/LZMA, bounded decoding, optional linker export; Player 11.0 API catalogue. | FWS/CWS/ZWS equivalence, malformed input and rollback. |
| R12 | C graphics-device ABI, handles, command submission, synchronization and context loss; reference CPU and mock. | Headless tests, lifetime and bounds. |
| R13 | Stage3D and Context3D lifecycle, configureBackBuffer, clear, present and dispose; events. | Async creation and recreation, one event per request. |
| R14 | Vertex/index buffers, programs and textures; vector/byte/bitmap uploads, cube maps, mipmaps, ATF. | Original triangles, upload snapshots, ownership and bounds. |
| R15 | AGAL 1 binary decoder, validation, IR, CPU evaluator and GLSL generation. | Independent instruction, register, sampler and malformed shader tests. |
| R16 | Draw pipeline, depth, stencil, blend, culling, scissor, render targets, readback. | Deterministic reference images and readback. |
| R17 | Desktop OpenGL, GLES/EGL, then optional SDL3 GPU and Clutter/Cogl integration. | Driver/device tests and explicit fallback. |
| R18 | StageVideo, Stage3D and 2D compositing; resize, visibility, viewport and presentation. | Video/3D/HUD examples with independent layers. |
| R19 | JIT, GC, threads, budgets, GPU queues, context loss, profiling and debug. | Six ABI checks, unload, stress and teardown. |
| R20 | Coco/R compiler, linker and Dis IDE: versioned API definitions, Vector, target SWF and ZWS. | Independent Flex/native examples, traces and debug maps. |
| R21 | SWF 13 / Player 11.0 acceptance. | Full catalogue and declared platform results; no hidden exceptions. |
| R22 | SWF 14–16 / Player 11.1–11.3 API and Stage3D differences. | Reproducible matrix for each version. |
| R23 | SWF 17–20 / Player 11.4–11.7 Worker, WorkerDomain, MessageChannel, shareable ByteArray, flash.concurrent and atomic operations; baselineConstrained and ATF. | Standard Worker semantics distinct from FlashVM extensions; bounded profiles. |
| R24 | SWF 21–24 / Player 11.8–13: baselineExtended, RectangleTexture, GameInput, stopAllChildren, profile matching, buffer usage, per-axis wrapping, Unicode and remaining catalogue. | Profile selection, hardware limits, Unicode pairs and API-version matrix. |
| R25 | Flash Player 13 / SWF 24 cumulative release acceptance. | SWF 1–24, both VMs and execution modes, platforms, packages and documented limitations. |

G1 follows R01 and correction of blocking legacy regressions; G2 follows R10,
G3 follows R21 (SWF 13 / Player 11), and G4 follows R25 (Player 13).
Do not claim parity from API existence, accepted tags or skipped tests.
AIR-only, closed DRM and unavailable browser or host functions are not implicit
targets; document their unsupported requirements.

## Shared execution and 3D architecture

The existing [shared instruction handlers](../src/avm2/handlers.cpp) and
[interpreter and native JIT dispatch](../src/avm2/native.cpp) are the model for
new complex native operations: implement once behind a C ABI, preserve result
and error propagation, rooted arguments and callback/debugger boundaries.
Both engines must execute the same implementation. Verify native entries and
zero unexpected fallbacks when JIT is available, not only identical trace text.
Keep the six Linux ABIs (x86, x86-64, ARMv7, ARM64, RV32, RV64).
The CPU JIT compiles ABC; AGAL shader translation is a separate pipeline.

* Ordinary display objects are flat planes in the 3D display list, with
  compositing order, masks, blending and hit testing left intact. Preserve
  fractional coordinates and clip before perspective division. Inverse
  projection uses a ray/plane intersection. Existing AGG/Cairo remains useful.
* Graphics.drawTriangles consumes 2D vertices and optional UV/UVT. It differs
  from Context3D.drawTriangles, which uses a programmable pipeline.
* Stage3D exposes a low-level GPU API, not a camera/mesh/lighting framework.
  StageVideo surfaces, Stage3D viewports and normal display objects composite
  from bottom to top; validate reference ordering and presentation semantics.
* Introduce an independent graphics C ABI with generation-checked handles,
  limits, command submission, resource ownership, fences, presentation and
  loss recovery. Avoid exposing platform GPU pointers as VM values.
* Start with a deterministic CPU backend (headless/fbdev and reference);
  desktop OpenGL and Android GLES/EGL follow. SDL3 GPU, Clutter/Cogl and GTK/Qt
  use the same ABI instead of separate incompatible renderers. SDL 2D
  geometry support alone is not Stage3D. A framebuffer is not a GPU API.
* AGAL binary validation and IR enforce profile limits, stage restrictions,
  register types, swizzle/mask, indirect indexing and sampler settings.
  Generate backend programs and evaluate them on CPU; centralize coordinate,
  depth, texture orientation and color conversions. Pixel Bender PBJ has a
  separate frontend and cannot be passed to AGAL.

Only the owning render thread accesses graphics handles. Snapshot or root
queued inputs; hold resources until fences complete; retire lost context
generations. No user callbacks under GPU locks. Dispatch asynchronous events
on the VM scheduler, cancel on unload/shutdown, and budget GPU resources
separately. Keep existing Async/Channel/Mutex/Ref/Table/UniBus/StyxRPC/DisVM
extensions without substituting them for Adobe Workers.

## Compiler and validation

Use versioned historical API signatures and traits rather than assuming modern
AIR APIs were in Player 13. Extend real ABC lowering and the linker, preserving
the established FIR/AVM1 path. Independent Flex/native fixtures must compare
trace, events, rendered frames and debug source mapping. Use original minimal
examples; external compatible Starling/Away3D fixtures need provenance.

For every feature record API/version, source, expected behavior, test, engine,
backend and pass/fail/skip/absent. Check compressed-file bounds, malformed
bytecode, GC and concurrency, resource loss, resize and unload. Compare original
triangle, textured quad, cube, depth/stencil, mipmap, render-to-texture,
readback, video and HUD fixtures. Record numeric render tolerances and driver.
Track CPU/GPU timings, allocations, GPU bytes, GC pause and compilation latency,
without claiming speed before measurements.

Native and QEMU CPU tests on the six ABIs do not certify physical Android,
Windows or Linux GPU/input/audio/IME/camera functionality. Record those
hardware checks separately. See the [Russian plan](SWF13_3D_ROADMAP.ru.md)
for historical specifications and detailed workflow.
