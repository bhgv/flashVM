# SWF 10–43 progress

**0.2988 · R17 / ModelIO (deferred).** [Merged GLB scene geometry](../../common/modelio/doc/modelio_gltf_decode_scene_geometry.md): one parse, contiguous arrays preserving instance/material ranges and peak budget. SWF viewer bridge remains open.

**0.2986 · R17 / ModelIO.** [Bounded GLES rasterization](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): clear and draw only within readback bounds, empty frames allocate and draw nothing; pixel parity and cache preservation tested on GLES.

**0.2981 · R17 / ModelIO.** [Shared-point preflight](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): indexed meshes project referenced points once per frame, retaining a map only with at least 25% fewer projections; exact bounds and work limits stay unchanged. [Parity test](../tests/graphics_gles_model_preview.cpp).

**0.2977 · R17 / ModelIO.** [Reusable RGBA scratch](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): one exact-sized owner buffer exchanged with BitmapData after a successful charged draw; no repeated same-size allocation. [Clone while locked](../tests/bitmap_clone_lock.cpp) preserves independent model/pixels and frozen-picture ownership.

**0.2976 · ModelIO / R17 (deferred).** [Static GLB instance baking](../../common/modelio/doc/modelio_gltf_bake_mesh.md): affine world-space positions, inverse-transpose normals, reflected winding, independent UV/material-preserving copies. Scene merge and guest viewer bridge remain open.

**0.2975 · R55.** [FRENewObject](FRENEWOBJECT.md): bounded Object and sparse/packed Array, retained roots and no guest constructor.

**0.2974 · R17 / ModelIO.** [Model revisions](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): retained VBO without a duplicate CPU shadow, linked uniform locations, clone and redraw checks.

**0.2973 · R17 / ModelIO.** [Bounded GPU readback](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): conservative visible rectangle only, no depth transfer or additional rectangle buffer; empty region skips transfer.

**0.2971 · R17 / ModelIO.** [Accelerated wireframe](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): retained EBO, single GL_LINES, no face sort or depth testing. CPU Graphics remains a fallback; physical-adapter acceptance remains open.

**0.2969 · R17 / ModelIO.** [Retained solid viewer GPU path](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): fixed vertex projection and lighting, persistent VBO and framebuffer, one RGBA readback; actual viewer camera avoids AS per-face work. CPU fallback and physical-adapter acceptance remain distinct.

**0.2965 · R26.** [Finite RGBA16F through GLES](GRAPHICS_AGAL2.md#gles-half-mrt-02965): direct replace constants, sparse mixed MRT, exact half packing and transactional D24/S8; general half shaders and MSAA remain CPU.

**0.2963 · R17/R26.** [Indexed MRT masks and blending on GLES](GRAPHICS_AGAL2.md#gles-indexed-mrt-02963): GLES 3.2 or complete OES/EXT family, sparse locations, portable D24/S8 and CPU fallback. Software Mesa verified.

**0.2962 · R26.** [Diagnostic Standard GLES for SWF25](GRAPHICS_AGAL2.md#standard-gles-02962): guest sparse RGBA8 MRT, retained CPU/GLES switching, queue/loss handling, mixed half CPU fallback. No hardware Standard match.

**0.2961 · R17/R26.** [Native RGBA8 MRT on GLES3](GRAPHICS_AGAL2.md#gles-mrt-02961): exact four/sparse outputs, atomic readback and CPU fallback; verified on Mesa software GL. Guest Standard/Extended driver admission and physical GPU remain open.

**0.2926 · ModelIO / SMD.** [Sparse pose keys](../../ide/tutorials/viewer-3d-time.md#sparse-keys) inherit missing local transforms, accept unordered unique bone rows, and require a complete reference at time 0. Full and sparse clips agree at exact and half-frame times. The independent woman.smd now stores changed rows only.

**0.2922 · ModelIO / SMD.** [Fractional pose time](../../ide/tutorials/viewer-3d-time.md) with shortest-arc quaternion rotation and linear translation. Actual Ctrl+Shift wheel, unequal intervals, exact keys and constant bone length checked.

**0.2921 · R17 / ModelIO.** [Solid viewport with D24 on CPU or GLES3](AVM2_BITMAPDATA_DRAW_MESH_3D.md). [Concave OBJ and ASCII STL](../../ide/tutorials/viewer-3d.md), [complete SMD poses and weighted bind transforms](../../ide/tutorials/viewer-3d-rig.md). CPU and software Mesa verified. Physical adapters, native ModelIO/GLB/STEP integration, arbitrary materials, automatic interpolated playback remain open.

**0.2925 · R55.** [FRE collections](FRE_ADAPTER.md#collections): Array/Vector length and indexed access, distinct roots for extracted objects; tests for sparse indices, typing, fixed size, GC and budgets.

**0.2921 · R55.** [Edit an AVM2 ByteArray in a local FRE callback](FRE_ADAPTER.md#byte-array). Fixed-size copy and explicit release. Shared Worker storage, arbitrary objects and foreign SDK binaries remain outside this adapter.

**0.2919** · [Limb IK](../../ide/tutorials/viewer-3d.md). Analytic two-link hand and foot IK, preserved lengths, reachable target clamp and one skin update. Inverse projection, independent limbs and reset verified in both FlashVM engines.

**0.2918** · [Runtime renderer selection](STAGE3D_RUNTIME_RENDERERS.md). Explicit hardware GLES, CPU and AUTO start policies; probe before loading SWF and live switch with retained buffers. The IDE file viewer imports separate OBJ/SMD assets with mouse camera and FK posing. Physical-adapter and installed SDL acceptance remain open.

**0.2916** · [S8 stencil and driver verification](STAGE3D_GLES.md). GLES supports per-face updates with masks and portable S8 transfers. CPU fallback preserves depth-first comparisons. Device classification recognizes Mesa's software device flag. AGAL overflow risk and zero cube directions are checked even on shader cache hits.

**0.2915** · [R17 · Automatic GPU selection and Stage3D checks](STAGE3D_GLES.md). Baseline and baselineConstrained can use GLES 3 with CPU fallback. The probe and two-scene comparison passed on software Mesa. No physical adapter was available. Physical Linux, Android and Windows runs and measurements of frame time and resources are outstanding.

Continuation / plan: [AIR and SWF 44–51: R49–R55, C ABI, DisVM and ANE/FRE](AIR_COMPATIBILITY_ROADMAP.md).

[Русский](SWF13_3D_PROGRESS.ru.md) · [Roadmap R01–R55](SWF13_3D_ROADMAP.md)

## 0.2892 — ModelIO / CAD · Borrowed embedded GLB image bytes

[Borrowed embedded GLB image bytes](../../common/modelio/doc/modelio_gltf_view_image.md).

## 0.2889 — R55 · Private Functions from local and DisVM modules

[Private Functions from local and DisVM modules](AIR_RUNTIME.md#native-private).

## 0.2885 — R55 · Native lease callbacks for String.replace

[Native lease callbacks for String.replace](AIR_RUNTIME.md#native-module-replace).

## 0.2884 — ModelIO / CAD · GLB texture and sampler metadata

[GLB texture and sampler metadata](../../common/modelio/doc/modelio_gltf_decode_texture.md) — Image and sampler indices, exact filters and U/V wrapping, without resource loading.

## 0.2883 — R55 · AS3 timers with native lease Functions

[AS3 timers with native lease Functions](AIR_RUNTIME.md#native-module-timers).

## 0.2882 — R55 · AVM2 event delivery to native lease Functions

[AVM2 event delivery to native lease Functions](AIR_RUNTIME.md#native-module-events).

## 0.2880 — R55 · Native lease callbacks for Array and Vector

[Native lease callbacks for Array and Vector](AIR_RUNTIME.md#native-module-collections).

## 0.2878 — ModelIO / CAD · Core GLB PBR material metadata

[Core GLB PBR material metadata](../../common/modelio/doc/modelio_gltf_decode_material.md) — Core defaults, five texture references, strict preflight and caller-owned output; no image loading or rendering.

## 0.2877 — R55 · Calling explicitly passed native module functions from AVM2

[Calling explicitly passed native module functions from AVM2](AIR_RUNTIME.md#native-module-avm2).

## 0.2875 — ModelIO / CAD · GLB cameras and projection matrices

[GLB cameras and projection matrices](../../common/modelio/doc/modelio_gltf_decode_camera.md) — C99 camera extraction, finite/infinite perspective, orthographic projection and checked matrices independent of renderer; example and source-only regression.

## 0.2874 — R55 · Native module owner teardown

[Native module owner teardown](AIR_RUNTIME.md#native-module-owner-teardown) — Detach host-owned handles after context cleanup; other contexts sharing the library remain operational and the host closes detached handles explicitly.

## 0.2872 — R55 · Local native C module loader

[Local native C module loader](AIR_RUNTIME.md#native-module-loader) — Trusted module loading with C ABI v3, export introspection and group revocation before unload.

## 0.2870 — R53 · AIR 51 String, Array and Vector queries

[AIR 51 String, Array and Vector queries](AIR_RUNTIME.md#air51-sequences) — Six methods share UTF-16, loose equality, work limits and caller gating.

## 0.2868 — R54 · AIR PermissionEvent

[AIR PermissionEvent](AIR_RUNTIME.md#permission-event) — Typed synthetic events reuse the existing payload and dispatch implementation; no OS grant is implied.

## 0.2866 — R55 · Negotiated local native table v3

[Negotiated local native table v3](AIR_RUNTIME.md#native-table-v3) — The v3 table retains v1/v2 and exposes the existing transactional batch operation for no-link modules.

## 0.2865 — R54 · AIR permission constants and trait visibility

[Permission constants and trait visibility](AIR_RUNTIME.md#permission-traits) — The four AIR-only constants share the caller gate with camera and microphone permission reflection.

## 0.2862 — R55 · Module lifetime across worker contexts

[Module lifetime across worker contexts](AIR_RUNTIME.md#native-workers) — The host joins two independent callers and a cancelled worker before unloading each generation. UniBus queue tests now build with CMake 3.10.3.

## 0.2860 — ModelIO · Portable STEPcode complex names

[Portable STEPcode complex names](../../external/stepcode/README.md#portable-names) — The build adapter emits short array initializers for the four STEP profiles. All eight structural/full tables match the raw generator byte for byte on Linux.

## 0.2859 — R52 · AS3 nullish coalescing and conditional member reads

[AS3 nullish coalescing and conditional member reads](AIR_RUNTIME.md#nullish) — The project compiler emits lazy branches for ?? and public ?. reads and calls, preserving false, zero and empty strings.

## 0.2858 — R55 · Revoking a group before module unload

[Revoking a group before module unload](AIR_RUNTIME.md#native-group) — The host can revoke several local registrations together. A Linux fixture exercises saved AVM1 functions across real shared-library unloads.

## 0.2857 — R54 · AIR capture permissions

[AIR capture permissions](AIR_RUNTIME.md#capture-access) — Camera and Microphone report effective access independently, using the same caller and URL checks as acquisition.

## 0.2856 — R55 · Revoking a native callback

[Revoking a native callback](AIR_RUNTIME.md#native-leases) — V2 retains the v1 table and can revoke a single registration, including saved function objects.

## 0.2855 — R53 · AIR 51 ByteArray Base64 and hex

[AIR 51 ByteArray Base64 and hex](AIR_RUNTIME.md#binary-text) — Six methods reuse the C codec with cursor, shared storage, work limits and caller checks.

## 0.2854 — R49 · Explicit AIR roots for SWF44, SWF50 and SWF51

[Explicit AIR roots for SWF44, SWF50 and SWF51](AIR_RUNTIME.md#roots) — R49–R51. Separate bounded inspection and opt-in playback of the existing AVM2 subset in FWS, CWS and ZWS.

## 0.2853 — R44 · SWF39–43 in the AS3 toolchain and VM

[SWF39–43 in the AS3 toolchain and VM](SWF43_SUBSET.md#targets) — R40–R48 partial checkpoint. Exact FP28–32 ceilings, mixed movies, file selection, media and rollback across the final Player profiles.

## 0.2852 — R39 · SWF38 and approved audio output changes

[SWF38 and approved audio output changes](SWF38_SUBSET.md#targets) — FP27 classes, context-owned device lists, input-scoped approval, change reasons and hotplug.

## 0.2851 — R38 · SWF37 and portable vector print pages

[SWF37 and portable vector print pages](SWF37_SUBSET.md#targets) — FP26 admission across the compiler, linker and runtime. A host can retain vector pages independently of the VM.

## 0.2850 — R37 · SWF36 and capture by movie URL

[SWF36 and capture by movie URL](SWF36_SUBSET.md#targets) — Independent camera and microphone grants bound to the exact HTTP or HTTPS source of the calling AVM2 movie.

## 0.2848 — R36 · SWF35 and spherical video metadata

[SWF35 and spherical video metadata](SWF35_SUBSET.md#targets) — FP24 NetStream client callbacks receive copied Spatial Media v1 strings. FP20+ exposes per-source MP4 header matrices through a bounded host adapter.

## 0.2847 — R35 · SWF34, FP23 and local AVM2 policy

[SWF34, FP23 and local AVM2 policy](SWF34_SUBSET.md#targets) — Local network defaults, explicit file and trusted modes, checks before Loader, socket and host dispatch, and isolation of Worker byte images.

## 0.2846 — R34 · SWF32–33, GPU memory and Loader recovery

[SWF32–33, GPU memory and Loader recovery](SWF33_SUBSET.md#targets) — FP21 property visibility, CPU budget breakdown, FP20–30 static SDK deltas and malformed shared Loader replacements.

## 0.2844 — R32 · SWF31, FP20 and StageVideo orientation

[SWF31, FP20 and StageVideo orientation](SWF31_SUBSET.md#targets) — SWF9–31 exact targets, 26,450 plan checks, clockwise rotation of shared video frames with a per-plane override and unchanged media clock.

## 0.2843 — R31 · SWF30 and FP19 collection edits

[SWF30 and FP19 collection edits](SWF30_SUBSET.md#targets) — Array and Vector insertAt/removeAt, sparse storage, coercion and fixed-length errors.

## 0.2841 — R30 · Stage3D pixel density and browser zoom

[Stage3D pixel density and browser zoom](SWF29_SUBSET.md#scale) — Logical placement, caller-gated physical resolution and atomic multi-plane resize.

## 0.2840 — R30 · SWF29 and raw ATF v3

[SWF29 and raw ATF v3](SWF29_SUBSET.md#targets) — FP18 caller gating, synchronous and queued ETC2/EAC uploads, exact compiler and linker targets.

## 0.2838 — R29 · SWF28, FP17 and historical SDK comparison

[SWF28, FP17 and historical SDK comparison](SWF28_SUBSET.md#targets) — SWF9–28 exact targets, 17,600 independent plan checks, FP13–20 public member deltas and explicit refusal of unsupported Standard Extended devices.

## 0.2837 — R28 · Standard Constrained on the CPU

[Standard Constrained on the CPU](SWF27_SUBSET.md#limited) — FP16 profile negotiation, eight samplers and varyings, single output, no fragment depth. Both Standard profiles now admit 4096-wide RGBA8 textures.

## 0.2835 — R28 · SWF27 toolchain and FP16 ceiling

[SWF27 toolchain and FP16 ceiling](SWF27_SUBSET.md#targets) — Both engines ran 180 compiler movies and 15,162 independent plan checks across SWF9–27.

## 0.2834 — R27 · Stage zoom and device coordinates

[Stage zoom and device coordinates](SWF26_SUBSET.md#zoom) — Shared host transform for SDL output and input, tested against fractional viewport scales and MovieClip hitTest.

## 0.2833 — R27 · FP15 texture clear and D24S8 reuse

[FP15 texture clear and D24S8 reuse](SWF26_SUBSET.md#preserve) — Guest draws and capture may skip the first clear. Compatible texture switches reuse depth and stencil across RGBA8/16F at 1/2/4/8 samples.

## 0.2832 — R27 · SWF26 targets and FP15 caller profiles

[SWF26 targets and FP15 caller profiles](SWF26_SUBSET.md#targets) — Exact SWF9–26 FWS/CWS and SWF13–26 ZWS. Both engines ran 168 compiler movies and 12,960 independent plan checks.

## 0.2831 — R26 · SWF25 Standard multiple render targets

[SWF25 Standard multiple render targets](GRAPHICS_AGAL2.md#guest-mrt-02831) — The fifth setRenderToTexture argument selects oc0–oc3. Shared depth, sparse outputs, mixed formats and retained MSAA are tested through guest ABC.

## 0.2829 — R26 · Guest RGBA16F textures and SWF25 draw

[Guest RGBA16F textures and SWF25 draw](GRAPHICS_AGAL2.md#guest-half-02829) — Stage3D uploads little-endian RGBA32F and BitmapData into finite 2D and cube half storage. ABC draws through fs15 and v9 into 4× MSAA targets.

## 0.2828 — R26 · SWF25 Standard CPU opt-in and guest AGAL2

[SWF25 Standard CPU opt-in and guest AGAL2](GRAPHICS_AGAL2.md#guest-standard-02828) — Independent host budget, FP14 caller checks and full guest shader banks. Hardware matching remains unavailable on CPU.

## 0.2827 — R26 · Multisampled MRT and per-output blending

[Multisampled MRT and per-output blending](GRAPHICS_AGAL2.md#mrt-msaa-02827) — Retain individual CPU samples and configure each color mask and blend independently.

## 0.2826 — R26 · Scoped and multisampled RGBA16F targets

[Scoped and multisampled RGBA16F targets](GRAPHICS_AGAL2.md#half-scope-02826) — One-shot mip rendering and scoped 1/2/4/8-sample CPU targets with independent D24S8, half resolve and byte snapshots.

## 0.2825 — R26 · RGBA16F blending

[RGBA16F blending](GRAPHICS_AGAL2.md#half-blend-02825) — All 100 factor pairs and straight-alpha source-over on mixed CPU targets.

## 0.2823 — R26 · Mixed RGBA16F native MRT

[Mixed RGBA16F native MRT](GRAPHICS_AGAL2.md#rgba16f-mrt-02823) — Finite binary16 render targets, exact per-format stride, shared D24S8 and deterministic rounding; guest and GPU admission remain open.

## 0.2822 — R26 · Native RGBA16F storage and sampling

[Native RGBA16F storage and sampling](GRAPHICS_AGAL2.md#rgba16f-storage-02822) — Finite binary16 mip/cube levels, exact physical budget, AGAL2 unclamped sampling and independent Mesa; float target and guest admission remain open.

## 0.2821 — R26 · Converged flow mip sampling

[Converged flow mip sampling](GRAPHICS_AGAL2.md#converged-flow-mip-02821) — AGAL2 mip before/after divergent control flow with independently advancing quad PCs and effective-state guards; inside-branch mip remains open.

## 0.2818 — R26 · Same-sample derivative quads with MSAA

[Same-sample derivative quads with MSAA](GRAPHICS_AGAL2.md#derivative-msaa-02818) — Native single-color backbuffer and texture scopes at 2/4/8 samples, per-sample od/KIL, exact resolve and rollback; MRT MSAA and GPU conformance remain open.

## 0.2817 — R26 · Atomic CPU multi-target raster

[Atomic CPU multi-target raster](GRAPHICS_AGAL2.md#mrt-draw-02817) — Up to four RGBA8 levels with one fragment evaluation, shared late D24/S8, per-destination blending, exact feedback/output-mask guards and atomic rollback.

## 0.2816 — R26 · Complete MRT fragment results

[Complete MRT fragment results](GRAPHICS_AGAL2.md#mrt-results-02816) — AGAL2 oc0–3, complete explicit/bound results, native quad scratch, independent GLSL/ESSL framebuffer tests; multi-target submission remains open.

## 0.2815 — R26 · Programmable AGAL2 fragment depth

[Programmable AGAL2 fragment depth](GRAPHICS_AGAL2.md#fragment-depth-02815) — Native scalar od.x, separate definite depth output, late D24/S8 after shader/discard; CPU and GLSL/ESSL comparisons without changing public output record sizes.

## 0.2814 — R26 · Discard after quad dependencies

[Discard after quad dependencies](GRAPHICS_AGAL2.md#derivative-kill-02814) — AGAL2 KIL after the final derivative/TEX; each killed lane terminates independently, only center discard is published; RGBA/D24S8 and CPU/Mesa tests.

## 0.2813 — R26 · Derivatives after reconverged AGAL2 flow

[Derivatives after reconverged AGAL2 flow](GRAPHICS_AGAL2.md#derivative-reconvergence-02813) — Four independently advancing fragment lanes reconverge for ddx/ddy outside structured conditions; non-mip TEX in branches; exact CPU/Mesa comparison.

## 0.2812 — R26 · Aligned implicit mip in derivative quads

[Aligned implicit mip in derivative quads](GRAPHICS_AGAL2.md#derivative-mip-02812) — Each AGAL2 quad lane computes mip from its own adjacent x/y coordinates; nearest/linear mip, dependent inputs, conservative four-lane accounting; CPU/Mesa comparison.

## 0.2811 — R26 · Non-mip texture derivatives

[Non-mip texture derivatives](GRAPHICS_AGAL2.md#derivative-textures-02811) — AGAL2 derivative quads admit TEX before and after derivatives with declared/effective mip=none, and charge every helper read; CPU/Mesa comparison.

## 0.2810 — R26 · Aligned fragment derivatives

[Aligned fragment derivatives](GRAPHICS_AGAL2.md#derivatives-02810) — Native AGAL2 ddx/ddy on complete aligned 2x2 CPU quads; GLSL120/ESSL100 independently tested; straight-line only, without TEX/KIL/MSAA.

## 0.2808 — R26 · Non-mip TEX in AGAL2 structured flow

[Non-mip TEX in AGAL2 structured flow](GRAPHICS_AGAL2.md#flow-tex-02808) — Native non-mip sampling on divergent paths; static and effective mip states still rejected before execution.

## 0.2807 — R26 · AGAL2 bounded CPU shader visits

[AGAL2 bounded CPU shader visits](GRAPHICS_AGAL2.md#draw-work-02807) — Count vertex, fragment and mip helper record visits, preserve AGAL1-only callback semantics and atomically reject exhausted draws.

## 0.2806 — R26 · AGAL2 sixteen fragment samplers

[AGAL2 sixteen fragment samplers](GRAPHICS_AGAL2.md#samplers-02806) — Full native fs bank, additive API, transactional feedback and context lifecycle; legacy and guest limits retained.

## 0.2804 — R26 · AGAL2 ten varying registers and full-record C ABI

[AGAL2 ten varying registers and full-record C ABI](GRAPHICS_AGAL2.md#varyings-02804) — Independent version gates retain eight for AGAL1; v8/v9 linking, clipping, interpolation, full explicit and bound records, old ABI unchanged. 44 pairs and CPU/Mesa pixels.

## 0.2802 — R26 · AGAL2 1024-token stages and exact retained storage

[AGAL2 1024-token stages and exact retained storage](GRAPHICS_AGAL2.md#tokens-02802) — Independent version gates retain AGAL1 200; exact-sized decoded arrays, checked device memory and atomic replacement. 32 boundary cases, 1024-record flow and budget rollback.

## 0.2801 — R26 · Structured AGAL2 flow

[Structured AGAL2 flow](GRAPHICS_AGAL2.md#flow-02801) — Scalar ife/ine/ifg/ifl, els/eif in both native stages; definite assignments at joins, CPU and GLSL/ESSL execution; texture/flow mixing and other AGAL2 operations remain open.

## 0.2800 — R26 · AGAL2 full vertex constant bank

[AGAL2 full vertex constant bank](GRAPHICS_AGAL2.md#vc-02800) — 250 vertex constants, separate explicit bank preserving the old ABI, relative and matrix bounds, indexed CPU draw and Mesa. 502 direct and 248 relative cases.

## 0.2799 — R26 · AGAL2 extended fc bank

[AGAL2 extended fc bank](GRAPHICS_AGAL2.md#fc-02799) — 64 fragment constants, explicit C API write, legacy 28 ceiling, CPU/raster/GLSL; 130 cases, matrices, rollback and context loss. Standard still not advertised.

## 0.2797 — R26 · Versioned Standard negotiation

[Versioned Standard negotiation](AVM2_STAGE3D_PROFILE_MATCHING.md#standard-02797) — FP14/SWF25 STANDARD constant, reflection and exact requests; recognized profile without a provider fails asynchronously, retaining a live generation. 140 mixed guest cases. Actual Standard and GPU fallback remain open.

## 0.2796 — R26 · Native AGAL2 admission

[Native AGAL2 admission](GRAPHICS_AGAL2.md) — Explicit native API flag, 26 temporaries, CPU and GLSL/ESSL; 162 version/index cases, 52 uninitialized-lane refusals, Mesa pixel oracle. Other limits and Standard unchanged.

## 0.2795 — R26 · SWF25 version admission

[SWF25 version admission](SWF25_SUBSET.md) — FWS/CWS/ZWS and exact C99 compiler/linker target, shared FP14 ceiling, independent plans; fix Dis IDE Exact decoding. 10,982 container cases and 312 Coco/R movie executions; Dis execution, AGAL2 and Standard remain open.

## 0.2794 — R24 · Masked Unicode range contours

[Masked ranges and underline](TEXT_COLOR_RANGES.md#masked-unicode-ranges-02794) — translate retained logical source spans to display-mask offsets in one scan, without changing text or style; compare detached contours and invalid boundaries.

## 0.2793 — R24 · Adjacent Unicode surrogate units

[Adjacent UTF-16 units](STANDARD_TEXT.md#adjacent-utf-16-units-02793) — normalize complete WTF-8 pairs for text, htmlText, replaceText and restrict; canonical limits, NUL and transactional refusal; native and four SWF23/24 engine cases; historical parity open.

## 0.2792 — R24 · Unicode password geometry

[Unicode password geometry](STANDARD_TEXT.md#password-geometry-and-unicode-02792) — corrected scalar/byte mapping for pointer, caret and selection; native font-backed tests, historical parity open.

## 0.2776 — R24 · Geometry usage hint

[Buffer usage hint](AVM2_CONTEXT3D_BUFFER_USAGE.md) · FP12/SWF23, STATIC_DRAW/DYNAMIC_DRAW, optional arguments on both factories, native metadata; provider optimization open. 48 guest combinations in both engines; C90 and Coco/R with/without ZWS.

## 0.2775 — R24 · Stage3D profile identity and matching

[Stage3D profile matching](AVM2_STAGE3D_PROFILE_MATCHING.md) · BASELINE_EXTENDED admission (FP11.8), actual Context3D.profile and hardware matching (FP12) with asynchronous CPU-provider failure; actual extended/GPU remain open. 96 guest combinations across both engines.

## 0.2774 — R24 · Recursive timeline stop

[stopAllMovieClips](AVM2_STOP_ALL_MOVIE_CLIPS.md) · FP11.8/SWF21, sandbox boundaries, origin grants, bound methods, host delivery, work exhaustion before publication; 32 combinations in both engines. External acceptance open.

## 0.2773 — R24 · Guest ATF v2

[ATF v2 for SWF21+](AVM2_STAGE3D_ATF_V2.md) · FP11.8, raw 2D tags 3 and 5, shared snapshot lock, old/capped caller and v3/cube rejection, tail retention, sync/async and fresh streamed readiness; both engines and native regressions. GPU transfer and historical acceptance open.

## 0.2772 — R24 · SWF21–24 containers and toolchain

[Contract](SWF24_SUBSET.md) · FP11.8/11.9/12/13; 9216 independent-domain combinations, 44/32 SWL files, 144 Coco/R movies (288 executions); C99 with and without LZMA. Remaining R24 APIs, full Dis worker and platform acceptance open.

## 0.2771 — R22/R23 · Stage3D progressive mip residency

[Progressive mip residency](AVM2_STAGE3D_STREAMING.md) · FP11.3/SWF16: argument admission, readiness threshold, common cube mask, sparse-level sampling, bitmap/bytes and ATF publication, unready/RTT rejection. Mixed domains in both engines, native AGAL, rollback and related regressions verified. GPU transfer, guest sparse ATF and historical acceptance open.

## 0.2770 — R23 · Stage3D profile admission and constrained execution

[Constrained Stage3D profile](AVM2_CONTEXT3D_PROFILE.md) · FP11.4 exact class/arity, per-plane FIFO, generation switch and recreate/loss, one constrained owner, Stage bounds and transactional AGAL budget. Real mixed-domain SWF16/17 interpreter/JIT and native AGAL boundary tests. Physical GPU/direct presentation and historical parity open.

## 0.2769 — R23 · Shared ByteArray native consumers

[Native ByteArray consumers](AVM2_BYTE_ARRAY_NATIVE_CONSUMERS.md) · Loader/Worker image snapshots; Stage3D range/AGAL/ATF capture; Pixel Bender input, ShaderJob output and audio guarded access. Local public inputs are no longer permanently pinned. Native regressions cover actual guest loader/worker, audio, ATF, asynchronous mutation and prior byte-array services; headless interpreter/JIT, GPU and historical acceptance remain open.

## 0.2768 — R23 · Shared ByteArray codecs

[Contract](AVM2_BYTE_ARRAY_SHARED_CODECS.md) · [Regression](../tests/avm2_shared_byte_array_codecs.cpp). Shared UTF, multibyte, text, AMF0/3 and zlib/raw DEFLATE/LZMA; detached reads, staged writes, conditional replacement with deterministic conflict/floor/cap checks and reentrant backing guard. Original SWF18 guest fixtures in interpreter and native JIT. Raw consumers, historic behavior and physical acceptance remain open.

## 0.2767 — R23 · Native shared ByteArray arena

[Contract](AVM2_BYTE_ARRAY_SHAREABLE.md) · [Regression](../tests/avm2_shared_byte_array.cpp). Direct ID transport, isolated facade metadata, bounded native slots, serialized cross-worker CAS, scalar/indexed/copy access, guarded domainMemory and snapshot consumers. Two actual workers and primordial each increment one word 1000 times in both modes; verify channel transport, profile gates, domain floor, detach and root replacement. Complex codecs, raw consumers and historical/physical acceptance remain open.

## 0.2766 — R23 · Local ByteArray CAS

[Contract](AVM2_BYTE_ARRAY_ATOMIC.md) · [ABC regression](../tests/avm2_byte_array_atomic.cpp). FP11.5/SWF18: native int32 and length compare/replace of exclusive storage, coercion before storage access, caller gate and reflection, prior-value return, bounds, rollback and domainMemory subscription. SWF17/18 in both engines and adjacent regressions passed. Shareable ByteArray and cross-worker atomicity remain open; all buffer consumers require a shared access protocol.

## 0.2765 — R23 · Standard Mutex and Condition

[Contract](AVM2_STANDARD_SYNC.md) · [ABC regression](../tests/avm2_standard_sync.cpp). FP11.5/SWF18: native IDs with owner-local facades, recursive ownership, FIFO acquisition and notification, explicit timeout, cancellation and ownership retirement. Real SWF workers, three waiters, notify/notifyAll order, recursion restoration, direct property and MessageChannel transfer, older profiles and captured calls, GC, ID cap and reload during wait tested in both engines. Shared ByteArray, CAS, historical acceptance and physical platforms remain open.

## 0.2764 — R23/R20 · SWF18–20 container, compiler and linker targets

[Contract](SWF20_SUBSET.md): exact FWS/CWS/ZWS admission with FP11.5–11.7 ceiling, retaining independent declaring profiles and old API gates. SWL 0.3.37, C99 Coco/R and Limbo/IDE source target range updated without changing legacy ABI. Linux x86-64 strict C++98/C99: 4032 mixed-plan cases, 32 actual linker containers in both modes, 96 source-built SWF13–20 movies (192 executions) with independent codecs, SDK-off compiler, Worker regression and 35490 legacy catalogue comparisons pass. Dis worker execution, GUI selector, full FP11.5–11.7 API and hardware remain open.

## 0.2763 — R23 · Standard MessageChannel and AMF3 transport

[Contract](AVM2_MESSAGE_CHANNEL.md) · [ABC regression](../tests/avm2_standard_workers.cpp). FP11.4/SWF17: stable owner-local channel facades, directional FIFO, bounded queueLimit, cancellable waits, close/drain, endpoint retirement, channel events and direct group tokens in both shared properties and messages. Callback-free AMF3 graph copies preserve cycles and independent bytes. Real child SWFs echo a graph, counted string and channel identity; verify older caller and captured-call denial, events, full queue, stable ID cap, GC and root replacement while waiting, in both execution modes. Shareable bytes, Mutex/Condition, atomics, arbitrary AMF classes and historical/platform acceptance remain open.

## 0.2762 — R23 · Standard Worker lifecycle

[Contract](AVM2_STANDARD_WORKERS.md) · [ABC regression](../tests/avm2_standard_workers.cpp). FP11.4/SWF17: copied SWF, independent native thread and VM, typed running-worker snapshot, counted primitive exchange, owner-poll events, cooperative cancellation and reload/teardown. Original parent and child ABC executed in both modes with actual child native entries; old direct/captured calls denied, capacity/GC/retirement tested. MessageChannel, AMF, shared/atomic bytes, Mutex/Condition, nested workers, historical and physical acceptance remain open.

## 0.2760 — R11/R23 · Raw DEFLATE and LZMA ByteArray

[Contract](AVM2_BYTE_ARRAY_COMPRESSION.md) · [ABC regression](../tests/avm2_byte_array_compression.cpp). FP10 raw deflate/inflate, FP11.4 LZMA-alone, shared compiler name gate, direct and captured calls, bounded scratch/work and subscribed domainMemory rollback. Four contexts, 16 declaring domains, both engines, independent zlib/liblzma input fixtures and Python decode of guest output. Eight adjacent native regressions plus 1782 container cases and 23 real linker files; native C99 compiler target test passed. Historic selector/arity comparisons, Worker/shared bytes and physical ports remain open.

## 0.2756 — R23 · StageVideo.attachCamera

[Contract](AVM2_STAGE_VIDEO_ATTACH_CAMERA.md) · [ABC test](../tests/avm2_stage_video_camera.cpp). SWF17/FP11.4: direct/bound call, consistent reflection and old-caller denial, shared source on two planes, exact RGBA, mute, revoke, GC, renderState and handle retirement. 12 contexts, 60 domains, both engines; 13 adjacent tests passed. Physical camera and historical acceptance remain open.

## 0.2755 — R23 · Guest COMPRESSED_ALPHA

[Contract](AVM2_CONTEXT3D_TEXTURE_FORMAT.md) · [ABC test](../tests/avm2_stage3d_atf_alpha.cpp). FP11.4/SWF17: read-only constant, consistent read/in/hasOwnProperty, logical DXT5, 2D/cube legacy raw ATF 5 sync/async. Verified 12 contexts, 60 SWF13–17 domains, two loading orders, both engines, exact pixels and GC; an older caller is denied even on the shared device. Versioned guest ATF, streaming and physical GPU remain open.

## 0.2754 — R22/R23 · SWF14–17 admission

[Contract and tests](SWF17_SUBSET.md). 1782 mixed domain/profile cases and 23 real linker files in both engines; unchanged ABC 46.16/tag restrictions and rejection rollback. Linker 0.3.36. Complete catalogues, compiler service and IDE remain open.

## 0.2753 — ModelIO · Static GLB hierarchies

[Contract](../../common/modelio/doc/modelio_gltf_decode_scene.md) · [Test](../../common/modelio/tests/gltf_scene_test.c) · [Example](../../common/modelio/examples/gltf_scene/README.md). Explicit/default scene selection, iterative BFS tested to 2048 levels, mesh/camera references, TRS/affine local and world matrices, overflow checks, exact cap and rollback, locale independence. 16 strict C99 tests and eight examples, five ASan/UBSan (LSan disabled), public C90/C++98 header. Full scene assembly, materials, textures, skins, animation and guest bindings remain open.

## 0.2752 — R14/R15 · Independent ATF mip ranges

[Contract](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE_AT.md) · [Test](../tests/graphics_atf_image_fixture.inc). Native publication of independently decoded ranges at a selected mip of each face, preserved head/tail, exact scratch boundary, read/write rollback and MSAA sample preservation. Ten C90 graphics tests and SWF13 async interpreter/x64 JIT regression. Sparse ATF wire format and guest streaming remain open.

## 0.2751 — ModelIO · Independent polygon normals and RGBA

[Contract](../../common/modelio/doc/PLY.md) · [Test](../../common/modelio/tests/ply_face_attributes_test.c) · [Example](../../common/modelio/examples/ply_roundtrip/README.md). Face normal and RGBA schema independent of vertices/edges; scalar and two list fields interleaved freely, exact ordered decode, ASCII/LE/BE, explicit empty schema, cap and rollback. Face ABI grows, rebuild clients. 15 strict C99 tests, seven examples, four PLY ASan/UBSan tests (LSan disabled), C90/C++98 public header. Arbitrary attributes and scene conversion remain open.

## 0.2750 — R14/R15 · Owner-published asynchronous AS3 ATF

[Contract](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md) · [Native/ABC regression](../tests/avm2_stage3d_atf_async.cpp). Legacy tag 3 Texture/CubeTexture async=true, copied prefix, bounded per-device jobs with strong GC roots, bounded owner polling, atomic publication before textureReady/error, cancel on disposal/loss/reload. One in-flight upload per texture. Real SWF13 callback and constant pass interpreter and x64 JIT with no fallback; six cube faces, GC and saturation, 30 repeated runs. Full manual minimal headless build (1047 compilation units; system zlib/PCRE2); ten graphics and seven neighboring AVM2 tests, ASan/UBSan on modified bridge/queue/image units (LSan disabled). ASC oracle and physical GPU remain open.

## 0.2749 — ModelIO · Explicit PLY edges

[Contract](../../common/modelio/doc/PLY.md) · [Test](../../common/modelio/tests/ply_edge_test.c) · [Example](../../common/modelio/examples/ply_roundtrip/README.md). Two integer endpoints, independent RGBA, edge before/after face, loops/duplicates without repair, ASCII/LE/BE, exact caps and rollback. Expanded modelio_ply_mesh ABI requires rebuild. 14 strict C99 tests, seven examples, two ASan/UBSan (LSan disabled), C90/C++98 header. Arbitrary attributes, scene conversion and guest API remain open.

## 0.2748 — R14/R15 · Bounded background ATF queue

[Contract](FVM_GRAPHICS_ATF_QUEUE_CREATE.md) · [Example](../examples/embedding/graphics_atf_queue/README.md). One native worker per queue, prefix snapshot, aggregate ATF+RGBA reservation, FIFO unique tickets, decoder status, cancellation and join. Ten strict C90 graphics tests, 30 repeated queue runs, ASan/UBSan (LSan disabled), example, C90/C++98 header. Guest rooting/event boundary, textureReady and asynchronous GPU transfer remain open.

## 0.2747 — R14/R15 · Detached immutable ATF images

[Contract](GRAPHICS_ATF.md) · [Example](../examples/embedding/graphics_atf/README.md). Decode all existing codecs independently, owner publication zero scratch for complete chains, one staged current-tail merge for partial chains. Two real POSIX decode threads, mock provider failure/rollback, nine strict C90 graphics tests, two ASan/UBSan (LSan disabled), example and C90/C++98 headers. No guest queue/event, async GPU transfer, versioned cube or new codec claim.

## 0.2746 — Roadmap scope correction · FlashVM-native widgets

User direction: keep application widgets/controls/layout/interaction in FlashVM and script layers. Platform hosts remain thin; the historical GTK3/Qt5 examples are excluded from active R01–R55 tasks and acceptance, preserved without extension. Only reconsider after R55 by explicit user decision. Documentation-only; no runtime/build claim. [Roadmap](SWF13_3D_ROADMAP.md) · [Host guide](../../docs/VM-FRONTENDS.md).

## 0.2745 — ModelIO · Vertex and polygon-corner PLY UV

[Contract](../../common/modelio/doc/PLY.md) · [UV test](../../common/modelio/tests/ply_uv_test.c). Three vertex UV naming pairs, face texcoord list in both orders, independent seams, float32 canonical output, three encodings and transactional exact caps. Public vertex and mesh layout enlarged; rebuild clients. 13 strict C99 tests, seven examples, two ASan/UBSan (LSan disabled), C90/C++98 header. Arbitrary attributes/edges, textures/materials, mesh conversion and guest integration remain open.

## 0.2744 — R14/R15 · ETC2 RGB/EAC RGBA8 in ATF v3

[Contract](GRAPHICS_ATF.md) · [Test](../tests/graphics_atf_etc2_fixture.inc). All five ETC2 color modes, 16 EAC modifier tables, alpha-first blocks, clipped mips and full-chain fallback after DXT/ETC1/PVRTC1. Native atomic upload, no ABI or scratch-cap change. Nine C90 tests, two ASan/UBSan (LSan disabled), six-asset example; independent Mesa llvmpipe comparison 524288 exact RGBA pixels. Versioned cubes, compressed GPU storage, async, JPEG XR/LZMA and guest version gates remain open.

## 0.2743 — R14/R15 · Extended raw ATF v2/v3 2D framing

[Contract](GRAPHICS_ATF.md) · [Test](../tests/graphics_atf_extended_fixture.inc). Exact BE32 framing, three/four slots, explicit empty mip tail and native atomic DXT/ETC1/PVRTC import; three Starling samples independently probed/decoded. New guest header refused at SWF13. Nine C90 tests, example, ASan/UBSan (LSan disabled), runner C++98 syntax; SWF not executed. ETC2, versioned cubes, sparse stream and JPEG XR/LZMA open.

## 0.2742 — ModelIO · Typed MTL map options

[Contract](../../common/modelio/doc/MTL.md) · [Example](../../common/modelio/examples/mtl_lookup/README.md). Eleven leading options, typed metadata per map, canonical export, exact caps, unchanged output on errors. Twelve C99 test executables and example passed, option ASan/UBSan passed (LSan disabled). Material record enlarged: rebuild clients. Historical map options, color/PBR rendering and resource resolution remain open.

## 0.2741 — R14/R15 · PVRTC1 4bpp in legacy ATF

[Contract](GRAPHICS_ATF.md) · [Example](../examples/embedding/graphics_atf/README.md). Whole chain DXT, otherwise ETC1, otherwise PVRTC1; Morton, padded ≥8×8, wrapped edges, standard/punch-through modulation, RGB and alpha. Nine C90 regressions, C++98 runner, ASan/UBSan (LSan disabled), example; 387096 exact RGBA pixels vs PowerVR SDK. Extended ATF/JPEG XR/LZMA, async, physical GPU and ASC remain open.

## 0.2740 — ModelIO · Self-contained GLB mesh export

[Contract](../../common/modelio/doc/modelio_gltf_encode_mesh.md) · [Example](../../common/modelio/examples/gltf_mesh_export/README.md). One node/scene, float32 POSITION min/max, packed normal/UV, smallest legal U8/U16/U32 index width, exact GLB allocation without second BIN copy, failure-atomic output. Material reference rejected. Eleven strict C99 tests (including separate upstream cgltf validate), seven examples, three ASan/UBSan (LSan disabled), C90/C++98 header. Full scene writer/cgltf_write, PBR, external resources, meshoptimizer and guest admission remain open.

## 0.2739 — ModelIO · Embedded GLB triangle extraction

[Contract](../../common/modelio/doc/GLTF.md) · [Example](../../common/modelio/examples/gltf_primitive/README.md). Pinned MIT cgltf, checked BIN, float32 POSITION/NORMAL/TEXCOORD_0, U8/U16/U32 or sequential indices, stride and range checks, finite components, exact peak allocation budget, material index, failure-atomic output. Prefixed cgltf symbols, no I/O; C allocation-failure escape with tracked cleanup. Nine strict C99 regressions, six examples and ASan/UBSan (LSan disabled). Trusted host only; scenes, materials, resources, writer, meshoptimizer and guest admission remain open.

## 0.2738 — R14/R15 · Dual ETC1 alpha in legacy ATF

[Contract](GRAPHICS_ATF.md) · [Example](../examples/embedding/graphics_atf/README.md). Native tag 5 selects complete DXT5 or dual ETC1 (full RGB plane then full alpha plane read from red; independent block selectors). No extra plane buffer, invalid endpoints in either plane roll back entire texture, exact cap and cube/mip coverage. Nine native C90 graphics tests, two ASan/UBSan (LSan disabled), example; Mesa llvmpipe 64/64 pixels (32 opaque + 32 dual-plane). COMPRESSED_ALPHA belongs to FP11.4/R23 per Adobe, so SWF13 guest remains opaque only. Extended ATF, PVRTC, actual GPU and ASC remain open.

## 0.2737 — ModelIO · Deferred GLB container

[Contract](../../common/modelio/doc/GLB.md) · [Example](../../common/modelio/examples/glb_roundtrip/README.md). Bounded GLB 2.0 framing and UTF-8 JSON syntax, optional BIN, unknown chunks skipped, exact caller cap and rollback. Eight strict C99 ModelIO tests, five examples and GLB ASan/UBSan (LSan disabled) passed. Scene schema/asset version, buffers/accessors, external resources, cgltf integration, guest bindings and viewer remain open.

## 0.2736 — R14/R15 · ETC1 RGB in legacy ATF

[Contract](GRAPHICS_ATF.md) · [Example](../examples/embedding/graphics_atf/README.md). Select complete DXT or complete ETC1 for tag 3, no mixing. Individual/differential, flip, all tables, BE selectors, clipped mips, opaque alpha, reject invalid differential endpoints before publication. Nine native C90 graphics tests, two ASan/UBSan (LSan disabled), example, C++98 runner syntax; Mesa llvmpipe 32/32 exact pixels. Extended guest AS3 source test, unexecuted SWF (ASC/CMake absent). Dual ETC alpha, PVRTC, extended ATF and physical GPU remain open.

## 0.2735 — ModelIO · Deferred MTL export

[Contract](../../common/modelio/doc/modelio_mtl_encode.md) · [Example](../../common/modelio/examples/mtl_lookup/README.md). Two-pass canonical classic MTL output, exact byte cap, retained names/maps, duplicates, present fields, normalized d/Tr and bump. Independent wire text, binary32 edges, forged spans/fields and rollback. Seven native C99 ModelIO tests and four examples, MTL ASan/UBSan (LSan disabled) passed. Map options, VFS, glTF/GLB, guest API and viewer remain open.

## 0.2734 — R14/R15 · AGAL encodings and guest ATF upload

[Contract](GRAPHICS_AGAL_TEXTURE.md) · [AS3 example](../examples/actionscript/swf13_stage3d_atf/README.md). Immutable RGBA/DXT1/DXT5 tokens, matching fs preflight, reject ordinary upload/RTT for encoded texture. Synchronous AS3 COMPRESSED legacy DXT1 ATF for 2D/cube, absolute offset, budget, preserve position/endian. Nine native C90 graphics regressions, exact pixels and rollback, three ASan/UBSan runs (LSan disabled), C++98 guest/runner syntax passed; ASC/CMake unavailable. COMPRESSED_ALPHA, async, other ATF and GPU remain open.

## 0.2733 — R14 · Native legacy raw ATF import

[Contract](GRAPHICS_ATF.md) · [Example](../examples/embedding/graphics_atf/README.md). Bounded legacy ATF 3/5, DXT1 RGB/DXT5 RGBA, 2D/cube and mip prefixes, face order mapping, atomic upload with preserved tails and separate scratch cap. Independent raw blocks, color/alpha branches, truncation, invalid lengths, budget, rollback, context loss and example verified; strict C90/ASan/UBSan (LSan disabled). Extended ATF, JPEG XR/LZMA, PVRTC/ETC, AS3 and physical GPU remain open.

## 0.2732 — ModelIO · Deferred PLY exchange

[Contract](../../common/modelio/doc/PLY.md) · [Example](../../common/modelio/examples/ply_roundtrip/README.md). Two-pass bounded PLY 1.0 ASCII, LE/BE read/write, polygons/points, normals and RGBA. Independent wire bytes, float extremes, exact limits, rollback, truncation and mutation verified. Six native C99 ModelIO regressions and example passed with GCC; PLY ASan/UBSan passed (LSan disabled); CMake and ASC unavailable. Arbitrary attributes, scene conversion, guest ABI and AS viewer remain open.

## 0.2731 — R16 · 8x backbuffer and scoped multisample RTT

[Multisample contract](GRAPHICS_MULTISAMPLE.md) · [Texture API](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.md). CPU 8x stratified coverage, independent 2/4/8x texture samples, per-scope depth/stencil, lazy charged expansion after upload/clear, immediate successful resolve and transactional failures. AS3 configureBackBuffer/setRenderToTexture admit 0/2/4/8 through the same C path. Native strict C90 eight graphics regressions, exact cube face/mip and depth/stencil oracles, budget/loss/rollback, ASan/UBSan (without LSan), tutorial and C++98 guest/runner syntax passed locally; full ASC and actual GPU/Adobe acceptance remain.

## 0.2730 — ModelIO · Deferred MTL material read

[Contract](../../common/modelio/doc/MTL.md) · [Example](../../common/modelio/examples/mtl_lookup/README.md). Two-pass C99 read with exact retained memory limit, classic RGB/scalar material fields, opaque texture references, exact OBJ usemtl lookup with missing/ambiguous results. Reject unsupported options/directives and conflicting opacity; no implicit filesystem/GPU. Strict C99 independent test and ASan/UBSan (without LSan), native example and prior C-only model tests pass on Linux x86-64. Export, texture/VFS resolution, PBR and guest scene/viewer remain open.

## 0.2729 — R16 · AS3 multisample admission

[configureBackBuffer](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) accepts 0, 2 and 4, rejecting other counts without replacing existing surfaces; guest configure/clear charge all retained sample bytes, and counted draw uses the native resolution path. [New source-built SWF13 movie](../examples/actionscript/swf13_stage3d_multisample/README.md) and host oracle check rollback, resolved color and individual depth/stencil samples in two owner events, interpreter and JIT. C++98 adapter and runner syntax checked; actual ASC/SWF and full CMake execution pending (tools absent locally). Native graphics regressions rerun.

## 0.2728 — R16 · Native CPU multisample backbuffer

[Contract](GRAPHICS_MULTISAMPLE.md) · [Tutorial](../examples/embedding/graphics_multisample/README.md). Two/four independent color and D24S8 samples per pixel, deterministic coverage and sample-rate AGAL, retained work and resolve accounting, transactional rollback, unchanged resolved front/readback ABI, loss and single-sample RTT isolation. Native strict C90 pixel/depth/stencil and budget oracles, eight graphics regressions, ASan/UBSan (LSan unavailable) on Linux x86-64. AS3 admission, multisampled RTT, real GPU and historical parity pending.

## 0.2727 — ModelIO · Deferred OBJ triangulation

[Contract](../../common/modelio/doc/modelio_obj_triangulate.md) · [Example](../../common/modelio/examples/obj_triangulate/README.md). C99 bounded ear clipping of simple planar convex/concave faces, source corner/face provenance, independent UV/normal indices, winding, peak allocation and work limits, no partial output. Independent CW/CCW area/coverage, planar/rotated, malformed, budget and rollback tests; rejects collinear, self-intersecting, nonplanar and non-unit W. Native strict C99 and sanitizers locally; CMake/ARM64, viewer and materials remain separate.

## 0.2725 — R15 · Relative vertex AGAL1 constants

[Contract](GRAPHICS_PROGRAM.md): validate relative vc via va/vt component, signed displacement, swizzle and selected matrix rows; finite truncation toward zero, required attribute mask, transactional rejection. Shared CPU path and deterministic GLSL120/ESSL100 uniform-array lowering. Seven strict C90 native graphics regressions, ASan/UBSan on the program regression (without LSan), and independent Mesa llvmpipe direct/relative matrix pixel oracles passed on Linux x86-64. No physical GPU or Adobe address parity claim; full VM/ARM64 CI pending.

## 0.2724 — R16 · Implicit CPU mip LOD

[Reference](GRAPHICS_AGAL_TEXTURE.md): perspective-correct one-pixel helper inputs, lockstep AGAL registers, 2D/cube footprint before addressing, dependent TEX, signed bias, shared backbuffer/RTT and charged helper work. Standalone invocation retains explicit zero+bias. Exact C90 pixel tests, seven native graphics executables and ASan/UBSan (leak detection unavailable) passed locally on Linux x86-64. Full CMake, SWF interpreter/JIT, physical GPU and Adobe parity remain open.

## 0.2723 — R20 · Shared native class-name version gates

[Contract](../../disVM/compiler/dvm_as3_native_profile_minimum.md): 118 post-FP9 native IDs from the existing runtime, shared SWF AUTO/ceiling description; AVM2 and C99 service use one list. Exact builds check parsed imports, types and hierarchy of selected sources before discovery. Help displays the existing gate without claiming full members/frontend. Legacy entry points unchanged. Full SWC and Vector checking separate.

## 0.2722 — R20 · Exact SWF target in Dis and the IDE worker

[Contract and example](../../ide/dis/examples/as3-target/README.md): new Fircompiler methods validate the full WORD before C narrowing; old signatures, common publication, GC and Dis/VFS resolver retained. A target code uses the existing Request.target cell. Limbo test mounts sources, compares snapshots and actual builds, passes SWF13 to FlashVM. Graphical selector and class/member catalogue separate.

## 0.2721 — R20 · Exact output target in the Dis/Coco/R compiler service

[New C APIs](../../disVM/compiler/dvm_compile_as3_project_ex.md): pass exact SWF9–13 and encoding from the native compiler to SWL; preserve old entries, snapshots, resolver and debug index. Invalid target and missing SDK before lookup, W under SWF9 is a located plan error. Native Coco/R sources and both engines; Limbo IDE and catalogue separate.

## 0.2720 — R20 · Exact SWF target for SWLP1 and SWC

[Common linker](../../linker/swl_link_abc_scene_ex.md): preserve legacy automatic version, new APIs select SWF9–13 exactly, reject W under SWF9, all encodings and SWC selection/relocation. CLI --scene, two-frame ASC in three encodings, original writer and C ABI. Class/member catalogue, input SWC versions and Coco/R/IDE integration remain open.

0.2720 acceptance: [CI 52221711046](https://github.com/bhgv/flashVM/actions/runs/52221711046), x86-64/ARM64, SWL 9/9 and 8/8 (SDK ON/OFF), 18 native JIT runs per CPU; CMake 3.10.3. Master 4b92d10.

## 0.2719 — R20 · Explicit ABC container target in SWL linker

[API](../../linker/swl_link_abc_movie_ex.md): C99, SWF9–13, FWS/CWS and ZWS only for 13, original ABI retained. CLI accepts document class, stage size, frame rate and encoding. Independent decode, no-writer-on-rejection, builds with/without LZMA SDK and direct execution of real AS3 SWF13 in all three encodings in both engines. Container selection does not enforce the versioned API catalogue; SWC/SWLP1 and compiler remain open.

Initial linker check — [CI 52219954963](https://github.com/bhgv/flashVM/actions/runs/52219954963), before merging the ModelIO repair: x86-64/ARM64, SDK ON 9/9, OFF 8/8; ASC unoptimized/optimized, independent and direct packaging, 12 native JIT runs per CPU.

## 0.2718 — R19 · Repeated independent plane loss with active RTT

Three planes, two independent native surfaces, 16 upper losses with active RTT and D24S8. Checks RGBA, Stage3D identity/placement, stale handles, budget, absent third plane, GC, single recreation and reload. Both engines; GPU queues, sanitizers and physical devices remain separate. [Contract](FVM_STAGE3D_LOSE.md).

Additionally, ARM64 CI STEP round-trip exposed STEPcode replacing the authored timestamp with wall time. The ModelIO adapter preserves FILE_NAME; date and full-byte checks remain strict.

## 0.2717 — R19 · Host-reported Stage3D context loss

[Common C API](FVM_STAGE3D_LOSE.md): native device loss, stale old resources, stable plane and single recreation request. In the source-built SWF13 the host signals between frames, retained GC references never revive and a new context recreates resources; interpreter/JIT. Physical driver, GPU queues and concurrent stress remain open.

0.2717 acceptance — [CI 52219022364](https://github.com/bhgv/flashVM/actions/runs/52219022364): x86-64/ARM64, 33/33 plus desktop AGG 2/2; JIT 67 native/0 fallback. Master dd95a27.

## 0.2716 — R18 · Common host frame rendering

[Common C API](FVM_STAGE_RENDER_FRAME.md): validate current root and viewport, select background, video → Stage3D → 2D in one call, row padding, prior desktop fallback, separate event delivery. SWF fixture paints 2D HUD and two 3D layers above a native test video snapshot; exact 4×3 and 8×6 pixels in both alpha policies, both engines with AGG/Cairo. Not a decoder, physical window/GPU or full-frame transaction claim.

0.2716 acceptance — [CI 52219016725](https://github.com/bhgv/flashVM/actions/runs/52219016725): CMake 3.10.3, x86-64/ARM64, 33/33 plus desktop AGG 2/2; multi-plane JIT 9 native/0 fallback, Stage3DDraw 67/0. Master bb7921a.

## 0.2715 — R18 · Independent Stage3D planes and alpha policy

[Host policy](FVM_STAGE3D_CONFIGURE.md): zero to four independent CPU devices, round-robin requests, stable GC handles, index retirement and recreation, all plane snapshots before frame writes. Opaque viewport by default; standalone source-over opt-in, readback alpha unchanged. Two-plane exact-overlap SWF13 fixture in both engines; physical GPU, exact Adobe order and platforms remain open. v0.2714 acceptance (CI 52213563001): 33/33 on x86-64 and ARM64, SDL2/AGG desktop built and AGG test 1/1 on both CPUs, JIT 67 native/0 fallback.


v0.2715 acceptance — CI 52215460316: 33/33 on x86-64 and ARM64, CMake 3.10.3, SDL2/AGG build and 1/1 on both CPUs; multi-plane JIT 9 native/0 fallback, prior Stage3DDraw 67/0. Master c72a4e1.

## 0.2714 — R18 · Compose the Stage3D plane into the host frame

[Composition](FVM_STAGE3D_COMPOSITE.md): shared rectangle plan, affine clipping and source-over with StageVideo; front-only snapshot, AS3 visibility/position; desktop path between video and 2D. SWF regression checks placement, scale, negative coordinates, hiding, padding, invalid matrix and selected target isolation. One CPU plane, no hardware GPU. v0.2713 CI 52210196139: both architectures 31/31, JIT 67 native, fallback=0.

## 0.2713 — R16 · Active color target snapshot

[Native copy](FVM_GRAPHICS_DEVICE_COPY_RENDER_TARGET.md) and [drawToBitmapData](AVM2_CONTEXT3D_DRAW_TO_BITMAP_DATA.md): read back or texture face, clip without scaling, alpha, row padding, transactional rejection before publication, one C API for interpreter and JIT. Native example and source-built SWF exercise capture without presenting. GPU, later AIR overload, historical after-present behavior and Adobe color oracle remain open. v0.2712 acceptance (CI 52208431326): x86-64 and ARM64 31/31, CMake 3.10.3, 65 native Stage3DDraw entries without fallback.

## 0.2712 — R16 · AS3 texture target binding

[Selection](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) and [return](AVM2_CONTEXT3D_SET_RENDER_TO_BACK_BUFFER.md): common C scope, strong GC edge, first-clear gate, D24S8/target extent accounting and accepted optimization hint. SWF fixture checks two passes, feedback, invalid selection, GC-only target and disposal. Exact historical global pipeline state, R27, MSAA/GPU remain open. Published v0.2710 verification: 31/31 on x86-64 and ARM64, CMake 3.10.3, real SWF13/JIT without fallback (CI 52205387685).

## 0.2710 — R16 · Native scoped render-to-texture

[Target scope](GRAPHICS_RENDER_TARGET.md): 2D/cube mip zero, full viewport, temporary D24S8, isolated pipeline/stencil and exact retained budget; draw delegates to the published one-shot APIs. Tests for color, depth, scissor, feedback, rollback, disposal/present/configure/loss. No ActionScript binding, MSAA, GPU/Adobe validation; actual SWF/JIT still requires execution.

## 0.2708 — R16 · Explicit D24S8 for native RTT

[Native attachment API](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_TO_TEXTURE_DEPTH.md): caller-owned D24S8 per mip/face, explicit two-sided stencil, shared raster, rollback of both color and depth. Native depth/mip/stencil tests and C90 example. Persistent AS3 target, MSAA, GPU/Adobe comparison and actual SWF/JIT acceptance remain open.

## 0.2707 — R16 · Native one-shot render-to-texture with shared rasterizer

[RTT](GRAPHICS_RENDER_TEXTURE.md): 2D mip or cube face, explicit color pipeline, no backbuffer requirement, preflight feedback, one scratch and transactional upload, exact raw texture read. Native 2-pass pixel tests, invalid batch and metering rollback, mip/face isolation and C90 example pass. Persistent AS3 target state, D24S8/MSAA RTT, automatic LOD and real GPU remain open.

## 0.2706 — R15/R16 · AGAL1 tex, weak fs slots and managed binding

[Common AGAL tex](GRAPHICS_AGAL_TEXTURE.md) and [setTextureAt](AVM2_CONTEXT3D_SET_TEXTURE_AT.md): validated RGBA8 2D/cube operand, signed bias, same-slot consistency, weak owner-local tokens and strong guest roots. Actual textured 4x4 pixel oracle, atomic budget and rejection, GLSL/ESSL emitted from same plan. CPU LOD zero plus bias; derivatives, render targets, physical GPU and ASC acceptance remain open.

## 0.2705 — R16 · Reference RGBA8 face, mip and cube sampling

[C API](GRAPHICS_SAMPLER.md): nearest/bilinear, per-axis clamp/repeat, explicit nearest/linear mip LOD, six-face direction projection. Synchronous checked provider reads, no allocation, immutable output on error. Native pixel and provider oracles and C89 tutorial pass; AGAL tex, texture slots, render targets, GPU and Adobe comparisons remain open.

## 0.2704 — R16 · Two-sided S8 stencil and AS3 actions

[Native](GRAPHICS_STENCIL.md) · [AS3](AVM2_CONTEXT3D_STENCIL.md). Eight stencil actions, all comparisons, two face records, low-byte reference/read/write, depth-first outcome selection, discard and atomic rollback. Existing provider layout unchanged, no extra retained pixel bytes. CMake 3.10.3: 12 focused native/ModelIO tests passed, two ASC tests skipped; the C90 tutorial produced the exact S8 byte 247. Native byte/pixel oracles and previous depth/blend regressions pass locally; real Adobe behavior, GPU and ASC movie CI remain open.

## 0.2702 — R16 · Reference blend factors and AS3 binding

[Native and managed pipeline](AVM2_CONTEXT3D_PIPELINE.md): ten factor constants, all 100 pairs, original destination RGBA, write mask, rejection without publication, default replacement on configure. Existing pipeline layout and provider selectors preserved. CMake 3.10.3: 11 relevant native/ModelIO tests passed, including all 100 factor pairs; two ASC movie tests skipped because ASC is unavailable. CPU reference only; GPU, actual Adobe pixel equivalence, stencil actions and render targets remain open.

## 0.2701 — R12–R18 · Indexed OBJ format for ModelIO

[Contract and API](../../common/modelio/doc/OBJ.md). Independent position, UV and normal indices; polygons (including concave), relative indices, object/group/smoothing/material directives. Two-pass bounded memory, canonical writing, shared STL decimal codec. Strict local C99, OBJ/STL regression, ASan/UBSan and tutorial passed; CMake 3.10.3 and ARM64 CI pending. No triangulation, MTL I/O, guest binding or renderer yet.

## 0.2700 — ModelIO · STEP exchange and C schema generation (parallel R12–R18)

[ModelIO memory C ABI](../../common/modelio/README.md) and [STEPcode settings](../../external/stepcode/README.md): enabled by default, four selectable profiles, bounded structural probe and trusted-memory two-pass native exchange. The C99 schema/complex image output stage retains C++11 runtime bindings; cross builds automatically build the host generator. Native and C-only tests are covered; untrusted guest input, mesh/scene conversion, AS/Dis bindings and actual platform hardware remain open. No R16/R17/R18 closure claimed.

## 0.2699 — R16 · Reference D24S8 and managed depth testing

[Native attachment](GRAPHICS_DEPTH.md) · [AS3 API](AVM2_CONTEXT3D_DEPTH.md).
Optional D24S8 in shared device budget; independent clear masks, exact eight comparisons,
depth write mask, discard and atomic color/depth rollback. Strict C90, C++98 syntax,
ASan/UBSan and C90 example passed locally. Real SWF/JIT on both CPUs requires CI.
Stencil comparisons/actions, GPU and Adobe verification remain open.

## 0.2698 — R16 · Color pipeline state

[AS3 and C API](AVM2_CONTEXT3D_PIPELINE.md). All-face culling, RGBA mask,
normalized including empty scissor, transactional C API field edits.
Native and real SWF/JIT tests passed 28/28 on each x86-64/ARM64 in [CI](https://github.com/bhgv/flashVM/actions/runs/52189383446); master 4717ae39.
Fractional rounding and winding are not yet Adobe-verified. Blend factors,
depth/stencil, texture sampling and GPU remain open.

## 0.2697 — R16 · Program selection, constants, bindings and indexed drawing

[Common C API](GRAPHICS_DRAW.md) · [AS3](AVM2_CONTEXT3D_DRAW_TRIANGLES.md) · [C90](../examples/embedding/graphics_draw/README.md).
Program3D selection, Vector/Matrix constants and eight GC-rooted vertex slots:
[combined candidate CI](https://github.com/bhgv/flashVM/actions/runs/52186229259),
x86-64/ARM64 26/26; master then advanced with independent DesktopIDE work.
The independent master 172bbc34 (STEPcode, 0.2696) is retained unchanged; FVM_BUILD_STEPCODE defaults OFF. New software color draw: clipping, perspective varyings, top-left, cull,
scissor, source-over, mask, discard, transactional rollback and VM work
accounting. Local C90/ASan/UBSan pixel tests passed; exact integration requires CI.
Depth/stencil, textures, GPU, Stage and ByteArray constants remain open.

## 0.2692 — R16 · Native binding and constants

[API](FVM_GRAPHICS_PROGRAM_BIND.md) · [Example](../examples/embedding/graphics_program/README.md). Weak selection token, separate vc/fc banks, atomic copies, loss reset, shared CPU invocation. Local C90 test; AS3 binding, attributes, draw and GPU remain open.

## 0.2692 — R14 · Program3D binding

[AS3 API](AVM2_STAGE3D_PROGRAMS.md). Shared C API, GC roots, device lease, ByteArray upload and disposal. Local C++98 syntax checks; real ASC SWF in both engines require CI. setProgram, drawTriangles and sampling remain open.

## 0.2691 — R17 preparation · selected graphics runtime sources

[Source inventory](../../external/graphics/README.md). Directly include 387 needed/selected upstream source files (14.74 MB), including all 30 ordinary C/C++ text shader headers. No upstream demos/tests/media, prebuilt tools, graphics compilers or LFS filter. Optional isolated C++20 bgfx/bx/bimg Noop core; C99 init/frame/shutdown passes standalone and from FlashVM on CMake 3.10.3, Linux x64. No GPU/ANGLE or Cogl adapter acceptance; R17 remains open.

## 0.2690 — R15 · Common AGAL plan to GLSL/ESSL

[API](FVM_GRAPHICS_PROGRAM_GLSL.md) · [Tutorial](../examples/embedding/graphics_program/README.md). GLSL 1.20/ESSL 1.00, exact size, atomic emission, independent Mesa llvmpipe compiles all direct expressions and renders RGBA (64, 96, 128, 255) in both dialects. Samplers, indirect addressing, Program3D binding and GPU provider remain open.


[Common API](GRAPHICS_PROGRAM.md) · [Tutorial](../examples/embedding/graphics_program/README.md). Shared resource table, transactional pair upload, lane validation, 31 direct operations and CPU reference. Local C90 and ASan/UBSan checks passed; samplers, indirect addressing, AS3 Program3D, GPU and draw remain open.

## 0.2689 — R17 preparation · directly vendored C99 interface subset

[Source inventory and audit](../../external/graphics/README.md). Replace the three graphics Git links with the actual headers, IDL/templates and licenses used at this stage. CMake 3.10.3 standalone source export, local-header edits, missing-file diagnostics and the FlashVM component target pass. No linked renderer, full source-only implementation import or ANGLE provider yet. R14 and R17 remain open.

## 0.2688 — R14 · Managed AS3 staging textures

[AS3 textures](AVM2_STAGE3D_TEXTURES.md) · [Layout](FVM_GRAPHICS_TEXTURE_LAYOUT.md). Managed Texture/CubeTexture, BitmapData and BGRA ByteArray upload, exact mip layout query, shared C API and owner lease. ATF, sampling, render-to-texture, premultiplied-alpha compatibility and GPU remain open.

## 0.2687 — R17 preparation · shared Cogl / pinned graphics sources

[Architecture](GRAPHICS_BACKEND_CHOICES.md) · [Source group](../../external/graphics/README.md). bgfx/bx/bimg pins and offline C99 header check on CMake 3.10.3. No GPU library linkage or R17 acceptance; R14 remains open.

## 0.2686 — R55 · Local C API table v1

[API](NATIVE_API.md) · [C89 tutorial](../examples/extending/native_api/README.md). Version and exact size negotiation; existing callbacks, stack and GC roots. No loader, unload, ANE/FRE or remote ABI.

## 0.2685 — R53 · Shared binary text codec

[API](BINARY_TEXT.md) · [C90 tutorial](../examples/embedding/binary_text/README.md). Allocation-free checked Base64 and hex, size query, reuse by the existing decodeImage extension. AIR 51 ByteArray methods, profile admission and SDK oracles remain open; the separate R14 series continues.

## 0.2684 — R14 · RGBA8 texture staging

[RGBA8 texture staging](GRAPHICS_TEXTURE.md). Shared RGBA8 staging, 2D/cube, full or partial mip chains, exact mip upload, budgets and distinct token types. Guest Texture/BitmapData/ByteArray, ATF and GPU remain open.

## 0.2683 — R14 · AS3 geometry buffers

[AS3 geometry buffers](AVM2_STAGE3D_BUFFERS.md). Managed VertexBuffer3D and IndexBuffer3D, Vector/ByteArray upload, bounds, budget, dispose and sweep-safe native leases. Context recreation cannot revive old buffers. Textures, AGAL and drawing remain open.

## 0.2681 — R14 · Typed geometry-buffer layout

[API](FVM_GRAPHICS_BUFFER_CREATE_TYPED.md) · [C90 tutorial](../examples/embedding/graphics_buffers/README.md).
Common C registry stores immutable float32 vertex and uint16 index formats,
element strides and buffer sizes. Checked element upload and info preserve
the old provider ABI and RAW buffers. AS3 binding, textures, programs and
drawing remain open.

## 0.2680 — R13 · Initial software Context3D

[API](AVM2_STAGE3D.md) · [Tutorial](../examples/actionscript/swf13_stage3d/README.md).
One managed Stage3D per Stage; asynchronous request, CPU context with actual
RGBA8 surfaces, owner-boundary event, disposal/recreation, movie replacement
and C info/readback. Triangles, depth/stencil, AGAL, hardware providers and
Stage composition remain open.

Intermediate [CI 52161414691](https://github.com/bhgv/flashVM/actions/runs/52161414691) passed 3/3 CTest on x86-64 and ARM64, including 56 ASC cases per architecture with native JIT. Final integration also tests the request queue and rejected operations.

## 0.2679 — R12 · Versioned pipeline state extension

[API](FVM_GRAPHICS_DEVICE_SET_PIPELINE.md) · [Tutorial](../examples/embedding/graphics_device/README.md).

Separate provider table preserves ABI v1. Validate viewport, scissor,
cull, blend, compare, depth flags and channel mask. Pass a canonical
snapshot, publish only on success. CPU retains state but rejects depth
until the attachment exists; no new drawing support is claimed.


## 0.2678 — R12 · Batched native command submission

[API](FVM_GRAPHICS_DEVICE_SUBMIT.md) · [Tutorial](../examples/embedding/graphics_device/README.md).

Validate every CLEAR/UPLOAD/PRESENT/FINISH record before execution.
Synchronous dispatch uses existing C APIs and reports the exact successful
prefix on provider failure; malformed token/range rejects the entire
batch before any effects. CPU and independent mock.


## 0.2677 — R12 · Initial graphics device C ABI

[API](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md).

Provider-independent ABI and common token registry, CPU RGBA8 surface pair;
bounds, buffers, copying, clear/present/readback, finish, loss and restoration.
An independent mock exercises rollback and resource release ordering.
Stage3D, pipeline, batched submission and GPU are not connected yet.


## 0.2676 — R11 · MovieClip.isPlaying, GraphicsPath.cubicCurveTo

[API](AVM2_TIMELINE_PATHS.md) · [Tutorial](../examples/actionscript/swf13_timeline_paths/README.md).

The local flag uses the existing C timeline observation ABI; the cubic
method appends command 6 and six coordinates through the existing C ABI.
The three new names require FP11.0. The ASC matrix checks reflection,
local playback control, atomicity, vector identity and hit testing.


## 0.2675 — R11 · System.pauseForGCIfCollectionImminent

[API](AVM2_GC_HINT.md) · [Tutorial](../examples/actionscript/swf13_gc_hint/README.md).
The shared C ABI uses the current background GC threshold and FP11.0
argument normalization. Allocation pressure substitutes for Adobe's private
marking percentage, preserving the safe-pause hint. Host GC mode remains in force.

## 0.2674 — R11 · NetStream.dispose

[API](AVM2_NET_STREAM_DISPOSE.md) · [Tutorial](../examples/actionscript/swf13_net_stream_dispose/README.md).
The shared C ABI stops playback and clears Video surfaces, retaining the
attachments for later play. Existing close keeps ordinary Video pictures.
Real ASC checks invocation, bound Function, FP11.0 admission, stream reuse
and host planes without a physical device.

## 0.2673 — R11 · DisplayObjectContainer.removeChildren and profile matrix

[API](AVM2_REMOVE_CHILDREN.md) · [Tutorial](../examples/actionscript/swf13_remove_children/README.md).
Inclusive ranges use a rooted snapshot before reentrant event delivery and
the existing native scene/event primitives. FP11.0 caller admission is
checked for direct and reflective access. The regression matrix extends
SWF9–13, all seven requested profile choices and both execution modes,
including independently loaded domains and real ASC source.

## 0.2671 — R11 · Independent markerless LZMA1 test

[Container and oracle](SWF13_ZWS.md) · [Tutorial](../examples/actionscript/swf13_zws/README.md).
The optional C90 test helper uses independent liblzma 5.4 or newer, verifies the
raw stream without an end marker, and drives the real ASC corpus in both
engines with valid, trailing and truncated cases. No dependency is added to
FlashVM's runtime. [CI 52139563705](https://github.com/bhgv/flashVM/actions/runs/52139563705) passed on both x86-64 and ARM64, CMake 3.10.3: three selected tests, 32 SWF13 executions on each architecture and source-only tree verification. Physical platform coverage remains separate.

## 0.2668 — R11 · TCP Socket output progress and FP11.0 profile

[ActionScript API](AVM2_OUTPUT_PROGRESS.md) · [C host API](FVM_AVM2_SOCKET_PENDING.md) · [Tutorial](../examples/actionscript/swf13_output_progress/README.md).
The native TCP worker reports actual accepted writes; the owner coalesces
snapshots, dispatches OutputProgressEvent and retires stale attempts.
Historical profile admission covers the class, the read-only bytesPending
property and reflection. Interpreter and native JIT share the C implementation.
On this integrated tree, Linux x86-64, CMake 3.10.3, 10/10 selected CTest (including compute provider fixtures); 48 independent ASC executions
across optimization choices, profiles and engines, 16 real TCP connections,
reconnect, GC, exact exception IDs and native JIT entries without fallback.
Public header checked in strict C90. [ARM64 CI on the exact published tree](https://github.com/bhgv/flashVM/actions/runs/52136320788) also passed the 10 selected CTest; remaining physical/platform-specific transport checks are tracked in L208.

## 0.2667 — OpenCL runtime probe in the default source build

[Bundled Khronos core headers](../external/opencl/README.md) pinned under Apache-2.0; the normal build detects the runtime loader without a developer SDK. No driver/binary bundled, no hard OpenCL library dependency. Explicit OFF and SDK override retained; no additional physical device certification.

## 0.2666 — R11 · Bounded ZWS linker export

[SWL 0.3.33](../../linker/swl_encode_zws.md) converts counted FWS13 to raw LZMA1 ZWS, retains the version and tags, caps both containers and encoder scratch and calls the writer only on successful encoding. No SWF8/9 promotion or additional Player 11 API claim. Independent Python raw decoder and C API/CLI tests; SWF13 execution checks include SWL output. FP11.0 catalogue, markerless encoder fixture, nested Loader and platform coverage remain open.

## 0.2665 — Dedicated compute provider admission

[OpenCL and host DMA contract](COMPUTE_PROVIDER.md). Dynamically probe FP64 GPU/accelerator (no CPU device), compile radix-two source kernel, admit tested lengths and retain CPU fallback. Copy trusted provider table at startup, test asynchronous-boundary-free DMA contract and replay entire disjoint copies on refusal. Linux loader present, no OpenCL platforms; actual GPU/DMA device runs remain open.

## 0.2663 — Cross-stage CPU compute acceleration

[Architecture and C89 API](COMPUTE_ACCELERATION.md). Startup CPUID/OSXSAVE and AArch64 capability check, shared bounded scalar/SSE2/AVX2/NEON FFT for microphone and mixer, calibrated SIMD/libc copy for ByteArray. Independent DFT/round-trip and exact transfer tests; no dedicated GPU/DMA claim.

## 0.2662 — R11 · Decode SWF 13 ZWS/LZMA1

[Container](SWF13_ZWS.md) · [ASC tutorial](../examples/actionscript/swf13_zws/README.md).
LZMA SDK 26.06 sources, shared canonical FWS, bounded input/output and
scratch allocation, exact compressed length and atomic rollback.
Linux x86-64 and ARM64 CMake 3.10.3: 10/10 selected CTest on the published tree
([Actions 52127714333](https://github.com/bhgv/flashVM/actions/runs/52127714333)); 24 executions per architecture (6 encodings × 2 engines × 2 ASC
optimization choices), native JIT entries without fallback;
12 independent streams and 36 malformed/budget decoder cases.
R11 remains open: FP11.0 catalogue, ZWS export (implemented in 0.2666), independent markerless
stream, nested Loader/mixed cases, other platforms.

## 0.2661 — R10 · Experimental five-to-three microphone FFT isolation

[Algorithm and test evidence](MICROPHONE_SPECTRAL.md) · [Host control](FVM_AVM1_MICROPHONE_SET_SPECTRAL_MODE.md).
Implement the author's repeating five-band transfer with three bins per
band, fifth to third, others zero. Radix-two Hann STFT with 75% overlap,
global phase correction and saturation; fixed bounded storage, no FFT
allocations per block. Optional per-grant mode, OFF by default, processed
PCM drives existing activity/publication/monitor. Reset on mute/rate
change/revoke; one-window latency (~46 ms). Offline PCM tutorial runs
the exact same algorithm with delay compensation.

Linux x86-64, NO_MEDIA + AGG: 6/6 selected CTest passed. Tests on all four
rates verified exact relocated tones, centered rejection and off-bin
leakage peak 14 for input amplitude 12000, arbitrary partitions and
actual owner PCM lifecycle. Strict C++98 tutorial built independently
and preserved raw sample count. No conversation or physical acoustic
tests; this is experimental spectral isolation, not adaptive AEC.
R10 remains open: physical AEC, negotiated color, hardware
presentation and historical compatibility.

## 0.2660 — R10 · Enhanced microphone negotiation and historical Camera gate

[FP10.3 capture](AVM2_MICROPHONE_ENHANCED.md) · [C host tutorial](../examples/embedding/enhanced_microphone/README.md).
The VM exposes MicrophoneEnhancedOptions, MicrophoneEnhancedMode,
getEnhancedMicrophone and enhancedOptions only in FP10.3. Confirmed options
and requested options are separate, with owner-safe-point tickets,
coalescing, rejection, replacement and VAD status. Interpreter and JIT
share the C89 mailbox; without a real initialized adapter the guest receives
null and the old audio path remains available. No acoustic DSP is simulated.
Also correct the historical guest Camera method boundary: native Camera
attachment stays functional, guest StageVideo.attachCamera is reserved for
FP11.4 / SWF 17 at R23. Preserve the existing master Camera revoke semantics.

The x86-64 CMake 3.10.3 NO_MEDIA/JIT candidate with public microphone
reference passed 14/14 selected tests (including 288 enhanced capture fixtures). Actual acoustic
AEC and physical devices were not tested.

## 0.2658 — R10 · Public owner microphone reference

[Request API](FVM_AVM1_MICROPHONE_ECHO_REQUESTED.md) · [Reference API](FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.md).
Expose the existing software echo-suppression preference and optional
already-played 4 kHz mono reference to embedding hosts without SDL
internals. The bounded 1024-sample reference is copied for this owner call,
validated before state mutation, and routed through the existing
PCM gain pipeline. Rejected reference calls do not publish audio.
A muted or revoked grant is handled by the existing lifecycle.
This is correlation-based bounded gain reduction, not adaptive AEC.

Linux x86-64, NO_MEDIA + AGG: 9/9 selected CTest passed including the public
API, exact processed PCM, no-reference recovery, invalid rollback, regrant,
SDL audio queue, ungranted camera interpreter/JIT, legacy Video/Camera and
desktop/offscreen captures. Independent strict C90 example compiled and ran.
R10 remains open: enhanced microphone with actual AEC when available,
negotiated color, hardware presentation, historical compatibility.

## 0.2657 — R10 · Authorized Camera presentation on StageVideo

[AS3 camera binding](AVM2_STAGE_VIDEO.md#live-camera) · [C89 camera attachment](FVM_STAGE_VIDEO_ATTACH_CAMERA.md).
The existing host camera grant supplies local RGBA previews to the same
source-slot table as NetStream. Camera attachment copies a cached snapshot
and later owner frames, shares storage among planes, retains placement and
crop, and does not request another device or permission. Mute preserves
the attachment without a picture; revocation/replacement detaches every
consumer of that camera. Wrong types and revoked sources are rejected.
Tests cover the original padded input, exact pixels and viewport, shared
snapshots, GC, revision, owner render-state transitions and cross-context
rejection.

Linux x86-64, NO_MEDIA + AGG: 14/14 selected CTest passed, including
SWF 10 rejection, SWF 11–12 with both engines and ASC modes, native shared
Camera/NetStream planes, legacy Video/Camera, CPU raster and desktop capture.
JIT StageVideo object runs: 45 native entries, zero fallbacks. Strict
C90 tutorial compiled independently and ran. Two further desktop ungranted-camera
tests passed (interpreter/JIT). No physical camera/GPU tested.

R10 remains open: negotiated color metadata, enhanced microphone/AEC,
hardware presentation and historical compatibility.

## 0.2656 — R10 · Source pan/zoom and colorSpace discovery boundary

[AS3 API](AVM2_STAGE_VIDEO.md#source-sampling) · [C89 source sampling](FVM_STAGE_VIDEO_SET_SAMPLING.md).
Independent pan and zoom axes are copied through the public host API and
the AVM2 Point properties. Nearest sampling selects the normalized crop
under the same viewport, including affine mapping; raw RGBA copies and
dimensions stay intact. Changes advance revision; invalid or repeated
values do not. Retirement/reset restores default sampling. colorSpaces
is a fresh typed empty vector for this unnegotiated CPU path, not a claim
of BT.601/BT.709 support.

Linux x86-64, NO_MEDIA + AGG: 13/13 selected CTest passed, including AS3
SWF 10 rejection and SWF 11–12 with both engines and ASC modes; distinct CPU
source pixels, axis crop, rotation, raw copy/revision, rollback and desktop
capture. Strict C90 tutorial compiled and ran. StageVideo object JIT runs:
39 native entries, zero fallbacks. No physical devices tested.

R10 remains open: camera, negotiated color metadata, enhanced microphone/AEC,
hardware presentation and historical compatibility.

## 0.2655 — R10 · Owner-bound StageVideo renderState

[Contract and AS3 source](AVM2_STAGE_VIDEO_EVENTS.md#owner-renderstate-delivery).
Cached managed handles receive initial and changed CPU snapshot availability
after Stage availability and before ordinary render. Only successfully
published frames report software; no accelerated flag or guessed color
space. Roots protect receivers across earlier callbacks; removed handles
are skipped. Decode and native attachment never invoke guest callbacks.
Frame/placement changes of the same state do not resend it; rapid attach
and detach changes coalesce at the owner boundary.

Linux x86-64, NO_MEDIA + AGG: 13/13 selected CTest passed, including
SWF 10 rejection, SWF 11–12 with both ASC optimizations and engines, native
planes/composition and desktop/offscreen capture. JIT StageVideo object runs:
34 native entries, zero fallbacks. No physical devices tested.

R10 remains open: camera, pan/zoom and color metadata, enhanced microphone/AEC,
hardware presentation and historical compatibility.

## 0.2654 — R10 · Managed StageVideo objects and desktop host integration

[API and samples](AVM2_STAGE_VIDEO.md).
FP10.2 adds Stage.stageVideos, typed vector snapshots and stable managed
StageVideo identities. The active handle provides copied Rectangle viewport,
signed depth, read-only presented dimensions and same-context NetStream
attachment/detachment. Pool shrink and movie reset retire handles without
reusing old identities; managed cache edges are traced by GC. Desktop and
offscreen players declare one CPU plane for SWF 11+, embedding still opts in.

Linux x86-64, NO_MEDIA + AGG: 8/8 StageVideo CTest passed, including
SWF 10 rejection and SWF 11–12 with both ASC optimizations and VM engines.
Four of these were rerun with a real compressed original ScreenVideo frame
attached from AS3; decoded RGBA, composite placement and guest dimensions
passed. 5/5 desktop/dummy and offscreen CTest passed, including source-built
SWF 11–12 testing initial availability-before-render and the default pool.
No physical device or GPU tested.

R10 remains open: automatic renderState events, camera, pan/zoom and color
metadata, enhanced microphone/AEC, hardware presentation and historical
compatibility; the current stageVideos path is a logical CPU presentation.

## 0.2651 — R10 · StageVideo event classes and owner availability

[API and example](AVM2_STAGE_VIDEO_EVENTS.md).
Adds FP10.2-gated StageVideoAvailabilityEvent, StageVideoEvent and
StageVideoAvailability constants, nullable typed payloads, native reflection
and shared event dispatch. The active Stage receives initial and changed
host plane availability at the owner presentation boundary; changes before
one boundary coalesce, and a nonzero count means logical host planes only.

Linux x86-64, NO_MEDIA + AGG: 8/8 selected CTest passed (ASC SWF 10
rejection, SWF 11–12 with both ASC optimizations and engines; gesture,
AUTO cursor and native planes/composition regressions); 4/4 desktop/dummy
and offscreen capture CTest passed. Four separately source-built
StageRender/StageFrameRate runs passed in both VM engines. JIT StageVideo
runs reported 7 native entries and zero fallbacks. No physical GPU or
media device tested.

R10 remains open: guest StageVideo/stageVideos and attachment, automatic
renderState notifications, camera, enhanced microphone/AEC and hardware
presentation. This is not a full historical StageVideo implementation.

## 0.2650 — R10 · CPU composition of native StageVideo planes

[Contract](FVM_STAGE_VIDEO_COMPOSITE.md) · [Native planes](STAGE_VIDEO_PLANES.md).
The owner can composite current snapshots before ordinary display-list rendering;
the desktop player clears the background, renders video, then the ordinary scene.
Stable depth/index order, nearest sampling with straight alpha, affine size,
rotation/shear, clipping and preflight before any raster write. No extra
decoder, guest pixel access, permission, allocation or VM execution.

Local Linux x86-64, NO_MEDIA + AGG: 9/9 selected CTest passed, including
a real decoded ScreenVideo plane, deterministic overlap/padding/alpha tests,
ordinary display-list foreground, and desktop/dummy and offscreen capture
in interpreter and JIT. The C90 embedding example also passed strict compilation
and execution. Hardware presentation and physical devices were not tested.

R10 remains open: AS3 StageVideo class/events and stageVideos, camera attachment,
hardware/other backends, enhanced microphone and historical compatibility.

## 0.2649 — R10 · Target-sensitive AVM2 AUTO cursor

[Resolver C API](FVM_INPUT_RESOLVE_CURSOR.md) and [SDL presentation](AVM2_CURSOR_SDL.md).
The current Stage hit target and attached ancestors select ARROW, HAND
or IBEAM without dispatching input or changing the requested Mouse.cursor.
The nearest button-like ancestor controls useHandCursor; input and selectable
text are supported. Explicit and custom requests keep their previous meaning.
SDL resolves on the owner thread from the last published Stage coordinates.

Local Linux x86-64: original AS3 button and selectable/input text movies
passed with and without ASC optimization in interpreter and native JIT
(11 and 6 native entries respectively, no fallback); the button test also
passed in the no-font profile. The SDL dummy driver verifies the unavailable
shape capability, not actual cursor presentation. Physical devices, positive
SDL X11/Wayland and historical player equivalence remain unverified.

R10 remains open: StageVideo API/events and composition, enhanced microphone, physical devices,
AVM1/other backends and exact historical cursor/error behavior.

## 0.2648 — R10 · Native StageVideo source planes

[Contract](STAGE_VIDEO_PLANES.md) · [C90 tutorial](../examples/embedding/stage_video/README.md).
A host declares up to four planes with stage-pixel rectangles and depth.
One retained snapshot per attached NetStream follows the existing due-frame
boundary, not speculative decoder output. Context GC roots, separate copy
revisions, redraw, track toggling, close and movie replacement are covered by
generated ScreenVideo and AVC regressions; the latter also drives actual
AS3 interpreter and JIT entry points. No new decoder or permissions.

R10 remains open: AS3 StageVideo class/events and stage composition, camera
sources, hardware paths, enhanced microphone and physical device verification.

## 0.2647 — R10 · Native animated SDL cursors

[Contract and tests](AVM2_CURSOR_SDL.md). Real SDL color objects from the
shared RGBA8 C API, a single lease for standard and custom shapes.
Hotspot, animation, SDL tick wrap, cursor wait deadline independent of
movie FPS/host pause, replacement and lease restoration on focus loss.
The adapter retains no VM pointers. A source AS3 movie checks both
host declarations before its first frame.

R10 remains open: target-specific AUTO, StageVideo, enhanced microphone,
physical devices and other window backends. X11/Xvfb is not a physical device.

## 0.2646 — R10 · MouseCursorData and AS3 registration

FP10.2 admits managed data, frameRate and hotSpot properties and
register/unregister through the shared native C API. BitmapData pixels
are copied at registration, independent of later mutation and GC.
Declaring profile and failed replacement are covered.
[Contract](AVM2_CURSOR_DATA.md) · [Tutorial](../examples/actionscript/swf11_mouse_cursor_data/README.md).

R10 remains open: SDL raster/animation, AUTO by target, StageVideo,
enhanced microphone, physical devices and exact historical error edges.

## 0.2645 — R10 · Custom cursor snapshot registry

Copied RGBA8 frames, counted UTF-8/WTF-8 names, snapshot revisions,
independent contexts, bounded budget and native capability declaration;
Mouse.cursor on FP10.2+ selects host-registered names. Exact nullable
Vector.<BitmapData> prepares MouseCursorData. Both engines use the common
C API with no escaped GC pointers. SDL still renders standard shapes.
[Contract](AVM2_CURSOR_IMAGE.md) · [C90](../examples/embedding/cursor_image/README.md).

R10 remains open: MouseCursorData, AS3 registration, SDL raster/animation,
target-specific AUTO, StageVideo, enhanced microphone and physical devices.

[CI 52105426366](https://github.com/bhgv/flashVM/actions/runs/52105426366): 28/28 CTest per architecture, 192 AS3 cases, C90, SDL X11 and dummy, native JIT without fallback, CMake 3.10.3. [Commit a72c8d46](https://github.com/bhgv/flashVM/commit/a72c8d4626a1db38ab7271fcdd6d1080a9a9f1ce) in master.

## 0.2644 — R10 · SDL standard shape presentation

The context request is applied on the SDL owner thread with actual mouse
focus. Native shapes belong to each window; the single global cursor
lease transfers between windows and ends on AUTO, focus loss, background
or close. Capability is declared before the first movie advance. X11/Xvfb
checks actual SDL objects; original AS3 exercises both engines and the
X11/dummy host declarations. File/network policy is unchanged.
[Contract](AVM2_CURSOR_SDL.md).

R10 remains open: MouseCursorData, target-specific AUTO, StageVideo,
enhanced microphone and physical-device tests.

[CI 52103761628](https://github.com/bhgv/flashVM/actions/runs/52103761628): 6/6 CTest and 192 source AS3 cases per architecture, real SDL X11 and dummy, JIT without fallback, CMake 3.10.3 on both. [Commit de9e6021](https://github.com/bhgv/flashVM/commit/de9e6021ccd05bc18f3f1d7c76cd92e2a3610bf0) verified in master.

## 0.2643 — R10 · Standard cursor requests

MouseCursor and Mouse.cursor are admitted from profile 10.0. Shape,
visibility and persistent pointer capability are separate context C API
state. supportsCursor from 10.1 reports the host declaration;
supportsNativeCursor from 10.2 is false for now. Member admission follows
the calling plan; an invalid shape leaves the request unchanged. Source
AS3 tests use both engines; C90 demonstrates independent contexts
without window SDKs.
[Contract](AVM2_MOUSE_CURSOR.md) · [AS3](../examples/actionscript/swf10_mouse_cursor/README.md) · [C](../examples/embedding/cursor_state/README.md).

R10 is open: SDL application, automatic shape selection by target,
MouseCursorData, custom registration/animation, StageVideo and enhanced microphone.

[CI 52100794910](https://github.com/bhgv/flashVM/actions/runs/52100794910): 12/12 CTest and 192 source AS3 cases on each architecture; ARM64 CMake 3.10.3, real JIT without fallback. [Commit 0a365ea4](https://github.com/bhgv/flashVM/commit/0a365ea4f0a694fd48ee670e6c205f0d643fd2c9).

## 0.2642 — R10 · SWF 11/12 containers and FP10.2/10.3 levels

FWS/CWS 11/12 admit the existing verified AVM2 subset. The declaring
container caps the native-name profile; AUTO for SWF 10 remains 10.0,
for 11/12 it selects 10.2/10.3. One static/reflection gate preserves
independent plans. ABI 4 is unchanged. Regressions: 192 independent
plan combinations, 384 real AS3 FWS/CWS cases in both engines; rejected
SWF 13 and truncated CWS leave the active root unchanged.
[API](AVM2_API_PROFILE.md) · [C](../examples/embedding/avm2_api_profile/README.md) · [AS3](../examples/actionscript/swf10_api_profile/README.md).

[CI 52096639549](https://github.com/bhgv/flashVM/actions/runs/52096639549): 337 passed CTest on each x86-64/ARM64, one worker_domains skip each; 384 source AS3 cases and 192 plan combinations, native JIT and ARM64 CMake 3.10.3. [Commit 807090ca](https://github.com/bhgv/flashVM/commit/807090ca02fc362c554554ee5290cb28308e7622) verified in master.

R10 remains open: new StageVideo, MouseCursorData, enhanced microphone
and actual host adapters. AVM1 admission is not extended.

## 0.2641 — R09 · Progressive H.264 (AVC) through the pinned MEDIA SDK

FLV codec 7 uses the shared native NetStream path and validates avcC, signed
composition and length-prefixed units before the SDK. Decode in DTS order,
present the actual decoded PTS, drain delayed B pictures at EOF and seek by
IDR presentation timestamps. The source-built fixture and AS3 movie exercise
both engines, partial delivery, render and NO_MEDIA rejection.
[Guide](FLV_AVC_PLAYBACK.md) · [Tutorial](../examples/actionscript/swf10_avc_playback/README.md).

[CI 52094500704](https://github.com/bhgv/flashVM/actions/runs/52094500704): x86-64/ARM64 6/6 CTest, 12 frames and 11 native JIT entries with zero fallback on each (both ASC modes), NO_MEDIA; ARM64 CMake 3.10.3. [Commit 18e620ab](https://github.com/bhgv/flashVM/commit/18e620ab0ef008974e70e4067c54069e3dd9f615) verified in master.

R09 remains open: changing AVC configuration, MP4-specific NetStream support,
historical temporal parity, physical touch/audio/video and hardware backends.

## 0.2640 — R09 · Explicit host gestures and declared capabilities

The [C API](AVM2_GESTURE_EVENTS.md) injects six recognized gesture kinds,
synchronously or as copied entries in the existing FIFO. Capability masks
are independent per context; Multitouch.supportedGestures returns a detached
exact String vector or null. Both gesture anchor and second tap point
are mapped through the shared scene input path. [AS3 example](../examples/actionscript/swf10_host_gestures/README.md)
and [C90 example](../examples/embedding/host_gestures/README.md).
The old host gesture-to-mouse mapper remains separate.

R09 remains open: automatic device routing/recognition, hardware acceptance,
remaining milestone APIs, and historical/platform comparisons.

## 0.2639 — R08/R09 · String and nested String vectors

Exact specialization identities, nullable string defaults, coercion,
collection operations, reflection and GC use the existing shared Vector path.
AMF3 object-vector names use the registered String/Object alias; selected
FP9 is rejected even in SWF10. Test exact independent wire bytes and shared
identity, and run source-built [String-vector tutorial](../examples/actionscript/swf10_string_vectors/README.md).
Unregistered String vectors decode as Object vectors. Nested typed
vectors and unknown aliases remain incomplete in AMF3.

## 0.2638 — R09 · Native script-created gesture events

FP10.1: GestureEvent, GesturePhase, TransformGestureEvent and
PressAndTapGestureEvent. Shared fields, constructors, inheritance, clone,
two positions and the common display-event path. [Contract](AVM2_GESTURE_EVENTS.md),
[source example](../examples/actionscript/swf10_gesture_events/README.md),
and bilingual IDE help. Tests cover earlier profiles, both engines and GC.

R09 remains open: host-recognized gesture delivery, capability reporting,
device routing, physical acceptance and remaining milestone tasks.

## 0.2637 — R09 · Multitouch capabilities and requested mode

The FP10.1/SWF10 profile admits Multitouch and MultitouchInputMode.
Four C API calls and AS3 share context state; the host declares contact
capacity, initially 0, and the default mode is gesture.
[AS3 tutorial](../examples/actionscript/swf10_multitouch/README.md) /
[C90 tutorial](../examples/embedding/touch_input/README.md) and
[contract](AVM2_MULTITOUCH.md). Source-built tests cover two live contexts,
mode, errors, reflection, SWF 9, GC and both engines.

R09 remains open: gesture events, automatic device input translation,
hardware acceptance and the remaining work of the milestone.

## 0.2636 — R09 · TouchEvent contacts in the existing input FIFO

The [common queue](INPUT_QUEUE.md) copies phase and contact by value,
alongside mouse, keyboard, wheel and recognized gestures; it reuses the
existing budget, cancellation and synchronous dispatcher. A real SWF
regression checks order, snapshot independence, capacity, failed-entry
consumption, GC, callback entry-batch bounds and both engines.
Disambiguate the new raw-event constants as [FVM_TOUCH_EVENT_BEGIN](../include/flashvm/touch.h#L14)/MOVE/END/TAP
from existing [FVM_TouchAction](../include/flashvm/gesture_recognizer.h#L17) without changing numeric values.
The C90 tutorial demonstrates immediate and deferred input with a checked
source-built SWF in the build directory.
R09 remains open: Multitouch, gesture events and hardware acceptance.

## 0.2635 — R09 · Explicit host TouchEvent delivery

The separate FP10.1/SWF10 profile admits TouchEvent statically and through
reflection. The [C API](AVM2_TOUCH_EVENT.md) accepts an explicit contact
snapshot with ID, primary flag, stage coordinates, size and pressure.
Shared event delivery resolves the target, transforms local coordinates
and traverses ancestors without modifying the mouse state. AS3 exercises
construction, clone, fields, two contacts, scaled targets, bubbling and redraw.
[AS3](../examples/actionscript/swf10_touch/README.md) /
[C90](../examples/embedding/touch_input/README.md).
R09 remains open: Multitouch, gestures, queued input, physical devices
and automatic phase generation are not implemented in this slice.

## 0.2634 — R02/R09 · API name profile independent of the SWF container

The [C interface](AVM2_API_PROFILE.md) retains the request in the context,
verified plan and worker copy. Static and reflective native names use one
gate. AUTO preserves existing admission; selecting catalogue 9 for SWF 10
does not alter container admission. The 10.1 selection is distinct, but its
implemented catalogue still equals 10.0. [AS3 tutorial](../examples/actionscript/swf10_api_profile/README.md),
[C90 tutorial](../examples/embedding/avm2_api_profile/README.md) and
regressions exercise both engines, mixed plans and worker replay.
R02/R09 remain open: member versioning, the full 10.1 catalogue and external
mixed-version libraries are not accepted yet. Access policy is unchanged.

## 0.2633 — R08 · Pixel Bender boolean ANY/ALL reductions

The common typed C90 decoder/executor admits 0x3d/0x3e for two to four
canonical int-bank bool cells and one explicit destination lane. Validate
initialized swizzles and every operand even after the truth value is decided;
an aliased destination is not written until all cells are checked.
[C regression](../tests/pbj_integer.c) adds 56 truth-table cases and 12
rejection checks; the [C tutorial](../examples/embedding/pbj_number/README.md)
and [SWF tutorial](../examples/actionscript/swf10_shader_number/README.md)
verify repeated execution and output atomicity. No historical equivalence
claim for raw noncanonical cells or other mask forms; vector comparisons remain open.

## 0.2632 — R08 · Mixed-face and paint bidi wrapping

Mixed layout uses absolute full-source spans and resolved levels of the
current paragraph. Detached snapshots choose paint by the original glyph
cluster bytes, grouping real paths in visual order.
[BidiMovie](../examples/actionscript/swf10_font_metrics/BidiMovie.as) and
[C regression](../tests/avm2_fte_bidi_checks.hpp) check 20/10 px faces,
a red hyphen between green paths, advances, indices and actual pixels
after GC. Two logical spans produce three visual paint records. Public
C ABI is unchanged. All group fonts must be available during composition.
Complex bidi/tab/justification policies, historical metrics, atom order
and caret parity remain open.

## 0.2631 — R08 · FTE wrapping with full bidi paragraph context

Single-face layout now resolves the entire current paragraph but
shapes only one line, retaining original byte indices at its own width.
Starts inside UTF-8, a grapheme or CRLF are rejected. Atom snapshots
use absolute indices; hard separators are consumed without atoms.
New [C++98](../tests/text_layout_line_at.cpp) and
[SWF](../examples/actionscript/swf10_font_metrics/BidiMovie.as) checks
cover a neutral hyphen following a wrap, changing width, two paragraphs
and independent snapshot ownership. Public C ABI is unchanged.
Mixed-face bidi wrapping, tabs and justification with nonzero levels,
historical atom ordering and exact caret semantics remain open.

## 0.2630 — R08 · Bidirectional FTE complete paragraphs

The shared FriBidi/HarfBuzz layout supplies visual glyph order and
embedding levels instead of assuming LTR. The detached atom table and
managed numeric rows retain actual levels, logical UTF-16 ranges, visual
pen positions and the direction-sensitive word boundary on the left.
A base level of 1 uses the same composer with RTL direction. Complete
one-line paragraphs with no tabs/justification are admitted; wrapped
bidi needs full paragraph context across calls and is still refused.
The [new source-only SWF](../examples/actionscript/swf10_font_metrics/BidiMovie.as)
and [C regression](../tests/avm2_fte_bidi_checks.hpp) check mixed levels,
logical ranges, visual hit tests, chain rollback and actual contour pixels
after GC. The fixture font gains two codepoint mappings to existing
original shapes, not a binary resource. The optional source CTest runs
both ASC variants and execution modes. Historical ordering and caret
equivalence remain open. Local executor remains unavailable.

## 0.2629 — R08 · Canonical boolean XOR and B2I instructions

The private typed C90 decoder and evaluator now admit XOR and B2I
for canonical bool cells in the int bank. Each supports scalar and vector
masks, initialized reads and overlapping source/destination with snapshot
semantics. The C regression covers the full XOR truth table, bank errors,
aliased swizzles and late lane failure without partial publication.
The [numeric C tutorial](../examples/embedding/pbj_number/README.md)
converts the comparison result via B2I; the
[SWF 10 ShaderJob tutorial](../examples/actionscript/swf10_shader_number/README.md)
exercises changed uniform values and target preservation. The public ABI is
unchanged. Historical noncanonical XOR/B2I and vector reductions remain
open; this is a documented finite CPU profile. The local executor remains
offline; native CI validates the candidate.

## 0.2628 — R08 · Immutable PBJ directory summary

The directory fill pass retains the last output index and IF/SELECT
bank-check result; the existing queries are O(1) without extra traversal.
Structural parsing still admits invalid bank combinations and a refused
fill never publishes partial state. The regression checks last wire-order
output rather than register order, invalid SELECT followed by valid IF,
independent immutable copies, missing output and refusal after summary
preparation. Extended [contracts](FVM_PBJ_LAST_OUTPUT.md) and the
[C90 tutorial](../examples/embedding/pbj_prepare/README.md).
ABI, preparation visit counts and work-budget boundaries are unchanged.
The local executor disconnected; CI validates the exact source candidate,
including real SWF execution in interpreter and ARM64 native JIT.

## 0.2627 — R08 · Detached raster C ABI with preparation and work polling

The [new entry](FVM_MOVIE_RASTER_DRAW_SHADER_WORK_POLL.md) accepts two
independent callbacks sharing borrowed host state: before a PBJ record
or operation and before a sample with its decoded plan operation count.
Both replay contracts share atomic frame staging; the old entry is
unchanged. A two-layer regression checks second-layer compile refusal,
last-sample retry, earlier completed cache reuse, zero calls on a
completed cache hit, exact colors/work and row padding, and both
optional callbacks independently. The [C90 tutorial](../examples/embedding/movie_raster_poll/README.md)
extends the real source-built AS3 movie with preparation refusal and
retry: 16 preparation visits and three samples of one operation each.
Replay remains usable after destruction of the VM; GPU and other
painting stages are outside these callbacks.
Local CMake 3.10.3: all three affected CTest entries passed, including
both ASC optimization variants and three native JIT entries in each;
strict C90/C++98 header and C90 example syntax checks passed.

## 0.2626 — R08 · Transactional PBJ preparation and shared work budget

The [C90 preparation API](PBJ_PREPARE_POLL.md) adds two optional polled
entries for both structural scans and numeric compile/padding passes. A
refusal releases unpublished decoder/plan and branch snapshots, preserves
all caller outputs and returns the exact result. The public sample-only
raster poll is unchanged. The shared owner budget now charges each visited
record/operation and the same static operation count per output sample in
ShaderGrid and detached-layer compositing. ShaderData, snapshots and the
capture/getter path use the identical decoder preparation adapter. Split
getter reconstruction from the overlong layer adapter.
The [new C90 tutorial](../examples/embedding/pbj_prepare/README.md) cancels
then retries an original program. Local CMake 3.10.3: 10/10 affected
CTest, 19 strict C90 ASan/UBSan tests (local leak detection unavailable),
C90 and C++98 public headers; 26 ASC variants of 13 original movies in interpreter and native JIT. Native layer test checks exact 33-unit total
and no publication at limit 32. The GPU and historical geometry, and
polling within an individual record/copy or other raster operations remain open.

## 0.2625 — R08 · Source-built raster example registered in CTest

The ordinary CTest suite registers the polled raster example without
arguments if ASC is not configured. This now explicitly skips with exit
77 rather than failing on the missing source-built movie. Configure
`FVM_RUFFLE_ASC_ROOT` to compile the original AS3 twice and check the
pixel/callback oracle through the same C90 target in interpreter and JIT
mode. Actual x86-64 CMake 3.10.3 ran both cases: explicit skip without
ASC, real pass with ASC (3 native entries per variant). The example is
compiled as strict C90; no new runtime/build dependency or binary fixture.

## 0.2624 — R08 · Public detached raster polling and atomic frame publication

The [public C90 raster API](FVM_MOVIE_RASTER_DRAW_SHADER_POLL.md) exposes the
opaque capture/draw/destroy lifecycle and a polled whole-frame transaction.
The shared PBJ callback propagates through nested groups and masks; refusal
cannot be suppressed by an optional cache/tile retry. Synchronous owner
compositing uses the existing execution-work and worker-stop budget.
The [C90 example](../examples/embedding/movie_raster_poll/README.md)
builds an original AS3 SWF temporarily, captures in both engines, destroys
the VM, refuses the final sample and retries with pixel/padding checks.
Local CMake 3.10.3, C90/C++98 declarations, native poll/cache/budget tests,
both ASC optimization modes with 3 JIT entries each, and previous layer
regressions passed. Only real CPU PBJ sample work is polled; other draws,
plan compilation, GPU and historical compatibility remain open.

## 0.2623 — R08 · Retained additional ShaderInput snapshots for display layers

The [scene setter](PBJ_SHADER_LAYER.md) now uses the same input snapshot
adapter as ShaderJob, binds the first declared RGBA source, and copies
the remaining BitmapData, little-endian ByteArray or Number Vector cells
in wire order. The optional portable graph block stores dimensions and
exact LE binary32 cells within the existing aggregate 32 KiB bound.
The typed getter restores independent LE ByteArrays; missing and invalid
bindings reject before publishing a replacement. The [AS3 tutorial](../examples/actionscript/swf10_shader_filter_layer_textures/README.md)
verifies assignment timing, independent getters, reassignment, missing
input, zero border and GC. Local CMake 3.10.3, both ASC variants and
interpreter/JIT (20 native entries each optimized/unoptimized) passed,
as did native record, raster, ShaderGrid and ShaderJob tests. GPU,
historical geometry and cancellation remain open; R08 is not complete.
Global help: 8130 original documents, 9768 language views, 11086 reachable
pages (inherited untranslated EN=21, RU=1090).

## 0.2622 — R08 · Additional native PBJ layer textures

The [C binding set](FVM_PBJ_FILTER_TEXTURE_SET_INIT.md) validates all declared
nonprimary wire indices and exact packed shapes without allocation.
The [callback](FVM_PBJ_FILTER_TEXTURE_SET_SAMPLE.md) uses the common zero-border
sampler. Native display records own their additional float textures and
charge all cells to recording and exact cache inputs. The [C tutorial](../examples/embedding/pbj_filter_textures/README.md)
and regressions cover missing/duplicate bindings, source selection, refusal,
cache changes and payload charge. The AS3 owner snapshot remains single-source;
capturing additional ShaderInput objects is the next step.

## 0.2621 — R08 · Managed DisplayObject ShaderFilter assignment

The [scene adapter](PBJ_SHADER_LAYER.md) admits the single-primary texture
profile on the owner thread, stores only copied executable fields, and
reconstructs independent typed getters. A mixed ordered list is published
once; an invalid shader leaves it intact. The [AS3 tutorial](../examples/actionscript/swf10_shader_filter_layer/README.md)
checks signed edges, actual source sampling, getter edits, reassignments and
GC between ticks in interpreter and native JIT. Native tests verify portable
record round-trip, malformed coordinate/index and aggregate payload bound.
[Corrected validation](https://github.com/bhgv/flashVM/actions/runs/52053269521)
passed on ARM64 and x86-64; the permanent workflow edit was deferred (L166a).
Retained additional textures, historical geometry and GPU remain open.

## 0.2620 — R08 · Detached ShaderFilter layer in the native renderer

The [native PBJ layer](PBJ_SHADER_LAYER.md) retains program bytes, numbers,
texture index and margins without VM references. The recorder accounts for
their storage and full cache key; raster replay preserves the complete
offscreen source and replaces the isolated plane via the common C90 filter
on success. The [C++98 tutorial](../examples/embedding/pbj_shader_layer/README.md)
and regression cover offscreen input, crop, padding, budget refusal and cache
identity. Initial native one-texture nonzero-alpha bounds profile; managed
DisplayObject.filters assignment, layer extra textures, VM cancellation
and historical geometry remain open.

## 0.2619 — R08 · Independent native PBJ raster filter execution

[fvm_pbj_filter_render_rgba8](FVM_PBJ_FILTER_RENDER_RGBA8.md) combines texture
snapshots, the extended grid and atomic clipped straight-RGBA8 publication
in one C90 call without managed references or hidden allocation. Accepts a
compiled plan, exact uniforms, explicit primary texture index, additional
sampler and work poll. The source-built [C tutorial](../examples/embedding/pbj_filter_render/README.md)
checks transparent expansion and preserved pitch padding. Native regression
checks overlapping rasters, extra texture, capacity failures and last-sample
cancellation. This is an independent raster layer service; retaining filters
on scene objects and replay integration remain open.

## 0.2618 — R08 · VM-independent pitched RGBA exchange for PBJ

The [texture snapshot C API](FVM_PBJ_RGBA8_TEXTURE.md) accepts a pitched
raster buffer; the [region publication C API](FVM_PBJ_FLOAT_RGBA8_REGION.md)
converts a clipped RGB/RGBA grid into the same raster type. Validate all
visible cells before the first write; preserve padding and uncovered pixels.
AVM2 ShaderInput/ShaderFilter shares this code in interpreter and JIT paths.
The [C tutorial](../examples/embedding/pbj_rgba/README.md) shows a pitched
round trip; tests cover capacity, overflow and atomic last-row rejection.
This prepares an independent layer filter; assigning ShaderFilter to a
scene object is not yet implemented.

## 0.2617 — R08 · Signed ShaderFilter output extensions

The whole-source [extended-grid C API](FVM_PBJ_FILTER_EXTENDED_GRID.md) preserves
source-local sample centers, computes the signed enlargement/crop and clips the
destination without overflow or allocation. The existing detached ShaderGrid
executes the extended positive domain before atomic publication. Empty extents
are no-ops after plan/output admission; positive overflows reject. [C tutorial](../examples/embedding/pbj_filter/README.md)
and [AS3 tutorial](../examples/actionscript/swf10_shader_filter_apply/README.md)
exercise asymmetric edges, clipping, negative/empty extents and shifted in-place
application. Explicit finite CPU profile, not independently certified historical
placement. Nonzero sourceRect origin, scene filtering and GPU parity remain open.

## 0.2616 — R08 · Projective Shader interoperability probes

The existing projective Shader path is now explicitly exercised with indexed
triangles without UVT, non-hinted screen-space strokes and hairlines, and
color/alpha offsets on visible and hidden geometry. The [source tutorial](../examples/actionscript/swf10_shader_projective/README.md)
retains the independent pixel expectations in both execution modes and ASC
optimization settings. The [C90 mapped-grid tutorial](../examples/embedding/pbj_affine_grid/README.md)
demonstrates independent mask storage and absolute resume across a hidden sample.
No new execution engine or historical UVT compatibility claim.

## 0.2615 — R08 · Projective retained CPU Shader paint

The [mapped grid C ABI](FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.md) runs bounded
absolute intervals with external coordinate mapping, hidden-sample visibility,
cancellation and transactional per-sample output. Projective Shader fill and
supported projected stroke outlines use the same detached execution and
existing inverse paint map. Source-only [two-movie tutorial](../examples/actionscript/swf10_shader_projective/README.md)
checks independent pixel probes for direct Stage and detached replay, masks,
filtered layers, near-plane crossing and GC, in both execution engines and ASC
optimization settings. Explicit UVT mesh shaders, GPU, cache/print and full
historical parity remain open. R08 continues.

## 0.2614 — R08 · Affine CPU Shader paint

New [affine grid C API](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md)
shares the sample traversal with ShaderJob and ShaderFilter.
[GraphicsShaderFill, beginShaderFill and lineShaderStyle](AVM2_SWF10_GRAPHICS_SHADER_FILL.md)
now capture finite RGB/RGBA paint through one [C ABI](FVM_GRAPHICS_CLIP_SHADER_FILL.md).
Direct and transactional records, nested strokes, inverse affine coordinates,
live texture pixels and GC, detached BitmapData.draw, error rollback, SWF9
reflection/read/call gates are tested with source-generated SWF in both modes.
[AS3 tutorial](../examples/actionscript/swf10_graphics_shader_fill/README.md) ·
[C90 tutorial](../examples/embedding/pbj_affine_grid/README.md).
GPU, perspective/explicit UVT, cache/print and full historical parity remain open.

## 0.2613 — R08 · Historical PBJ control banks and selected output

The [explicit numerical profile](FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.md)
zeroes only the last selected result at sample entry for ShaderJob and ShaderFilter.
Legacy C constructors and arbitrary temporary reads remain strict.
[Control-bank checking](FVM_PBJ_VALIDATE_CONTROL_BANKS.md) rejects float conditions
and mixed SELECT banks at ShaderData creation before descriptor publication.
Historical IF checks any nonzero integer; SELECT checks exactly one;
wide conditions use the first swizzle lane. The native regression can read 14
original reference PBJ files from the pinned external fixture checkout.
[Native test](../tests/pbj_player10.c) · [C tutorial](../examples/embedding/pbj_player10/README.md)
· [AS3 tutorial](../examples/actionscript/swf10_shader_control/README.md).
No reference binaries are committed. Nonfinite arithmetic, arbitrary temporary
initialization, full historical GPU and corpus acceptance remain open. R08 continues.

## 0.2612 — R08 · Cooperative ShaderJob lifecycle

The [owner queue](../src/avm2/shader_job_async.cpp) snapshots the job before
returning from start(false) or start(), advances one maximum-64-sample slice
on a frame or explicit timer poll, and delivers typed ShaderEvent.COMPLETE
only after atomic publication. Incomplete jobs move to the tail; cancellation,
failure, reset and teardown drop the receiver and original target pins.
Queued staging reserves the existing memory budget collectively. Both
synchronous and queued jobs share the same prepared run and C90 range API.
[Reference](AVM2_SWF10_SHADER_JOB.md) · [AS3 tutorial](../examples/actionscript/swf10_shader_async/README.md)
· [Native owner, GC, cancellation, failure, reservation and teardown test](../tests/avm2_shader_job_async.cpp).
Independent worker/GPU, historical error-event delivery and exact timing
remain open; R08 is not complete.

## 0.2611 — R08 · Bounded grid ranges and detached execution

The new [fvm_pbj_number_grid_run_range](FVM_PBJ_NUMBER_GRID_RUN_RANGE.md)
is the same C90 traversal with exact first/count bounds, absolute sample
and output indices, and one input snapshot per call. It supports textures,
mixed numeric plans, cancellation, empty intervals and transactional
per-sample failure. Independent intervals reproduce the whole grid,
including cross-row coordinates. The [C tutorial](../examples/embedding/pbj_grid/README.md)
demonstrates resume without an intermediate output copy.

ShaderGrid now transfers plan ownership into a [detached native execution](../src/avm2/shader_grid_execution.cpp)
with copied uniforms, texture snapshots and private output. Synchronous
ShaderJob and ShaderFilter use 64-sample slices under the same work budget.
The [new C++ regression](../tests/avm2_shader_grid_execution.cpp) changes
the managed source after preparation, collects original managed objects,
resumes after another GC, and confirms the snapshot and one-time output
transfer. The expanded [AS3 texture tutorial](../examples/actionscript/swf10_shader_texture/README.md)
tests 150 samples across slice boundaries and an RCP error at sample 70;
the target remains unchanged and a corrected rerun succeeds. 62 native
JIT entries per ASC mode, both modes pass. No AS scheduler or async event
delivery is claimed yet; next work is the owner-managed job queue and
event/cancel lifecycle.

[0.2610 native and publication checks](https://github.com/bhgv/flashVM/actions/runs/52036509908)
passed, including all four original output-channel fixtures, ARM64
CMake 3.10.3 and all strict C90 sanitizer suites. Verified
[master 1390c5b09](https://github.com/bhgv/flashVM/commit/1390c5b09569415286db6c7aeb3f1ec570511d9b).
No binary outputs tracked.

## 0.2610 — R08 · Historical scalar PBJ output channels

The common C90 [padding analysis](../src/capi/pbj_float_padding.c)
recognizes synthetic zero padding when the program is an independent
scalar float instruction stream. A forward provenance scan and backward
read-before-overwrite proof identify only unread padding-derived results.
A genuine arithmetic error in such a lane becomes zero; a real operand,
later read, published padded channel or callback failure remains an error.
Vector reductions, matrix or typed operations and control flow disable
the proof. No public ABI or separate JIT implementation is needed.

All four original historical [output-channel shaders](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_shaderjob_output_channels)
match their two-row numeric grid on the shared C plan. The
[source-built AS3 texture example](../examples/actionscript/swf10_shader_texture/README.md)
checks 24 cells on both raw targets and real failure rollback; 51 genuine
JIT entries per ASC mode, both modes pass. All 15 strict C90 ASan/UBSan
suites pass locally (LSan disabled). No new binary is tracked.
[Sampled plan](PBJ_SAMPLE_PLAN.md) · [C tutorial](../examples/embedding/pbj_sample_plan/README.md).

0.2609 passed the native ARM64 and strict sanitizer tests in
[52035371375](https://github.com/bhgv/flashVM/actions/runs/52035371375);
the publication guard detected independent DesktopIDE menu commit
a5f9d415f. Rebased unchanged source diff and published in
[52036021503](https://github.com/bhgv/flashVM/actions/runs/52036021503):
[canonical master](https://github.com/bhgv/flashVM/commit/a6d593eb6724564312147b4cbbd985fa5a3366ce).
No force or unrelated overwrite. Async ShaderJob, general nonfinite
semantics and historical GPU/texture-edge precision remain open.

## 0.2609 — R08 · Managed ShaderEvent and wide PBJ sample masks

The native [ShaderEvent class](AVM2_SWF10_SHADER_EVENT.md) shares the Event
constructor, typed field access, clone, formatter, and dispatcher with
other payload classes. It exposes COMPLETE and three separately writable
GC-traced references. Dynamic type failure raises TypeError #1034 without
replacing the stored object; no automatic event is emitted by synchronous
ShaderJob. The [source tutorial](../examples/actionscript/swf10_shader_event/README.md)
checks two owner ticks with host GC and typed cancellation on ShaderJob.
SWF 9 reflection rejects this SWF 10 definition; older payload and audio
event regressions pass.

The [shared sampled plan](PBJ_SAMPLE_PLAN.md) admits a full RGBA destination
for 1–3 declared texture channels. Callbacks still request only the
declared count, and padded CPU lanes are zero. A narrow float input with
a full RGBA declaration consumes its actual width and initializes the
remaining claimed lanes to zero. Public output counts are unchanged.
Three original [historical programs](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_shaderjob_output_channels)
(float2/3/4) match all cells of a two-row grid; float1's full-width
division by padded zero lanes still fails the finite profile. The
[source-built variant](../examples/actionscript/swf10_shader_texture/README.md)
uses an R broadcast and verifies every cell of Vector and ByteArray
targets for all four arities. GPU padding/precision, dead-lane
nonfinite semantics and actual async delivery remain open.

All 15 strict C90 ASan/UBSan suites pass locally (LSan disabled).
ShaderEvent: 7 genuine native entries in both ASC modes, zero
interpreter entries and fallbacks in JIT. Texture movie: 34 native
entries per ASC mode. No binary fixture is tracked. Previous 0.2608
ARM64 validation [52033450745](https://github.com/bhgv/flashVM/actions/runs/52033450745)
passed; [rebased publication 52034444653](https://github.com/bhgv/flashVM/actions/runs/52034444653)
preserved the independent QEMU timeout fix and verified the new master
tree. [0.2607 matrix](https://github.com/bhgv/flashVM/actions/runs/52032363136)
passed Linux socket/curl x86-64, ARM64, Windows and macOS with CMake 3.10.3.

## 0.2608 — R08 · Historical PBJ qualifiers and last output

The [typed descriptor API](PBJ_INFO.md) normalizes wire qualifier 2 to an
output and every other byte to an input while preserving raw record bytes.
All VM descriptor and C plan bindings use identical interpretation;
the new [last output query](FVM_PBJ_LAST_OUTPUT.md) distinguishes a
structurally valid input-only directory from a shader, and ShaderData
raises ArgumentError #2004 before publishing replacement data.
For multiple supported float outputs, the final declaration in wire order
sets output arity, regardless of register number. Previous output
declarations remain disjoint, uninitialized register claims; no
unsupported bank or implicit register read is admitted.

Evidence: [qualifier traces](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_param_qualifier/output.txt),
[missing output](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_no_out_param/output.txt),
[multiple outputs](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_multiple_out_params/output.txt).
Local original C source tests cover every byte, 255 alias executions,
float/matrix/exact mixed numeric bindings, missing and uninitialized
last output, overlap rejection and borrowed record lifetime. The independent
multiple-output PBJ fixture was read outside the checkout: all four
float cells matched. All 15 strict C90 ASan/UBSan suites passed locally
(LSan disabled), public header C++98. The 15 source-authored Shader
movies passed in both ASC modes and execution modes on CMake 3.10.3;
the [new declaration movie](../examples/actionscript/swf10_shader_declarations/README.md)
had 1058 native entries, zero interpreter entries and fallbacks in JIT.
[C tutorial](../examples/embedding/pbj_info/README.md).
No binary fixture is tracked. Full NOP, integer/matrix outputs, other
unverified malformed-input edge cases, async ShaderJob and GPU parity remain open.

## 0.2607 — R08 · Distinguish incomplete PBJ records and stabilize deadline tests

The [new diagnostic C API](FVM_PBJ_OPEN_DIAGNOSTIC.md) shares structural
decoding with [fvm_pbj_open](../include/flashvm/pbj.h#L70) and preserves its result, offset and ownership
contracts. ShaderData reports EOFError #2030 for incomplete known records
and the historical single-byte NOP case rather than ArgumentError #2004.
Empty, unsupported and otherwise invalid input retains the argument error.
Full NOP decoding, multiple outputs, nonstandard qualifiers and other
unverified malformed-input edge cases remain open. No shader or SWF binary
is tracked. [C tutorial](../examples/embedding/pbj_records/README.md) ·
[AS3 tutorial](../examples/actionscript/swf10_shader_data/README.md).

The old-CMake Windows build passed with Schannel and SDK identity, and
macOS passed with native TLS and Objective-C++ STT in
[52030527396](https://github.com/bhgv/flashVM/actions/runs/52030527396).
Adjust only the network test's deadline and playback rate to allow TLS
setup and still require cancellation of a stalled partial body before
the two-second server delay. No runtime timeout or protocol changes.
Local CMake 3.10.3: 24/24 real socket/RTMP/TLS tests, 14 Shader tutorials
with both ASC optimization choices and both execution modes (49 native
entries in ShaderData, zero interpreter entries). All 15 strict C90
ASan/UBSan suites passed locally (without LSan).

## 0.2606 — R08 · Historical PBJ instruction padding

The immutable [shared PBJ plan](PBJ_FLOAT_PLAN.md) now ignores only the
observed unused bytes in IF/ELSE/ENDIF, scalar SELECT and ordinary MOV.
The [historical trace](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_padding_bytes/output.txt)
supports this compatibility correction. Record framing, register bank and
lane validation, assignment and nested branch checks are unchanged;
the record API retains all raw bytes. Nonzero padding does not enter the
execution plan or affect either branch. No relaxation for matrix or other
unverified instruction encodings.
[C regressions](../tests/pbj_flow.c) · [C tutorial](../examples/embedding/pbj_flow/README.md)
· [AS3 tutorial](../examples/actionscript/swf10_shader_flow/README.md).

Local: 49 flow cases (24 additional, including the 22 historical padding
positions, combined padding and wrong condition bank); all 15 strict C90
ASan/UBSan suites (LSan disabled locally), 15/15 native PBJ CTest on actual
CMake 3.10.3, the C tutorial and 14 native Shader tutorials in both ASC modes.
New flow example has 44 native JIT entries, zero interpreter entries in
both builds. Historical malformed-data exception distinctions, multiple
output declarations, nonstandard qualifiers, remaining opcodes, asynchronous
ShaderJob and GPU parity remain open. No binary fixture is tracked.

## 0.2605 — R08 · Historical numeric parameter array handling

The [numeric uniform contract](PBJ_NUMBER_PLAN.md) now distinguishes a
missing cell, explicit nonnumeric value and replaced ShaderParameter.
The shared ShaderJob adapter truncates signed16-range int/bool numbers
toward zero, zero-pads short/sparse float, matrix and integer Arrays,
ignores excess cells, and recovers original metadata when a descriptor
is replaced or deleted. ShaderFilter snapshots retain holes. C90 host
numeric inputs remain exact signed32; no separate JIT implementation.
[Numeric example](../examples/actionscript/swf10_shader_number/README.md) ·
[Matrix example](../examples/actionscript/swf10_shader_matrix/README.md) ·
[Filter snapshot example](../examples/actionscript/swf10_shader_filter_snapshot/README.md).
Local real CMake 3.10.3, 14 Shader tutorials, both ASC modes, native
interpreter/JIT agree (21 native entries in the expanded numeric movie,
32 in the filter snapshot; zero in interpreter). Historical out-of-range,
nonfinite and null-value conversion, GPU precision and asynchronous jobs
remain open.

[Network CI 52029113204](https://github.com/bhgv/flashVM/actions/runs/52029113204):
all three Linux profiles passed, including ARM64 with actual CMake 3.10.3, and
[macOS](https://github.com/bhgv/flashVM/actions/runs/52029113204/job/160871001827)
built the TLS and Objective-C++ STT player and passed SDK identity and version.
Windows reached native code after the curl include fix, revealing two
mixed declarations in the Win32 caption menu. Move both declarations
to the C90 block head, retaining the exact call order and flags. Repeat
Windows acceptance; the latest local curl/media protocol tests passed 19/19,
15/15 PBJ CTest plus SDK identity, and the global help contains 8056 original
documents, 9694 language views and 10986 reachable pages with no stale source links.

## 0.2604 — R08 · Exact mixed numeric PBJ uniforms

The [numeric C90 plan](PBJ_NUMBER_PLAN.md) adds float/matrix and exact signed32
int/bool uniforms without rounding integer data through binary32. Independent
register banks, the same decoder, sample executor and grid, and the same
ShaderJob bridge serve interpreter and native JIT. Legacy float constructors
and runners reject integer inputs; AS3 admits the conservative exact signed16
numeric subset with wire defaults and transactional target publication.
[C regression](../tests/pbj_number.c) · [C tutorial](../examples/embedding/pbj_number/README.md)
· [AS3](../examples/actionscript/swf10_shader_number/README.md).
Local: 15 PBJ C suites under strict C90 ASan/UBSan (LSan disabled), 22 new
checks, linked C tutorial, native SWF 10 with 19 JIT entries and zero
interpreter entries in both ASC modes. Historical coercion, XOR, vector
comparisons and full GPU parity remain open.

Native CMake 3.10.3 CTest: 15/15 PBJ, all 14 Shader tutorials in both ASC
optimization modes (28 source-to-SWF runs in each VM mode).
[Network CI 52027907011](https://github.com/bhgv/flashVM/actions/runs/52027907011)
revealed a MinGW header diagnostic and the Apple SDL2 framework requirement.
Both build-description corrections keep strict C90 and actual strong/weak
framework semantics; all 20 framework expressions passed the local script
check. Native Windows/macOS reruns remain required.

## 0.2603 — Source network SDKs on CMake 3.10

The pinned AWS-LC, libcurl, librtmp and FFmpeg sources now build together on
CMake 3.10.3 without a newer generator or a system network/media SDK. The
curl build-description adapter is checked against the exact upstream hash;
codecs, transports, TLS trust and pins are unchanged. C90/C++98 remains the
VM baseline; the newer C header mode is confined to the two TLS bridges.
[Build and regression tutorial](../../external/NETWORK_BUILD.md) ·
[SDK identity probe](../frontend/tests/bundled_network_sdk.c).
Linux x86-64 on real CMake 3.10.3: 18/18 curl protocol regressions with
player-jit plus the linked-SDK probe; 19/19 curl tests with player-media
(including SDK identity); 24/24 native socket regressions with player-media. Both include interpreter and JIT, HTTPS and RTMPS. Direct
dependencies contain no system curl/TLS/RTMP/FFmpeg shared SDK.
The same CMake 3.10.3 player-media core passes the SWF 10 integer shader
trace in both ASC modes: 54 native JIT entries and zero in interpreter mode.
The version-specific CI workflow also defines ARM64, Windows and macOS
checks; their results are separate from local Linux acceptance.

## 0.2602 — R08 · Checked PBJ integer arithmetic and historical logic

The common [C90 plan](PBJ_FLOAT_PLAN.md) adds signed32 ADD/SUB/MUL/DIV/MOD/MIN/MAX and logical AND/OR, bitwise historical NOT, I2B preservation and B2F zero following the pinned reference. Division/remainder use unsigned magnitudes for portable signed truncation; signed32 overflow rejects without publication. All typed decoding/evaluation lives in [one module](../src/capi/pbj_float_typed.c). [C regression](../tests/pbj_integer.c) · [C tutorial](../examples/embedding/pbj_integer/README.md) · [AS3](../examples/actionscript/swf10_shader_integer/README.md). Local predecessor passed 32 cases in strict C90 ASan/UBSan before executor disconnection; reconstructed source candidate and both language tutorials are checked on CI before publication. Public int/bool uniforms, XOR, vector comparison, other conversions and historical GPU overflow remain open.

[CI 52023036944](https://github.com/bhgv/flashVM/actions/runs/52023036944) passed all four profiles and publication of [4fa55fc7](https://github.com/bhgv/flashVM/commit/4fa55fc7a6de341bd054db2ced50a00c1f90ba55): 27 PBJ C regressions/tutorials, SWF 9 rejection, SWF 10 with 54 native JIT entries and no interpreter entries on x86-64 with both ASC modes, 5 FTE, 18 AVM2, 217 text and 2 SDL tests in their corresponding profiles. Documentation: 8042 documents, 9680 views, 10968 reachable pages.

## 0.2601 — R08 · Structured PBJ control flow

The [C90 plan](PBJ_FLOAT_PLAN.md) executes forward IF/ELSE/ENDIF and SELECT with a scalar integer condition: IF tests nonzero, SELECT equality to one. Compilation validates both register banks on every path, intersects definite assignments at joins, and bounds nesting and instruction count. Skipped branches do not execute; failure in the chosen arm does not publish output. [C regression](../tests/pbj_flow.c) · [C tutorial](../examples/embedding/pbj_flow/README.md) · [AS3](../examples/actionscript/swf10_shader_flow/README.md). Locally 25 new cases and all 13 PBJ suites passed strict C90 and ASan/UBSan (local LSan disabled). Loops, general integer arithmetic, remaining logical operations and historical GPU precision remain open.

[CI 52021156051](https://github.com/bhgv/flashVM/actions/runs/52021156051) passed all four profiles and publication: 25/25 PBJ tests/tutorials, SWF 9 rejected, SWF 10 with 35 native JIT and zero interpreter entries on x86-64/ARM64 for both ASC modes; 5/5 FTE, 18/18 AVM2, 217/217 text tests in text-jit and 2/2 SDL in minimal-jit. Help 8,038 documents, 9,676 language views, 10,960 reachable pages, zero stale source links; 27 unchanged historical source-only exceptions. [Commit 960dba84](https://github.com/bhgv/flashVM/commit/960dba845bbeea1f024691178bae6e6650e26e9d) verified in master.

## 0.2600 — R08 · Typed PBJ temporary registers

The common [C90 plan](PBJ_FLOAT_PLAN.md) adds an independent signed32 bank, LOAD/MOV, FLOAT_INT, INT_FLOAT, FLOAT_BOOL and scalar EQ/NE/LT/LE writing i0.r. Public cells remain float; definite assignment, register bounds and transactional output are shared by ShaderJob in interpreter and JIT. [C regression](../tests/pbj_typed.c) · [C tutorial](../examples/embedding/pbj_typed/README.md) · [AS3](../examples/actionscript/swf10_shader_typed/README.md). Locally all 12 PBJ suites, including 16 new cases, passed strict C90 and ASan/UBSan (local LSan disabled). Historical GPU precision, public int/bool uniforms, general integer arithmetic and control flow remain open.

[CI 52019966160](https://github.com/bhgv/flashVM/actions/runs/52019966160) passed all four profiles and publication: 23/23 PBJ, 39 native JIT entries and zero interpreter entries on x86-64/ARM64 (ASC optimized and unoptimized), SWF 9 rejected; 5/5 FTE, 18/18 AVM2, 217/217 text tests in text-jit, 2/2 SDL in minimal-jit. Help: 8,034 documents, 9,672 language views, 10,952 reachable pages, zero stale source links; 27 unchanged historical source-only exceptions. [Commit 99c54cce](https://github.com/bhgv/flashVM/commit/99c54cceff89af0c4f9a26566e38f770538be0dc) verified in master.

## 0.2599 — Bundled FFmpeg and CMake 3.10

Default MEDIA builds pinned FFmpeg 6.1.6 from source alongside bundled zlib and Flash decoders. NO_MEDIA profiles remain available. No implicit system encoder is used. [Build and test](../external/ffmpeg/README.md). Local menu and installation checks: 45 and 16; reproducible SWF generation passed. FFmpeg build verification runs in CI: the local TLS proxy restricts submodule retrieval.

The first real run [52016685645](https://github.com/bhgv/flashVM/actions/runs/52016685645) linked the SDK on x86-64/CMake 3.10.3 and ARM64/Ninja, but revealed missing ScreenVideo2 keyframe metadata and Git-format SDK version. Added independent [C90 packet classification](../src/capi/video_screen2_key.c) and a separate [test](../tests/screen2_key.c). V4L2 is enabled after disabling all components.

[CI 52017579061](https://github.com/bhgv/flashVM/actions/runs/52017579061) built FFmpeg and passed 6/6 tests per architecture; x86-64 additionally built the SDL2 player with CMake 3.10.3 and ran `--help`. Publication stopped because master received an independent IDE change [b546a5f](https://github.com/bhgv/flashVM/commit/b546a5f0c0800ff48c2552064a32dbaa7a869ef2); the changes have no overlapping paths. Workspace builds forward the menu job count to FFmpeg.

## 0.2598 — Build menu and ADPCM tutorial repair

Empty Enter at the component prompt selects `all`; subsequent questions remain.
Explicit `--projects all` and positional `all` stay unattended. [Menu test](../../tools/test_build_menu.py).
The ADPCM generator emits complete packets from source with Python 3 alone; the system FFmpeg
encoder is no longer a build prerequisite. Legacy `--ffmpeg` is accepted and ignored.
[Generation regression](../tests/test_player_movie_generation.py) · [Tutorial](../examples/player/pcm_stream/README.md).
Local verification: 45 menu tests, reproducible SWF without an external encoder, independent FFmpeg 7.1.6
decoded eight packets of 4096 samples. The user's installed FFmpeg version is not known from the screenshot.
[Matrix CI 52013482717](https://github.com/bhgv/flashVM/actions/runs/52013482717) passed all four profiles and publication
[422e146](https://github.com/bhgv/flashVM/commit/422e146db41ca5dab786450f5166350048f87669).

## 0.2597 — R08 · Finite PBJ matrix inputs and multiplication

The [C90 PBJ float plan](PBJ_FLOAT_PLAN.md) admits matrix2x2/3x3/4x4 inputs, packed column-major, and matrix MOV, MATMAT, MATVEC and VECMAT with explicit shape, register bounds and definite assignment. Private staged operands and finite transactional results preserve overlapping registers. ShaderJob flattens matrix uniforms in the same order. [C regression](../tests/pbj_matrix.c) · [C tutorial](../examples/embedding/pbj_matrix/README.md) · [AS3 tutorial](../examples/actionscript/swf10_shader_matrix/README.md). Historical bit-exact GPU behavior, additional matrix opcodes, int/bool and control flow remain open.

[CI 52012280200](https://github.com/bhgv/flashVM/actions/runs/52012280200) confirmed 0.2596 math and vector reductions in four profiles and publication. Commit [f887d67](https://github.com/bhgv/flashVM/commit/f887d6717b573e1ad9a49fd096e021f274dd54fa) verified in master.

## 0.2596 — R08 · Finite PBJ vector reductions and products

The common [C90 PBJ float plan](PBJ_FLOAT_PLAN.md) adds NORMALIZE, LENGTH, DISTANCE, DOT and CROSS, with independent length source/destination arities, broadcast reduction results, and exactly three cross-product lanes. Source and old destination lanes are detached before publication even for self-swizzle. Double intermediates, explicit degenerate normalization/range failure, transactional output. [C regression](../tests/pbj_vector.c) · [C tutorial](../examples/embedding/pbj_vector/README.md) · [AS3 tutorial](../examples/actionscript/swf10_shader_vector_math/README.md). Historical bit-exact GPU math, matrices, integer/bool and control flow remain open.

[CI 52010181167](https://github.com/bhgv/flashVM/actions/runs/52010181167) passed all four math build profiles; publication stopped because master advanced independently. The first combined run [52011538879](https://github.com/bhgv/flashVM/actions/runs/52011538879) passed C90 sanitizers and rejected the AS3 helper name colliding with DisplayObject.mask; renamed before publication. The math and vector changes are now tested together on the updated base [6f05dc4](https://github.com/bhgv/flashVM/commit/6f05dc48efad657f9f47dc3ddfc398e6a026b699).

## 0.2595 — R08 · Extended finite scalar/vector PBJ math

The common [C90 PBJ float plan](PBJ_FLOAT_PLAN.md) admits ATAN2, POW, MOD, STEP, SIN, COS, TAN, ASIN, ACOS, ATAN, EXP, EXP2, LOG, LOG2, SQRT, RSQRT, SIGN and FRACT. Decoder validates initialized lanes and exact operand counts; libm double intermediates are converted to binary32, with explicit domain/range failures and transactional output. [C regression](../tests/pbj_math.c) · [C tutorial](../examples/embedding/pbj_math/README.md) · [AS3 tutorial](../examples/actionscript/swf10_shader_math/README.md). Historical bit-exact GPU math, vector reductions, matrices, integer/bool and control flow remain open.

[CI 52009055150](https://github.com/bhgv/flashVM/actions/runs/52009055150) confirmed 0.2594 private filter snapshot and zero-origin behavior in four profiles and publication; 24 native JIT entries per CPU/profile, help 8,017 documents and zero stale links. Commit [ee688bf](https://github.com/bhgv/flashVM/commit/ee688bf35790ebb8582dd7cc143d707202a99436) verified in master.

## 0.2594 — R08 · ShaderFilter private assignment snapshot

[ShaderFilter](AVM2_SWF10_SHADER_FILTER.md) preserves the public Shader identity but captures private program state, numeric parameter arrays and image input bindings at assignment, as documented by Adobe. Zero-origin sourceRect uses the whole source regardless of finite rectangle size; destination converts to AS3 signed word. First implicit input is image4. [Source regression](../examples/actionscript/swf10_shader_filter_snapshot/README.md). Nonzero origin, actual extension rendering, display/fill and historical alpha/GPU behavior remain open.

[CI 52007456821](https://github.com/bhgv/flashVM/actions/runs/52007456821) initially rejected 0.2593 due to missing native exception and library slot header includes; no master publication occurred. Corrected [CI 52008041535](https://github.com/bhgv/flashVM/actions/runs/52008041535) passed all four profiles and publication; 15/15 PBJ, 26 native JIT entries in filter SWF per CPU/profile, help 8,015 documents and zero stale links. Commit [5818b9e](https://github.com/bhgv/flashVM/commit/5818b9e370acc2fd3a230fb7dfee25f5bb4d0fcf) verified in master.

## 0.2593 — R08 · Synchronous whole-bitmap ShaderFilter

[ShaderFilter](AVM2_SWF10_SHADER_FILTER.md) now applies a finite sampled PBJ filter to the entire source with zero extensions, integral translation and clipped destination. The first declared texture receives the source snapshot regardless of its managed input, other textures use ShaderData; outside centers return zero. In-place application is staged; common C grid, clip and RGBA functions are shared with ShaderJob where applicable. [Example](../examples/actionscript/swf10_shader_filter_apply/README.md). Subrectangles, fractional destination positions, application extensions, scene/fill and historical alpha/GPU behavior remain open.

[CI 52006296233](https://github.com/bhgv/flashVM/actions/runs/52006296233) passed 0.2592: four profiles and publication; 15/15 PBJ tests/tutorials, SWF 9 denial and SWF 10 trace with 9 real JIT entries per CPU/profile, zero in interpreter. Help 8,013 documents, 9,652 language views, 10,912 reachable, zero stale links and 27 unchanged legacy exceptions. Commit [75dc507](https://github.com/bhgv/flashVM/commit/75dc507f33798579a7ec28d9efe239e772d24f0b) verified in master.

## 0.2592 — R08 · ShaderFilter descriptor and bounds

[ShaderFilter](AVM2_SWF10_SHADER_FILTER.md) is admitted from SWF 10 with managed Shader references and signed extensions. BitmapData.generateFilterRect uses the whole bitmap and the common [C geometry](PBJ_FILTER_BOUNDS.md). [Example](../examples/actionscript/swf10_shader_filter/README.md). Raster and scene application explicitly reject until actual integration; historical extreme wrap remains unverified.

[CI 52004059458](https://github.com/bhgv/flashVM/actions/runs/52004059458) passed 0.2591: four profiles and publication; native SWF 10 texture trace had 14 JIT entries on each CPU/profile and zero interpreter JIT entries. Help 8,005 documents, 9,644 language views, 10,900 reachable pages, zero stale links; 27 unchanged legacy exceptions. Commit [d96c5c3](https://github.com/bhgv/flashVM/commit/d96c5c39178cf2fa160cf05170f15a8a9eba900f) verified in master.

## 0.2591 — R08 · Synchronous ShaderInput texture snapshots

[ShaderJob](AVM2_SWF10_SHADER_JOB.md) now snapshots declared ShaderInput BitmapData, little-endian ByteArray and Vector.<Number> sources, including in-place target use, before executing the common sampled C plan/grid. Raw dimensions and finite cells are validated, ByteArray cursor unchanged, memory staging budget shared, nearest/linear with edge clamp. The uniform reader is split from the job runner; no second executor. [Source tutorial](../examples/actionscript/swf10_shader_texture/README.md). Historical premultiplied-alpha/rounding comparisons, async/events and filter/fill remain open.

[CI 52002914073](https://github.com/bhgv/flashVM/actions/runs/52002914073) passed 0.2590: four profiles and publication; 13/13 native PBJ tests/tutorials, all previous native SWF/JIT traces, 5/5 FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. Help 8,003 documents, 9,642 language views, 10,896 reachable pages, zero stale links; 27 unchanged legacy exceptions. Commit [9c5d6c1](https://github.com/bhgv/flashVM/commit/9c5d6c118f209934af683e63b0755c089fb3ad0e) verified in master.

## 0.2590 — R08 · Common sampled PBJ plan and finite texture lookup

[Sampled plan](PBJ_SAMPLE_PLAN.md) admits texture declarations, sampleNearest/sampleLinear and two initialized coordinates, requiring the destination arity to match declared channels. The original constructor and runner remain texture-free. The same IR executor calls a host sampling function; the C texture view provides nearest/linear and explicit clamp/zero policies. Grid sampling propagates errors before the failing sample is published. AS ShaderInput execution remains a separate integration step.

[CI 52001352311](https://github.com/bhgv/flashVM/actions/runs/52001352311) passed 0.2589: four profiles and publication, 11 native JIT entries per ShaderBitmap variant on x86-64/ARM64, SWF9 rejected; 10/10 PBJ tests/tutorials, 5/5 FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. Help 7,987 documents, 9,626 language views, 10,878 reachable pages, zero stale source links; 27 unchanged legacy exceptions. [Commit 438f6a8](https://github.com/bhgv/flashVM/commit/438f6a8273f30bbe866ca6b4535271c9d36691f1) verified in master.

## 0.2589 — R08 · Common normalized RGBA8 and ShaderJob BitmapData

[fvm_pbj_float_rgba8](FVM_PBJ_FLOAT_RGBA8.md) converts a complete finite float3/4 grid into straight RGBA8 with clamp and half-up quantization, exact shapes and transactional validation. [ShaderJob](AVM2_SWF10_SHADER_JOB.md) now uses live BitmapData dimensions and existing alpha-rounding and presentation, while raw targets keep their numeric arities. Wrong bitmap arity raises #2162, invalid target #2004, disposed bitmap #2015. The source-built movie covers float3/4 target, dimensions, opacity and errors. Wider historical alpha/rounding comparisons are still pending.

[CI 52000305492](https://github.com/bhgv/flashVM/actions/runs/52000305492) passed 0.2588: all four profiles, 13 native JIT entries per ShaderJob variant on x86-64/ARM64, SWF9 rejected; 8/8 native PBJ tests/tutorials, pinned float1–4/shaderdata fixtures, 5/5 FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. Help 7,981 documents, 9,620 language views, 10,868 reachable pages and zero stale links. 27 unchanged legacy exceptions. Commit [7af2b41](https://github.com/bhgv/flashVM/commit/7af2b410862b04aa5dc96cff25a70e426ca51faf) verified in master.

## 0.2588 — R08 · Common PBJ grid and synchronous raw ShaderJob

[Grid](PBJ_GRID.md) traverses finite float plans in row-major order, with optional coordinate lanes, exact dimensions, snapshot uniforms and a cancellation/work poll. Each sample is transactional, the caller stages the whole target. [ShaderJob](AVM2_SWF10_SHADER_JOB.md) synchronously gathers AS input arrays, uses the shared C executor and publishes packed LE float ByteArray or numeric Vector only on success. No textures, BitmapData target, async events, filters or graphics fills.

[CI 51996753459](https://github.com/bhgv/flashVM/actions/runs/51996753459) passed 0.2587: four profiles, 39 native JIT entries per ShaderData variant and 5 for the GC movie, SWF 9 correctly rejected in both modes. Six native PBJ tests/tutorials, pinned float1–4/shaderdata fixtures, 5/5 FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. Help 7,971 documents, 9,610 language views, 10,854 reachable pages, zero stale source links; 27 unchanged legacy exceptions. [Commit 49249dc](https://github.com/bhgv/flashVM/commit/49249dcae4f4a3e37ca922d7011d9b3b3e0179d3) verified in master.

## 0.2587 — R08 · AVM2 Shader data and parameter objects

[Shader descriptors](AVM2_SWF10_SHADER_DATA.md): native SWF 10 Shader, ShaderData, ShaderParameter, ShaderInput and parameter type/precision constants. Common C decoder, managed metadata and values, private byte snapshot, separate public parameter/texture ordinals and transactional byteCode replacement. Real source-built SWF, dynamic names, readonly access, GC and version admission. No ShaderJob/filter/fill execution yet.

[CI 51994440042](https://github.com/bhgv/flashVM/actions/runs/51994440042) passed 0.2586: standalone strict C90 ASan/UBSan, C++98 header, six PBJ native tests/tutorials, pinned float1–4 and shaderdata fixtures, four profiles; 5/5 focused FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. Global help 7,967 documents, 9,606 language views, 10,848 reachable pages. Source-only guard: 27 unchanged legacy exceptions. [Commit 5ffa4ba](https://github.com/bhgv/flashVM/commit/5ffa4ba8fa1be87b7d9d17cd436ca100ffcf093b) verified in master.

## 0.2586 — R08 · Typed PBJ descriptors and metadata

[Metadata](PBJ_INFO.md): C90 queries for parameter/texture names, wire type, register bank and channel mask, metadata owner and typed numeric or raw text values. Preserve all sixteen wire types and exact binary32 bits (including nonfinite payloads). Share finite conversion with the CPU-plan decoder; views are borrowed from the immutable record owner. Source-generated native test and example, pinned independent shaderdata fixture. AS ShaderData and JIT access are not implemented by this layer.

[CI 51991583868](https://github.com/bhgv/flashVM/actions/runs/51991583868) passed 0.2585: four profiles, 4/4 PBJ tests/tutorials and independent float1–4 fixtures, 5/5 focused FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. Native 29 DeviceMetrics and 9 SpaceJustifier entries per variant, no interpreter fallback. Global help 7,955 source documents, 9,594 language views and 10,834 reachable pages. [Commit eaf9a98](https://github.com/bhgv/flashVM/commit/eaf9a98c897d7b8f2ffae69e3ffe17198be72f88) verified in master.

## 0.2585 — R08 · Bounded finite-float CPU plan for PBJ

[Plan](PBJ_FLOAT_PLAN.md): compile independent typed channel maps and operations, require initialized reads and output, support finite LOAD/MOV, binary arithmetic, reciprocal, ABS, FLOOR and CEIL. Capture swizzle before destination writes, allocate only during plan creation, transactional one-sample output. Native source-built regression plus pinned independent external PBJ output arities, without adding binary fixtures. ShaderData, target handling, filter and native JIT bindings remain open.

[CI 51990578490](https://github.com/bhgv/flashVM/actions/runs/51990578490) passed 0.2584: standalone C90 ASan/UBSan, C++98 header, 2/2 PBJ tests/tutorial, 5/5 focused FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit; SDL 2/2 both CPUs. Global help 7,945 documents, 9,584 language views, 10,822 reachable pages; zero stale source links. [Commit 924bde4](https://github.com/bhgv/flashVM/commit/924bde434bd2e78040bdb9589d1c90d09f98a30c) verified in master.

## 0.2584 — R08 · Bounded Pixel Bender record decoder

[Native PBJ C90](PBJ_RECORDS.md): immutable input copy, counted record directory, metadata ownership, bounded IF nesting, complete texture references, explicit unknown-opcode/type rejection. NOP framing differs between reference implementations; unsupported until independent evidence. Source-built native probes and tutorial; semantic validation, shader evaluator and AS/JIT API binding remain open. Local executor unavailable, so the reused source-only CI branch is the reproducible source candidate; no binary artifact or new branch.

[CI 51986197944](https://github.com/bhgv/flashVM/actions/runs/51986197944) verified 0.2583: four profiles, 5/5 focused, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit, two SDL probes per CPU. Both variants of SpaceJustifier 9 native JIT entries, DeviceMetricsMovie 29, zero interpreter entries. [Commit 9b329fd](https://github.com/bhgv/flashVM/commit/9b329fd55c690aebcb6e5a7269308c73c0274f55) verified in master.

## 0.2583 — R08 · Mixed-face and hard-break SpaceJustifier

[Interword composition](AVM2_FTE_SPACE_JUSTIFIER.md) uses actual advances of mixed fonts and separate paints with a common shaping policy. allButLast distinguishes the final block line from a hard break before more text; CRLF consumes two UTF-16 units. Public C JUSTIFY preserves the old natural width of each paragraph end. Probes: 90/60 widths for CRLF, 60 for terminal LF, 90 for ALL, mixed sizes/paints 90/48 and positions 24/78. Justified tabs, letter expansion, other settings and historical Player remain open.

[CI 51985295635](https://github.com/bhgv/flashVM/actions/runs/51985295635) verified 0.2582: four profiles, 5/5, 18/18 AVM2 (five Flex disabled), 217/217 text tests per text-jit; both SDL checks on both architectures. 29 native JIT entries and zero in interpreter for both DeviceMetricsMovie variants. [Commit e4dea9ca](https://github.com/bhgv/flashVM/commit/e4dea9ca044d67ca8a77a809abdc070a0deccd5d) verified in master. Global help: 7,933 source documents, 9,572 language views, 10,808 reachable pages.

## 0.2582 — R08 · Aligned tab fields

[START/CENTER/END/DECIMAL](FVM_FTE_COMPOSE_LINE_ALIGNED_TABS.md) use actual shaped field advances in each trial and final line. C90 takes parallel anchor descriptors and the existing offset. A multi-byte UTF-8 token is matched at scalar boundaries and must start on a shaping cluster; empty or absent token uses the field end. Probes: AS positions 19/50 and 13/50, native collisions, tokens, wrapping, periodic tail, offset and unchanged outputs. Historical geometry, complex bidi and other profiles remain open.

[CI 51983209632](https://github.com/bhgv/flashVM/actions/runs/51983209632) verified 0.2581: four profiles, 5/5 focused, 18/18 AVM2 (five Flex disabled), 217/217 text tests per text-jit, both SDL probes on both CPUs. Nine SpaceJustifier native entries, zero in interpreter. [Commit a899b07c](https://github.com/bhgv/flashVM/commit/a899b07c48991f4df70837e7aad394ef5a7774bc) verified in master.

## 0.2581 — R08 · SpaceJustifier interword layout

[SpaceJustifier](AVM2_FTE_SPACE_JUSTIFIER.md) admits allButLast and allIncludingLast for a single explicitly formatted LTR paragraph. Expand internal ordinary spaces only; retain natural width separately from actual width. New internal C90 FTE entry and public native layout query. Probes: 90/60 widths, gap 42, V at x=66, zero-width trailing atom, natural final line, tab/hard-break/letter-spacing rejection. Complex profiles remain unclaimed.

[CI 51981775654](https://github.com/bhgv/flashVM/actions/runs/51981775654) checked 0.2580: all four compile/test jobs succeeded (3/3 and 18/18 each; 216/216 per text-jit; both SDL checks on both architectures). Publication was refused because the optional workflow edit requires extra GitHub permission. Remove that edit, retain the guard self-test; recheck the combined series without rewriting master or creating a new remote ref.

## 0.2580 — R08 · Source-built CFF and SWF8 event probes

Remove three compiled C arrays: CFF and two ClipActions movies. The [CFF recipe](../tests/fixtures/avm2/font4/build_face.py) and [input-record recipe](../frontend/tests/build_clip_movies.py) produce the data in the build tree. Compared against the former contents: 872/261/237 bytes respectively, every byte identical locally (fontTools 4.61.1). The AS3 packer calls the same CFF recipe directly. The index guard rejects those paths and long arrays with signatures or generator marks, including forced additions. [Source-only rules and self-test](../../docs/SOURCE-ONLY.md). History remains untouched.

[CI 51980533879](https://github.com/bhgv/flashVM/actions/runs/51980533879) verified 0.2579: 3/3 focused, 18/18 executed AVM2 (five Flex-dependent disabled) per four profiles, 216/216 in each text-jit. Both ASC variants: 30 native entries in the FTE metrics probe, zero in interpreter. [Commit 0a909a50](https://github.com/bhgv/flashVM/commit/0a909a50ecf1d32b791ccebce4a843a8f45e1a46) verified in master.

## 0.2579 — R08 · Independent tab-grid lineOffset

[START grid offset](AVM2_FTE_START_TABS.md) transforms global stops to local line coordinates, drops already passed stops and continues the period when the explicit table is exhausted. Line width and the display object's origin are not shifted. A C90 entry accepts lineOffset independently; existing entries retain zero offset. Checks cover positions 14/80 at offset 6, default grid width 42 px, both signs and unchanged outputs. Normalized positions beyond the native extent reject explicitly. Historical Player comparison, CENTER/END/DECIMAL, complex bidi and other properties remain open.

[CI 51979738787](https://github.com/bhgv/flashVM/actions/runs/51979738787) verified the 0.2578 tree: 3/3 focused, 18/18 executed AVM2 (five Flex-dependent disabled) per four profiles, 216/216 text on both text-jit jobs. Both ASC variants: 31 native JIT entries, zero in interpreter, no fallback. [Commit 9c130783a](https://github.com/bhgv/flashVM/commit/9c130783a110b2f760da11419ff7a8fdb341d52b) verified in master.

## 0.2578 — R08 · START tabs

[Explicit START positions](AVM2_FTE_START_TABS.md) use the shared native layout with 36 px repetition past the last stop. A C90 entry accepts an array; the AS adapter consumes the copied Vector.<TabStop>. Existing finite and periodic native APIs retain their behavior. Tests check positions 20, 50, 86 px, width 98 px, copy isolation and CENTER refusal; also check a tab atom and unchanged C outputs. Split the oversized text_layout_c.cpp into responsibility-based modules under 500 lines without rearranging implementation order. Nonzero lineOffset, other alignments and the exact continuation origin against historical Player remain open.

[CI 51978680108](https://github.com/bhgv/flashVM/actions/runs/51978680108) verified the combined 0.2577 tree: 3/3 focused, 18/18 executed AVM2 (five Flex-dependent disabled) per each of four profiles, 216/216 text on both text-jit jobs. Both ASC variants: 29 native JIT entries, zero in interpreter, no fallback. [Commit fa8058b92](https://github.com/bhgv/flashVM/commit/fa8058b92125c9c121d8d4e0b3130c4699a953a0) verified in master; independent IDE fix preserved.

## 0.2577 — R08 · FTE paint runs

[Mixed colors and opacity](AVM2_FTE_MIXED_PAINT.md): new independent paint paths use the shared shaped layout, preserve logical metrics and copy into the ordinary Graphics scene. C90 ownership now uses [`fvm_fte_line_layout_dispose`](../src/avm2/fte_line_layout.h#L102) to release aggregate and separate paint paths; atoms remain independent. Tests check suffix paint, grapheme-edge rejection, isolated paths and post-GC RGBA8 samples. R08 remains open.

[CI 51977756970](https://github.com/bhgv/flashVM/actions/runs/51977756970) for candidate 0.2576: all four compile jobs passed 3/3 focused, 18/18 executed AVM2 (five Flex-dependent disabled), 216/216 text on each x86-64/ARM64 text-jit; both ASC variants recorded 27 native JIT entries and zero in interpreter. Publication stopped at the expected-head check because of the independent [IDE commit b827b1f0a](https://github.com/bhgv/flashVM/commit/b827b1f0a6c1e37d04756f8fd5498cbca29d2818). Combine 0.2576 and 0.2577 on that commit and retest the exact tree.

## 0.2576 — R08 · Actual FTE font spans

[Mixed faces and sizes](AVM2_FTE_MIXED_FACES.md) extend nested group composition: adjacent equal requests merge while distinct exact face spans use the existing variable-height layout engine. Original UTF-16 positions, full word boundaries and chain validity are preserved. Different sizes and faces with shared paint/locale/flags are admitted; a face change inside a grapheme or a missing font rejects without substitution. The [tutorial](../examples/actionscript/swf10_font_metrics/README.md) checks 20/10 px metrics, width 18 and wrapping, grapheme rejection and missing exact face. Mixed paints, complex bidi and other per-run parameters remain open.

[CI 51976698381](https://github.com/bhgv/flashVM/actions/runs/51976698381) verified the exact 0.2575 tree: 3/3 focused, 18/18 executed AVM2 with five Flex-dependent tests disabled in each Linux x86-64/ARM64 minimal-jit/text-jit job; 216/216 text per text-jit. Both ASC DeviceMetricsMovie variants: 24 native JIT entries, zero in interpreter, no fallback. [Commit 0.2575](https://github.com/bhgv/flashVM/commit/3952e4e67106077d614aae7a046f699596602ac0) verified in master. [L093–L095](SWF_HOST_LIMITS.md) record limits. R08 remains open.

## 0.2575 — R08 · Homogeneous nested GroupElement composition

[Group layout](AVM2_FTE_GROUP_LAYOUT.md) validates the tree and assembles logical text without altering live records, original parents or TextBlock links. Leaves sharing one locked ElementFormat shape as one sequence, so a grapheme can cross leaf boundaries. The same C90 helper serves the compositor, line chain and navigation without guest callbacks. The [tutorial](../examples/actionscript/swf10_font_metrics/README.md) checks nesting, UTF-16, atoms after GC, descendant invalidation, mixed-format rejection and recomposition. Mixed runs, inline graphics, independent group formatting, complex bidi and mirrors remain open.

[CI 51975732323](https://github.com/bhgv/flashVM/actions/runs/51975732323) verified the exact 0.2574 tree on Linux x86-64/ARM64 minimal-jit/text-jit: 3/3 focused, 18/18 executed AVM2 with five Flex-dependent tests disabled; 216/216 text per text-jit. Both ASC DeviceMetricsMovie variants: 22 native JIT entries, zero in interpreter, no fallback. [Commit 0.2574](https://github.com/bhgv/flashVM/commit/2d65902627e5f74e827d6cb53a85789c2f0f258a) verified in master. [L090–L092](SWF_HOST_LIMITS.md) record admitted profile and test limits. R08 remains open.

## 0.2574 — R08 · TextBlock atom and word boundary navigation

[Navigation reference](AVM2_FTE_BOUNDARY.md) adds four TextBlock methods through one internal C90 entry shared by both engines. Atom queries use saved clusters and line edges, including CRLF; word queries classify the whole leaf using the same routine as composition, without inventing word breaks at soft wraps. Invalid or absent coverage rejects without modifying source state. The [tutorial](../examples/actionscript/swf10_font_metrics/README.md) adds strict boundary, combining/supplementary scalar, wrapping and range tests. R08 remains open: mixed content, complex bidi/justification, reuse, mirror regions and other Player 10 APIs.

[CI 51974614142](https://github.com/bhgv/flashVM/actions/runs/51974614142) verified the exact source-only 0.2573 tree, all four profiles, 3/3 focused and 18/18 executed AVM2 per job with five Flex-dependent tests disabled; 216/216 text tests per text-jit job. Both ASC DeviceMetricsMovie variants: 18 native JIT entries, zero in interpreter. [Commit 0.2573](https://github.com/bhgv/flashVM/commit/3d43d4081bdfa0eb625a775f473460659a1aad83) in master. [L087–L089](SWF_HOST_LIMITS.md) record limits.

## 0.2573 — R08 · Shaped FTE atoms, word boundaries and line validity

[Atom and validity reference](AVM2_FTE_ATOMS.md) connects actual cluster/grapheme intervals, UTF-16 positions, full-leaf word boundaries, logical boxes and Stage point queries to native TextLine. The C90 table and scene-query entry points share one implementation between interpreter and native JIT. Validity changes manage the attached prefix/suffix atomically; static preserves contours and display children while releasing paragraph links and atom metadata. Ordinary invalid lines retain the old snapshots. The [device-face tutorial](../examples/actionscript/swf10_font_metrics/README.md) tests transformed hits, tabs, invalidity, range errors, GC, and zero fallback.

[Candidate CI 51970131166](https://github.com/bhgv/flashVM/actions/runs/51970131166) passed 3/3 focused, 23/23 AVM2 in all four Linux x86-64/ARM64 minimal-jit/text-jit jobs and 216/216 text tests per text-jit job before rebasing onto the source-only 0.2572 base. Both ASC variants of DeviceMetricsMovie ran with 18 native entries in JIT, none in interpreter. [L083–L086](SWF_HOST_LIMITS.md) record the exact profile, source-only rebuild and documentation limits. Next: block-wide boundary navigation, line recreation/reuse, mixed runs, complex alignment, mirroring and the remaining R08 subsystems. R08 remains open.

## 0.2571 — R08 · Real native TextLine display and line chains

[TextLine](AVM2_SWF10_TEXT_LINE.md) connects the detached composer to TextBlock with an actual native DisplayObjectContainer role, managed line/paragraph/sibling links and baseline-local glyph contours in the existing scene path renderer. The same C90 entry points serve interpreter and native JIT adapters; create/release/index lookup, documented creation outcomes, UTF-16 indices, scalar metrics, userData, conservative invalidation, atomic range errors and empty/unsupported cases are tested. [Host tutorial](../examples/actionscript/swf10_font_metrics/README.md) checks composed lines from real SWF, post-GC scene pixels and direct C-chain queries; [no-font tutorial](../examples/actionscript/swf10_text_block/README.md) covers empty and unavailable layouts.

[Acceptance CI 51967347163](https://github.com/bhgv/flashVM/actions/runs/51967347163): 3/3 focused, 23/23 AVM2 per profile on Linux x86-64/ARM64, plus 216/216 text tests per text-jit profile. The native line SWF uses genuine JIT entries with zero fallback, and no native entries in interpreter mode; SWF 9 absence is checked. [L079–L082](SWF_HOST_LIMITS.md) record the local tool/physical-platform limits, exact admitted subset, follow-up checks and documentation audit. Next: validity transitions, atom/word navigation, mixed runs, complex layout, mirroring and the remaining R08 subsystems. R08 remains open.

## 0.2570 — R08 · Native FTE first-line geometry

[Native FTE line layout](AVM2_FTE_LINE_LAYOUT.md) reads one rooted explicitly formatted TextElement, shares the face request and exact device/CFF opener with FontMetrics, maps UTF-16 boundaries to counted UTF-8, uses the existing bounded shaping/wrapping/tab engine and transfers actual baseline-local glyph outlines, ascender/descender/leading, advance, color, alpha and consumed length. Oversized first glyph, EOF and error outcomes are separate. The independent C90 result retains neither the font nor the layout, and no display/guest state is changed. The host [tutorial](../examples/actionscript/swf10_font_metrics/README.md) creates a managed leaf in both engines, collects, then composes and paints it; the new compositor is not yet a guest TextLine method.

[Release CI 51964424772](https://github.com/bhgv/flashVM/actions/runs/51964424772): all four jobs passed (Linux x86-64/ARM64, text-jit/minimal-jit): 3/3 focused, 23/23 AVM2 in every job, 216/216 additional text tests in each font-enabled job. Both ASC variants of DeviceMetricsMovie ran the new native line check, actual contour hits and raster output, four native entries and no fallback in JIT, zero native entries in interpreter. The prior SWF 9 gate, group/Block GC traces, CFF and style fixtures passed. [L075–L078](SWF_HOST_LIMITS.md) describe first-run correction, host limits, admitted profile and documentation. Next: genuine native TextLine display role, TextBlock line chain creation/release/invalidation, atoms, mixed runs and paragraph controls. R08 remains open.

## 0.2569 — R08 · TextBlock ownership and isolated paragraph settings

[TextBlock, TabStop and TextJustifier](AVM2_SWF10_TEXT_BLOCK.md), including SpaceJustifier and EastAsianJustifier, add SWF 10 configuration records, typed Vector.<TabStop>, deep tab snapshots, independent justifier clones and a locale factory. Bidirectional root ownership is GC-visible; descendant positions count current UTF-16 including inline graphic markers using the existing bounded tree traversal. Failed root attachment preserves both trees. Common internal C90 entry points serve both engines; line composition and rendering are not faked. [Tutorial](../examples/actionscript/swf10_text_block/README.md) · [C-entry test](../tests/avm2_group_tree.cpp) · [two-tick GC SWF](../tests/fixtures/avm2/swf10_block_gc/BlockGCMovie.as).

[Release CI 51961798365](https://github.com/bhgv/flashVM/actions/runs/51961798365): all four jobs passed 3/3 focused and 23/23 AVM2 CTests in minimal-jit and text-jit profiles on Linux x86-64 and ARM64, plus 216/216 additional text tests in each text-jit job. Both ASC variants ran exact interpreter/native JIT traces, with 10 native entries in TextBlockMovie and five in BlockGCMovie, zero in interpreter. SWF 9 static rejection and dynamic class absence, previous groups, leaves, metrics, styles and Font4 passed. [L071–L074](SWF_HOST_LIMITS.md) record limits and first-run correction. Next: TextLine and real line creation, atoms/words, invalidation, glyphs and events. R08 remains open.

## 0.2568 — R08 · Managed FTE content trees and structural editing

[GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) adds all nine SWF 10 methods with a private typed child vector, bidirectional GC-visible ownership, dynamic raw/visible UTF-16 traversal, index/identity lookup and half-open atomic replacement. Grouping, ungrouping, merging and splitting stage text and vectors before publication. Duplicate, null, already owned, cyclic and nested-rotation inputs are rejected without changing the existing graph. The common internal C90 interface covers traversal, replacement and structural edits; interpreter and native JIT use it through one native adapter. [AS3 tutorial](../examples/actionscript/swf10_group_element/README.md) · [C-entry regression](../tests/avm2_group_tree.cpp) · [two-tick GC fixture](../tests/fixtures/avm2/swf10_group_gc/GroupGCMovie.as).

[Release CI 51959772430](https://github.com/bhgv/flashVM/actions/runs/51959772430) passed 3/3 focused and 23/23 AVM2 CTests in each minimal-jit and text-jit profile on Linux x86-64/ARM64, plus 216/216 additional text tests in each text-jit job. Both ASC variants of the tutorial entered native JIT 22 times and reported zero native entries in interpreter mode; the two-tick GC fixture entered native code five times. SWF 9 static dependencies rejected and dynamic class name hidden; previous metrics, styles, leaves and Font4 FWS/CWS passed. [L067–L070](SWF_HOST_LIMITS.md) record the tested scope, review adjustment and remaining limitations. TextBlock, TextLine and complete glyph composition remain open; R08 continues.

## 0.2567 — R08 · FTE FontMetrics and design units

[FontMetrics](AVM2_SWF10_FONT_METRICS.md) and [ElementFormat.getFontMetrics()](AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.md) provide SWF 10 managed snapshots from embedded Font4/CFF faces or exact device faces registered by a C host. The shared internal C90 interface reads FreeType design units and optional OS/2 metrics, scales size and coordinates, returns unavailable measurements as NaN and rejects missing faces without substitution. Mutable fields and independent rectangles retain normal object lifetime. Common fixed-member membership now covers FTE styles and content without invoking getters. Font face, BiDi and metrics code are separated into readable modules without changing the public C ABI. [AS3 tutorial](../examples/actionscript/swf10_font_metrics/README.md) · [C regression](../tests/font_fte_metrics.c) · [device host](../tests/avm2_font_metrics_device.cpp).

[Release CI 51956939173](https://github.com/bhgv/flashVM/actions/runs/51956939173): 2/2 focused and 23/23 AVM2 CTests in each minimal-jit/text-jit profile on Linux x86-64 and ARM64, 216/216 additional text tests in each text-jit profile. The two ASC variants ran in interpreter and JIT: seven native entries for the FontMetrics tutorial and four for device metrics, plus embedded Font4 FWS/CWS and collection/retention checks. SWF 9 static/dynamic gating and earlier FTE fixtures passed. [L062–L066](SWF_HOST_LIMITS.md) record the recovered environment failure, corrected acceptance failures, historical reference limits and documentation debt. GroupElement, TextBlock, TextLine and complete glyph composition remain open. R08 continues.

## 0.2566 — R08 · Managed FTE content leaves and UTF-16 editing

[ContentElement, TextElement and GraphicElement](AVM2_SWF10_CONTENT_ELEMENT.md) have native class identity, typed vectors, retained format/graphic/dispatcher/user data, locked attached formats, raw and visible text, and atomic UTF-16 replacement. The common internal C90 interface preserves individual UTF-16 units and rejects invalid ranges without changing the destination. Both engines use the existing native member path. [AS3 tutorial](../examples/actionscript/swf10_content_element/README.md) · [C regression](../tests/avm2_content_text.c) · [GC fixture](../tests/fixtures/avm2/swf10_content_element_gc/ContentElementGCMovie.as).

[Release CI 51952078263](https://github.com/bhgv/flashVM/actions/runs/51952078263) passed 23/23 AVM2 CTests in each minimal-jit and text-jit profile on Linux x86-64 and ARM64, and 215/215 additional text tests in each text-jit profile. The tutorial ran with both ASC variants in interpreter and JIT, each JIT run entering native code 12 times. The two-tick GC fixture entered native code five times. SWF 9 static dependencies are rejected and class names hidden dynamically; previous ElementFormat, FontDescription and Font4 movies also passed. [L058–L060](SWF_HOST_LIMITS.md) record the corrected failure, environment and scope. GroupElement, TextBlock, TextLine, real FontMetrics and glyph composition remain open; R08 continues.

## 0.2565 — R08 · Managed ElementFormat

[ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.md) represents all 17 constructor fields, one-way locking, validation, selected FontDescription and independent clones. Managed slots retain descriptors and native class identities; failed validation preserves old state. Both interpreter and JIT reach the same native handlers, with no new public C ABI. [AS3 tutorial](../examples/actionscript/swf10_element_format/README.md), [GC fixture](../tests/fixtures/avm2/swf10_element_format_gc/ElementFormatGCMovie.as), [native implementation](../src/avm2/element_format.cpp).

[Release CI 51949361655](https://github.com/bhgv/flashVM/actions/runs/51949361655) passed 22/22 AVM2 tests in both text-jit and minimal-jit profiles on Linux x86-64 and ARM64, and 215/215 additional text tests per text-jit job. All four jobs ran both ASC variants with interpreter and native JIT: 14 native entries for the format tutorial, five for the two-tick GC fixture, four for the SWF 9 dynamic absence probe and ten for FontDescription. Static SWF 9 ElementFormat dependencies were rejected in both modes. The text jobs also ran Font4 FWS/CWS regression. [L055–L057](SWF_HOST_LIMITS.md) record the failures corrected before acceptance. FontMetrics and text content/line composition remain unimplemented; R08 stays open.

## 0.2564 — R08 · Default SWF file widget and standalone file adapter

The Linux SDL player now chooses the bundled SWF dialog without an environment variable when FONTS and a supported window backend are available. GTK3 is explicitly selected only; off disables the local adapter. The test removes the environment selector and checks the live process's library mappings.

Per the author's standalone-engine direction, the native file adapter no longer requires a prior physical input gesture or matching/nonempty source for local reads/writes. Upload starts without a separate confirmation; FileReference HTTP requests use their configured transport without the browser same-origin/cross-domain policy. No changes were made to the other HTTP APIs, VM object/serial lifetime, OS permissions, buffer bounds or atomic publication behavior. [Removed-rule development note](DEFERRED_FILE_POLICY.md) is not a plan to restore these rules. File and access authority in a paired deployment belongs to DisVM and its VFS. [R54/R55](AIR_COMPATIBILITY_ROADMAP.md) · [Current file picker and modes](LINUX_SWF_FILE_WINDOW.md) · [LOAD tutorial](../examples/actionscript/swf10_native_file_load/README.md) · [SAVE tutorial](../examples/actionscript/swf10_native_file_save/README.md).

[Final Linux CI 51949014777](https://github.com/bhgv/flashVM/actions/runs/51949014777): x86-64 and ARM64 passed all steps per CPU: 2/2 descriptor tests, 8/8 generic network regression, 6/6 real descriptor/dialog/HTTP tests, 2/2 disabled-mode tests, 20 SAVE and 12 LOAD runs (both ASC variants and execution modes). Tests exercise initialization without a gesture, repeated upload without another gesture, actual HTTP port changes, exact payload bytes and interpreter/native JIT counters without fallback. The generated FileWindow is byte-identical to the embedded movie. On x86-64 the explicit GTK option passed 6/6 and the NO_FONTS profile passed 2/2 descriptor and 2/2 default-disabled cases. No skipped tests in the acceptance suites. [L051–L054](SWF_HOST_LIMITS.md) record the recovered timing failure, scope and outstanding platforms. R08 remains open.

## 0.2563 — R08 · Trusted SWF file window and standalone IDE widgets

The opt-in Linux player file chooser now supports an isolated SWF 9 movie (FLASHVM_FILE_CHOOSER=swf). SDL2 handles window presentation and input, the existing FONTS support provides text, and the same C file host retains consent, descriptor checks, opaque tokens, LOAD, SAVE and HTTP transfers. The private movie has a separate context/heap, pinned root and explicit ExternalInterface command set. It uses the caller's selected execution engine. No GTK3 runtime is required in SWF mode; gtk3 remains an explicit option and an unset selector still disables the file service. A missing device face refuses the trusted prompt.

[Host guide](LINUX_SWF_FILE_WINDOW.md) · [Window source](../frontend/linux/chooser/FileWindow.as) · [Owner C API adapter](../frontend/linux/file_chooser_swf.c) · [Widgets and tutorials](../../ide/widgets/README.md). Independent ListView, CodeEditor, VectorEditor, SvgView and MarkdownView compile from shared IDE controls, text spans, pen and diagram renderer. The repository includes six compiled SWFs with a checksum manifest. Local lexical colors are updated when the draft changes; full parser analysis, binary module embedding and the remaining geometry/editor/document services are still open.

[Linux x86-64 initial SAVE](https://github.com/bhgv/flashVM/actions/runs/51942881685): 16 scenarios. [Linux ARM64 LOAD and file/transfer suite](https://github.com/bhgv/flashVM/actions/runs/51943179663): 12 LOAD executions and 6/6 CTest, with independent native versus interpreter counts and no fallback. [Initial five-widget playback](https://github.com/bhgv/flashVM/actions/runs/51943454904) passed both engine modes. [Adjusted interaction acceptance](https://github.com/bhgv/flashVM/actions/runs/51944251996) passed 10 widget runs on x86-64; each ran 210 frames and observed authored pixel checks (including pointer selection, vector closure and live keyword coloring). The first exact-color check 51943928646 failed on both CPUs and has been recorded. [Generated SWFs](https://github.com/bhgv/flashVM/actions/runs/51944668176) match the reported SHA-256 values and the embedded FileWindow byte array.
Final runtime candidate [51944522445](https://github.com/bhgv/flashVM/actions/runs/51944522445) passed 6/6 real descriptor/chooser/transfer tests and ten 210-frame independent widget runs per architecture, Linux x86-64 and ARM64, no skipped tests or JIT fallbacks. Each JIT editor run entered native code 756 times, ListView 102, MarkdownView 83, SvgView 25 and VectorEditor 54. The full X11 SAVE/LOAD and existing GTK regression were also exercised on x86-64 in [51944119718](https://github.com/bhgv/flashVM/actions/runs/51944119718); including 16 SAVE and 12 LOAD runs, 6/6 existing GTK tests and 2/2 descriptor tests in the separate player-images NO_FONTS build before the final required-face change. Global help local check reached 7863 original documents and 10726 reachable pages (1086 inherited untranslated RU views). The standalone viewers support the documented bounded subsets. The pair integration, physical platforms and remaining compatibility acceptance continue in the [host ledger](SWF_HOST_LIMITS.md). R08 remains open.

## 0.2562 — R08 · FontDescription and CFF matching

[FontDescription](AVM2_SWF10_FONT_DESCRIPTION.md) stores six validated strings, supports one-way locking and independent unlocked clones, and resolves exact embedded styles through a common C interface. [Trace tutorial](../examples/actionscript/swf10_font_description/README.md) and [linked CFF movie](../examples/actionscript/swf10_font4/README.md) cover both absence and availability after GC. HTML serialization now sizes its decimal buffer for the platform width of unsigned long.

[Linux Release](https://github.com/bhgv/flashVM/actions/runs/51940136140) on x86-64 and ARM64 passed 22/22 CTests per profile, 215/215 additional text tests per text-jit build and a C90 header check. Each CPU ran 16 pairs of interpreter and native JIT movies with text-jit and eight with minimal-jit. FontRequestMovie recorded ten native entries per ASC variant, Font4Movie seven per FWS/CWS run. Each job checked 12 SWF 9 static refusals. [L041–L044](SWF_HOST_LIMITS.md) record the workstation outage, scope and remaining diagnostics.

## 0.2561 — R08 · Flash Text Engine options and DisVM playback

[18 classes and 65 constants](AVM2_SWF10_TEXT_OPTIONS.md) share runtime lookup, SWF version checks and DesktopIDE indexing. [Linux CI](https://github.com/bhgv/flashVM/actions/runs/51937363728) passed 22/22 CTests per profile on x86-64 and ARM64. Each CPU ran 14 interpreter/JIT movie pairs with text-jit and six with minimal-jit, including both ASC variants. The [SWF 10 tutorial](../examples/actionscript/swf10_text_options/README.md) recorded four native entries. Static SWF 9 references were rejected before execution.

[Paired project build](DIS_AS3_PLAYBACK.md) checks selected PATHS1 records, ABC1 snapshots and right-side desktop menus. [Two Dis modes on both CPUs](https://github.com/bhgv/flashVM/actions/runs/51937881433) passed 2/2 per CPU. FlashVM entered native code six times for the button and up to 145 times for project movies. Local x86-64 also checked two selected paths in an ASC-built SWC project. [Ledger L036–L040](SWF_HOST_LIMITS.md) records limits, recovered failures and compiler warnings.

## 0.2560 — R08 · DefineFont4 and allocation-free plain text reentry

[SWF 10 Font](AVM2_SWF10_FONT4.md) links a top-level CFF face with SymbolClass, registers it once and checks Unicode coverage after GC. The [C89 API](FVM_SWF_FONT4_OPEN.md) also supports standalone layout and contour extraction. Cached plain text no longer allocates an HTML lookup key during onScroller. Pending images keep dimension checks.

[Linux x86-64 and ARM64](https://github.com/bhgv/flashVM/actions/runs/51935819164) passed 5/5 native tests in both text-jit and minimal-jit. Each text build passed 215/215 regression tests, 2/2 MarkupLayout pixel tests and six [ASC movie pairs](../examples/actionscript/swf10_font4/README.md) with both compiler modes. SWF 9 produced four native JIT entries, SWF 10 FWS/CWS seven each, no fallback. No-font builds check explicit refusal. Full FTE and device fonts remain open. See [L031–L035](SWF_HOST_LIMITS.md).

## 0.2558 — R08 · Linux GTK3 local file output

[Native SAVE](LINUX_FILE_REFERENCE_SAVE.md) uses the common C API snapshot and a gesture-authorized dialog. A worker writes to an unnamed temporary file. The VM owner publishes only after cancellation and exact size checks. A competing destination is preserved. [AS3 tutorial](../examples/actionscript/swf10_native_file_save/README.md), [descriptor test](../frontend/tests/native_file_save.c), [window test](../frontend/tests/native_file_save.py).

[Linux x86-64 and ARM64 CI](https://github.com/bhgv/flashVM/actions/runs/51933897997) exercised real GTK3 under Xvfb on each CPU with two ASC variants and both engines. 16 SAVE runs (binary and empty files, chooser dismissal and cancellation from OPEN), 12 LOAD runs, CTest 2/2 without HTTP and 6/6 with HTTP. The harness checks pixels, disk bytes and JIT counters. See [ledger](SWF_HOST_LIMITS.md) L029–L030 for restrictions, physical devices and other platforms.

## 0.2557 — R08 · Local FileReference.save snapshot service

[FileReference.save](AVM2_FILE_REFERENCE_SAVE.md) adds version-gated String, ByteArray and XML snapshots. The [additive C89 API](FVM_AVM2_FILE_SAVE_VIEW.md) borrows copied, bounded bytes only during the explicit SAVE callback. No layout change to old request/update structures or automatic filesystem access. ByteArray cursor/endian do not affect bytes; UTF-8 includes NUL; XML uses existing markup formatting. The common request/serial lifecycle validates SELECT size, OPEN, monotonic PROGRESS and exact COMPLETE; cancellation fences stale replies. The destination and consent belong to the host; new SAVE opt-in is independent of LOAD.

[AS3 tutorial](../examples/actionscript/swf10_file_save/README.md), [native host test](../tests/avm2_file_save.cpp), [SWF9 admission](../tests/fixtures/avm2/swf9_spatial_gate/FileReferenceSaveGateMovie.as). Local Linux x86-64: C90 header, changed C++98 units, both ASC variants with actual JIT (17 native entries for admitted SAVE, four for old host and SWF9, no fallback); binary/UTF-8/XML/empty snapshots, host callback lifetime, GC, busy, cancellation and invalid update tests. Original FileReference.load and Player9FilesMovie passed both variants and modes. [Full CI](https://github.com/bhgv/flashVM/actions/runs/51931987072) passed all four Linux x86-64/ARM64 jobs: eight source-built SWF pairs per CPU (two ASC variants, admitted/legacy host, SWF10/9), native entries 17/4, no fallback. CTest groups per CPU: 17/43/6/1/1/5/3/465 (434 passed, 31 explicit fixture skips)/9/280 (277 passed, three separately driven)/24; minimal 17/17. Combined help: 7835 originals, 9474 language views, 10688 reachable pages, 4720 editable sources, 123 projects, 434 records, 18 execution contracts; untranslated EN=0/RU=1086 inherited. Physical destination chooser/writing adapters, historical gesture and error behavior, XMLList and unspecified data coercion remain open.

## 0.2556 — R08 · Dynamic PCM via SampleDataEvent

[Dynamic Sound](AVM2_SWF10_DYNAMIC_SOUND.md) queues a producer on the VM owner. The first event follows play's return; later events use the shared native mixer's source position. The [C89 ABI](FVM_SOUND_SAMPLE_DATA_PCM.md) deterministically decodes whole float32 blocks to S16, both endian orders, saturation, NaN and 2048/8192 frame bounds. Shared START/APPEND/POLL/STOP retain native PCM copies and managed edges through completion/cancellation; the event's data buffer may be replaced. SoundMixer.stopAll fences producers even before their first START. No audio worker executes guest code.

[AS3 tutorial](../examples/actionscript/swf10_dynamic_sound/README.md), [C89 tutorial](../examples/embedding/sound_sample_data/README.md), [real mixer host](../tests/avm2_sound_dynamic.cpp), [C89 test](../tests/sound_sample_data.c). Local Linux x86-64: both ASC variants and execution modes for lifecycle, tutorial, old host and SWF 9; actual mixed values (4096+32 frames), forced GC and zero fallback. [Full CI](https://github.com/bhgv/flashVM/actions/runs/51930640070) passed all four Linux x86-64/ARM64 jobs after the independent IDE release 0.2555. Ten new source-built SWF pairs per CPU (two ASC variants of stress, bad block, tutorial, legacy host and SWF9; native entries 10/5/6/3/3, zero interpreter entries and fallback in JIT). A malformed block produces INVALID_ARGUMENT and STOP with 2048 mixed and no completion. CTest groups per CPU: 17/43/6/1/1/5/3/464 (434 passed, 30 fixture skips)/9/280 (277 passed, three separately driven)/24; minimal 17/17. Combined help: 7827 originals, 9466 language views, 10678 reachable pages; 4719 editable sources, 123 projects, 434 members, 18 execution contracts; untranslated EN=0/RU=1086 inherited. Physical devices, historical timing, simultaneous play calls on one Sound, invalid-call gates, microphone, Speex and embedded AS3 Sound remain open.

## 0.2554 — R08 · PCM extraction from completed Sound sources

[Sound.extract](AVM2_SWF10_SOUND_EXTRACT.md) exposes current admitted external MP3 data as interleaved stereo float32 at 44.1 kHz. A [pure C ABI](FVM_SOUND_PCM_EXTRACT.md) implements rational-phase linear conversion, mono duplication, EOF and exact query before writing. Both VM paths use it; ByteArray growth and work are bounded, source and destination cursors are distinct, final origin and current caller checked. SWF 9 absence is checked by the same native admission policy.

[AS3 tutorial](../examples/actionscript/swf10_sound_extract/README.md), [C89 tutorial](../examples/embedding/sound_pcm_extract/README.md), [native wire test](../tests/sound_pcm_extract.c), [real SWF host](../tests/avm2_sound_extract.cpp). Local Linux x86-64: native C89 wire test and tutorial passed; real SWF10 mono 11.025 kHz/stereo 48 kHz reload, foreign/missing-origin denial, SWF9 gate and tutorial passed in both ASC variants and modes (eight pairs; JIT native entries respectively 9/7/6/4, no fallback; forced GC between replies). The original Player9AudioMovie also passed both ASC variants and modes (seven metadata/origin cases in each variant). The concurrent IDE project release 0.2553 is preserved. [Full CI](https://github.com/bhgv/flashVM/actions/runs/51927526542) passed all four jobs on x86-64 and ARM64, including eight new Sound.extract SWF pairs per architecture (native JIT 9/7/6/4, no fallback), the previous audio fixture and reference traces. CTest groups per architecture: 17/43/6/1/1/3/463 (434 passed, 29 explicit skips)/9/280 (277 passed, three separately exercised)/24; minimal 15/15. Global help: 7813 originals, 9452 language views, 10660 reachable pages; 4721 editable sources, 121 projects, 428 members, 16 execution contracts. Untranslated EN=0/RU=1086 inherited. No audio device used. Progressive extraction, linked AS3 Sound, sample generation and physical audio remain open.

## 0.2552 — R08 · Standalone GTK local FileReference load

[Linux native file load](LINUX_FILE_REFERENCE_LOAD.md) extends the approved descriptor grant to local reads independently of HTTP. The exact source/token must match; the worker reads in bounded chunks and checks the inode, length and timestamps before/after. The owner detaches old serial state before the managed ByteArray copy and dispatch, retaining both worker bytes and explicit pin. Legacy upload/download consent is unchanged. [Native SWF tutorial](../examples/actionscript/swf10_native_file_load/README.md), [descriptor regression](../frontend/tests/native_file_local.c), [X11 regression](../frontend/tests/native_file_load.py).

The full standalone Linux x86-64 build and real descriptor CTest passed locally with HTTP disabled. Both pinned ASC variants compiled. The isolated local X server could not open a listening socket, so native GUI acceptance was moved to GitHub CI. [Native CI](https://github.com/bhgv/flashVM/actions/runs/51923734245) passed on Linux x86-64 and ARM64: six real SWF interpreter/JIT pairs per architecture (two ASC variants × binary, empty, dismissal and retry as one scenario), descriptor CTest without HTTP 1/1 and legacy transfers with HTTP 5/5, no skips. Real GTK X11, result pixel and JIT counters checked. Combined-tree help: 7801 originals, 9440 language views, 10644 reachable pages, 4787 editable sources, untranslated EN=0/RU=1086. FileReference.save and other OS adapters remain open.

## 0.2551 — R08 · SWF 10 local FileReference loading

[FileReference.load/data](AVM2_SWF10_FILE_LOAD.md) use the common file chooser service with an additive optional C ABI. The host explicitly enables LOAD, receives the approved selection token and source instead of a path, authorizes and reads it itself. The VM checks generation, serial, size and budget, copies binary data before COMPLETE, retains ByteArray through GC and fences stale replies. AS3 event callbacks now read copied file metadata directly; old C setter, AVM1 and SWF 9 transfers remain compatible. Read/write/call admission and reflection agree for the new members. [Host contract](FVM_AVM2_FILE_LOAD_COMPLETE.md), [tutorial](../examples/actionscript/swf10_file_load/README.md), [SWF 9 gate](../tests/fixtures/avm2/swf9_spatial_gate/FileReferenceLoadGateMovie.as).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_player9_host flashVM/examples/actionscript/swf10_file_load/FileReferenceLoadTutorial.as
python3 flashVM/tests/fixtures/avm2/demo/run_player9_files_asc.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_player9_host
```

Local Linux x86-64 C++98 build and both ASC variants/modes passed, including 15 native JIT entries with enabled load and 8 with legacy-host refusal; SWF 9 gate with 7 entries, existing Player9FilesMovie, AVM1 host services. Initial CI found a tutorial method name conflict and incorrect event-time metadata access; both fixed, existing fixtures preserved. [Full CI acceptance](https://github.com/bhgv/flashVM/actions/runs/51922605651): Linux x86-64 and ARM64, 203 real SWF interpreter/JIT pairs with native-entry evidence plus two legacy Player9FilesMovie pairs and eight supplemental native pairs per architecture. CTest groups 17/43/6/1/3/462 (434 passed, 28 skipped)/9/280 (277 passed, three separately exercised)/23; both minimal builds passed. Global help reached 7795 original documents, 9434 language views, 10634 reachable pages; untranslated EN=0, RU=1086 inherited. Standalone GTK host does not yet opt into LOAD; FileReference.save remains separate. R08 stays open.

## 0.2549 — R08 · Typed audio event payload for SWF 10

[SampleDataEvent](AVM2_SWF10_SAMPLE_DATA_EVENT.md) uses the common managed event descriptor, with Number position, retained ByteArray data, default values, static SAMPLE_DATA, cloning, formatting and reflection. Static and reflective native class admission share one profile predicate. EventDispatcher delivers authored events; no Sound dynamic callback or playback is claimed. [SWF fixture](../tests/fixtures/avm2/swf10/SampleDataEventMovie.as), [GC fixture](../tests/fixtures/avm2/swf10/SampleDataEventGCMovie.as), [legacy payload fixture](../tests/fixtures/avm2/swf9_spatial_gate/LegacyPayloadEventMovie.as), [tutorial](../examples/actionscript/swf10_sample_data_event/README.md).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SampleDataEventMovie.as
```

[Targeted CI](https://github.com/bhgv/flashVM/actions/runs/51917993537): five native tests, both ASC variants of the new event and tutorial, SWF9 reflection gates and static rejection succeeded on Linux x86-64 and ARM64. Each event and tutorial SWF used four JIT native entries and no fallback. The last job step failed while compiling the unrelated Player9LibraryMovie due to ASC ambiguity of String.fromCharCode. The original legacy fixture is preserved. In the first full run the two-tick GC fixture succeeded, but the general one-tick loop mistakenly ran it again. [Corrected full CI](https://github.com/bhgv/flashVM/actions/runs/51918878745) passed on Linux x86-64 and ARM64, including dedicated GC and legacy event checks. Per architecture: 197 real SWF interpreter/JIT pairs (169 timeline, six input, four spatial raster, 18 Graphics raster), eight supplemental native pairs; CTest groups 17, 43, 6, 3, 462 (28 skipped), 9, 280 (3 skipped), 23 passed with no failures. Headless C geometry passed on both architectures. The IDE catalogue and bilingual class/field articles are registered; local global help verification passed (7,777 originals, 9,416 language views, 10,614 reachable pages). Translation gaps remain. This is a typed event contract, not dynamic Sound generation; R08 remains open.

## 0.2548 — R07 · Source-root geometric script masks in BitmapData.draw

The same retained drawing basis now reaches both sides of a geometric script mask group. The mask parent's affine chain is composed to the source root without inverting it, preserving the root scroll origin. A reciprocal link inside the subtree stays active after the source is removed from Stage. External peers keep legacy attachment and mapping. No changes to public C ABI or Stage/AVM1 admission; the interpreter and JIT native methods reach the same renderer. [Implementation](../src/standard/movieclip_script_mask_render.inc), [fixture](../tests/fixtures/avm2/swf10/SpatialBitmapMaskMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_bitmap_mask/README.md).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialBitmapMaskMovie.as
```

[Targeted CI](https://github.com/bhgv/flashVM/actions/runs/51916052119) passed on x86-64 and ARM64, including nine attached/detached/cleared mask checks, eight native entries for draw and five for mask in both ASC variants. [Full CI](https://github.com/bhgv/flashVM/actions/runs/51916633100) passed on Linux x86-64 and ARM64 (work branch 0.2547, renumbered to preserve the published source-root draw series). Per architecture: 187 real SWF interpreter/JIT pairs (159 timeline, six input, four spatial raster, 18 Graphics raster), eight additional native AMF/Array/enumeration/primitive pairs, and the SWF9/SWF13 admission matrix. CTest groups: 17 early numeric, 43 AVM2, six legacy Transform, three bitmap drawing, 462 broad (434 passed, 28 skipped), nine legacy stroke/duplicate, 280 geometry/raster (277 passed, three separately exercised), 23 C ABI/tutorial and 13 minimal. The final fixture checks 12 pixel relations, the tutorial three. Both ASC variants used respectively six and three actual native JIT entries with zero interpreter-mode native entries. Merged global help generation validates 7767 originals, 9406 language views and 10602 reachable pages.

The scoped mask policy is analytic and not yet independently verified against Flash Player. External masks, script-mask groups with alpha coverage, spatial text, Scale9, axis/hinted strokes and Stage3D remain open.

## 0.2547 — R07 · Source-root spatial BitmapData.draw

[Shared C ABI](FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.md) composes descendant poses without inverting the drawing root. Root and external authored poses are excluded, its scroll origin retained, local cameras selected within the subtree. AVM2 BitmapData.draw applies the caller matrix after perspective. Ordinary Stage and AVM1/internal draw retain their paths. Detached source descendants remain drawable because removal admission stops at the source, while removed children no longer paint. [Native test](../tests/avm2_scene3d_projection.cpp), [C89 tutorial](../examples/embedding/scene3d_clip/README.md), [AS3 tutorial](../examples/actionscript/swf10_spatial_bitmap_draw/README.md), [fixture](../tests/fixtures/avm2/swf10/SpatialBitmapDrawMovie.as).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialBitmapDrawMovie.as
```

[Initial targeted CI](https://github.com/bhgv/flashVM/actions/runs/51914980257) passed the five native projection/bitmap tests on both architectures and exposed a detached-child admission regression in the real SWF. The scoped removal query corrects that path. [Full CI](https://github.com/bhgv/flashVM/actions/runs/51915658421) passed on Linux x86-64 and ARM64 (work branch 0.2546, renumbered after the independent IDE help change). Per architecture: 183 real SWF interpreter/JIT pairs (155 timeline, six input, four spatial raster, 18 Graphics raster), eight additional native AMF/Array/enumeration/primitive pairs, and the SWF9/SWF13 admission matrix. CTest groups: 17 early numeric, 43 AVM2, six legacy Transform, three bitmap drawing, 462 broad (434 passed, 28 skipped), nine legacy stroke/duplicate, 280 geometry/raster (277 passed, three separately exercised), 23 C ABI/tutorial and 13 minimal. The new fixture checks 11 pixels/relations and the tutorial checks two; both ASC variants used respectively eight and three actual native JIT entries with no interpreter entries or fallback. C89 tutorial prints subtree 5.000 7.000 0.000. Local global help generation validates 7521 originals, 8918 language views and 9976 reachable pages.

Spatial script-mask groups in draw, text, Scale9, axis/hinted strokes and exact camera/near-plane reference behavior remain open. No SWF13 admission or Stage3D.

## 0.2545 — R07 · Shared screen stroke coverage and hit test

[Shared C ABI](FVM_SCENE3D_SCREEN_STROKE_OUTLINE_DEVICE.md) constructs device-pixel coverage from the projected centerline and a positive-width pen. Spatial shape hit testing uses the same constructor with an identity host affine in logical Stage pixels. Masks and normal local strokes retain existing rules; an invisible local-plane point need not exclude visible screen-pen coverage. Tests cover none, hairline, hidden planes and width boundaries. [C89 tutorial](../examples/embedding/stroke_outline/README.md), [AS3 tutorial](../examples/actionscript/swf10_projective_stroke/README.md), [numeric test](../tests/avm2_scene3d_path.cpp).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_projective_stroke_render flashVM/tests/fixtures/avm2/graphics_projective_stroke/GraphicsProjectiveStrokeMovie.as
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51913158971) passed on Linux x86-64 and ARM64 (work branch originally numbered 0.2543; release renumbered after global help and R48 roadmap integration). Per architecture: 179 real SWF interpreter/JIT pairs (151 timeline, six input, four spatial raster, 18 Graphics raster), twelve SWF9 and two SWF13 admission/rejection pairs. CTest groups: 17 early numeric, 43 AVM2, six legacy Transform, 462 broad (434 passed, 28 skipped), nine legacy stroke/duplicate, 280 geometry/raster (277 passed, three separately exercised), 23 C ABI/tutorial and 13 minimal. Five new AS3 hitTestPoint checks, 27 RGB/alpha probes in two host views and detached recording after GC; both ASC variants used 17 native JIT entries with no fallback. [Targeted CI](https://github.com/bhgv/flashVM/actions/runs/51912528627) also passed on both architectures. Numeric test and C89 example passed locally.

Exact Flash Player pixel boundary behavior, near-plane caps, partial axis modes, pixelHinting, host-scale hit semantics and BitmapData.draw remain open. No SWF13 admission or Stage3D.

## 0.2542 — R07 · Projected screen-width centerlines

[Shared centerline C ABI](FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.md) uses the same bounded homogeneous subdivision as fill projection, clips open chains individually and preserves explicit visible rings. The native display path uses screen-space coverage expansion for scale mode none and hairline without pixel hinting. Padded viewport clipping avoids synthetic visible edge caps; local inverse bitmap/gradient sampling remains shared. [C89 comparison](../examples/embedding/stroke_outline/README.md), [AS3 tutorial](../examples/actionscript/swf10_projective_stroke/README.md), [numeric test](../tests/avm2_scene3d_path.cpp), [real SWF](../tests/fixtures/avm2/graphics_projective_stroke/GraphicsProjectiveStrokeMovie.as).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_projective_stroke_render flashVM/tests/fixtures/avm2/graphics_projective_stroke/GraphicsProjectiveStrokeMovie.as
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51912100680) passed on Linux x86-64 and ARM64 (work branch originally numbered 0.2541; release renumbered after the independent SWF history integration). Per architecture: 179 real SWF interpreter/JIT pairs (151 timeline, six input, four spatial raster, 18 Graphics raster), twelve SWF9 and two SWF13 admission/rejection pairs. CTest groups: 17 early numeric, 43 AVM2, six legacy Transform, 462 broad (434 passed, 28 skipped), nine legacy stroke/duplicate, 280 geometry/raster (277 passed, three separately exercised), 23 C ABI/tutorial and 13 minimal. The fixture checks 27 RGB/alpha probes in two host views, direct and detached recording after GC; both compiler variants used 15 native JIT entries with no fallback. [Targeted CI](https://github.com/bhgv/flashVM/actions/runs/51911732964) also passed. Local C++98/FMA and ASan/UBSan numeric tests passed (LeakSanitizer disabled); C89 tutorial gives normal/screen edge 0/1.

Near-depth cuts create an open endpoint; tessellated curve join and AA precision remain approximations. Axis-dependent modes, pixelHinting, exact screen-width hit tests and BitmapData.draw spatial basis remain open. No SWF13 admission or Stage3D.

## 0.2540 — R07 · Qualified ASC fixture names and legacy filter acceptance

The ASC fixture wrapper accepts one explicit dotted document class (`--document-class`), preserves the original default-package/eager cases and rejects use with multiple sources or vector oracles. Its [independent host unit test](../tests/fixtures/avm2/swf10/test_asc_movie.py) checks short/long SWF tag headers, SymbolClass root character id zero and the no-document DoABC path without Java. It is registered as `flashvm_asc_movie_host`.

The earlier 0.2538 `FiltersMovie` diagnostic is corrected: ASC had produced `demo.FiltersMovie`, but the wrapper emitted unqualified `FiltersMovie` in SymbolClass. That explains the -3 load error. With the actual class name and four host ticks (initialization plus three ENTER_FRAME events), all seven expected trace lines pass in both engines and both ASC optimization variants on x86-64 and ARM64, including filter family copies, BitmapData.applyFilter and the explicit cache preference.

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --swf-version 9 --ticks 4 --document-class demo.FiltersMovie flashVM/tests/fixtures/avm2/demo/FiltersMovie.as
```

[Packaged ASC and registered host CTest](https://github.com/bhgv/flashVM/actions/runs/51910768735) passed on both architectures. The two optimized/unoptimized runs each report seven native JIT entries per architecture. The original Flex pixel fixture is still a distinct test. No new runtime or SWF 13 admission change.

## 0.2539 — R07 · Project normal local stroke coverage

[Shared stroke outline C ABI](FVM_PATH_STROKE_OUTLINE.md) expands a local positive-width centerline into closed polygons with consistent winding. Bodies, caps, bevel/round/clipped-miter joins and subdivided curves compose as one nonzero coverage union. After projection and clipping, solid, bitmap and gradient normal strokes use that same coverage; local bitmap/gradient coordinates are sampled via the inverse map. The retained recording snapshots geometry and styles. Native C89 clients and the interpreter/JIT display path use the same implementation.

[Numeric test](../tests/stroke_outline.cpp), [real SWF](../tests/fixtures/avm2/graphics_projective_stroke/GraphicsProjectiveStrokeMovie.as), [pixel runner](../tests/avm2_graphics_projective_stroke_render.cpp), [C89 tutorial](../examples/embedding/stroke_outline/README.md), [AS3 tutorial](../examples/actionscript/swf10_projective_stroke/README.md).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_projective_stroke_render flashVM/tests/fixtures/avm2/graphics_projective_stroke/GraphicsProjectiveStrokeMovie.as
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51910120680) passed on Linux x86-64 and ARM64. Per architecture: 177 real SWF interpreter/JIT pairs (149 timeline, six input, four spatial raster, 18 Graphics raster), twelve SWF9 and two SWF13 admission/rejection pairs. CTest groups: 17 early numeric, 43 AVM2, six legacy Transform, 462 broad (434 passed, 28 skipped), nine legacy stroke/duplicate, 280 geometry/raster (277 passed, three separately exercised), 23 C ABI/tutorial and 12 minimal. The new fixture compares 22 RGB/alpha probes in two host views, direct and detached output after GC; both compiler variants used 13 native JIT entries with no fallback. [Targeted CI](https://github.com/bhgv/flashVM/actions/runs/51909184965) also passed. Local C++98/FMA and ASan/UBSan numeric tests passed; LeakSanitizer was unavailable in the local execution sandbox.

The bounded local 1/32-pixel curve tolerance is a FlashVM approximation, not exact Adobe AA. Hairlines, pixel hinting, nonnormal scale modes, native SWF-authored stroke variants, explicit gradient UV/UVT and full BitmapData.draw spatial semantics remain open. No SWF 13 admission or Stage3D.

## 0.2538 — R07 · Inverse projective bitmap and gradient contour paints

[Projective paint C ABI](FVM_PROJECTIVE_PAINT.md) prepares a copied inverse device homography from the shared world/camera/host plane, with positive normalized depth. Ordinary bitmap and gradient fill matrices keep their local meaning. Projected path coverage and inverse sample share the same plane; direct and detached raster reuse existing bitmap/gradient samplers and alpha composition. Recording copies the map, accounts for cropped tile origins and declines the affine-only cache key. The retained bitmap memory-limit path now checks recording extent instead of assuming a destination pointer.

[Numeric and pixel regression](../tests/projective_paint.cpp), [real SWF](../tests/fixtures/avm2/graphics_projective_paint/GraphicsProjectivePaintMovie.as), [native pixel runner](../tests/avm2_graphics_projective_paint_render.cpp), [C89 tutorial](../examples/embedding/projective_paint/README.md), [AS3 tutorial](../examples/actionscript/swf10_projective_paint/README.md).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_projective_paint_render flashVM/tests/fixtures/avm2/graphics_projective_paint/GraphicsProjectivePaintMovie.as
```

AS3 filters and `cacheAsBitmap` use the shared native retained state instead of the AVM1 prototype shadow; a separate SWF9 fixture verifies detached filter snapshots and reset.

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51908792518), Linux x86-64 and ARM64, 173 successful real-SWF interpreter/JIT pairs per architecture (including two ASC variants of the projective-paint fixture: 17 independent pixel probes, two views, nine native JIT entries). Also 12 SWF9 admission pairs and two SWF13 rejection pairs. CTest groups: 16/43/6/461 (434 passed, 27 skipped)/9/278 (276 passed, two separately exercised)/22; minimal build 10. Legacy Flex `FiltersMovie` compiled with ASC fails with [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) (-3) in both engines with both the original and new display bindings; this known compatibility gap is not counted as passed.

Near/horizon visibility and the local coordinate bound are FlashVM numerical policies. Perspective strokes, explicit gradient UV/UVT, precise historical AA and full BitmapData.draw spatial semantics remain open; no Stage3D or SWF 13 admission.

## 0.2537 — R07 · Projected explicit bitmap meshes, shared coverage and UVT

[Native device projection](FVM_GRAPHICS_MESH_PROJECT_DEVICE.md) clips retained local triangles against positive homogeneous depth and the four viewport planes. The fan retains source triangle IDs, combines local UV/UVT with reciprocal world depth and preserves culling and painter order. Normal Stage and detached recording use the same common C ABI. A single canonical edge calculation now handles top-left coverage and interpolation; the previously failing x86-64 near-plane raster is covered by a numerical regression of every interior pixel with half alpha.

[Numeric and raster regression](../tests/graphics_mesh_project.cpp), [real SWF](../tests/fixtures/avm2/graphics_projective_mesh/GraphicsProjectiveMeshMovie.as), [pixel runner](../tests/avm2_graphics_projective_mesh_render.cpp), [AS3 tutorial](../examples/actionscript/swf10_projective_mesh/README.md), [C89 tutorial](../examples/embedding/graphics_mesh_project/README.md).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_projective_mesh_render flashVM/tests/fixtures/avm2/graphics_projective_mesh/GraphicsProjectiveMeshMovie.as
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51906477356) passed on Linux x86-64 and ARM64. Per architecture: 15 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 460 broad (434 passed, 26 skipped), nine legacy stroke/duplicate, 278 raster/geometry (276 passed, two separately exercised runners), 21 C ABI/tutorial and eight minimal checks. 167 real SWF interpreter/JIT pairs (143 timeline, 6 input, 4 spatial raster, 14 Graphics raster); twelve SWF 9 static and two SWF 13 admission pairs explicitly rejected. The new fixture compares 14 independent RGB/alpha probes in two host views, direct and detached output after GC; both compiler variants used nine native JIT entries with no fallback. Earlier x86-64 disagreement between coverage and sampling and ARM64 FMA clipping discrepancy were reproduced locally and corrected, not skipped. Skips are not counted as passes.

Output caps, positive normalized near depth and numeric intersection policy are FlashVM choices. No ordinary non-mesh world-perspective bitmap/gradient/stroke paint, explicit gradient UV/UVT, Stage3D or SWF 13 admission.

## 0.2536 — R07 · Native GraphicsStroke and shared bitmap line styles

[GraphicsStroke](AVM2_SWF10_GRAPHICS_STROKE.md) retains seven typed fields and exact live IGraphicsFill identity. IGraphicsStroke and its exact Vector specialization use appended native tokens; the three existing marker vectors retain their IDs. The shared raw line-state helper publishes the width, caps/joins, scale and hint settings for legacy lineStyle, AS3 lineStyle and transactional drawGraphicsData. Solid, gradient and bitmap stroke paint reuse the existing retained descriptors; [Graphics.lineBitmapStyle](AVM2_GRAPHICS_LINEBITMAPSTYLE.md) also uses that bitmap publisher. Completed paths retain independent paint, and a duplicate retains live bitmap identity without sharing the editable path table.

[Headless C++98 regression](../tests/avm2_graphics_stroke_data.cpp), [real SWF](../tests/fixtures/avm2/graphics_stroke_data/GraphicsStrokeDataMovie.as), [dynamic SWF 9 gate](../tests/fixtures/avm2/graphics_stroke_data_gate/GraphicsStrokeDataGateMovie.as), [pixel regression](../tests/avm2_graphics_stroke_data_render.cpp), [bitmap duplicate/GC regression](../tests/movieclip_script_bitmap_stroke.cpp), [AS3 tutorial](../examples/actionscript/swf10_graphics_stroke/README.md).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_stroke_data_render flashVM/tests/fixtures/avm2/graphics_stroke_data/GraphicsStrokeDataMovie.as
```

Acceptance: [targeted CI](https://github.com/bhgv/flashVM/actions/runs/51903893697) and [full CI](https://github.com/bhgv/flashVM/actions/runs/51904627903) passed on Linux x86-64 and ARM64. Per architecture: 14 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 459 broad (434 passed, 25 skipped), nine legacy stroke/duplicate checks, 278 raster/geometry (276 passed, two SWF runners separately exercised), 20 C ABI/tutorial and six minimal checks. 163 successful real SWF interpreter/JIT pairs (141 timeline, 6 input, 4 spatial raster, 12 Graphics raster), twelve SWF 9 static and two SWF 13 admission pairs explicitly rejected. The new fixture compares 15 independent RGB/alpha probes in two host views, including direct/detached output after GC; both compiler variants used five native JIT entries with no fallback. Skips are not counted as passes.

Null/NaN disable semantics, bounded callback-free batch and invalid selector checks are FlashVM policies. readGraphicsData, graphics shader records, explicit world-perspective sampling and full mask/filter compatibility remain open; SWF 13 admission remains disabled.

## 0.2535 — R07 · Native GraphicsGradientFill and shared gradient snapshots

[GraphicsGradientFill](AVM2_SWF10_GRAPHICS_GRADIENT_FILL.md) retains all eight typed fields, including exact Array/Matrix identities, without overlapping the earlier constructor slot or renumbering native tokens. The [transactional batch](FVM_GRAPHICS_CLIP_DRAW_DATA.md) copies own numeric entries from the three arrays and checked matrix/option values. The ordinary pen and batch share the same numeric stop encoder, configuration and retained gradient publisher; callbacks remain confined to the ordinary script-argument path. Path and batch publication now have separate source modules with a common retained-geometry helper.

[Headless C++98 regression](../tests/avm2_graphics_gradient_data.cpp), [real SWF](../tests/fixtures/avm2/graphics_gradient_data/GraphicsGradientDataMovie.as), [dynamic SWF 9 gate](../tests/fixtures/avm2/graphics_gradient_data_gate/GraphicsGradientDataGateMovie.as), [pixel regression](../tests/avm2_graphics_gradient_data_render.cpp), [AS3 tutorial](../examples/actionscript/swf10_graphics_gradient_fill/README.md).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_gradient_data_render flashVM/tests/fixtures/avm2/graphics_gradient_data/GraphicsGradientDataMovie.as
```

Acceptance: [targeted CI](https://github.com/bhgv/flashVM/actions/runs/51902846291) and [full CI](https://github.com/bhgv/flashVM/actions/runs/51903375884) passed on Linux x86-64 and ARM64. Per architecture: 13 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 457 broad (433 passed, 24 skipped), 275 raster/geometry (274 passed, one real SWF runner separately exercised), 20 C ABI/tutorial and five minimal checks. 155 successful real SWF interpreter/JIT pairs (135 timeline, 6 input, 4 spatial raster, 10 Graphics raster); ten SWF 9 static and two SWF 13 admission pairs explicitly rejected. The new fixture compares 14 independent RGB/alpha probes in two host views, direct and detached output after GC. Both ASC variants used seven native JIT entries with no interpreter entries or fallback. Skips are not counted as passes.

The callback-free dense numeric input policy, bounds and transaction are FlashVM choices. GraphicsStroke, readGraphicsData, explicit gradient UV/UVT and world-perspective sampling remain open; SWF 13 admission is not enabled.

## 0.2534 — R07 · Native GraphicsBitmapFill and shared retained bitmap styles

[GraphicsBitmapFill](AVM2_SWF10_GRAPHICS_BITMAP_FILL.md) is a typed SWF 10 native record implementing IGraphicsData and IGraphicsFill. The record retains exact bitmap and matrix references; the batch snapshots coefficients/flags at draw time and keeps live bitmap pixels. The same native style helper is used by beginBitmapFill and drawGraphicsData; explicit mesh UV/UVT remains in the shared mesh raster. Existing native IDs are not renumbered, and new record construction uses the common record predicate.

[SWF fixture](../tests/fixtures/avm2/graphics_bitmap_data/GraphicsBitmapDataMovie.as), [SWF 9 dynamic gate](../tests/fixtures/avm2/graphics_bitmap_data_gate/GraphicsBitmapDataGateMovie.as), [direct/detached pixel checks](../tests/avm2_graphics_bitmap_data_render.cpp), [AS3 tutorial](../examples/actionscript/swf10_graphics_bitmap_fill/README.md).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_bitmap_data_render flashVM/tests/fixtures/avm2/graphics_bitmap_data/GraphicsBitmapDataMovie.as
```

Acceptance: [targeted CI](https://github.com/bhgv/flashVM/actions/runs/51900794205) and [full CI](https://github.com/bhgv/flashVM/actions/runs/51901350324) passed for Linux x86-64 and ARM64. Per architecture: 12 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 455 broad (432 passed, 23 skipped), 275 raster/geometry (274 passed, one real SWF runner separately exercised), 20 C ABI/tutorial and four minimal checks. 147 successful real SWF interpreter/JIT pairs (129 timeline, 6 input, 4 spatial raster, 8 Graphics raster), eight SWF 9 static and two SWF 13 admission pairs explicitly rejected. The bitmap raster fixture compares ten independent RGB/alpha probes in two host views, direct and detached output after GC; both compiler variants used four native JIT entries with no interpreter entries or fallback. Existing bitmap stroke, triangle, path and batch regressions passed. Skips are not counted as passes.

Null source, invalid/singular matrix and disposed bitmap follow the bounded shared native style contract. Gradient/stroke records, additional bitmap sampling compatibility, world-perspective textured paths and SWF 13 admission remain open.

## 0.2533 — R07 · Transactional drawGraphicsData through the common C ABI

[Shared batch C ABI](FVM_GRAPHICS_CLIP_DRAW_DATA.md) applies the four admitted native graphics-data record classes in order. It decodes the current typed vectors with the existing numeric path/mesh helpers, shares solid-fill state updates with the legacy pen, and prepares changes in private managed state. Both native display-state and path-table identities survive the final map exchange. Prior geometry and styles survive every rejected batch; inputs are copied and may be edited afterwards. The same dispatcher serves interpreter and JIT.

[SWF 10 draw/rollback fixture](../tests/fixtures/avm2/graphics_data_draw/GraphicsDataDrawMovie.as), [SWF 9 method gate](../tests/fixtures/avm2/graphics_data_draw_gate/GraphicsDataDrawGateMovie.as), [direct/detached pixel regression](../tests/avm2_graphics_data_render.cpp), [AS3 tutorial](../examples/actionscript/swf10_draw_graphics_data/README.md).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_data_render flashVM/tests/fixtures/avm2/graphics_data_draw/GraphicsDataDrawMovie.as
```

Acceptance: [targeted CI](https://github.com/bhgv/flashVM/actions/runs/51899648336), [raster/C90 CI](https://github.com/bhgv/flashVM/actions/runs/51899916628) and [full CI](https://github.com/bhgv/flashVM/actions/runs/51900222116) passed for Linux x86-64 and ARM64. Per architecture: 12 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 454 broad (432 passed, 22 skipped), 275 raster/geometry (274 passed, one real SWF runner separately exercised), 20 C ABI/tutorial and four minimal checks. 139 successful real-SWF interpreter/JIT pairs (123 timeline, 6 input, 4 spatial raster, 6 Graphics raster); six SWF 9 and two SWF 13 admission pairs explicitly rejected. The new batch regression checks ten independent RGB/alpha probes in two host views, before/after detached capture and GC, including both style order and rollback; direct C tests also exhaust shared work after the fill and mesh have been staged.

The all-or-nothing transaction and bounded list are FlashVM policies. This is native SWF 10 Graphics, not Stage3D; readGraphicsData, other fill/stroke records, backend mask/filter interactions and explicit world-perspective texture paths remain open. No SWF 13 admission.

## 0.2532 — R07 · Typed graphics-data records and marker vectors

[Native graphics data](AVM2_SWF10_GRAPHICS_DATA.md): GraphicsTrianglePath retains its three nullable numeric vectors and validates the culling selector before writing. GraphicsSolidFill retains a typed color and alpha; GraphicsEndFill is a zero-argument marker. GraphicsPath and GraphicsTrianglePath implement IGraphicsPath/IGraphicsData; solid and end-fill implement IGraphicsFill/IGraphicsData. Exact Vector specializations for all three markers share existing vector coercion, GC and methods. Previously published type IDs remain stable.

[SWF 10 fixture](../tests/fixtures/avm2/graphics_data_objects/GraphicsDataObjectsMovie.as), [SWF 9 dynamic gate](../tests/fixtures/avm2/graphics_data_gate/GraphicsDataGateMovie.as), [later-frame GC fixture](../tests/fixtures/avm2/graphics_data_gc/GraphicsDataGCMovie.as), [AS3 tutorial](../examples/actionscript/swf10_graphics_data/README.md).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --ticks 3 flashVM/tests/fixtures/avm2/graphics_data_gc/GraphicsDataGCMovie.as
```

Acceptance: [targeted CI](https://github.com/bhgv/flashVM/actions/runs/51898547009) and [full CI](https://github.com/bhgv/flashVM/actions/runs/51899243235) passed for Linux x86-64 and ARM64. Per architecture: 12 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 453 broad (432 passed, 21 skipped), 275 raster/geometry (274 passed, one real SWF runner separately exercised), 20 C ABI/tutorial and four minimal checks. 131 successful real-SWF interpreter/JIT pairs (117 timeline, 6 input, 4 spatial raster, 4 Graphics raster), six SWF 9 and two SWF 13 admission pairs explicitly rejected. The later-frame fixture confirms that the marker Vector, records and inner vectors survive host GC.

No implicit draw occurs when constructing a record; rendering uses the existing common drawPath/drawTriangles C ABIs. The marker interface acceptance is limited to the admitted native classes; drawGraphicsData/readGraphicsData, other fill/stroke records, user-authored marker implementations, typed AMF3 aliases, worker transport and SWF 13 playback remain open. Invalid culling fails atomically (FlashVM policy).

## 0.2531 — R07 · Native GraphicsPath object

[AS3 GraphicsPath](AVM2_SWF10_GRAPHICS_PATH_OBJECT.md) is a typed managed native object available from SWF 10. Its constructor retains exact vector identities; null vectors are allocated lazily and published only after successful native append. Winding is checked on construction and assignment. moveTo, lineTo, curveTo, wideMoveTo and wideLineTo delegate to the common [live vector C ABI](FVM_GRAPHICS_PATH_VECTOR_APPEND.md), avoiding duplicate interpreter and JIT numeric implementations.

[SWF 10 fixture](../tests/fixtures/avm2/graphics_path_object/GraphicsPathObjectMovie.as), [SWF 9 dynamic gate](../tests/fixtures/avm2/graphics_path_object_gate/GraphicsPathObjectGateMovie.as), [later-frame GC fixture](../tests/fixtures/avm2/graphics_path_object_gc/GraphicsPathObjectGCMovie.as), [AS3 tutorial](../examples/actionscript/swf10_graphics_path_object/README.md).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --ticks 3 flashVM/tests/fixtures/avm2/graphics_path_object_gc/GraphicsPathObjectGCMovie.as
```

Acceptance: [targeted CI](https://github.com/bhgv/flashVM/actions/runs/51897740903) and [full CI](https://github.com/bhgv/flashVM/actions/runs/51898214304) passed on Linux x86-64 and ARM64. Per architecture: 12 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 453 broad (432 passed, 21 skipped), 275 raster/geometry (274 passed, one real SWF runner separately exercised), 20 C ABI/tutorial and four minimal checks. 121 successful real-SWF interpreter/JIT pairs (107 timeline, 6 input, 4 spatial raster, 4 Graphics raster), four SWF 9 and two SWF 13 admission pairs explicitly rejected. The later-frame fixture confirms that GraphicsPath retains its typed vectors across host GC.

This does not expose IGraphicsData, IGraphicsPath, GraphicsTrianglePath, drawGraphicsData, the cubic method or SWF 13 playback. The bounded numeric policy and atomic behavior on errors are deliberate FlashVM restrictions; historical malformed-input compatibility and physical Player oracles remain open.

## 0.2530 — R07 · Transactional append into live GraphicsPath vectors

[Shared native append and validation C ABI](FVM_GRAPHICS_PATH_VECTOR_APPEND.md) validates one selector by the same rules as the full decoder and appends the command plus numeric operands to rooted, exact same-context Vector.&lt;int&gt; and Vector.&lt;Number&gt;. Both buffers reserve before logical publication; the existing elements and lengths are preserved on failure. The common VM work counter and native size caps apply; ignored wide coordinates are copied, not interpreted. No AS3 class is admitted yet.

[Native regression](../tests/avm2_graphics_path_vector.cpp) verifies invalid selectors, types, ownership, operand count, version, fixed vectors, size caps, between-buffer work failure and GC; [internal C++98 tutorial](../examples/embedding/graphics_path_vector/README.md) shows copy and decode after GC.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_path_vector flashvm_examples_embedding_graphics_path_vector_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_path_vector|flashvm_examples_embedding_graphics_path_vector_main)$' -V
```

Acceptance: [targeted CI](https://github.com/bhgv/flashVM/actions/runs/51896427416) on x86-64/ARM64 in minimal and player-images; [full CI](https://github.com/bhgv/flashVM/actions/runs/51897353509) per architecture: 12 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 453 broad (432 passed, 21 skipped), 275 raster/geometry (274 passed, one real SWF runner separately exercised), 20 C ABI/tutorial and four minimal checks. 111 successful real-SWF interpreter/JIT pairs (97 timeline, 6 input, 4 spatial raster, 4 Graphics path/triangle raster); two SWF 9 static option-admission pairs and two SWF 13 pairs explicitly rejected. The new tutorial printed the retained endpoint (12, 8) on both architectures.

This is a common native building block for GraphicsPath; the ActionScript object, its live property accessors, drawGraphicsData/GraphicsTrianglePath and IGraphicsData remain open. No SWF 13 admission.

## 0.2529 — R07 · Graphics selector class tokens and versioned definitions

[Native option classes](AVM2_SWF10_GRAPHICS_OPTIONS.md): GraphicsPathCommand, GraphicsPathWinding, TriangleCulling from SWF 10. The shared option table uses the C ABI path selector values; constants are own non-enumerable fixed members. Native class tokens support direct and reflective name resolution, immutable constants, and use by the existing drawPath/drawTriangles bridges. The shared SWF-level gate now covers both static ABC admission and reflective definitions for the SWF 10 vector, geometry and Graphics option classes.

[SWF 10 fixture](../tests/fixtures/avm2/graphics_options/GraphicsOptionsMovie.as), [dynamic SWF 9 gate](../tests/fixtures/avm2/graphics_options_gate/GraphicsOptionsGateMovie.as), [static SWF 9 gate](../tests/fixtures/avm2/graphics_options_static_gate/GraphicsOptionsStaticGateMovie.as), [AS3 tutorial](../examples/actionscript/swf10_graphics_options/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_options_admission flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/graphics_options/GraphicsOptionsMovie.as
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51896134908), Linux x86-64 and ARM64, per architecture: 11 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 452 broad (431 passed, 21 skipped), 274 raster/geometry (273 passed, one real SWF runner separately exercised), 19 C ABI/tutorial and two headless minimal checks. 111 successful real-movie interpreter/JIT pairs (97 timeline, 6 input, 4 spatial raster, 4 Graphics path/triangle raster, including repeated examples); two SWF 9 static option-admission pairs and two SWF 13 pairs explicitly rejected before trace. Dynamic SWF 9 reflective rejection and the SWF 10 option fixture exercised both engines and two independent compiler settings.

No SWF 13 CUBIC_CURVE_TO class constant or playback admission yet. Typed instances of these option classes and complete historical class reflection/constructor behavior, GraphicsPath/GraphicsTrianglePath and IGraphicsData objects, perspective textured geometry and mixed Loader admission remain open.

## 0.2528 — R07 · Retained Graphics.drawTriangles

[AS3 drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.md) is admitted from SWF 10 using one native method table and [shared C ABI](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.md) for both execution modes and hosts. Typed vertices, indices and UV/UVT are checked and copied against VM work limits; culling occurs in local geometry, empty indices draw nothing, invalid input does not publish partially. Native retained parts store a flattened numeric mesh and a silhouette outline, keep the current bitmap live, reconstruct the affine device mesh without re-culling, and use the same raster for direct and detached output.

[Real SWF 10 fixture](../tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as), [SWF 9 reflection gate](../tests/fixtures/avm2/graphics_triangles_gate/GraphicsTrianglesGateMovie.as), [direct/recorded pixel runner](../tests/avm2_graphics_triangles_render.cpp), [AS3 tutorial](../examples/actionscript/swf10_graphics_triangles/README.md), [C89 retained tutorial](../examples/embedding/graphics_triangles/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_triangles_render flashvm_examples_embedding_graphics_triangles_main
ctest --test-dir build-r04 -R '^flashvm_examples_embedding_graphics_triangles_main$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_triangles_render flashVM/tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51894987673), on Linux x86-64 and ARM64, per architecture: 11 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 451 broad (431 passed, 20 skipped), 274 raster/geometry (273 passed, one real SWF runner separately exercised), 19 C ABI/tutorial and two headless minimal checks. 103 successful real-movie interpreter/JIT pairs (89 timeline incl. two repeated tutorial pairs, 6 input, 4 spatial raster, 4 GraphicsPath/Triangles raster); two SWF 13 pairs explicitly rejected. Actual SWF 10 triangle pixels match 10 independent probes at two host views and direct/recorded RGBA after GC; both compiler settings give five native JIT entries, zero fallback. Actual SWF 9 excludes the method. The [short gate](https://github.com/bhgv/flashVM/actions/runs/51894696326) also succeeded. C89 tutorial prints both 1 1, culled 0 1, preserved 1 in graphics and minimal builds.

Remaining: GraphicsPath/GraphicsTrianglePath and IGraphicsData, class constants, AA, explicit gradient UV, world perspective textured triangles, exact coverage/overlap semantics with vector sink and masks/filters, mixed Loader and historical input error oracle. Solid perspective/sink and bitmap/gradient without UV use an outline fallback. This is display-list Graphics, not Stage3D; playback admission remains SWF 10.

## 0.2527 — R07 · Affine copy and detached mesh replay

[Affine C ABI](FVM_GRAPHICS_MESH_COPY_AFFINE.md) copies transformed geometry while retaining UVT, indices and original surviving order; local culling is not reapplied after reflection. [Detached recording C entry](FVM_MOVIE_RASTER_MESH.md) owns the mesh and copied texture, counts it against the existing recording budget and uses the same native mesh raster during replay, including cropped/tile-local integer origin. Outlines serve bounds/measurement only; a mesh declines the existing outline-only cache key and solid-only preview.

[Numeric and detached pixel test](../tests/avm2_graphics_mesh_record.cpp), [C89 affine tutorial](../examples/embedding/graphics_mesh_transform/README.md), [C++98 recording tutorial](../examples/embedding/graphics_mesh_record/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh_record flashvm_examples_embedding_graphics_mesh_transform_main flashvm_examples_embedding_graphics_mesh_record_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_mesh_record|flashvm_examples_embedding_graphics_mesh_(transform|record)_main)$' -V
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51894173691) succeeded on Linux x86-64 and ARM64: 11 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 450 broad (431 passed, 19 skipped), 274 raster/geometry (273 passed, one real SWF runner separately exercised), 18 C ABI/tutorial checks per architecture. 95 real movie interpreter/JIT pairs (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath rendering) completed; two SWF 13 pairs still explicitly rejected. [Separate graphics/minimal gate](https://github.com/bhgv/flashVM/actions/runs/51893582847) also passed. Affine C89 example reports area -16 and sample 0.25/0.25; C++98 example reports detached red/green after releasing sources. Native recording verifies direct/replay equality, mirrored UV, UVT, crop offset and invalid admission.

No retained AS3 mesh or drawTriangles is published by this slice. No perspective world mesh projection, AA, Stage3D, GPU, cache-key or exact historical malformed-input oracle. Copy budget is checked on capture; clipped work and graphics availability are checked on replay. The existing recording's normal clear/error semantics are unchanged. Earlier R06/R07 outstanding work remains open.

## 0.2526 — R07 · Reference UV/UVT triangle raster

[Mesh raster C ABI](FVM_GRAPHICS_MESH_DRAW.md) uses pixel-center top-left coverage for both orientations and the existing texture sampler and straight RGBA compositor. Optional normalized UV/UVT, wrapping, edge extension, nearest and alpha-aware bilinear filtering, channel multiply/add. Preflight bounded clipped work; publish only active bytes after the complete draw, preserving stride padding and aliasing semantics.

[Pixel regression](../tests/avm2_graphics_mesh_draw.cpp), [C89 texture tutorial](../examples/embedding/graphics_mesh_draw/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh_draw flashvm_examples_embedding_graphics_mesh_draw_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_mesh_draw|flashvm_examples_embedding_graphics_mesh_draw_main)$' -V
```

Acceptance: [GitHub Actions 51892654992](https://github.com/bhgv/flashVM/actions/runs/51892654992) and [graphics/minimal gates 51892363046](https://github.com/bhgv/flashVM/actions/runs/51892363046), Linux x86-64 and ARM64. Per architecture, player-images: 10 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform/color/C, 449 broad SWF/AVM2/worker (430 passed, 19 explicitly skipped, 0 failed), 274 raster/path/mask/viewport (273 passed, one source-built runner skipped in CTest and executed separately) and 16 C ABI/tutorial checks. 95 interpreter/JIT pairs (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath raster); two SWF 13 admission rejection pairs, not playback. Analytic mesh checks: two opposite-winding triangles with shared diagonal, overlap alpha, atomic work limit, padding, affine UV quadrants, UVT, aliased texture, negative clipping, repeat, alpha-aware filtering and invalid style/UV. C89 tutorial prints quad red green blue yellow; budget 31 preserves 16 pixels. Separate minimal profile passes no-graphics validation and unchanged surface check. Relative links and line anchors checked in 12 changed reference/tutorial pages. Skips are not counted as passes.

This is a device-space reference C ABI, not retained AS3 drawTriangles or Stage3D; no world projection, gradient, stroke, mask integration or edge AA. No-graphics returns UNSUPPORTED after validation. Near-degenerate coverage and historical error behavior are not certified. Earlier open R06 and R07 gates remain open.

## 0.2525 — R07 · Numeric triangle mesh and UVT

[Mesh C ABI](FVM_GRAPHICS_MESH_BUILD.md) copies bounded indexed or consecutive triangles with optional normalized UV/UVT, validates every input before publication and preserves order of surviving source triangles. [Sample C ABI](FVM_GRAPHICS_MESH_SAMPLE.md) checks inclusive coverage and calculates affine UV or perspective-correct UVT; [outline C ABI](FVM_GRAPHICS_MESH_OUTLINE.md) returns equally oriented contours for a nonzero solid union. These functions are context/backend independent and intended for the shared native bridge.

[Numeric test](../tests/avm2_graphics_mesh.cpp), [C89 tutorial](../examples/embedding/graphics_mesh/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_graphics_mesh$' -V
```

Acceptance: [GitHub Actions 51891623100](https://github.com/bhgv/flashVM/actions/runs/51891623100), Linux x86-64 and ARM64, player-images. Per architecture: 9 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform/color/C, 448 broad SWF/AVM2/worker (429 passed, 19 explicitly skipped, 0 failed), 274 raster/path/mask/viewport (273 passed, one source-built runner skipped in CTest and executed separately) and 15 C ABI/tutorial checks. 95 interpreter/JIT pairs (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath raster); two SWF 13 admission rejection pairs, not playback. Each GraphicsPath JIT pixel run had 6 native entries. Mesh grid oracle tests 338 sample points across both orientations; C89 tutorial prints triangles 2, second area -100, uvt 0.190476 0.571429 2.100000, union 1 1, culled 1. Checked relative links and line anchors in 10 changed reference/tutorial pages. Skips are not counted as passes.

This slice does not publish AS3 drawTriangles, GraphicsTrianglePath, IGraphicsData or textured rasterization. Positive T, exact counts, coordinate bounds and degenerate handling are numeric safety policies; historical malformed-stream behavior and exact near-degenerate predicates remain open. R06 perspective strokes/bitmap/gradient/text, Stage3D and earlier outstanding gates remain open.

## 0.2524 — R07 · Typed Graphics path and winding

[Numeric C ABI](FVM_GRAPHICS_PATH_BUILD.md), [retained C ABI](FVM_GRAPHICS_CLIP_DRAW_PATH.md), [AS3 method and reflection](AVM2_GRAPHICS_DRAWPATH.md). Decode and copy typed paths through the existing retained pen, use the same method table for call and reflection, preserve the cursor on malformed input. SWF 10 drawPath uses evenOdd or nonZero; SWF 13 cubic selector and pen have a C ABI path, but actual SWF 13 playback remains beyond the current admission ceiling.

[Numeric test](../tests/avm2_graphics_path.cpp), [pixel test](../tests/avm2_graphics_path_render.cpp), [AS3 tutorial](../examples/actionscript/swf10_graphics_path/README.md), [C89 tutorial](../examples/embedding/graphics_path/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_path flashvm_tests_avm2_graphics_path_render
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_graphics_path$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_graphics_path_render flashVM/tests/fixtures/avm2/graphics_path/GraphicsPathMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_graphics_path_render --expect-unsupported --swf-version 13 \
  flashVM/tests/fixtures/avm2/graphics_path_cubic/GraphicsPathCubicMovie.as
```

Acceptance: [GitHub Actions 51890691755](https://github.com/bhgv/flashVM/actions/runs/51890691755), Linux x86-64 and ARM64, player-images. Per architecture: 8 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform/color/C, 447 broad SWF/AVM2/worker tests (428 passed, 19 explicitly skipped, 0 failed), 274 raster/path/mask/viewport (273 passed, one source-built runner skipped in CTest and executed separately) and 14 C ABI/tutorial checks. 95 pairs interpreter/JIT (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath raster); two independent compilations of the real SWF 13 movie rejected in both modes with UNSUPPORTED, not playback. Each GraphicsPath JIT pixel run had 6 native entries and zero fallback. Twelve analytic pixel probes for two device views, full direct vs detached RGBA equality after GC. C89 tutorial prints commands 10, evenOdd 1 0, nonZero 1 1, preserved 1, cubic 1 0 1 0. Checked 12 reference and tutorial pages, source anchors, historical tail. Skips are not counted as passes.

Separate retained parts across calls, GraphicsPathCommand/GraphicsPathWinding class tokens, GraphicsPath and IGraphicsData objects, drawGraphicsData, drawTriangles, UVT, mixed Loader and historical error oracle remain open. R06 perspective strokes/bitmap/gradient/text and Stage3D remain open. SWF 13 fixture checks admission rejection until R11; do not count as playback.

## 0.2523 — R06 · Actual perspective solid-fill raster

The [device projection C ABI](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md) moves the host affine into homogeneous numerators before division. [Rendering](AVM2_SPATIAL_RENDER.md) snapshots world/camera per node and uses the same numeric path for direct raster, detached recording, geometric mask, scrollRect and background. Flat chains retain the previous route; the affine preview cache is not used for a spatial fill.

[Pixel test](../tests/avm2_scene3d_render.cpp), [SWF10 fixture](../tests/fixtures/avm2/spatial_render/SpatialRenderMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_render/README.md), [C89 tutorial](../examples/embedding/scene3d_path_device/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_render flashVM/tests/fixtures/avm2/spatial_render/SpatialRenderMovie.as
```

Acceptance: [GitHub Actions 51888932145](https://github.com/bhgv/flashVM/actions/runs/51888932145), Linux x86-64 and ARM64, player-images. Per architecture: 7 early geometry, 43 focused AVM2, 6 legacy Transform/color/C tests, 445 SWF/AVM2/worker tests (427 passed, 18 explicitly skipped with code 77, 0 failed), 272 raster/path/mask/viewport and 13 C ABI/tutorial tests. 89 interpreter/JIT pairs (79 timeline, 6 input, 4 raster); every JIT raster run had 14 native entries without fallback. 14 analytic pixel probes for two host views and full RGBA equality of direct and recorded surfaces cover tilt, curve, eye crossing, hidden plane, mask, scrollRect, opaque background and flat sibling. C89 tutorial checked 6 vertices, bounds 10.000 8.000 13.000 14.000 and hit 1. Checked 26 reference/tutorial pages, history and commands. Skips are not counted as passes.

Perspective strokes, textures, gradients, text, BitmapData.draw, spatial Scale9, drag, special button state, mixed Loader and Stage3D/AGAL remain open. Dimensionless path sink capture returns UNSUPPORTED for a spatial node.

## 0.2522 — R06 · Projective fill geometry

The [C ABI](FVM_SCENE3D_PROJECT_FILL_PATH.md) accepts local paths with straight, quadratic and cubic segments, clips before perspective division and returns an independently owned Stage path. Adaptive de Casteljau subdivision is bounded by tolerance and work. The caller retains the fill rule; errors leave the input path and output slot unchanged.

[Regression](../tests/avm2_scene3d_path.cpp), [C89 tutorial](../examples/embedding/scene3d_path/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_path
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_path$' -V
```

Acceptance: [GitHub Actions 51887535883](https://github.com/bhgv/flashVM/actions/runs/51887535883), Linux x86-64 and ARM64, player-images profile. Per architecture: independent 851-point rectangle and 2004-sample reflected Bezier oracles plus eye-crossing curves, winding, budget and failure atomicity. 7 early geometry, 43 focused AVM2, 6 legacy Transform/color/C tests, 444 SWF/AVM2/worker tests (427 passed, 17 skipped with code 77, 0 failed), 272 raster/path/mask/viewport and 12 C ABI/tutorial tests. 85 interpreter/JIT pairs (79 timeline, 6 input); checked 13- and 1444-line numeric traces and 6 changed reference/tutorial pages. Tutorial checked 6 vertices, bounds 1.500 -1.000 3.000 1.000 and hit 1.

This is numeric fill geometry, not yet integrated display-list perspective rendering, textures, strokes or Stage3D.

## 0.2521 — R06 · Actual spatial AVM2 pointer input

The [own shape C ABI](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) and [local pointer C ABI](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md) reuse common numeric and geometric operations. [AS3 target selection](AVM2_SPATIAL_INPUT.md) admits spatial paths, masks, ancestor viewports and hitArea in painter order. MouseEvent.localX/Y and SWF10+ mouseX/Y account for camera; getObjectsUnderPoint uses the same geometry. Flat chains, SWF9 old properties and AVM1 route are retained. For flat input, also fix ancestor viewport admission without a sibling mask.

[Native regression](../tests/avm2_scene3d_hit.cpp), [actual input runner](../tests/avm2_scene3d_input.cpp), [SWF10 AS3](../tests/fixtures/avm2/spatial_input/SpatialInputMovie.as), [SWF9 AS3](../tests/fixtures/avm2/spatial_input/FlatInputMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_input/README.md), [C89 tutorial](../examples/embedding/scene3d_input/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_hit flashvm_tests_avm2_scene3d_input
ctest --test-dir build-r04 -V -R '^flashvm_tests_avm2_scene3d_hit$'
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_input flashVM/tests/fixtures/avm2/spatial_input/SpatialInputMovie.as \
  flashVM/examples/actionscript/swf10_spatial_input/SpatialInputTutorial.as
```

Acceptance: [GitHub Actions 51887049257](https://github.com/bhgv/flashVM/actions/runs/51887049257), Linux x86-64 and ARM64, player-images profile. Per architecture: 6 early geometry, 42 focused AVM2, 6 legacy Transform/color/C tests, 443 SWF/AVM2/worker tests (426 passed, 17 skipped with code 77, 0 failed), 271 raster/path/mask/viewport and 11 C ABI/tutorial tests. 79 interpreter/JIT timeline pairs and 6 actual SWF10/SWF9 input/tutorial pairs (both ASC variants); JIT had 25–28 native entries for each input test with no interpreter fallback. Independent displayobject_z (13 lines) and perspective_projection (1444 lines) traces matched within 1e-6. Checked 26 changed reference/tutorial pages, history and commands. Skipped external fixtures are not counted as passed.

Perspective rendering, spatial drag, special button state, exact bitmap/text picking, Scale9, screen-dependent strokes and mixed Loader versions remain open. Testing uses actual native host events, not physical devices.

## 0.2520 — R06 · Homogeneous rectangle clipping

The [numeric C ABI](FVM_SCENE3D_CLIP_RECT.md) clips a local z=0 rectangle before perspective division against positive depth W+Z/focal and four Stage edges. Returns up to nine vertices with local_x/y, stage_x/y and depth. Preserves local winding, accepts degenerate/empty geometry, and needs no allocation or context. Numerically unsafe results preserve out. This prepares a shared rendering API without changing original point queries or the rasterizer.

[Native regression](../tests/avm2_scene3d_clip_rect.cpp), [C89 tutorial](../examples/embedding/scene3d_clip_rect/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_clip_rect
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_clip_rect$' -V
```

**Acceptance:** [GitHub Actions 51885077919](https://github.com/bhgv/flashVM/actions/runs/51885077919) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 6 early numeric/C ABI checks, 42 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 442 broad AVM2/SWF/worker/channel/mutex tests (426 passed, 16 skipped by profile, 0 failed), 271 shape/path/mask/viewport/stroke/raster tests (all passed) and 10 C ABI and embedding tutorial checks. The new native clipping regression checks a 2491-point independent membership grid, the nine-vertex maximum, near-eye/viewport intersections, degenerate/empty output and failure-atomic validation. The C89 tutorial prints six vertices and Stage bounds (1.500, -1.000, 3.000, 1.000). All 79 interpreter/JIT pairs passed; every JIT run had nonzero native entries. Original Copy2D/Copy3D 13 lines and full perspective_projection 1444 lines, both ASC settings and engines, finite tolerance 1e-6. Relative links and line anchors checked in 8 changed reference/tutorial pages. Hardware rendering and other profiles are not certified.

The API is not yet wired into drawing, arbitrary target bounds, masks or actual input. The caller selects the eye threshold; equivalence to the Adobe Player eye boundary is not certified.

## 0.2519 — R06 · Projected Stage bounds

The [shared C ABI](FVM_SCENE3D_CLIP_STAGE_BOUNDS.md) projects local envelopes of the clip and each spatial descendant separately. The [forward numeric rectangle bound](FVM_SCENE3D_PROJECT_BOUNDS.md) accepts visible edge-on planes. SWF10+ [getBounds(stage), getRect(stage), hitTestPoint(false) and hitTestObject](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md) use the common host/interpreter/JIT implementation. Flat chains, SWF9 and AVM1 retain their former path. Empty/hidden geometry publishes zeros, eye crossing is an error, and failed C ABI calls preserve outputs.

[Native regression](../tests/avm2_scene3d_bounds.cpp), [AS3 test](../tests/fixtures/avm2/swf10/SpatialBoundsMovie.as), [C89 tutorial](../examples/embedding/scene3d_bounds/README.md), [AS3 tutorial](../examples/actionscript/swf10_spatial_bounds/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_bounds flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_bounds$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialBoundsMovie.as \
  flashVM/examples/actionscript/swf10_spatial_bounds/SpatialBoundsTutorial.as
```

**Acceptance:** [GitHub Actions 51884270588](https://github.com/bhgv/flashVM/actions/runs/51884270588) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 5 early numeric/C ABI checks, 41 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 441 broad AVM2/SWF/worker/channel/mutex tests (425 passed, 16 skipped by profile, 0 failed), 271 shape/path/mask/viewport/stroke/raster tests (all passed) and 9 C ABI and embedding tutorial checks. 79 interpreter/JIT pairs, every JIT run had nonzero native entries. Original Copy2D/Copy3D 13 lines and full perspective_projection 1444 lines, both ASC settings and engines, finite tolerance 1e-6. New C89 tutorial prints projected (160.000, 210.000, 210.000, 260.000) and flat (220.000, 270.000, 320.000, 370.000) edges. Relative links and line anchors checked in 28 changed reference/tutorial pages. Hardware rendering and other profiles are not certified.

Curve and stroke local rectangles give conservative envelopes, not exact raster bounds. Arbitrary target spaces, eye/viewport clipping, Scale9, screen-dependent strokes, masks for exact visible bounds, rasterization and input remain open.

## 0.2518 — R06 · Spatial shape point admission

[hitTestPoint(x,y,true)](AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) in SWF 10+ calls a [shared C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.md). Each spatial node is tested in its own local plane; keep the former 2D path, SWF9 and AVM1. Fills, ordinary positive-width strokes, mask admission and scrollRect share the projection. A hidden local plane does not preclude independently transformed descendants. The C ABI preserves output on errors. Complex functions are shared by interpreter, JIT and host.

[Native regression](../tests/avm2_scene3d_hit.cpp), [AS3 fixture](../tests/fixtures/avm2/swf10/SpatialShapeMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_hit/README.md), [C89 tutorial](../examples/embedding/scene3d_hit/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_hit flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_hit$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialShapeMovie.as \
  flashVM/examples/actionscript/swf10_spatial_hit/SpatialHitTutorial.as
```

**Acceptance:** [GitHub Actions 51883052663](https://github.com/bhgv/flashVM/actions/runs/51883052663) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 4 early numeric/C ABI checks, 40 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 440 broad AVM2/SWF/worker/channel/mutex tests (424 passed, 16 skipped by profile, 0 failed), 271 shape/path/mask/viewport/stroke/raster tests (all passed) and 8 C ABI and embedding tutorial checks. 74 ASC compilations and 75 interpreter/JIT pairs, every JIT run had nonzero native entries. Original Copy2D/Copy3D 13 lines and full perspective_projection 1444 lines, both ASC settings and engines, finite tolerance 1e-6. Links and anchors checked in 22 reference/tutorial pages; corrected older line anchors for frame blocks, initializers, scene controls and stroke styles. Hardware rendering and other profiles are not certified.

Hairline, pixelHinting and non-normal strokes temporarily retain affine testing. shapeFlag=false, hitTestObject, spatial Scale9, object bounds, raster, special text/bitmap hits and actual input remain open. The analytic trace suite does not certify full Player compatibility.

## 0.2517 — R06 · Prepared plane projection and bounds

Four new C89 [prepared plane](FVM_SCENE3D_PLANE_PREPARE.md) operations reuse the numeric projection layer: preparation, forward and inverse point mapping, and bounds of a wholly visible rectangle. No world or camera pointer is retained; four independent double rows retain separate W and Z/focal for eye proximity checks. A collapsed Z axis is allowed; a plane through the eye is rejected. All outputs are unchanged on failure. The original xyz point API and its computation order are unchanged.

[Native regression](../tests/avm2_scene3d_plane.cpp), [C89 tutorial](../examples/embedding/scene3d_plane/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_plane flashvm_tests_avm2_scene3d_math
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_(plane|math)$' -V
```

**Acceptance:** [GitHub Actions 51881472636](https://github.com/bhgv/flashVM/actions/runs/51881472636) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 3 early numeric/C ABI checks, 39 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 439 broad AVM2/SWF/worker/channel/mutex tests (423 passed, 16 skipped by profile, 0 failed), 7 C ABI and embedding tutorial checks. The new C tutorial produced bounds (160.000, 204.545, 200.000, 235.000), Stage point (176.923, 217.308) and local (40.000, 20.000). 70 ASC compilations, 71 interpreter/JIT pairs with nonzero native entries in every JIT run. Original Copy2D/Copy3D 13 lines and full perspective_projection 1444 lines, both ASC settings and engines, finite tolerance 1e-6. Links and line anchors checked in 16 reference/tutorial pages. Hardware rendering and other profiles are not certified.

These are numeric rectangle bounds, not arbitrary object or subtree bounds. Polygon clipping, rasterization, masks, actual shape hits and input are not implemented in this series.

## 0.2516 — R06 · Projected display coordinate queries

The [projection-state C ABI](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) samples world transform and nearest camera in the same live traversal, retaining scrollRect offsets. A no-callback pose probe preserves the exact original double affine path for an entirely flat chain. [DisplayObject.localToGlobal/globalToLocal](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) use the shared numeric projection and inverse in SWF 10; the new local3DToGlobal/globalToLocal3D methods are version gated at direct, dynamic and bound method dispatch. No pose promotion or camera mutation during the query. A failed numeric point projection or inverse uses NaN x/y.

[Native regression](../tests/avm2_scene3d_points.cpp), [AS3 fixture](../tests/fixtures/avm2/swf10/SpatialPointMovie.as), [SWF9 gate](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md), [C89 tutorial](../examples/embedding/scene3d_points/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_points flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_points$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialPointMovie.as \
  flashVM/examples/actionscript/swf10_spatial_points/SpatialPointTutorial.as
```

**Acceptance:** [GitHub Actions 51880479794](https://github.com/bhgv/flashVM/actions/runs/51880479794) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 38 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 438 broad AVM2/SWF/worker/channel/mutex tests (422 passed, 16 skipped by profile, 0 failed), 6 C ABI and embedding tutorial checks. 70 independent ASC compilations (optimized/unoptimized), 71 interpreter/JIT pairs with nonzero native entries in every JIT run. Original Copy2D and Copy3D: 13 trace lines; full `perspective_projection`: 1444 lines, both ASC settings and both engines, finite numerical tolerance 1e-6. Relative links and line anchors checked in 38 changed reference/tutorial pages. Hardware rendering and other build profiles are not certified by this run.

Projection is verified against analytic values and round trips, not the original Flash numerical trace for arbitrary 3D queries. Detached camera defaults and invalid intersections remain provisional. Raster, projected bounds, hit testing, masks and mouse/drag input integration remain open.

## 0.2515 — R06 · Atomic whole spatial Transform copy

[DisplayObject.transform](AVM2_DISPLAYOBJECT_TRANSFORM.md) from SWF 10 uses the new [copy C ABI](FVM_SCENE3D_CLIP_COPY_TRANSFORM.md) shared by interpreter and JIT. Retain the old SWF 9/AVM1 route. Matrix (including signed scale and authored angle state), affine and local color are copied into an independent destination; a 2D source clears the previous spatial pose. Destination children, parent and local camera are unchanged. Self-assignment retains the live Matrix3D. The shared transaction restores both maps on allocation failure and detaches the old reverse edge only after the final pose publication succeeds. Source getters may run script before the transaction; explicit side effects are retained.

[Native regression](../tests/avm2_scene3d_copy.cpp) tests both allocation sweeps, GC, independence, context isolation and getter exceptions. [AS3 SWF 10](../tests/fixtures/avm2/swf10/SpatialTransformCopyMovie.as), [shared SWF 9/10 2D movie](../tests/fixtures/avm2/swf9_spatial_gate/FlatTransformCopyMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_copy/README.md), [C89 tutorial](../examples/embedding/scene3d_copy/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_copy flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_copy$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTransformCopyMovie.as \
  flashVM/examples/actionscript/swf10_spatial_copy/SpatialCopyTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_transform_copy_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
```

**Acceptance:** [GitHub Actions 51878674863](https://github.com/bhgv/flashVM/actions/runs/51878674863) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 37 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 437 broad AVM2/SWF/worker/channel/mutex tests (421 passed, 16 skipped by profile, 0 failed), 5 C ABI and embedding tutorial checks. 66 independent ASC compilations (including optimized/unoptimized), 67 interpreter/JIT pairs with nonzero native entries in every JIT run. Original `geom_transform` Copy2D and Copy3D: 13 trace lines; full `perspective_projection`: 1444 lines, both ASC settings and both engines, finite numerical tolerance 1e-6. Relative links and line anchors checked in 24 changed reference/tutorial pages. Hardware rendering and other build profiles are not certified by this run.

Independent Copy2D/Copy3D reference confirms numeric matrix copying, **not all of geom_transform**. Preserving destination camera is the current chosen policy pending additional Flash evidence. Point projection, inverse conversion, projected rendering, bounds, masks, hit testing and Stage3D remain open.

## 0.2514 — R06 · Attached perspective camera

[Transform.perspectiveProjection](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) uses five new C89 functions in both engines. Assignment copies numeric settings; distinct read proxies share one target. Stage and context document root have separate implicit cameras; ordinary clips without a local assignment return null. An old proxy does not recreate a cleared camera; a new assignment is visible through it. Assignment does not promote the affine matrix. C outputs are caller-owned; atomic publication and GC are exercised with allocation failures. Fix native Stage recognition in the shared Transform adapter. Complex angle/focal arithmetic and nearest-camera search live in the C API, not duplicated in JIT.

[Native regression](../tests/avm2_scene3d_projection.cpp), [source movie](../tests/fixtures/avm2/swf10/AttachedProjectionMovie.as), [AS3 tutorial](../examples/actionscript/swf10_attached_projection/README.md), [C89 tutorial](../examples/embedding/scene3d_projection/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_projection flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_projection$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/AttachedProjectionMovie.as \
  flashVM/examples/actionscript/swf10_attached_projection/ProjectionTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_perspective_projection_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
```

Acceptance: [GitHub Actions 51876279928](https://github.com/bhgv/flashVM/actions/runs/51876279928) on Linux x86-64 and ARM64, **per architecture**: 36 focused native tests; broad 420 passed, 16 skipped, 0 failed out of 436 (skips are the previously documented profile exclusions); 56 labeled ASC compilations and 57 interpreter/native-JIT pairs (including a native timeline smoke); actual native entries with zero unexpected interpreter fallback. The unchanged Ruffle `perspective_projection` test source and its entire 1444-line expected stream at revision `02ba23c03a2c777d05ccc74af0cd5d733a23aebd` matched both ASC settings and both engines, on both architectures. This opt-in comparator preserves line count, nonnumeric text and punctuation exactly; finite numbers use relative/absolute tolerance 1e-6. All four C89 ABI/tutorial checks passed, and 33 changed reference/tutorial pages passed relative path and line-anchor checks. Supplementary legacy Transform checks: [GitHub Actions 51876792170](https://github.com/bhgv/flashVM/actions/runs/51876792170) — six per architecture (matrix/color, allocation rollback and legacy C ABI).

Exact Flash resize/noScale and nonfinite edge cases remain open; finite validation is also applied to standalone cameras. This is not a full Flash compatibility claim. Whole-Transform copy, projected coordinate conversion, rasterization, bounds, masks, hit testing and Stage3D remain open.

## 0.2513 — R06 · Bidirectional spatial scale and rotation

[DisplayObject spatial scalars](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md)
use the C89 [scale read](FVM_SCENE3D_CLIP_GET_SCALE.md),
[scale write](FVM_SCENE3D_CLIP_SET_SCALE.md),
[rotation read](FVM_SCENE3D_CLIP_GET_ROTATION.md) and
[rotation write](FVM_SCENE3D_CLIP_SET_ROTATION.md) ABI in both engines.
SWF 10 gains fixed nonenumerable scaleZ/rotationX/Y/Z; SWF 9 callers
do not see them. RotationZ aliases rotation in the old 2D route;
scaleZ and rotationX/Y promote the local affine on write. The live
matrix resource retains scalar-authoring state, signed scales, shear
and collapsed column directions. Rotation uses Rz*Ry*Rx in degrees.
Raw linear changes invalidate that state; translation-only changes do not.
No change to the numeric Matrix3D.decompose contract. Finite-only
coefficient validation, atomic affine/pose publication and GC are shared.

The [native regression](../tests/avm2_scene3d_translation.cpp) now tests
scale/angle defaults, promotion, negative and zero scales, angle normalization,
gimbal state, shear, homogeneous row, allocation rollback and GC.
The [new SWF trace](../tests/fixtures/avm2/swf10/SpatialBasisMovie.as),
[AS3 tutorial](../examples/actionscript/swf10_spatial_basis/README.md)
and [C89 tutorial](../examples/embedding/scene3d_clip/README.md) demonstrate
the same contract. Reproduce in the player-images profile:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_translation flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_translation$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialBasisMovie.as \
  flashVM/examples/actionscript/swf10_spatial_basis/SpatialBasisTutorial.as
```

Acceptance: [GitHub Actions 51873680510](https://github.com/bhgv/flashVM/actions/runs/51873680510)
on Linux x86-64 and ARM64, profile player-images. On each architecture:
35 focused tests passed (included in the broad suite); 419 passed, 16
skipped, zero failures out of 435 regressions. Fifty ASC-labelled compilations
and 51 interpreter/JIT run pairs (including both wrappers of the independent
displayobject_z numeric oracle). The spatial basis SWF had 18 native entries
and the tutorial three native entries, with both ASC optimization settings
on both architectures. Three C89 geometry/API/tutorial checks passed, including
signed-scale recovery after rotation. Relative source paths and line anchors
in 38 changed reference/tutorial pages passed. Native Windows and Android
executions were not exercised in this series.

Remaining: exact external Flash behavior for arbitrary signed scales, promotion
with defaults, shear, singular matrices and orientations near gimbal lock is
not established. Whole-Transform assignment, attached camera, perspective
rasterization, bounds, masks, input and Stage/Loader semantics remain open.
The original displayobject_z image setup is still not accepted.
R06 is open; this is numeric scalar support, not full Player 10/13 support.

## 0.2512 — R06 · Bidirectional DisplayObject translation

[DisplayObject.x/y/z](AVM2_DISPLAYOBJECT_Z.md) uses shared C89
[read](FVM_SCENE3D_CLIP_GET_TRANSLATION.md) and
[write](FVM_SCENE3D_CLIP_SET_TRANSLATION.md) operations. Reading absent Z
returns zero without promotion; writing Z, even zero, embeds the existing
affine pose. Spatial scalar writes preserve every other coefficient and
the live attachment identity. An affine-only X/Y keeps its original path.
The interpreter and JIT converge on the same publication barrier. Coercion
runs before selecting the current attachment; failed spatial writes preserve
the previous pose. SWF 9 excludes the new fixed z trait. Stage rejects a z write.

The [native regression](../tests/avm2_scene3d_translation.cpp) exercises
promotion, atomic allocation failures, GC, matrix identity and shared coordinate
readback. The [SWF fixture](../tests/fixtures/avm2/swf10/SpatialTranslationMovie.as),
[AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md) and
[C89 tutorial](../examples/embedding/scene3d_clip/README.md) demonstrate the
scalar and matrix paths. The SWF 9 gate checks dynamic visibility and reflection. Caller version is
also propagated through with-scope lookup; legacy button tests explicitly
select the SWF 9 profile.

The numeric method of external displayobject_z from pinned Ruffle revision
02ba23c03a2c777d05ccc74af0cd5d733a23aebd is checked by a
[separate runner](../tests/fixtures/avm2/swf10/run_displayobject_z_trace.py)
without its image and Stage.scaleMode setup. The original full movie returned
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) (-5) in both engines. The runner keeps the original numeric method
and the complete reference text; both document wrappers (Sprite and MovieClip)
passed the numeric comparison. The complete movie is not accepted; the Stage.scaleMode setup path requires
separate diagnosis.

Reproduce from repository root with the player-images profile used by the
[AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md):

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_translation flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_translation$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTranslationMovie.as
git -C ruffle-asc sparse-checkout add tests/tests/swfs/avm2/displayobject_z
python3 flashVM/tests/fixtures/avm2/swf10/run_displayobject_z_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_displayobject_z_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline --movieclip-wrapper
```

Acceptance: [GitHub Actions 51871686449](https://github.com/bhgv/flashVM/actions/runs/51871686449)
on Linux x86-64 and ARM64, profile player-images. On each: 35 selected tests
passed (included in the broad suite); 419 passed, 16 skipped, zero failures
out of 435 broad regressions. Forty-six independent ASC compilations (SWF 9
and 10, both optimization settings) produced 92 interpreter/JIT executions
per architecture: JIT runs used native entries with no interpreter fallback.
The translation movie had nine native entries in both ASC settings on both
architectures. Three C89 geometry/API/tutorial checks passed. Relative source
paths and line anchors in 30 changed reference/tutorial pages passed.
The native Windows and Android builds were not exercised in this series.

Remaining: Scale/rotation synchronization, camera attachment, whole-Transform
assignment, projected rasterization, bounds, masks, input and Stage/Loader
semantics. The finite-only spatial policy is intentionally explicit; unusual
nonfinite inputs and the external image comparisons are not established Flash
Player compatibility. R06 remains open.

## 0.2511 — R06 · Live Matrix3D attachments through a common C ABI

[Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) now returns the exact bound
object. A second owner is rejected (#2189); a detached object may be attached
again. Raw data and position reads, clone() and relative matrices remain copies.
The same [binding](FVM_SCENE3D_CLIP_BIND_MATRIX3D.md),
[lookup](FVM_SCENE3D_CLIP_GET_MATRIX3D.md) and
[mutation](FVM_SCENE3D_MATRIX3D_SET.md) C89 functions serve both AVM2 engines
and native hosts. Typed, dynamic and bound invokes share the mutation barrier.
Numeric set_pose and set_transform retain their independent-copy contracts.
Failed allocations preserve both managed edges, affine and matrix coefficients.
The full and background collectors trace both edges and retire unreachable cycles.

The [native regression](../tests/avm2_scene3d_attachment.cpp) sweeps allocation
boundaries, foreign contexts, numeric binding/clearing, redraw and both GC
paths with both string policies. The [SWF fixture](../tests/fixtures/avm2/swf10/MatrixAttachmentMovie.as),
[AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md) and
[C89 tutorial](../examples/embedding/scene3d_clip/README.md) demonstrate
live identity, mutation, cloning and detachment. Reproduction follows the 0.2509
ASC commands and the new reference pages.

[GitHub Actions 51863740599](https://github.com/bhgv/flashVM/actions/runs/51863740599)
confirmed the initial implementation on Linux x86-64 and ARM64: 418 of 434
passed, 16 skipped, zero failures, 34 focused C++ tests, three C89 checks and
80 ASC/SWF playbacks per architecture, including the pinned unmodified
[TransformBasics](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics)
source and recorded output. Both ASC optimization settings and both engines
matched that reference. A local executor was unavailable.

[Final acceptance 51865631206](https://github.com/bhgv/flashVM/actions/runs/51865631206)
repeated all counts on both architectures with the expanded compose/reentrant
callback fixture, new C89 live mutation tutorial and RU/EN documentation.
The C example printed live 80.000 20.000; both engine/optimization pairs
matched the complete SWF oracle. Relative paths and line anchors in 67
changed reference/tutorial pages passed. The source index generator identified
10 scoped pages for refresh; unrelated pages are kept unchanged.

Still open: reverse scalar-to-Matrix3D synchronization, attached camera,
Transform copying, projected rendering/viewport/hit tests and the full
geom_transform corpus. This completes the attachment slice, not R06 or the
SWF 10 profile.


## 0.2510 — R06 · Transform null transitions and Matrix3D text

In SWF 10, [Transform.matrix](AVM2_TRANSFORM_MATRIX.md) promotes the local
affine to Matrix3D when written with null; an already spatial pose is
unchanged. [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) written with
null resets the local affine to identity. Both operations reuse the C89
conversion and transactional setter. Passing two nulls to the separate
numeric API still preserves affine. SWF 9 behavior remains unchanged.

Default Matrix3D string conversion returns [object Matrix3D];
getRelativeMatrix3D(null) uses the precise TypeError #2007 text from the
[TransformBasics oracle](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics).
Transitions follow the
[recorded geom_transform trace](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/geom_transform/output.txt).
This is a partial correction, not acceptance of the external corpus: live
Matrix3D ownership, scalar synchronization, camera, Transform copying and
rendering remain open.

The [SWF 10 fixture](../tests/fixtures/avm2/swf10/SpatialTransformMovie.as),
[SWF 9 fixture](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as) and
[AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md)
exercise new transitions, text and the historical SWF 9 error.
Sources were prepared through GitHub after the local executor disconnected.
Reproduction: compile with ASC and run both engines using the 0.2509 commands.

[GitHub Actions 51861147601](https://github.com/bhgv/flashVM/actions/runs/51861147601)
confirmed 417 of 433 regressions passed, 16 skipped, zero failures on each
of Linux x86-64 and ARM64, plus the 33 C++ programs, three C89 checks and 72
ASC/SWF playbacks. All verified JIT runs entered native code. Relative links
and line anchors in 12 reference and tutorial pages were checked, and the
source-link generator did not require changes in those pages. Unrelated
historical pages were not reformatted. Local builds were unavailable for this
series because the executor disconnected; the evidence is from CI.


## 0.2509 — R06 · AS3 Transform spatial snapshots and atomic 2D/spatial transitions

SWF 10 [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) and
[Transform.getRelativeMatrix3D](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.md) now use the
common native clip storage and C89 API from both engines. The adapter checks the
calling ABC's container version, exposes the same typed, runtime-name and bound
method behavior, advertises nonenumerable fixed members and rejects the new
members for a SWF 9 caller.

[fvm_scene3d_clip_set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.md) copies all
16 binary32 entries and synchronizes the unprojected XY affine fallback in one
operation. Invalid input or an allocation failure preserves both matrices.
Affine assignment clears the spatial snapshot, and a null spatial assignment
clears it while keeping the current XY fallback. The numeric-only set_pose
retains its independent storage behavior. AS3 matrix returns null for an
explicit pose; matrix3D returns a fresh managed snapshot or null.

[fvm_scene3d_clip_relative_pose](FVM_SCENE3D_CLIP_RELATIVE_POSE.md) computes
inverse(target_world) * source_world for real native clips, including viewport
content origins. The C outputs are transactional. The AS3 binding returns
null when no source ancestor has an explicit pose. Both new C calls use the
existing native storage and checked math without duplicated JIT arithmetic.

[Native regression](../tests/avm2_scene3d_clip.cpp) checks mixed ancestry,
relative coordinates, singular and foreign targets, allocation failure at every
boundary for initial spatial assignment, replacement and return to 2D; clear
preserves the current affine. [SWF 10 fixture](../tests/fixtures/avm2/swf10/SpatialTransformMovie.as)
checks typed/late reads, writes, bound method, reflection and exceptions.
[SWF 9 fixture](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as)
checks member absence, reflection and reference errors. Both are compiled by
ASC without and with optimization and played in the interpreter and native
JIT. The [AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md)
and [C89 tutorial](../examples/embedding/scene3d_clip/README.md) include expected
traces, ownership and per-member API links in both languages.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_clip flashvm_tests_avm2_timeline flashvm_examples_embedding_scene3d_clip_main
ctest --test-dir build-r06 -R '^(flashvm_tests_avm2_scene3d_clip|flashvm_examples_embedding_scene3d_clip_main)$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r06/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTransformMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r06/flashvm_tests_avm2_timeline --swf-version 9 flashVM/tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as
```

The pinned ASC checkout steps are in the tutorial. The unprojected XY fallback
is not perspective rendering. Coherent scalar mutation, whole Transform copy,
attached cameras, exact Player null and relative scrollRect/Stage semantics,
projected pixels/bounds/masks/input, mixed Loader versions and serialization
remain open. R06 is not complete.

Local x86-64: 33 C++ regression programs, 56 compiler-generated SWF 10
playbacks (including the pinned Vector fixtures), four SWF 9 playbacks and
12 playbacks of the three AS3 tutorials in both engines and optimization
settings. Total 72 ASC/SWF playbacks. The new SWF 10 fixture, SWF 9 fixture and
spatial-tree tutorial have respectively 7, 6 and 3 native entries per JIT
run, with no interpreter fallback. Strict C90/C++98 compilation passed; the
C89 tutorial printed relative 5.000 7.000 0.000, fallback 50.000 20.000,
reset 10.000 20.000. Both new C ABI symbols were verified with nm.

The new native operations and C++ regression also passed ASan/UBSan when
linked to the remaining uninstrumented headless library (leak detection off).

**Open compatibility check.** The independent
[Shumway/Ruffle TransformBasics oracle](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics) was compiled with ASC
optimization on and off and played in both engines. All four reference trace
comparisons differed. The staged snapshots currently accept assignment of one
Matrix3D to two clips; Player rejects the second attachment with ArgumentError
#2189. Matrix3D string conversion is [object Object] instead of [object Matrix3D];
the null-target TypeError message differs (code #2007 is covered by our test).
After the accepted second assignment, the second object has a pose instead of
the oracle's null after rejection. This oracle is not acceptance evidence;
a single-owner managed Matrix3D attachment, mutation synchronization and
accurate string representation remain necessary. These four comparisons were
additional to the 72 successful playbacks.

[GitHub Actions 51858675041](https://github.com/bhgv/flashVM/actions/runs/51858675041)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **417 passed, 16 skipped and zero failed
out of 433** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.
Additionally all 72 positive ASC/SWF trace playbacks and three checks of
the C89 API and tutorials passed on each architecture. The four external
TransformBasics comparisons described above remain separate, failing local checks.

## 0.2508 — R06 · Native clip pose snapshots and spatial ancestry

Three new [C89 operations](SCENE3D_CLIP.md) connect the spatial numeric layer
to real native MovieClip nodes: [`fvm_scene3d_clip_set_pose`](../include/flashvm/scene3d.h#L126),
[`fvm_scene3d_clip_get_pose`](../include/flashvm/scene3d.h#L134), and [`fvm_scene3d_clip_world_pose`](../include/flashvm/scene3d.h#L148).
The [shared implementation](../src/capi/scene3d_clip.cpp) stores an independent
managed Matrix3D snapshot in the traced private clip state. Publication is
transactional; clearing the edge returns future numeric queries to the
current affine pose. No user-data pointer or mutable script matrix is retained.

World composition follows physical parent edges, embeds ordinary affine nodes,
applies scrollRect's content offset before spatial projection, reports whether
any explicit pose was found, and rejects invalid, cyclic or overlong graphs.
The binary32 matrix and flag are written together only on success. Legacy
affine rendering is deliberately unchanged. Normal affine reads retain their
existing conversion/callback semantics.

The new [live graph regression](../tests/avm2_scene3d_clip.cpp) exercises
real native parent and child creation, snapshot ownership, mixed hierarchy,
viewport offsets in Z, inverse picking, traced string GC, allocator-failure
rollback for initial insertion and replacement, foreign contexts, malformed
and cyclic ancestry, clearing and detach. Strict C++98 checks with warnings
as errors passed. The [C89 tutorial](../examples/embedding/scene3d_clip/README.md)
and [Russian tutorial](../examples/embedding/scene3d_clip/README.ru.md) print
pose 1 stage 70.000 43.500 followed by pose 0 stage 40.000 37.000. All
three public functions have separate Russian/English reference pages, connected
to the source, tutorial, API index and example catalog.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_clip flashvm_tests_scene3d_api flashvm_examples_embedding_scene3d_clip_main flashvm_examples_embedding_scene3d_pick_main
ctest --test-dir build-r06 -R '^(flashvm_tests_(avm2_scene3d_clip|scene3d_api)|flashvm_examples_embedding_scene3d_(clip|pick)_main)$' -V
```

Local x86-64 headless: 33 C++ tests, the C90 numeric ABI test, both C89
tutorials and 60 compiler-generated SWF playbacks passed. All three new
symbols have unmangled C linkage. The new native geometry query has no
separate interpreter/JIT implementation; future AS3 dispatch should call
the same API. The existing AVM2 native JIT cases were rerun, not replaced by
a numeric-only test.

Still open: coherent DisplayObject scalar transforms and Transform.matrix3D,
attached perspective, AS3 version gates, projected pixels, bounds and input
hit testing. Spatial poses currently affect only the new numeric query,
not rendering or the old Transform.matrix. Pose transport and Stage coverage
remain unaccepted. R06 is not complete.

[GitHub Actions 51856154725](https://github.com/bhgv/flashVM/actions/runs/51856154725)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **417 passed, 16 skipped, zero failed out of 433**
in the selected regressions. The existing AVM2 fixtures confirmed native JIT.
The separate C ABI test and both C89 tutorials also passed on both architectures.

The documentation-only revision adds a [geometry method reference](AVM2_SWF10_GEOMETRY_REFERENCE.md)
with 41 constructor/method contracts, each in English and Russian (82 pages).
It includes signature, parameters, result, mutation, errors, ownership,
threading, limits, source references and an executable fragment with expected trace.
The tutorial README now links the demonstrated APIs individually. All 41
fragments were assembled into a document class and compiled by ASC with
optimization on and off. Four local x86-64 playbacks (both engines and both
optimization settings) matched all traces; each JIT run had 44 native entries
and zero fallback. Markdown was expanded after CI, with no runtime or test
source changes.

## 0.2507 — R06 · Shared spatial scene math and C89 interface

The numeric foundation of R06 is now implemented in
[scene3d_math.cpp](../src/avm2/scene3d_math.cpp), using the existing
Matrix3DData and Vector3DData layer.
It embeds affine transforms in spatial homogeneous matrices, composes
parent and child transforms, computes source relative to a target,
projects around a supplied camera center, and finds local x/y on a
tilted plane from a stage pixel. The inverse plane computation also
works for a collapsed local Z axis, but rejects an eye-plane
intersection or collapsed projected area. Invalid or nonfinite inputs
do not publish invalid positions.

The [C89 embedding interface](../include/flashvm/scene3d.h) exposes
[fvm_scene3d_from_affine](../include/flashvm/scene3d.h#L70), [fvm_scene3d_compose](../include/flashvm/scene3d.h#L77), [fvm_scene3d_relative](../include/flashvm/scene3d.h#L87),
[fvm_scene3d_project](../include/flashvm/scene3d.h#L99) and [fvm_scene3d_unproject](../include/flashvm/scene3d.h#L111). Its
[implementation](../src/capi/scene3d.cpp) uses the same math, with
transactional pointer and coefficient checks. All data belongs to
the caller; no VM context, allocation, callbacks or graphics device.
Matrices use binary32 coefficients and the camera uses double coordinates.
This adds a reusable C ABI for future scene integration, without
changing the existing 2D transform path.

See the [API guide](SCENE3D_MATH.md) /
[RU](SCENE3D_MATH.ru.md) and the [plane picking tutorial](../examples/embedding/scene3d_pick/README.md) /
[RU](../examples/embedding/scene3d_pick/README.ru.md), including line-by-line
bilingual comments, ownership, error handling and an expected output.
Geometry, projection and AMF3 headers also receive additional Russian
descriptions of members and retained state.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_math flashvm_tests_scene3d_api flashvm_examples_embedding_scene3d_pick_main
ctest --test-dir build-r06 -R '^(flashvm_tests_(avm2_scene3d_math|scene3d_api)|flashvm_examples_embedding_scene3d_pick_main)$' -V
```

[Numeric regression](../tests/avm2_scene3d_math.cpp) covers 357 tilted points,
mixed hierarchies, sibling-relative coordinates, homogeneous matrices,
singular and eye-plane cases. A [C test](../tests/scene3d_api.c)
exercises the exported C linkage, hierarchy, projection, inverse plane,
alias validity and transactional errors. Local isolated C90/C++98
strict builds, ASan/UBSan with leak detection disabled, and linkage against
the full x86-64 headless runtime passed. The runnable tutorial prints
stage 58.333 38.889 and local 25.000 10.000.

This is a numerical foundation, not complete R06 acceptance. Actual
DisplayObject z/scaleZ/rotationX/rotationY, Transform.matrix3D and
perspective attachment, projected display bounds, shared render and
input coordinates, masks, and device integration remain to be implemented
and tested; no Stage3D support is claimed.

The complete local selected run passed 32 C++ executables, the C ABI
regression, the C tutorial and 60 compiler-generated SWF playbacks.
The new C ABI symbols were verified with nm as unmangled exports.

[GitHub Actions 51854127471](https://github.com/bhgv/flashVM/actions/runs/51854127471)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **416 passed, 16 skipped and zero failed
out of 432** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed the existing AVM2 native JIT regressions.
The C89 spatial API and runnable tutorial also passed in both jobs
(two additional tests outside the 432-test set). Five individual API reference
pages are available in each language, linked from the guide and tutorial. Their
C89 syntax snippets and relative links were checked after the CI run.

## 0.2506 — R04 and R05 · Dictionary AMF3 and matrix orientation

[Dictionary AMF3](../src/avm2/amf3_dictionary.hpp) adds marker 0x11
to ByteArray object encoding 3 in SWF 10 and later. The
[reader](../src/avm2/amf3_read_dictionary.inc) and
[writer](../src/avm2/amf3_write_dictionary.inc) retain the weak-key flag,
string and serializable object keys, cyclic references and aliases.
The writer snapshots live pairs under roots and tracks object identity
independently of movable GC slot numbers. Integer keys serialize as
decimal strings; collisions between an integer and the same string
are refused with #2004 without changing the existing ByteArray,
position or source Dictionary. Other primitive wire keys, nested
unsupported classes, AMF0 Dictionary and unversioned SOL/transport
remain outside this implementation.

[Matrix3D components](../src/avm2/matrix3d_components.cpp) and their
[typed AVM2 bridge](../src/avm2/matrix3d_component_values.cpp) add
decompose and recompose with Orientation3D.EULER_ANGLES,
AXIS_ANGLE and QUATERNION. The three Vector3D snapshots are independent
of their source matrix. Signed fractional translations, nonuniform
scale, odd reflections on Z, gimbal lock, collapsed axes and recovery
are covered. Affine decomposition strips shear and perspective,
and uses a deterministic basis for zero scales. The numeric behavior
is documented for the implemented cases, including
[reference compose traces](https://github.com/ruffle-rs/ruffle/blob/358beabf5a49807bafd0122a73ff62514ceb4b9a/tests/tests/swfs/avm2/matrix3d_compose/output.txt)
and [edge cases](https://github.com/ruffle-rs/ruffle/blob/7d0d83720234d77654ed56eaabf0bcc7230bd1a5/tests/tests/swfs/avm2/matrix3d_recompose_edge_cases/output.txt).
Orientation3D participates in the existing SWF 10 admission gate.

[Matrix interpolation](../src/avm2/matrix3d_interpolate.cpp) adds
static interpolate and instance interpolateTo: linear translation,
normalized shortest-arc quaternion interpolation, alias-safe updates
and rejection of an invalid rotation. Raw scaled bases contribute to
rotation extraction, but scale and shear are not interpolated by this
implementation. The [later-version reference](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/matrix3d_interpolate/output.txt)
informed the numeric sample; it does not establish Player 10 parity
for all inputs.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_dictionary_amf flashvm_tests_avm2_matrix3d_components flashvm_tests_avm2_matrix3d_interpolate flashvm_tests_avm2_vector_nested flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(dictionary_amf|matrix3d_components|matrix3d_interpolate)' -V
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as flashVM/examples/actionscript/swf10_*/*.as
```

[AMF tests](../tests/avm2_dictionary_amf.cpp) cover distinct wire bytes,
keys, truncation, limits, weak/strong GC, version boundaries and faults.
[Component tests](../tests/avm2_matrix3d_components.cpp) compare 27 traces,
eight errors and numeric round trips. [Interpolation tests](../tests/avm2_matrix3d_interpolate.cpp)
compare five traces, six errors and rotations including short arcs.
These run in both engines with native entries where supported.
[ComponentsMovie](../tests/fixtures/avm2/swf10/ComponentsMovie.as),
[DictionaryMovie](../tests/fixtures/avm2/swf10/DictionaryMovie.as)
and [InterpolationMovie](../tests/fixtures/avm2/swf10/InterpolationMovie.as)
compile real SWF 10 ABC via ASC in both optimization settings.

Local x86-64 headless tests passed 31 executables and 60 ASC playbacks
(13 fixtures plus two tutorials, two optimization settings, two engines). Strict C++98
checks of the new component, interpolation and codec sources passed.
The isolated Dictionary changes also passed ASan/UBSan with leak
detection disabled.

### Nested typed containers

[Vector type binding](../src/avm2/vector_types.cpp) resolves two levels of
`Vector.<Vector.<T>>` for int, uint, Number, *, Object and flash.geom.Vector3D.
Two passes handle forward TypeName references. Static and runtime types share
class identity and qualified names. Rows default to null. The outer Vector
checks the exact inner specialization and retains references across collection.
An incompatible row raises #1034 without replacing the old value.
Static uses and dynamic applications of a third level return
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48). AMF3 writing of nested specializations fails before
publishing bytes because nested class aliases are not implemented.
A graph containing ordinary one-level vectors inside `Vector.<*>` still works.

[The SWF test](../tests/avm2_vector_nested.cpp) checks 17 traces and three
errors per engine, SWF 9 rejection, duplicate type identities, a cycle with
a shared row, enumeration and unsupported depth/serialization.
[The ASC movie](../tests/fixtures/avm2/swf10/NestedVectorMovie.as) exercises
all six base types and checks 12 trace lines with both optimization settings.
On Linux x86-64 both engines passed, including five native entries for each
compiled variant. ASan and UBSan passed for avm2_vector_nested, avm2_vector,
avm2_vector_amf and avm2_vector_collections with leak detection disabled.

### API guides and runnable tutorials

New bilingual guides cover [geometry](AVM2_SWF10_GEOMETRY.md) /
[RU](AVM2_SWF10_GEOMETRY.ru.md) and [typed containers / AMF3](AVM2_SWF10_CONTAINERS.md) /
[RU](AVM2_SWF10_CONTAINERS.ru.md). The runnable, line-commented
[spatial projection tutorial](../examples/actionscript/swf10_geometry/README.md) /
[RU](../examples/actionscript/swf10_geometry/README.ru.md) and
[shared typed graph tutorial](../examples/actionscript/swf10_typed_data/README.md) /
[RU](../examples/actionscript/swf10_typed_data/README.ru.md) include expected traces,
build instructions, API links, ownership, usage and restrictions.
The ASC harness executes both tutorials in both engines and optimization settings.

R04 and R05 remain partial. Arbitrary Vector specializations beyond two levels and
full generic semantics, unsupported Dictionary keys and AMF paths,
Matrix3D.pointAt and Utils3D.pointTowards, exhaustive nonfinite and
singular sign parity and the R06 display-tree integration remain open.

[GitHub Actions 51853363389](https://github.com/bhgv/flashVM/actions/runs/51853363389)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **415 passed, 16 skipped and zero failed
out of 431** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2505 — R05 · Matrix3D, perspective and homogeneous projection

[Matrix3D](../src/avm2/matrix3d.cpp) now has binary32 column-major
coefficients, independent rawData and position objects, determinant,
clone, identity, transpose and inversion. Singular inversion leaves
the matrix unchanged. Append and prepend support full matrix
composition, translation, scale and rotation with an optional pivot.
transformVector, deltaTransformVector and transformVectors use the
same numeric implementation from both execution engines. The
[math layer](../src/avm2/matrix3d_math.cpp) preserves fractional
coordinates and the homogeneous row for general 4x4 products.

The standalone [PerspectiveProjection](../src/avm2/perspective.cpp)
starts with a horizontal field of view of 55 degrees on a 500-pixel
surface, a copied Point center and mutually converted focal length
and angle. Invalid limits produce #2182 or #2186, null center produces
#2007. toMatrix3D returns a fresh matrix with depth in the homogeneous
coordinate. The center is reserved for applying the camera to the
display tree in R06.

[Utils3D](../src/avm2/utils3d.cpp) implements projectVector and
projectVectors for typed numeric buffers. It preserves the input UV
coordinates, writes the reciprocal homogeneous depth in T and
grows short nonfixed destinations. Nulls, type errors and fixed
short buffers are checked.

Reproduce with the SWF 10 profile and pinned ASC checkout of 0.2504.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_matrix3d flashvm_tests_avm2_utils3d flashvm_tests_avm2_projection flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(matrix3d|utils3d|projection)$' -V
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as
```

[Matrix tests](../tests/avm2_matrix3d.cpp) check 32 traces and eight
errors, including singular matrices and rotations around nonzero pivots.
[Projection tests](../tests/avm2_projection.cpp) compare four focal
lengths with the [independent reference output](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/perspective_projection/output.txt),
four traces and six errors. [Utils3D tests](../tests/avm2_utils3d.cpp)
check seven traces and five errors, including the recorded
[projection values](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/utils3d/output.txt).
All three check SWF 10 admission and native entries when JIT is available.
The original [Matrix3DMovie](../tests/fixtures/avm2/swf10/Matrix3DMovie.as),
[ProjectionMovie](../tests/fixtures/avm2/swf10/ProjectionMovie.as) and
[Utils3DMovie](../tests/fixtures/avm2/swf10/Utils3DMovie.as) also
exercise real ASC-generated ABC in both modes.

R05 remains partial: decomposition, recomposition, orientation,
interpolation and aiming are still open in this version. R06 scene
integration and inverse hit testing, GPU rendering, remaining APIs
and exhaustive nonfinite behavior have not been accepted.

Local Linux x86-64 headless verification passed 26 executables and
36 ASC playbacks (nine cases, two optimization settings, two engines).
The new sources passed strict C++98 syntax checks with warnings as errors.

[GitHub Actions 51852015373](https://github.com/bhgv/flashVM/actions/runs/51852015373)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **411 passed, 16 skipped and zero failed
out of 427** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2504 — R04 and R05 · ASC, weak Dictionary values and Vector3D

The independent [ASC tests](../tests/fixtures/avm2/swf10/run_asc_trace.py)
exposed a runtime lookup failure (#1065) when the compiler emits a
Multiname containing the public, AS3 and __AS3__.vec namespaces.
[Factory lookup](../src/avm2/builtin_names.cpp) now recognizes the package
in a set before applytype. Static TypeName binding still checks a qualified
base. Deleting a numeric Vector property reports success while keeping the
dense element. Reference searches accept an Object probe.

A weak [Dictionary](../src/avm2/library_dictionary.cpp) previously kept
its value alive even after the key expired. After final marking, the
[owner sweep](../src/gc/common/weak_object.cpp) drops the private pair's
value edge. An otherwise unreachable value can be reclaimed on the next
collection. A strong path from the value back to the key still keeps it
alive. [The test](../tests/avm2_dictionary_gc.cpp) covers both engines,
both collectors, both string policies, finalizer revival, reuse and teardown.
The isolated GC change reproduced the old failure and passed ASan/UBSan
on Linux x86-64 with leak detection disabled.

[Vector3D](../src/avm2/vector3d.cpp) exposes x/y/z/w, length, lengthSquared,
three shared axes, clone, toString and spatial operations including dot and
cross products, normalization, projection, angle and distance. Its
[math](../src/avm2/vector3d_math.cpp) preserves fractional coordinates.
The asymmetric fourth-coordinate nearEquals test follows
[recorded Player output](https://github.com/ruffle-rs/ruffle/blob/4e689c6c17dbf62273f611a5fa8bb7d3c00650a3/tests/tests/swfs/avm2/vector3d/output.txt#L212-L224).
The [SWF fixture](../tests/avm2_vector3d.cpp) compares 43 traces and
seven errors per engine, checks GC and rejects SWF 9. `Vector.<Vector3D>`
adds nullable typed elements, exact class identity and checked assignments.
AMF3 for that additional specialization, other classes, full namespace
precedence and later Player APIs remain open. R04 and R05 are partial.

Reproduce with the player-images profile below, Java and Python 3.
Only compile-time imports use the pinned Ruffle sources. The VM loads
the generated test SWFs, never the import library. Original documents
[VectorMovie](../tests/fixtures/avm2/swf10/VectorMovie.as) and
[Vector3DMovie](../tests/fixtures/avm2/swf10/Vector3DMovie.as) run alongside
four external reference cases. No external binaries are vendored.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector3d flashvm_tests_avm2_dictionary_gc flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(vector3d|dictionary_gc)$' -V
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals tests/tests/swfs/avm2/{vector_enumeration,vector_int_access,vector_int_delete,array_vector_null_callback}
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as
```

Local Linux x86-64 headless verification passed 23 executables and
24 ASC playbacks (six cases, two optimization settings, interpreter
and native JIT). This checks compiler-generated ABC against expected
traces, without claiming an Adobe playerglobal or hardware GPU check.

[GitHub Actions 51850940541](https://github.com/bhgv/flashVM/actions/runs/51850940541)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **408 passed, 16 skipped and zero failed
out of 424** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2503 — R04 · Vector callbacks, splice and sort

[Callbacks](../src/avm2/vector_callbacks.cpp) implement map, filter, some,
every and forEach. They snapshot the initial length, read each element
live and root the current item, index, receiver, callback result and
unpublished output. Predicate methods use strict Boolean results.
A direct SWF 10 AS3::map call executes the callback and yields undefined.
The public map returns a new Vector with the input specialization.

[Splice](../src/avm2/vector_splice.cpp) returns a variable-length Vector
of the removed items. It supports negative offsets and delete counts.
The historical SWF 10 behavior allows splice to resize a fixed Vector,
preserving its fixed flag. Coercion can run user code after the tail moves,
so the destination is checked again for each insertion.
[Sort](../src/avm2/core_calls.inc) reuses the [Array ordering code](../src/avm2/array_sort.cpp)
for numeric, text, descending, unique, index and comparator modes. Direct
AS3::sort returns the receiver. Both engines use the existing shared
AVM2 handlers. The SWF admission ceiling is unchanged.

Behavior references include [VectorImpl.as](https://github.com/adobe/avmplus/blob/master/core/VectorImpl.as),
[VectorClass-impl.h](https://github.com/adobe/avmplus/blob/master/core/VectorClass-impl.h)
and [AVMPlus version switches](https://github.com/adobe/avmplus/blob/master/core/AvmCore.cpp#L5950-L5973).
The [callback](../tests/avm2_vector_callbacks.cpp), [splice](../tests/avm2_vector_splice.cpp)
and [sorting](../tests/avm2_vector_sort.cpp) tests use original SWF 10 bytecode.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector_callbacks flashvm_tests_avm2_vector_splice flashvm_tests_avm2_vector_sort
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector_(callbacks|splice|sort)$' -V
```

Local Linux x86-64 runs passed in the interpreter and native JIT,
including 13 callback movies, 16 splice traces, four splice faults,
GC, mutation during conversion, throw propagation and work limits.
Separate coverage is still needed for extracted AS3 namespace closures,
mixed namespace sets, independent compiler output, exact sort tie order
and further Vector element types. R04 remains open.

[GitHub Actions 51850135057](https://github.com/bhgv/flashVM/actions/runs/51850135057)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **406 passed, 16 skipped and zero failed
out of 422** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2502 — R04 · Vector conversions, methods, enumeration and AMF3

[Class conversion](../src/avm2/vector_conversion.cpp) preserves identity
and fixed length for the same specialization. For a different Vector,
Array or indexed object it reads length once, then fetches and coerces
each element into a rooted, variable-length result. The four call forms
share the [AVM2 C ABI](../src/avm2/handlers.cpp) in both execution modes.
[Live enumeration](../src/avm2/enumeration.cpp) uses one-based cursors,
numeric zero-based keys and current values. Shrinking terminates stale cursors.

[Front edits](../src/avm2/vector_value.cpp) add shift and unshift.
[Sequence methods](../src/avm2/vector_methods.cpp) add reverse, slice,
concat, indexOf, lastIndexOf, join, toString and toLocaleString.
SWF 10 concat appends argument blocks in reverse order. The
[AVMPlus implementation](https://github.com/adobe/avmplus/blob/master/core/VectorImpl.as)
documents these legacy semantics. Join bounds recursion and preserves NUL bytes.

ByteArray AMF3 [reading](../src/avm2/amf3_read_vector.inc) and
[writing](../src/avm2/amf3_write_vector.inc) cover markers 0x0d–0x10,
big-endian numbers, fixed length, object and string references and cycles.
The object marker distinguishes wildcard (*) from unnamed Object.
A known SWF 10 or later script is required. Other class aliases, AMF0,
unversioned SOL and transports remain outside this support.

Use the player-images profile below and run the [collection](../tests/avm2_vector_collections.cpp),
[method](../tests/avm2_vector_methods.cpp) and [wire](../tests/avm2_vector_amf.cpp) fixtures.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector flashvm_tests_avm2_vector_collections flashvm_tests_avm2_vector_methods flashvm_tests_avm2_vector_amf
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector(_collections|_methods|_amf)?$' -V
```

Local Linux x86-64 headless tests passed in the interpreter and native
JIT without fallback. Collection and method fixtures compare 19 and 28
traces, five and three errors per mode, and a work limit. The AMF3 fixture
checks independent bytes, GC, truncation, bounds and the SWF 9 rejection.
R04 remains open for callback methods, splice, sort, other element classes,
nested specializations, compiler coverage and independent SWFs.

[GitHub Actions 51849342842](https://github.com/bhgv/flashVM/actions/runs/51849342842)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **403 passed, 16 skipped and zero failed
out of 419** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2501 — R04: five Vector specializations and applytype

[Vector type binding](../src/avm2/vector_types.cpp) resolves the built-in
`__AS3__.vec::Vector` factory and statically named `Vector.<int>`,
`Vector.<uint>`, `Vector.<Number>`, `Vector.<*>` and `Vector.<Object>`.
ABC applytype (0x53) uses the same [C ABI call handler](../src/avm2/handlers.cpp)
from the interpreter and native JIT. Each specialization has its own class
token and exact reference type; `Vector.<*>` and `Vector.<Object>` are distinct.
Unimplemented element class parameters are not silently equated to Object.
The linker and builtin class materialization gate the new feature to SWF 10.

[Dense storage](../src/avm2/vector_value.cpp) supports construction with
length/fixed, canonical unsigned index reads and writes (including an append
at length), length/fixed accessors, push and pop. Numeric elements initialize
to zero; reference elements initialize to null. Assignment uses the existing
AS3 coercion, and push stages rooted converted values before resizing.
The shared [GC edge visitor](../src/gc/common/edges.cpp) traces managed
elements and strings. Capacity growth and copying charge the existing
configured memory limit and execution work scope. The native implementation
is original; [AVMPlus Vector semantics](https://github.com/adobe/avmplus/blob/master/core/VectorClass-impl.h)
were consulted for default values, fixed length and empty pop behavior.

[The executable fixture](../tests/avm2_vector.cpp) exercises five type
identities, 20 trace values, typed global slots, seven runtime error paths,
version/stack admission and collection with live object/string elements.
Build and run using the player-images profile below:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector$' -V
```

Validation: local C++98 syntax checks, including -Wall/-Wextra on the new
units, passed. A standalone ASan/UBSan check of fixture ABC structure and
static type mapping also passed (leak detection unavailable locally).
[Native CI run 51847526053](https://github.com/bhgv/flashVM/actions/runs/51847526053)
passed the three specialized Vector, TypeName and domain-memory tests
and the selected SWF/AVM2/codecs/worker/channel/mutex regressions on
Linux x86-64 and ARM64: **400 passed, 16 skipped, zero failed out of 416**
per architecture. The specialized fixture confirmed native JIT and zero
fallbacks. The verification branch contains identical runtime/test files.
This is a subset: class application to other authored/native reference types,
nested runtime specializations, casting from other containers, other Vector
methods, enumeration, AMF3 Vector serialization and compiler lowering remain
open. R04 is not complete.

## 0.2500 — R04: bounded ABC TypeName parsing

The ABC 46.16 reader now retains the base and single argument of a TypeName
instead of skipping its operands. It checks arity, nonzero base and both pool
indices, and accepts argument zero for the wildcard type. [Name graph validation](../src/avm2/generic_names.cpp)
accepts forward references, rejects a parameterized base and detects cycles
in the argument graph in linear time without recursion. The transient mark
array is bounded by the ABC allocation allowance. The movie linker admits
these records from SWF 10; SWF 9 returns UNSUPPORTED. TypeName parsing is a
prerequisite, not a claim that runtime Vector types are available. Runtime
class binding, applytype, typed Vector operations and AMF3 remain open.

[The fixture](../tests/avm2_generic_names.cpp) checks five retained links,
eight malformed records, 6000-node forward and cyclic chains, budget handling,
SWF 9/10 admission, and actual execution of an initializer with an unused
TypeName pool in both interpreter and native JIT. Reproduce in the profile
below with `cmake --build build-r04 --target flashvm_tests_avm2_generic_names`
and `ctest --test-dir build-r04 -R '^flashvm_tests_avm2_generic_names$' -V`.

Validation: local C++98 syntax checks and an additional ASan/UBSan
100,000-node graph check passed (leak detection unavailable locally).
[Native CI run 51845733709](https://github.com/bhgv/flashVM/actions/runs/51845733709)
passed both specialized TypeName/domain-memory tests and the selected
SWF/AVM2/codecs/worker/channel/mutex regressions on Linux x86-64 and ARM64:
**399 passed, 16 skipped, zero failed out of 415** per architecture.
The verification branch has identical runtime and test source blobs.
[Bundled dependencies 51846424941](https://github.com/bhgv/flashVM/actions/runs/51846424941)
also passed Linux/Windows/macOS builds and startup and Android ARM64 compilation;
this is not runtime TypeName or Vector acceptance on those platforms.

## 0.2499 — R04: checked AVM2 domain memory

SWF 10 admits the ten ABC domain-memory instructions `li8/li16/li32/lf32/lf64`
and `si8/si16/si32/sf32/sf64`, with verified operands and the existing shared
interpreter/JIT C entry-point dispatch. [Activation memory operations](../src/avm2/domain_memory_ops.cpp)
coerce operands before resolving the current buffer, then check the full range
before touching it. Integer loads of 8/16 bits are unsigned; 32-bit loads are
signed. Floating access uses IEEE binary32/binary64. All instructions are
little-endian regardless of ByteArray.endian and never move its cursor.

[Domain binding](../src/avm2/domain_memory.cpp) provides ApplicationDomain.domainMemory
and MIN_DOMAIN_MEMORY_LENGTH (1024) for SWF 10. Until assignment, a domain uses
zero-filled private scratch memory; null unbinds the selected ByteArray.
The domain strongly roots the selected buffer; the reverse subscriptions
are weak. Length changes and zlib replacements are checked before publication.
A shared ApplicationDomain shares its buffer within its owner context.
Cross-context worker ByteArray sharing and atomic memory operations remain open.

[Domain-memory test](../tests/avm2_domain_memory.cpp) covers FWS/CWS, all ten
instructions, range/type failures, signedness and IEEE special values,
independent and explicitly shared domains, GC and weak subscriptions.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_domain_memory
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_domain_memory$' -V
```

[Native CI run 51843738081](https://github.com/bhgv/flashVM/actions/runs/51843738081)
verified Linux x86-64 and ARM64 before publication: 23 exact trace values,
FWS/CWS, 20 admission failures, 7 runtime faults per mode and domain isolation,
with native JIT and zero fallback. The selected SWF/AVM2/codecs/worker/channel/
mutex regressions on each architecture: **398 passed, 16 skipped, zero failed
out of 414**. After building matching test executables, reproduce them with:

```sh
ctest --test-dir build-r04 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_|.*worker.*|.*channel.*|.*mutex.*)' --output-on-failure
```

The temporary CI-only branch used the same runtime and test source blobs as
master `85cceeee`. The [bundled-dependencies run 51844531928](https://github.com/bhgv/flashVM/actions/runs/51844531928)
also passed Linux, Windows and macOS builds/startup and Android ARM64 compilation.
Windows, macOS and Android runtime tests of the new feature are not established. R04 remains open for Vector, generic types, Dictionary
and remaining AMF3 behavior. No full SWF 10 or later compatibility claim.

## 0.2498 — R01: worker cancellation portability

The preceding Bundled dependencies Windows build failed on the GCC-specific
`__ATOMIC_ACQUIRE` / `__ATOMIC_RELEASE` calls in the C worker implementation.
The new [platform flag](../ports/stop_flag.h) preserves acquire/release
semantics on GCC/Clang, uses [MSVC interlocked intrinsics](https://learn.microsoft.com/en-us/cpp/intrinsics/interlockedcompareexchange-intrinsic-functions)
on Microsoft targets, and does not acquire a second mutex when cancellation
is read under the channel mutex. The [private worker record](../src/capi/worker_state.h)
is separated from its [lifecycle implementation](../src/capi/worker_c.c).
No public ABI change; the interpreter and JIT share the existing cooperative
polling/cancellation mechanism.

[Worker channel test](../tests/worker_stop_channel.c): 16 repetitions of
send and recv in a waiting worker and before start (64 native threads).
Checks idempotent stop, actual cancellation exception, unchanged pending
queue size and cleanup of wait registrations. No channel close is used
to unblock the worker. The [worker cancellation reference](WORKER_CANCELLATION.md)
distinguishes the script wrapper from direct raw C blocking I/O.

```sh
cmake --build build-r03 --target flashvm_tests_worker_stop_channel
ctest --test-dir build-r03 -R '^flashvm_tests_worker_stop_channel$' -V
```

Linux x86-64 Release player-images, without StyxRPC: **397 passed,
16 skipped, zero failed out of 413** SWF/AVM2/codecs/worker/channel/mutex
tests, including the previous native JIT sign-extension test.
Bundled dependencies [51840668567](https://github.com/bhgv/flashVM/actions/runs/51840668567) subsequently passed Linux, Windows and macOS builds/startup and Android ARM64 compilation. This is build/startup evidence, not execution of worker tests on all four targets.

## 0.2497 — R03/R04: rendering hints and AVM2 sign extension

SWF 10 FileAttributes now retains UseDirectBlit (0x40) and UseGPU (0x20)
as hints, per the [SWF v10 specification, p. 60](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=60).
The [document reader](../src/swf/document.hpp) still rejects reserved bits and
rejects these hints in older containers. The [C metadata query](../src/swf/movieclip_timeline.cpp)
returns the same flags for a rooted or detached clip after GC. No GPU backend
is selected or implied; the current software path remains available.

AVM2 recognizes the Player 10 sign-extension instructions `sxi1` (0x50),
`sxi8` (0x51), and `sxi16` (0x52), as described by the
[ActionScript memory reference](https://airsdk.dev/reference/actionscript/3.0/avm2/intrinsics/memory/package-detail.html).
The [decoder](../src/avm2/instruction_decode.cpp) uses the declaring plan's
SWF version for admission; the verifier records a single input and signed
integer output. For now admission is restricted to the SWF 10+ profile;
exact player/catalogue version distinctions are not yet established.
The [scalar operation](../src/avm2/scalar.cpp) masks the low bits and
computes the signed value using defined unsigned arithmetic. Primitive and
authored-object coercion use the existing numeric path. Both execution
engines dispatch through the same C ABI [`fvm_abc_numeric`](../src/avm2/handlers.cpp#L111) in
[handlers.cpp](../src/avm2/handlers.cpp); JIT does not require separate
instruction implementations per processor.

The [fixture](../tests/avm2_swf10_scalar_hints.cpp) verifies 17 cases
including boundaries, discarded high bits and primitive conversion,
all four combinations of render hints, FWS and CWS, both modes and
root/detached execution after GC. 544 trace comparisons across 32 initializer
executions; native JIT runs must have no interpreter entry or fallback.
Nine invalid fixtures check old versions, reserved bits and underflow
with inspection and transactional root/detached imports.

Reproduce with the player-images build (same configuration as below):

```sh
cmake --build build-r03 --target flashvm_tests_avm2_swf10_scalar_hints
ctest --test-dir build-r03 -R '^flashvm_tests_avm2_swf10_scalar_hints$' -V
```

Linux x86-64 Release, player-images, no StyxRPC: **354 passed, 16 skipped,
zero failed out of 370** SWF/AVM2/codec tests.
Previous v0.2496 Bundled dependencies CI: Ubuntu, macOS and Android arm64
builds succeeded, Windows MSVC failed on GCC-specific atomics in
`worker_c.c` (job 160264903849). That portability failure is outstanding.
The documentation checker still reports pre-existing stale links outside
this change; unrelated automatic updates were omitted.

R03/R04 remain in progress. This implements sign extension, not domainMemory
loads/stores, Vector or their compiler lowering. Rendering hints are not a
claim of GPU acceleration. Linux x86-64 native JIT verified locally;
other architecture and player-version oracle testing remains outstanding.

## 0.2496 — R01/R02: declaring ABC plan version and regression audit

The [plan container version](../src/avm2/initializer.hpp#L414) is set by the
[parser](../src/swf/parser.cpp#L117), transferred to its [domain](../src/avm2/domain_resource.cpp#L99)
and retained in [worker copies](../src/avm2/worker_plans.cpp#L327).
The domain rejects unknown versions. This is a prerequisite for future
versioned class/API checks; the Player 10.0/10.1 catalogues are not yet added.
The [mixed version test](../tests/avm2_container_versions.cpp) loads SWF 9
and 10 in either order, checks independent plans after GC, and verifies JIT
entry statistics. The [worker test](../tests/avm2_worker_values.cpp) checks
the declaring version of the active worker plan; six variants, two versions
and both engines (24 local transport runs), with native entry and no fallback.

Extended Linux x86-64 Release player-images build, without StyxRPC:
**353 passed, 16 skipped, zero failed out of 369** SWF/AVM2/codec programs.
The first run revealed the missing skip rule for desktop toolbar without
external SWF/font and a stale expectation of unsupported child streams
(reproduced against the v0.2494 library). The updated test verifies root-only
muting, actual child PCM delivery and rejection of malformed child PCM.
The toolbar without fixtures is skipped, not counted as passed.

After the R03 player-images configuration:

```sh
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_avm2_container_versions flashvm_tests_avm2_worker_values \
  flashvm_tests_swf_muted_stream_import
ctest --test-dir build-r03 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_)' -j8 --output-on-failure
```

For the broad run, first build all matching test targets (or the full project).
The 16 skips reflect missing external SWFs, tooling or host capabilities.
Full multi-project build, physical devices, other ABIs, API catalogues and
R03 remain open.

## 0.2495 — first part of R03: DefineBitsJPEG4

R01 and R02 remain in progress; R03 has started. The shared
[parser](../src/swf/parser.cpp) and [AVM2 tag profile](../src/swf/avm2_profile.cpp)
admit tag 90 for SWF 10; the [bitmap decoder](../src/swf/bitmap.cpp) validates
the eight-byte header, offset and one exact zlib alpha stream after JPEG.
Embedded PNG/GIF use their own alpha, without a separate alpha stream.
A nonzero JPEG DeblockParam returns unsupported: the deblocking filter is
not implemented. For PNG/GIF the field does not apply.
AVM1 admission and the other new tags are unchanged.

The [JPEG4 test](../tests/image_codecs_swf_jpeg4.cpp) checks all truncated
resource prefixes, versions, budgets, JPEG/PNG/GIF, textured shape alpha
pixels, FWS/CWS, transactional import and JIT native entries without
fallback. Linux x86-64 player-images: JPEG4, JPEG2/3 and PNG/GIF all passed
(3/3). Physical devices, other ABIs and nonzero JPEG deblocking are unverified.

```sh
cmake -S flashVM -B build-r03 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_image_codecs_swf_jpeg4 flashvm_tests_image_codecs_swf_jpeg \
  flashvm_tests_image_codecs_swf_png_gif
ctest --test-dir build-r03 -R '^flashvm_tests_image_codecs_swf_(jpeg4|jpeg|png_gif)$' --output-on-failure
```

## 0.2494 — initial audit and version admission

Base: master 2fc97b47e8679bb49da50e1f94a81cd20dce3b7f.

| Series | Status | Evidence / remaining work |
| --- | --- | --- |
| R01 | In progress | Initial Linux x86-64 Release player-jit build identified stale shape-reader test calls after the SWF version parameter was introduced. Pass the original SWF 8 version explicitly to preserve the reserved-bit tests. Full baseline and other ABIs/physical devices still need a clean run. |
| R02 | In progress | AVM2 SWF 10 accepts the existing checked ABC and tag profile without requiring a Shape4 winding flag; AVM1 admission remains unchanged. Future container versions are unsupported before decompression. Native-name profile selection is independent of the container; complete Player 10.0/10.1 catalogues, member versioning and mixed-version libraries remain open. |
| R03–R25 | Open | See the roadmap. No full SWF 10, SWF 13, Stage3D or Player 13 compatibility claim. |

The [SWF parser](../src/swf/parser.cpp) now separates the AVM2 and AVM1
admission boundaries. An accepted file still requires the existing ABC
verification and tag admission: changing the header is not a feature test.
The [ABC playback test](../tests/avm2_abc.cpp) exercises both SWF 9 and 10
with FWS/CWS, a detached movie, reload, invalid ABC and an instruction budget.
The [scalar test](../tests/avm2_scalar.cpp) checks 86 trace values for each
version, malformed methods, rejection of future versions, and native-entry
statistics. It passed in both interpreter and real native JIT on Linux x86-64,
with zero JIT fallback. The [AVM1 timeline test](../tests/swf_movieclip_timeline.cpp)
preserves rejection of an ordinary SWF 10 AVM1 movie.

Reproduction from the repository root, with CMake and Ninja installed:

```sh
cmake -S flashVM -B build-r02 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-r02 --parallel 8 --target \
  flashvm_tests_avm2_scalar flashvm_tests_avm2_abc \
  flashvm_tests_swf_movieclip_timeline flashvm_tests_swf_bitmap_allocation \
  flashvm_tests_swf_shape4_errors
ctest --test-dir build-r02 -R '^flashvm_tests_(avm2_scalar|avm2_abc|swf_movieclip_timeline|swf_bitmap_allocation|swf_shape4_errors)$' --output-on-failure
```

All five selected tests passed. All 30 modified ABC and shape-test
programs were also built and passed (31 unique programs with the AVM1 timeline).
The documentation checker found stale anchors from earlier changes; the
unrelated bulk refresh is deferred to a separate change. This headless build excludes image codecs,
media and fonts; it is not a physical device or GPU validation.
- **0.2758 / R20–R23:** rebuilt actual C Coco/R (9eb70db), AS3 and FIR; exact [C99 compiler targets SWF9–17](../../disVM/compiler/dvm_compile_as3_project_ex.md), 120 successful AVM2 executions with native JIT and independent codecs. Dis native wrapper/IDE cell sources updated, full Dis worker and historical catalogue remain open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_abc_numeric` | function | [src/avm2/handlers.cpp:111](../src/avm2/handlers.cpp#L111) |
| `fvm_fte_line_layout_dispose` | function | [src/avm2/fte_line_layout.h:102](../src/avm2/fte_line_layout.h#L102) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `fvm_pbj_filter_render_rgba8` | function | [include/flashvm/pbj_filter_render.h:60](../include/flashvm/pbj_filter_render.h#L60) |
| `fvm_pbj_float_rgba8` | function | [include/flashvm/pbj_rgba.h:28](../include/flashvm/pbj_rgba.h#L28) |
| `fvm_pbj_number_grid_run_range` | function | [include/flashvm/pbj_number_plan.h:68](../include/flashvm/pbj_number_plan.h#L68) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_scene3d_clip_get_pose` | function | [include/flashvm/scene3d.h:134](../include/flashvm/scene3d.h#L134) |
| `fvm_scene3d_clip_relative_pose` | function | [include/flashvm/scene3d.h:362](../include/flashvm/scene3d.h#L362) |
| `fvm_scene3d_clip_set_pose` | function | [include/flashvm/scene3d.h:126](../include/flashvm/scene3d.h#L126) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_world_pose` | function | [include/flashvm/scene3d.h:148](../include/flashvm/scene3d.h#L148) |
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:77](../include/flashvm/scene3d.h#L77) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:70](../include/flashvm/scene3d.h#L70) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:87](../include/flashvm/scene3d.h#L87) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_TOUCH_EVENT_BEGIN` | enum constant | [include/flashvm/touch.h:14](../include/flashvm/touch.h#L14) |
| `FVM_TouchAction` | enum | [include/flashvm/gesture_recognizer.h:17](../include/flashvm/gesture_recognizer.h#L17) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
