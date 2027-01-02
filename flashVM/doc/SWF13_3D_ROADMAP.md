# FlashVM: SWF 10–51, Stage3D, Flash Player 32 and AIR roadmap

**0.3144 · R55.** [Extension objects and independent contexts](NATIVE_EXTENSION_OBJECTS.md). Common Object/lease layer for V1/V2, linked handlers and proxies. Import `flashvm.Extensions`; 30 CAD object operations.

**0.3142 · IDE.** [CAD flange](../../ide/as3/models/README.md). Original exact CAD model, generated through the native extension and saved as text OBJ.

**0.3141 · R55.** [Exact profiles and placement](CAD_MODULE.md). Circles, ellipses, circular arcs, polynomial Bezier curves, joined wires, planar holes and independent placement transforms.

**0.3140 · R55.** [Exact CAD native module](CAD_MODULE.md). Optional vendored OCCT; exact BRep modeling, sweeps, loft, surface offsets, Boolean, fillets, chamfers, smoothed display mesh.

**0.3139 · R55.** [Stateful stack modules](NATIVE_MODULE_STACK.md). Trusted local V2 stack exports with per-open state and revocation; V1 compatibility.

**0.3137 · IDE.** [Full collections during Clip+](../../ide/as3/FILE_DIALOG.md). The paired viewer test can now check both full collection passes and report retained objects and string bytes.

**0.3136 · R55.** [Constructing an AS3 class](FRENEWOBJECT.md). Create an instance of a public initialized class in the calling movie and capture constructor exceptions.

**0.3135 · R55.** [Public ABC members](FRECALLOBJECTMETHOD.md). Call a public method, read a typed field or use a getter and setter on the same AS3 instance inside an AIR callback.

**0.3133 · 3D.** [Skinned GLB without image codecs](STYX_TERMINAL_PREVIEW_MODEL_GLB.md). Keep geometry and motion when the optional image decoder is absent.

**0.3132 · IDE.** [Shore crab and jumping spider](../../ide/as3/models/README.md). Two eight-legged rigs add walking and defence clips. The viewer now collects temporary data before and after decoding a cached animation.

**0.3131 · IDE.** [DirectX X motion files](../../ide/tutorials/viewer-motion.md). Play rigid matrix keys from text AnimationSets on an existing rig. Select another clip from the same file with Clip+.

**0.3130 · R55.** [Structured AVM2 exceptions](FREGETOBJECTPROPERTY.md). Inspect a thrown Error inside an extension. Construct built-in error objects with a counted UTF-8 message and a signed 32-bit code.

**0.3129 · R55.** [Calling ActionScript from an extension](FRECALLOBJECTMETHOD.md). A synchronous AIR call can invoke an explicit ABC closure on its Object argument. The callback shares the script instruction limit.

**0.3128 · R55.** [Vector operations for native extensions](FRECALLOBJECTMETHOD.md). Copy and concatenate typed vectors. Grow and reorder numeric batches with validation before the first write.

**0.3127 · R55.** [Typed vectors in native extensions](FRENEWOBJECT.md). Allocate vertex buffers in a callback, fill them by index and pass them to Matrix3D.

**0.3126 · R55.** [Matrix3D for native extensions](FRECALLOBJECTMETHOD.md). Transform points and vertex batches, exchange typed components and update the pose of a bound MovieClip.

**0.3124 · IDE.** [Stag beetle and scorpion](../../ide/as3/models/README.md). Test a six-legged and an eight-legged walk. Switch to a defensive display with Clip+.

**0.3123 · IDE.** [Inter-Quake Export animation](../../ide/tutorials/viewer-motion.md). Play standalone IQE motions and switch between clips of the same snapshot with Clip+.

**0.3122 · R55.** [Spatial vectors in native extensions](FRECALLOBJECTMETHOD.md). FRE and AVM2 now evaluate the same 13 numeric Vector3D methods.

**0.3121 · R55.** [Date in native extensions](FRENEWOBJECT.md). Construct a Date, read and change local or UTC fields and exchange timestamps through AMF0 and AMF3.

**0.3120 · IDE.** [Manta ray and hawksbill](../../ide/as3/models/README.md). Open self-contained glTF models, play embedded motion or attach both clips to a matching SMD rig.

**0.3119 · R55.** [AMF0 for native extensions](FRECALLOBJECTMETHOD.md). Use ByteArray.objectEncoding 0 to exchange one data record at a time with cursor rollback and bounded decoding.

**0.3117 · IDE.** [Open and animate successive meshes](../../ide/tutorials/viewer-3d.md). Drain cancelled directory replies, release the native preview, collect old poses and reuse large DisVM snapshot buffers.

**0.3115 · R55.** [Build result objects from FRE](FRESETOBJECTPROPERTY.md). Add own fields during the creating callback, retain aliases through GC and round-trip data with AMF3.

**0.3114 · R55.** [Read and write AMF3 records from FRE](FRECALLOBJECTMETHOD.md). Local ByteArray methods use the existing data codec with one transaction per record and no guest callbacks.

**0.3113 · R55.** [Inspect and activate an AIR extension by ID](AIR_EXTENSION_INFO.md). Read eight sealed fields from ExtensionInfo and call load() without aliasing a new registration after close.

**0.3112 · R55.** [Report ExtensionContext.call errors to AS3](FVM_FRE_EXTENSION_PUBLISH.md). Direct and saved calls raise ArgumentError for missing exports and Error for disposed instances and invalid return tokens. C callers keep their original result codes.

**0.3111 · R55.** [Load registered ANE on demand](FVM_FRE_EXTENSION_DEFER_ANE.md). In AIR 50 and 51, loadExtension(id, null) starts a trusted registration at most once.

**0.3109 · IDE.** [Acclaim AMC motion for SMD and GLB](../../ide/tutorials/viewer-motion.md). Load full XYZ tracks from the shared file picker. Generate two independent AMC clips per rig.

**0.3108 · IDE.** [Snowy owl and flying fox](../../ide/as3/models/README.md). Use two original wing rigs to compare delayed wingtip motion in steady flight and a banked turn.

**0.3107 · R55.** [Dispatch AIR status events during playback](FVM_FRE_EXTENSION_PUBLISH.md). A successful [fvm_advance](../include/flashvm/flashvm.h#L97) delivers up to one notification, rotating among guest instances and extensions.

**0.3106 · R55.** [Create and dispose AIR ExtensionContext instances](FVM_FRE_EXTENSION_PUBLISH.md). Publish an explicit owner-local ID for AS3, with a host-selected limit on simultaneous guests.

**0.3105 · R55.** [FlashVM and DisVM in two processes](G8_LOCAL_BRIDGE.md). Select 90 local CTest cases covering both call directions, channels, VFS, launch and native module lifetime with the flashvm-g8-local label.

**0.3104 · R55.** [Share actionScriptData with FRE](FVM_FRE_CONTEXT_OBJECT.md). Fixed and computed names access the same per-context value as the native getter and setter. Failed writes preserve it.

**0.3102 · IDE.** [One GLB with multiple clips for an SMD](../../ide/tutorials/viewer-motion.md). Open Motion once and use Clip+ to cycle the attached file without another VFS transfer.

**0.3101 · R55.** [Native and DisVM exports follow the lease](NATIVE_API.md). One batch removes dead broker targets, including private DisVM methods. Failed batches keep their entries. A saved revoked Function cannot be republished.

**0.3100 · R55.** [Retire exported FRE functions with their context](FVM_FRE_CONTEXT_DISPOSE.md). After broker handoff ends, disposal removes the dispatcher and named functions from the broker without interrupting other contexts.

**0.3099 · R55.** [AS3 calls and status events on one FRE object](FVM_FRE_CONTEXT_OBJECT.md). A host can pass an EventDispatcher with call(name, ...) or a separate revocable Function to the guest.

**0.3098 · R55.** [Bind ANE metadata to a registered FRE extension](FVM_FRE_EXTENSION_OPEN_ANE.md). Check the paired SWF and native image against the requested platform and host registration before entering the trusted initializer.

**0.3097 · R17.** [GLB cubic motion](STYX_TERMINAL_PREVIEW_MOTION_GLB.md). ModelIO and the AS3 viewer preserve Hermite slopes at merged times. The dive clips use cubic position and rotation.

**0.3096 · IDE.** [Orca and hammerhead shark](../../ide/as3/models/README.md). Open either rig and compare vertical and lateral tail beats with swim and dive.

**0.3095 · R55.** [Draw BitmapData from a local extension](FRECALLOBJECTMETHOD.md). Draw a live bitmap with an affine transform, color, blend, clip and smoothing through the AVM2 sampler.

**0.3094 · IDE.** [Play clips from the open GLB](../../ide/tutorials/viewer-motion.md). Use Play and Clip+ on a rigged GLB without sending the file again. Motion still reads a fresh copy.

**0.3092 · IDE.** [Playback timeout diagnostics](../../ide/tutorials/viewer-motion.md). The paired viewer test records its last phase and clip number. An optional full window capture shows a slow chooser or playback state.

**0.3091 · R55.** [Typed Matrix in the FRE adapter](FRECALLOBJECTMETHOD.md). Create, inspect and update six affine coefficients. Eleven local methods share AVM2 composition and box calculations and the native affine projection.

**0.3090 · R17.** [Independent GLB animation clocks](STYX_TERMINAL_PREVIEW_MOTION_GLB.md). Merge up to 256 distinct times, keep initial holds and mix STEP with LINEAR per joint and path.

**0.3089 · R55.** [Geometry properties in FRE](FREGETOBJECTPROPERTY.md). Read Point.length and BitmapData.rect. Read or set rectangle edges, corners and size with atomic coordinate updates.

**0.3088 · R17.** [Embedded GLB animation](STYX_TERMINAL_PREVIEW_MOTION_GLB.md). Choose the same GLB again in Motion to advance to the next clip. Seven rigged examples each include two clips.

**0.3087 · R55.** [Point and Rectangle methods in FRE](FRECALLOBJECTMETHOD.md). Six Point and fourteen Rectangle calls share typed bounds and normalization with AVM2.

**0.3085 · IDE.** [Red fox and jumping hare](../../ide/as3/models/README.md). Generate five quadrupeds as SMD or rigged GLB, each with two independent motions in BVH, SMD and MD5Anim.

**0.3084 · R17.** [CPU preview drawing](AVM2_BITMAPDATA_DRAW_MODEL_3D.md). Packed triangles now use the same clipping, pixel and work rules as indexed drawing.

**0.3083 · R17.** [Pose a GLB skin in the IDE](STYX_TERMINAL_PREVIEW_MODEL_GLB.md). Load an indexed skeleton and embedded colors through the common dialog. Attach separate BVH, SMD or MD5Anim motion and use the same FK and IK tools.

**0.3082 · R17.** [GLB skeletons in ModelIO](../../common/modelio/doc/modelio_gltf_decode_skin.md). Decode a rigid bind hierarchy, weighted triangles and a borrowed base color map in one call. The original static importer stays strict.

**0.3081 · R55.** [Native ColorTransform properties](FREGETOBJECTPROPERTY.md). Read or set eight RGBA fields and packed color from a local extension, then compose with concat and apply the result to BitmapData.

**0.3080 · IDE.** [MD5Anim clips for SMD rigs](../../ide/tutorials/viewer-motion.md). Load sparse version 10 tracks with the shared Motion dialog. The offline generator adds a basset hound and two MD5Anim clips for each of six skeletons.

**0.3079 · R55.** [BitmapData.colorTransform from FRE](FRECALLOBJECTMETHOD.md). Construct a local ColorTransform and apply it through the shared AVM2 pixel operation.

**0.3077 · 3D.** [Reuse SMD points across triangles](AVM2_BITMAPDATA_SET_SMD_SKIN_3D.md). Coincident bind points with identical influences share pose and software projection work. Colors and face normals remain independent.

**0.3076 · IDE.** [Rank directory results in one native call](../../ide/as3/FILE_DIALOG.md). The shared file dialog sorts small result sets by any column and keeps its selection heap for larger scans.

**0.3075 · IDE.** [Validated UTF-8 model records](../../ide/as3/FILE_DIALOG.md). Large text models travel from the VFS byte snapshot to ordinary named text records without a complete Limbo string round trip.

**0.3074 · R55.** [AVM2 indexed text and large meshes](STRING_ENCODING_STORAGE.md). Search and slice encoded receivers directly. The shared IDE dialog now loads the 109,728-triangle SMD and plays independent BVH and SMD clips.

**0.3073 · IDE.** [Stream file replies to the common viewer](../../ide/as3/FILE_DIALOG.md). One snapshot assembly, real record progress and counted ASCII indexing; high-polygon acceptance and automatic bulk routing remain open.

**0.3071 · IDE.** [Faster shared file dialog and model loading](../../ide/as3/FILE_DIALOG.md). Native wildcard matching, bounded UTC conversion, retained rows, 120 ms mask coalescing and observed transfer progress.

**0.3069 · R17/ModelIO.** [Native SMD geometry](AVM2_BITMAPDATA_SET_SMD_SKIN_3D.md). Decode directly into retained weighted geometry before animation; avoid per-vertex AS allocations.

**0.3068 · R54.** [Byte-triggered additional UniBus lanes](../../lib/styxrpc/MESSAGE_LANES.md). Encoded bytes, backlog, age and RTT select adaptive lanes. The existing [64-bit byte stream](../../lib/styxrpc/BULK_CONTROL.md) remains the data plane for logical payloads with 64-bit lengths; the ordinary IDE model and named Channel path must automatically select it. No fixed 16 MiB logical transfer ceiling; session memory, in-flight buffering, address space and destination resources are separate admission concerns.

**0.3067 · IDE.** [SMD sequence clips](../../ide/tutorials/viewer-motion.md). Attach a separate skeleton-only Valve SMD version 1 sequence with the target model’s original units and bind transforms, nominal 30Hz; the example generator emits SMD in addition to BVH.

**0.3065 · IDE.** [Bulk VFS model replies](../../ide/as3/FILE_DIALOG.md). Larger bounded reads and counted local handoff for model files; ordinary source editor records are unchanged.

**0.3064 · IDE.** [Source-generated continuous quadrupeds and detailed human](../../ide/as3/models/README.md). Two independent BVH clips per rig; 109728-triangle stress variant and separate textured/rigged GLB exports.

**0.3063 · IDE.** [Apply independent BVH motions](../../ide/tutorials/viewer-motion.md). Validated matching rig, timing, seek and looping playback; BIP conversion remains open.

**0.3061 · IDE.** [Large source and model snapshots](../../ide/as3/FILE_DIALOG.md). The common file service checks UTF-8 round trips and encodes binary models in native DisVM blocks when available.

**0.3060 · R27/R30.** [Context3D back buffer limits](AVM2_CONTEXT3D_BUFFER_LIMITS.md). SWF26 and newer callers can bound each axis independently during configuration and display scaling.

**0.3059 · IDE.** [Saving frame scripts after Debug](../../ide/as3/MEASURE.md). The SDL replay now selects Save in the Files menu and verifies the AS1 or AS3 edit alongside the other two scripts.

**0.3058 · R17.** [Reuse direct presentation checks on repeated frames](MODEL_TEXTURE.md). The AS3 viewer skips projection for an unchanged pose. Test automatic renderer selection and hardware-only acceptance separately.

**0.3056 · R04–R05.** [Projective raster tests from SWF 10 through 43](AVM2_SPATIAL_RENDER.md). The native compiler builds three camera scenes for every Player version in the range. SWF 9 must reject GraphicsPathCommand before trace.

**0.3055 · R55.** [Generate Perlin textures in FRE](FRECALLOBJECTMETHOD.md). AS3 and native callers share octave offsets and reuse the grayscale gradient for all three color channels.

**0.3054 · R55.** [Resume BitmapData.pixelDissolve from a native extension](FRECALLOBJECTMETHOD.md). AS3 and FRE share the clipped pixel order. The extension can pass the returned seed to the next call.

**0.3053 · R55.** [Generate bitmap noise from FRE](FRECALLOBJECTMETHOD.md). The native callback shares the script pixel generator and publishes only a complete image.

**0.3052 · IDE.** [Check both editor scrollbars and source marks](../../ide/as3/MEASURE.md). The SDL replay follows the source area above Run and Debug and can continue after Copy without an idle repaint.

**0.3051 · R04–R05.** [Native compilation of bitmap and filter movies](AVM2_BITMAP_TIMER.md). Implicit instance access, native package functions and scoped objects run through the source compiler and both VM modes.

**0.3049 · R17.** [One projection check per direct submission](MODEL_TEXTURE.md). The AS3 viewer projects shared points once. A matching GLES texture draw reuses the result.

**0.3048 · R55.** [Map bitmap channels in native extensions](FRECALLOBJECTMETHOD.md). Native Arrays and AS3 use the same clipped snapshot, color sums and Flash alpha rounding.

**0.3047 · R55.** [Pixel hit tests in FRE](FRECALLOBJECTMETHOD.md). AS3 and native callbacks share the clipped alpha scan for points, rectangles and pairs of bitmaps.

**0.3046 · IDE.** [Test scrolling through Ctrl+O and Esc](../../ide/DESKTOP-PAIRED.md). The AS3 replay checks the shared chooser and the visible top of the scene before checking the uncovered scene again.

**0.3045 · R17.** [Animated wireframes on GLES3](MODEL_TEXTURE.md). Switching between filled and wireframe views reuses the mesh and the current joint matrices.

**0.3044 · IDE.** [Open project help from the tutorial index](../../ide/GLOBAL-HELP-FORMATS.md). The AS3 reader looks up the installed contents by key. Title hits appear while the full-text search continues.

**0.3043 · R55.** [Compare bitmaps inside a native extension](FRECALLOBJECTMETHOD.md). AS3 and FRE share the difference scan. Equal blocks skip pixel arithmetic and only changed images need an output raster.

**0.3042 · R23 / R47.** [Portable signed 32-bit bounds](AVM2_BYTE_ARRAY_ATOMIC_LENGTH.md). ByteArray CAS, AMD64 immediate selection and the StyxRPC adapters use the shared integer bounds even when strict C++98 headers omit C99 limit macros.

**0.3041 · R04–R05.** [Build projected meshes from AS3](AVM2_SPATIAL_RENDER.md). The native compiler resolves SWF 10 graphics classes and Vector conversions. CTest compares masked and near-clipped textured triangles before and after a detached replay.

**0.3040 · R17.** [Skip unchanged desktop uploads around the 3D viewport](MODEL_TEXTURE.md). The SDL compositor redraws every staged mesh and uploads only the changed bands of the two surrounding desktop layers.

**0.3038 · R49–R51.** [Build and run standalone AIR sources](AIR_RUNTIME.md). The native AS3 compiler and timeline runner accept explicit AIR SWF 44, 50 and 51. The AIR 51 example edits a byte packet and checks its text representation.

**0.3037 · R49–R51.** [Explicit AIR output in SWL 0.3.57](AIR_RUNTIME.md). Link ABC 46.16 with or without a timeline and SWC resources as AIR SWF 44, 50 or 51. Player encodings keep the 9–43 boundary.

**0.3036 · R45.** [Source-built SWF 9–43 coverage](SWF43_SUBSET.md). The stage writer accepts all Player targets emitted by the native AS3 compiler. The runner checks the actual header and pixel trace in both optimization modes.

**0.3035 · R55.** [BitmapData.threshold from native extensions](FRECALLOBJECTMETHOD.md). ActionScript and FRE share a masked comparison that handles overlapping regions without allocating a pixel copy. Cloning a skinned model charges the retained points and faces.

**0.3034 · R17.** [C++98 fence and cache limits](MODEL_TEXTURE.md). Keep all bits set in GPU waits and saturated counters on targets with missing or incompatible SDK macros.

**0.3033 · R54.** [Live DisVM input filters](STYX_RPC_PLAYER_INPUT.md). Switch the active keyboard, mouse and touch subset within the launch grant, including across pause and resume.

**0.3032 · R17.** [Direct SDL presentation in the AS3 viewer](MODEL_TEXTURE.md). A shared EGL context can put the mesh between the desktop and overlapping controls.

**0.3031 · R17.** [Host-owned GLES3 render targets](MODEL_TEXTURE.md). Draw into a bound texture without reading pixels or copying a second color image.

**0.3029 · R55.** [Masked BitmapData bounds through FRE](FRECALLOBJECTMETHOD.md#bitmapdata). The getColorBoundsRect method returns an independent Rectangle.

**0.3027 · R17.** [Text STL loading through ModelIO](../../ide/tutorials/viewer-3d-stl.md). The CPU and GLES paths share retained geometry and the original source remains available to copy.

**0.3025 · R17.** [3D camera in the IDE](../../ide/tutorials/viewer-3d.md). One draw per input turn during orbit, pan, zoom and pose changes. Physical GPU tests and direct SDL composition remain open.

**0.3024 · R55.** [BitmapData and ByteArray pixel exchange through FRE](FRECALLOBJECTMETHOD.md#bitmapdata). The getPixels and setPixels methods share the AVM2 ARGB conversion.

**0.3023 · R55.** [BitmapData channels through FRE](FRECALLOBJECTMETHOD.md#bitmapdata). The copyChannel and merge methods share allocation-free pixel traversal with ActionScript.

**0.3022 · R17.** [GLB and PLY vertex lighting on CPU and GLES](STYX_TERMINAL_PREVIEW_GLB.md). GLB textures and animation remain open.

**0.3018 · R17.** [On-demand GLES3 depth storage and reusable wire indices](AVM2_BITMAPDATA_DRAW_MODEL_3D.md).

**0.3017 · R55.** [Point and Rectangle](FRENEWOBJECT.md) for [fillRect and copyPixels](FRECALLOBJECTMETHOD.md#bitmapdata) with clipping, alpha masks and overlap.

**0.3016 · R17.** [Colored PLY models in the IDE](../../ide/tutorials/viewer-3d-ply.md)

**0.3015 · R17.** [Shared point projections for CPU and GLES](AVM2_BITMAPDATA_DRAW_MODEL_3D.md). Building a binary STL map preserves face normals and order.

**0.3014 · R55.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.md#bytearray) supports 29 ByteArray methods including readMultiByte, writeMultiByte and toString.

**0.3011 · R17.** [Binary STL in the IDE](../../ide/tutorials/viewer-3d-stl.md) Shared dialog, thumbnails, CPU and GLES. Physical GPU testing remains open.

**0.3010 · R17.** [GLB colors in the viewer and thumbnails](STYX_TERMINAL_PREVIEW_GLB.md)

**0.3009 · R55.** [BitmapData operations from FRE extensions](FRECALLOBJECTMETHOD.md#bitmapdata). Added clone, scroll and floodFill. Arbitrary guest methods remain open.

**0.3007 · R17.** [Checking the IDE 3D driver](STYX_RPC_PLAYER.md#mesh-renderer). Run `./8.sh --list-renderers` to identify the driver. Use `./8.sh --renderer auto` for GLES and CPU counters on exit.

**0.3006 · R17.** [Image and model thumbnails](../../ide/as3/FILE_DIALOG.md). The shared SWF previews images and small models in the IDE. The standalone Linux player previews images.

**0.3005 · R55.** [FRE pixel access for BitmapData](FRECALLOBJECTMETHOD.md). Four methods and three read-only properties. General guest and remote calls remain open.

**0.3004 · R17.** [GLB in the IDE with StyxTerminal.previewGLB](STYX_TERMINAL_PREVIEW_GLB.md). Shared AS3 dialog, VFS snapshot and ringed planet example. Materials, animation and external resources remain open.

**0.3001** · [Shared IDE and player file dialog](../../ide/as3/FILE_DIALOG.md)

**0.2997 · R17.** [BitmapData.drawModelWire3D](AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.md)in the SWF viewer with GLES3 or CPU lines and a beacon orbit measurement.

**0.2995 · R17.** [Direct 3D output into a shared GLES3 texture](MODEL_TEXTURE.md). EGL GLES3 host, no frame readback. Direct SDL desktop composition and physical GPU testing remain open.

**0.2988 · R17 / ModelIO (deferred).** [Merged GLB scene geometry](../../common/modelio/doc/modelio_gltf_decode_scene_geometry.md): one parse, contiguous arrays preserving instance/material ranges and peak budget. SWF viewer bridge remains open.

**0.2992 · R17 / ModelIO.** [Native GLB model import](FVM_BITMAP_SET_MODEL_GLB.md): trusted static scene into retained BitmapData, shared native CPU/EGL draw; IDE binary VFS and materials remain open.

**0.2991 · R17 / ModelIO.** [Top-down GLES readback](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): optional driver reverse packing, portable block exchange and complement-only CPU clear. 100 pairs plus wide/odd rows verified on llvmpipe.

**0.2986 · R17 / ModelIO.** [Bounded GLES rasterization](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): clear and draw only within readback bounds, empty frames allocate and draw nothing; pixel parity and cache preservation tested on GLES.

**0.2981 · R17 / ModelIO.** [Shared-point preflight](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): indexed meshes project referenced points once per frame, retaining a map only with at least 25% fewer projections; exact bounds and work limits stay unchanged. [Parity test](../tests/graphics_gles_model_preview.cpp).

**0.2977 · R17 / ModelIO.** [Reusable RGBA scratch](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): one exact-sized owner buffer exchanged with BitmapData after a successful charged draw; no repeated same-size allocation. [Clone while locked](../tests/bitmap_clone_lock.cpp) preserves independent model/pixels and frozen-picture ownership.

**0.2976 · ModelIO / R17 (deferred).** [Static GLB instance baking](../../common/modelio/doc/modelio_gltf_bake_mesh.md): affine world-space positions, inverse-transpose normals, reflected winding, independent UV/material-preserving copies. Scene merge and guest viewer bridge remain open.

**0.2975 · R55.** [FRENewObject](FRENEWOBJECT.md): bounded native Object and sparse/packed Array construction; no guest constructor, token roots and exact payload budget.

**0.2974 · R17 / ModelIO.** [Revision-based VBO reuse](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): immutable owner-local model tickets, no CPU shadow for versioned geometry, cached uniform locations; clone/replacement and counter exhaustion regressions.

**0.2973 · R17 / ModelIO.** [Bounded GPU readback](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): conservative visible rectangle only, no depth transfer or additional rectangle buffer; empty region skips transfer.

**0.2971 · R17 / ModelIO.** [Accelerated wireframe](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): retained EBO, single GL_LINES, no face sort or depth testing. CPU Graphics remains a fallback; physical-adapter acceptance remains open.

**0.2969 · R17 / ModelIO.** [Retained solid viewer GPU path](AVM2_BITMAPDATA_DRAW_MODEL_3D.md): fixed vertex projection and lighting, persistent VBO and framebuffer, one RGBA readback; actual viewer camera avoids AS per-face work. CPU fallback and physical-adapter acceptance remain distinct.

**0.2965 · R26.** [Finite RGBA16F through GLES](GRAPHICS_AGAL2.md#gles-half-mrt-02965): direct replace constants, sparse mixed MRT, exact half packing and transactional D24/S8; general half shaders and MSAA remain CPU.

**0.2963 · R17/R26.** [Indexed MRT masks and blending on GLES](GRAPHICS_AGAL2.md#gles-indexed-mrt-02963): GLES 3.2 or complete OES/EXT family, sparse locations, portable D24/S8 and CPU fallback. Software Mesa verified.

**0.2962 · R26.** [Diagnostic Standard GLES for SWF25](GRAPHICS_AGAL2.md#standard-gles-02962): guest sparse RGBA8 MRT, retained CPU/GLES switching, queue/loss handling, mixed half CPU fallback. No hardware Standard match.

**0.2961 · R17/R26.** [Native RGBA8 MRT on GLES3](GRAPHICS_AGAL2.md#gles-mrt-02961): exact four/sparse outputs, atomic readback and CPU fallback; verified on Mesa software GL. Guest Standard/Extended driver admission and physical GPU remain open.

**0.2915** · [R17 · Automatic GPU selection and Stage3D checks](STAGE3D_GLES.md). Baseline and baselineConstrained can use GLES 3 with CPU fallback. The probe and two-scene comparison passed on software Mesa. No physical adapter was available. Physical Linux, Android and Windows runs and measurements of frame time and resources are outstanding.

**0.2900** · [GLB surface and five PBR maps](../../common/modelio/doc/modelio_gltf_decode_surface.md). The caller owns the mesh and borrows embedded images from the GLB. TEXCOORD_0 is supported. Pixel decoding and rendering remain open.

[Русский](SWF13_3D_ROADMAP.ru.md) · [Current progress](SWF13_3D_PROGRESS.md) · [SWF/FP history](SWF_HISTORY.md)

Approved development direction, based on FlashVM 0.2493, 2026-12-25.
This extends rather than replaces the [SWF 9 plan](SWF9_COMPLETION.md).
Extension dated 2026-12-26 adds R26–R48 without renumbering R01–R25.
A container number does not establish full player compatibility. ActionScript
3.0 is the language, ABC the bytecode format, and AVM2 the execution engine.

R49–R55 extension dated 2026-12-26 (master 32b741f, FlashVM 0.2558): separate AIR profile; R01–R48 and G1–G7 remain unchanged. [Detailed AIR and extension plan](AIR_COMPATIBILITY_ROADMAP.md).

## Product direction: portable application and multimedia engine

The primary target is a portable standalone/embedded application engine, later a game runtime with strong multimedia and 2D/3D support. Historical Flash Player/SWF behavior is a compatibility and regression profile, not a requirement to reproduce a browser plugin. The engine is also the graphical and multimedia interface backend for [DisVM/Limbo](../../disVM/README.md); reciprocally DisVM is a system, networking and distributed/cluster service backend for FlashVM. Preserve and test that symbiosis rather than creating duplicate operating-system facilities in each VM.

- **Core:** maintain portable C90/C++98, one native C ABI for interpreter and JIT, managed values, cancellation, GC, debugging, and explicit owner-thread interfaces. Compile ActionScript/FIR and Limbo with the established toolchains. Keep the CPU JIT independent of shader compilation.
- **Frontends:** expose equivalent window, input, fonts, graphics, audio, video, capture and device contracts to SDL, Clutter/Cogl, framebuffer and embedding hosts. Use the existing C APIs and platform adapters; reference software and hardware acceleration must remain independently testable. Do not equate browser/NPAPI/ActiveX facilities with a runtime requirement. **UI widgets, controls, layout and interaction are implemented in FlashVM and its script layers, rather than in native widget toolkits.** Thin frontends provide windows/surfaces, presentation, native input/IME and OS/media services. GTK3/Qt5 are existing historical optional examples, not R01–R55 tasks or acceptance prerequisites; reconsider only by explicit user decision after R55.
- **Symbiosis:** FlashVM owns display, input and multimedia service APIs for DisVM/Limbo clients; DisVM owns system/network/distributed facilities for FlashVM clients where appropriate. Preserve [StyxRPC](../../lib/styxrpc/README.md), [UniBus](../../lib/libunibus/README.md), channels and worker ownership; test both directions with real interpreters and JIT, not just a one-way mock. Define schemas, serialization, lifetimes, disconnect/reconnect, cancellation, backpressure and permission boundaries. Existing protocol compatibility remains mandatory. Never wait for a foreign VM while holding rendering or GC locks.
- **Profiles:** keep historical SWF API gates and error behavior for unmodified content. Standalone host capability policy is separately configurable and auditable; explicitly authorized files, devices and network services need not inherit obsolete browser UI/prompt conventions. Do not make a system-wide browser sandbox assumption or silently disable ownership, bounds, permissions or source authorization. Browser-only and DRM/obsolete services may be explicitly excluded after review; other missing functionality is not accepted automatically.
- **Acceptance at R25 and R48:** in addition to versioned fixtures, run original standalone applications (UI/events, local data, audio/video, 2D/3D) and Limbo↔FlashVM UI and system/network service examples in both execution modes. At R48, record platform and integration results for all scoped functionality; where a capability cannot be tested, distinguish absent implementation, mock/reference test, emulator and physical-device evidence.

Record every environment/access interruption, capability denial, hardware/driver restriction, historical API gate and unresolved exclusion in the [bilingual limitations and access ledger](SWF_HOST_LIMITS.md). Record the affected stage, observed status, actual cause or uncertainty, workaround if any, remaining evidence and repro command/run. Do not mark an unexecuted test as passed. User review decides which nonessential plugin-specific features or platform limitations may be excluded; open entries remain visible until resolved or explicitly accepted.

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
| 25–43 | 14–32 (SWF = FP + 11) |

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
| R17 | Desktop OpenGL and GLES/EGL, native Cogl first, optional bgfx adapter/ANGLE where native graphics APIs are unsuitable, then SDL3 GPU and native provider integration; direct source-only vendoring and offline CMake 3.10. [Architecture/build](GRAPHICS_BACKEND_CHOICES.md). | Driver/device tests, explicit fallback, offline builds and provider-specific compiler isolation. |
| R18 | StageVideo, Stage3D and 2D compositing; resize, visibility, viewport and presentation. | Video/3D/HUD examples with independent layers. |
| R19 | JIT, GC, threads, budgets, GPU queues, context loss, profiling and debug. | Six ABI checks, unload, stress and teardown. |
| R20 | Coco/R compiler, linker and Dis IDE: versioned API definitions, Vector, target SWF and ZWS. | Independent Flex/native examples, traces and debug maps.  [C99 SWF9–20 targets](../../disVM/compiler/dvm_compile_as3_project_ex.md) and 192 actual AVM2 runs verified; full Dis worker and Flex comparison remain open. |
| R21 | SWF 13 / Player 11.0 acceptance. | Full catalogue and declared platform results; no hidden exceptions. |
| R22 | SWF 14–16 / Player 11.1–11.3 API and Stage3D differences. | Reproducible matrix for each version. [Bounded SWF14–17 admission](SWF17_SUBSET.md) tested; catalogue/semantics remain open. [Progressive mip residency](AVM2_STAGE3D_STREAMING.md) wired for FP11.3/SWF16 in 0.2771; GPU/historical acceptance open. |
| R23 | SWF 17–20 / Player 11.4–11.7 StageVideo.attachCamera (FP11.4), Worker, WorkerDomain, MessageChannel, shareable ByteArray, flash.concurrent and atomic operations; baselineConstrained and ATF. | Standard Worker semantics distinct from FlashVM extensions; bounded profiles. [Bounded SWF14–17 admission](SWF17_SUBSET.md) tested; catalogue/semantics remain open. [COMPRESSED_ALPHA admission](AVM2_CONTEXT3D_TEXTURE_FORMAT.md) verified for SWF17. [StageVideo.attachCamera](AVM2_STAGE_VIDEO_ATTACH_CAMERA.md) verified for SWF17/FP11.4 in mixed domains.  [ByteArray LZMA and raw DEFLATE](AVM2_BYTE_ARRAY_COMPRESSION.md), mixed-domain gates and independent format checks completed.  [Standard Worker lifecycle](AVM2_STANDARD_WORKERS.md), [MessageChannel FIFO and AMF3 copies](AVM2_MESSAGE_CHANNEL.md) implemented; [Mutex/Condition](AVM2_STANDARD_SYNC.md) implemented for FP11.5 with FIFO and cancellation; [Local ByteArray CAS](AVM2_BYTE_ARRAY_ATOMIC.md) implemented in 0.2766; [Shared bytes and cross-worker CAS](AVM2_BYTE_ARRAY_SHAREABLE.md) implemented in 0.2767; [Shared codecs](AVM2_BYTE_ARRAY_SHARED_CODECS.md) implemented in 0.2768; [Native ByteArray consumers](AVM2_BYTE_ARRAY_NATIVE_CONSUMERS.md) implemented in 0.2769; [Constrained Stage3D profile](AVM2_CONTEXT3D_PROFILE.md) implemented as bounded CPU subset in 0.2770; exact constrained display/driver behavior, extended ATF/graphics, remaining API and historical acceptance remain open.  [SWF18–20 subset and exact targets](SWF20_SUBSET.md) tested in 0.2764. **0.2781:** [Guest fs state](AVM2_CONTEXT3D_SET_SAMPLER_STATE.md) — FP11.6/SWF19, three classes, method and AGAL ignoresampler; FP13/SWF24 axes, CPU subset, GPU remains open. |
| R24 | SWF 21–24 / Player 11.8–13: baselineExtended, RectangleTexture, guest ATF v2 admission (SWF21), GameInput, stopAllMovieClips (pre-release stopAllChildren), profile matching, buffer usage, per-axis wrapping, Unicode and remaining catalogue. | Profile selection, hardware limits, Unicode pairs and API-version matrix. [SWF21–24 subset and exact targets](SWF24_SUBSET.md) verified in 0.2772; [ATF v2 for SWF21+](AVM2_STAGE3D_ATF_V2.md) wired in 0.2773; remaining API and acceptance open. [stopAllMovieClips](AVM2_STOP_ALL_MOVIE_CLIPS.md) implemented in 0.2774; historical acceptance remains open. [Stage3D profile matching](AVM2_STAGE3D_PROFILE_MATCHING.md) (0.2775): BASELINE_EXTENDED admission (FP11.8), actual Context3D.profile and hardware matching (FP12) with asynchronous CPU-provider failure; actual extended/GPU remain open. [Buffer usage hint](AVM2_CONTEXT3D_BUFFER_USAGE.md) (0.2776): FP12/SWF23, STATIC_DRAW/DYNAMIC_DRAW, optional arguments on both factories, native metadata; provider optimization open. [RectangleTexture BGRA/NPOT](AVM2_RECTANGLE_TEXTURE.md) — FP11.8/SWF21, one level up to 2048, upload, RTT, clamp/no-mip; extended/packed formats open. (0.2777). **0.2778:** [CPU baselineExtended](AVM2_STAGE3D_EXTENDED.md) — explicit opt-in, RGBA8 2D/NPOT up to 4096 and 13 mips; no cube/ATF or GPU expansion. **0.2779:** [AGAL wrap U/V](AVM2_STAGE3D_WRAP.md) — SWF24/FP13, independent axes for 2D; dynamic setSamplerStateAt and GPU remain open. **0.2780:** [Native fs state](GRAPHICS_PROGRAM_SAMPLER_STATE.md) — bank, ignoresampler, unified preflight/work; AS3 admission remains open. **0.2781:** [Guest fs state](AVM2_CONTEXT3D_SET_SAMPLER_STATE.md) — FP11.6/SWF19, three classes, method and AGAL ignoresampler; FP13/SWF24 axes, CPU subset, GPU remains open. **0.2782:** [Native GameInput](GAME_INPUT_HOST.md) — context-owned registry, copied descriptors, connection tokens, atomic snapshots; AVM2 and OS adapters remain open. **0.2783:** [AVM2 GameInput polling](AVM2_GAME_INPUT.md) — FP11.8/SWF21, three classes, identity, enabled and samples; events, caching and OS ports remain open. **0.2784:** [Typed GameInputEvent](AVM2_GAME_INPUT.md) — fourth FP11.8/SWF21 class, device, three constants, clone, explicit AS3 dispatch and GC; automatic host delivery, CHANGE, caching and OS ports remain open. **0.2785:** [Automatic GameInput lifecycle](AVM2_GAME_INPUT.md) — owner-poll deviceAdded/deviceRemoved, weak sources, stable identity and coalesced snapshots; DEVICE_UNUSABLE, CHANGE, sampleInterval, caching and OS ports remain open. **0.2786:** [GameInput control CHANGE](AVM2_GAME_INPUT.md) — one event per changed enabled control per tick, including changes returning to the original value; fresh samples deferred, disable resets; DEVICE_UNUSABLE, sampleInterval, caching and OS ports remain open. **0.2787:** [GameInput usability events](AVM2_GAME_INPUT.md) — explicit native usability state without detach, typed DEVICE_UNUSABLE, stable identity and enable recovery; sampleInterval, caching, full historical event order and OS ports remain open. **0.2788:** [GameInput sampling](AVM2_GAME_INPUT.md) — enabled sampleInterval int, bounded monotonic raw offers, latest frame sample at zero and rate-limited positive offers, unchanged direct publication; caching and OS ports remain open. **0.2789:** [GameInput caching](AVM2_GAME_INPUT.md) — start/stop/get, up to 32000 bytes per token, selected IDs, binary64/NaN, endian/append, transactional draining; physical adapters and exact historical comparison remain open. **0.2790:** [SDL2 GameInput host](GAME_INPUT_SDL.md) — visible standalone player, raw axes/buttons/hats, hotplug, owner sampling and balanced SDL ownership; virtual joystick test, physical devices and other hosts remain open. **0.2791:** [SDL2 guest integration](GAME_INPUT_SDL.md#end-to-end-guest-check-02791) — lock coherent discovery/sample reads; virtual SDL to real ABC lifecycle, CHANGE, frame/interval sampling, ByteArray cache, GC and reconnect in SWF21/24 and both engines. **0.2792–0.2794:** [TextField Unicode](STANDARD_TEXT.md#password-geometry-and-unicode-02792): caret/selection and surrogate pair normalization; [mask ranges](TEXT_COLOR_RANGES.md#masked-unicode-ranges-02794). SWF23/24 interpreter/JIT, native font tests; isolated surrogates, historical Player and full platform acceptance remain open. |
| R25 | Flash Player 13 / SWF 24 cumulative release acceptance. | SWF 1–24, both VMs and execution modes, platforms, packages and documented limitations. |
| R26 | FP14 / SWF25: catalogue delta, Stage3D standard profile and AGAL2. Extend the shared AGAL IR/validator, registers, instructions and resource limits using historical specifications; negotiate capabilities. | Genuine AGAL2 shaders, negative register/profile tests, CPU/GL/GLES comparisons, fallback to supported profiles and no leakage into older players.  0.2795: [SWF25 version admission](SWF25_SUBSET.md); R25 remains open.  0.2796: [Native AGAL2 admission](GRAPHICS_AGAL2.md).  0.2797: [Versioned Standard negotiation](AVM2_STAGE3D_PROFILE_MATCHING.md#standard-02797).  0.2799: [AGAL2 extended fc bank](GRAPHICS_AGAL2.md#fc-02799).  0.2800: [AGAL2 full vertex constant bank](GRAPHICS_AGAL2.md#vc-02800).  0.2801: [Structured AGAL2 flow](GRAPHICS_AGAL2.md#flow-02801).  0.2802: [AGAL2 1024-token stages and exact retained storage](GRAPHICS_AGAL2.md#tokens-02802).  0.2804: [AGAL2 ten varying registers and full-record C ABI](GRAPHICS_AGAL2.md#varyings-02804).  0.2806: [AGAL2 sixteen fragment samplers](GRAPHICS_AGAL2.md#samplers-02806).  0.2807: [AGAL2 bounded CPU shader visits](GRAPHICS_AGAL2.md#draw-work-02807).  0.2808: [Non-mip TEX in AGAL2 structured flow](GRAPHICS_AGAL2.md#flow-tex-02808).  0.2810: [Aligned fragment derivatives](GRAPHICS_AGAL2.md#derivatives-02810).  0.2811: [Non-mip texture derivatives](GRAPHICS_AGAL2.md#derivative-textures-02811).  0.2812: [Aligned implicit mip in derivative quads](GRAPHICS_AGAL2.md#derivative-mip-02812).  0.2813: [Derivatives after reconverged AGAL2 flow](GRAPHICS_AGAL2.md#derivative-reconvergence-02813).  0.2814: [Discard after quad dependencies](GRAPHICS_AGAL2.md#derivative-kill-02814).  0.2815: [Programmable AGAL2 fragment depth](GRAPHICS_AGAL2.md#fragment-depth-02815).  0.2816: [Complete MRT fragment results](GRAPHICS_AGAL2.md#mrt-results-02816).  0.2817: [Atomic CPU multi-target raster](GRAPHICS_AGAL2.md#mrt-draw-02817).  0.2818: [Same-sample derivative quads with MSAA](GRAPHICS_AGAL2.md#derivative-msaa-02818).  0.2821: [Converged flow mip sampling](GRAPHICS_AGAL2.md#converged-flow-mip-02821).  0.2822: [Native RGBA16F storage and sampling](GRAPHICS_AGAL2.md#rgba16f-storage-02822).  0.2823: [Mixed RGBA16F native MRT](GRAPHICS_AGAL2.md#rgba16f-mrt-02823).  0.2825: [RGBA16F blending](GRAPHICS_AGAL2.md#half-blend-02825).  0.2826: [Scoped and multisampled RGBA16F targets](GRAPHICS_AGAL2.md#half-scope-02826).  0.2827: [Multisampled MRT and per-output blending](GRAPHICS_AGAL2.md#mrt-msaa-02827).  0.2828: [SWF25 Standard CPU opt-in and guest AGAL2](GRAPHICS_AGAL2.md#guest-standard-02828).  0.2829: [Guest RGBA16F textures and SWF25 draw](GRAPHICS_AGAL2.md#guest-half-02829).  0.2831: [SWF25 Standard multiple render targets](GRAPHICS_AGAL2.md#guest-mrt-02831). |
| R27 | FP15 / SWF26: render-to-texture clear relaxation and valid depth/stencil reuse; host zoom/device-pixel contract. Separate AIR mobile changes from FP. | Preserve/clear sequences, attachment formats, context loss and viewport/hit tests at fractional zoom.  0.2832: [SWF26 targets and FP15 caller profiles](SWF26_SUBSET.md#targets).  0.2833: [FP15 texture clear and D24S8 reuse](SWF26_SUBSET.md#preserve).  0.2834: [Stage zoom and device coordinates](SWF26_SUBSET.md#zoom). |
| R28 | FP16 / SWF27: standardConstrained, exact profile caps and feature matrix. | Context negotiation and rejection, shaders and textures at boundaries on CPU and available GPUs; no unconditional capability claim.  0.2835: [SWF27 toolchain and FP16 ceiling](SWF27_SUBSET.md#targets).  0.2837: [Standard Constrained on the CPU](SWF27_SUBSET.md#limited). |
| R29 | FP17 / SWF28: historical SWC/member and behavior audit, Stage3D state/driver fixes; only implement proven public deltas. | Version-specific positive/negative fixtures, state transitions and old-profile regressions.  0.2838: [SWF28, FP17 and historical SDK comparison](SWF28_SUBSET.md#targets). |
| R30 | FP18 / SWF29: guest ATF v3 admission, Stage3D zoom, resize, HiDPI and embedding; verify plugin-specific versus independent host contracts. | Pixel alignment, composition and input with resize/zoom across supported frontends.  0.2840: [SWF29 and raw ATF v3](SWF29_SUBSET.md#targets).  0.2841: [Stage3D pixel density and browser zoom](SWF29_SUBSET.md#scale). |
| R31 | FP19 / SWF30: Array/Vector insertAt/removeAt, coercion, negative index/fixed vectors; Stage3D error diagnostics. | Typed and generic vectors, sparse arrays, exceptions, GC rooting and actual JIT, historical version gates; GPU error oracle.  0.2843: [SWF30 and FP19 collection edits](SWF30_SUBSET.md#targets). |
| R32 | FP20 / SWF31: video orientation metadata/transform and supported acceleration controls; investigate instancing but gate AIR-only drawTrianglesInstanced separately. | Rotated clips, timestamps, composition and capability changes; no AIR-only member in FP profile absent evidence. G5 cumulative FP14–20 gate.  0.2844: [SWF31, FP20 and StageVideo orientation](SWF31_SUBSET.md#targets). |
| R33 | FP21 / SWF32: Context3D.totalGPUMemory accounting and resource lifetimes across buffers, textures, programs and context generations. | Independent allocation/free/recreate measurements, budgets, deferred deletion and CPU/GPU distinction.  0.2846: [SWF32 / Context3D.totalGPUMemory](SWF32_SUBSET.md#targets). |
| R34 | FP22 / SWF33: exact member/build delta and host stability; installer-only changes and AIR HTMLLoader not VM features. | Catalogue and old/new Loader tests, malformed resource and context reset regressions.  0.2846: [SWF32–33, GPU memory and Loader recovery](SWF33_SUBSET.md#targets). |
| R35 | FP23 / SWF34: local file/network sandbox transition, origin and policy enforcement, explicit host grants. | Default deny cross-origin/filesystem access, trusted/local modes, Loader/URLLoader/Socket/ExternalInterface negative and positive policy fixtures; no browser-specific assumption.  0.2847: [SWF34, FP23 and local AVM2 policy](SWF34_SUBSET.md#targets). |
| R36 | FP24 / SWF35: spherical/equirectangular streaming video metadata; verify actual NetStream members, callback and codec behavior; rendering is separate from metadata. | Original metadata/stream fixtures with orientation, timestamps, seeking, absent fields and host fallback.  0.2848: [SWF35 and spherical video metadata](SWF35_SUBSET.md#targets). |
| R37 | FP25 / SWF36: verify HTTP/HTTPS camera/microphone isolation introduced in FP24 and Linux host capability; audit media/host regressions. | Permission isolation, denial/revocation, source selection, capture lifecycle, mock and physical tests separated.  0.2850: [SWF36 and capture by movie URL](SWF36_SUBSET.md#targets). |
| R38 | FP26 / SWF37: vector printing/Direct2D host feature where available; portable PrintJob/backend contract and versioned API audit. | Editable vector output or explicit unsupported host path, cancellation, page geometry and existing PrintJob behavior.  0.2851: [SWF37 and portable vector print pages](SWF37_SUBSET.md#targets). |
| R39 | FP27 / SWF38: AudioDeviceManager/AudioOutputChangeEvent, enumeration, user-approved output changes and hotplug. | Mock and actual device switch, scheduler/event order, no deadlock/drop of playback state, denial and unsupported devices. G6 cumulative FP21–27 gate.  0.2852: [SWF38 and approved audio output changes](SWF38_SUBSET.md#targets). |
| R40 | FP28 / SWF39: Stage3D memory/file-dialog/playback regression audit, exact public delta; closed DRM not a target. | GPU resource leak/teardown stress, file chooser consent/cancel, ordinary supported media and explicit DRM boundary.  [0.2853](SWF39_SUBSET.md#targets). |
| R41 | FP29 / SWF40: maintenance and security behavior; compare historical catalogue/build deltas, no speculative AIR APIs. | Reproducible per-version admission, traits and behavior; parser, verifier and decoder regression/fuzz corpus.  [0.2853](SWF40_SUBSET.md#targets). |
| R42 | FP30 / SWF41: historical API and behavior delta; runtime/renderer/host security regressions and architecture portability. | SWF41 and prior profiles, actual JIT across six ABIs, malformed inputs and host capabilities.  [0.2853](SWF41_SUBSET.md#targets). |
| R43 | FP31 / SWF42: historical API/build verification and final-period host/media/Stage3D fixes. | Per-profile regression including loading, events, media and memory; no inferred features from AIR SDK.  [0.2853](SWF42_SUBSET.md#targets). |
| R44 | FP32 / SWF43: final international Adobe Player generation, complete proven public catalogue and maintenance behavior. Do not copy Adobe's EOL playback block or updater into FlashVM. | SWF43 positive/negative/mixed movies, exact FP gate at 43 vs AIR 33.1/SWF44 outside scope, historical build differences and explicit unsupported APIs.  0.2853: [SWF39–43 in the AS3 toolchain and VM](SWF43_SUBSET.md#targets). |
| R45 | Toolchain and IDE end-to-end for FP14–32/SWF25–43: Coco/R C99, FIR/ABC, library/trait catalogue, linker, FWS/CWS/ZWS, target selector, debugging and global RU/EN help. | Independent compiler fixtures and native output by target, reject future API and wrong SWF, source maps and run/debug interpreter/JIT, offline docs links and examples.  [0.2853](SWF43_SUBSET.md#targets). |
| R46 | Security and lifecycle hardening across SWF1–43: sandbox, verifier, bounded decoding, native callbacks, GC/worker/atomic/queue shutdown, GPU handles and budgets. | Negative/fuzz and sanitizer results, no new leaks/deadlocks, isolated host capabilities, reproducible independent tests.  [0.2853](SWF43_SUBSET.md#targets). |
| R47 | Full multi-backend and platform validation, compatibility/performance matrix: CPU reference, OpenGL, GLES/EGL, optional bgfx/ANGLE, SDL3 GPU and Clutter/Cogl, SDL/fbdev and media hosts; six CPU ABIs. | Linux/Windows x64, Android arm64 physical checks separated from native/QEMU results, pixel/event/timing tolerances, device/driver records and bounded workloads.  [0.2853](SWF43_SUBSET.md#targets). |
| R48 | Final Flash Player 32 / SWF43 cumulative release: archive reproducible builds and original examples/tutorials, RU/EN API docs, unresolved gaps and provenance; keep R25 release intact. | SWF1–43 and both VMs/modes; exact catalogue, independent corpus, platform/backend results and explicit exclusions. G7 only when all scoped work passes or is explicitly accepted as limited.  [0.2853](SWF43_SUBSET.md#targets). |

### Model exchange and viewer (independent extension)

In parallel with R12–R18, use [ModelIO](../../common/modelio/README.md) for graphics-independent model exchange and the [scene/CAD/viewer plan](../../common/modelio/doc/ARCHITECTURE.md). Native STL ASCII/binary and trusted-memory STEP exchange with C ABI are implemented; STEPcode defaults on, supports AP203/AP203e2/AP214/AP242 and generates C99 descriptor tables. OCCT is deferred. OBJ implemented ([API](../../common/modelio/doc/OBJ.md)); [bounded planar triangulation](../../common/modelio/doc/modelio_obj_triangulate.md) implemented; [Bounded MTL read/write, typed map options and exact lookup](../../common/modelio/doc/MTL.md) implemented; [bounded ASCII/binary LE/BE PLY exchange, vertex/corner UV](../../common/modelio/doc/PLY.md) implemented; remaining MTL extensions/resource resolution, glTF scene semantics ([GLB container](../../common/modelio/doc/GLB.md) and [embedded triangle extraction](../../common/modelio/doc/GLTF.md) and [single mesh export](../../common/modelio/doc/modelio_gltf_encode_mesh.md) exist), wider PLY attributes and conversion, secure guest admission, precise scene conversion, AS bindings and a viewer remain open. R45/R47 should test interpreter/JIT and available renderers. This extension does not close R17 or R18.

G1 follows R01 and correction of blocking legacy regressions; G2 follows R10,
G3 follows R21 (SWF 13 / Player 11), G4 follows R25 (Player 13),
G5 follows R32 (FP20), G6 follows R39 (FP27), G7 follows R48 (FP32).
Do not claim parity from API existence, accepted tags or skipped tests.
AIR-only, closed DRM and unavailable browser or host functions are not implicit
targets; document their unsupported requirements.

## FP14–32 extension acceptance

For each SWF25–43 / FP14–32 pair, record historical playerglobal traits, observed build behavior, error semantics and host capabilities separately. No proven change means no invented tag, opcode or class. SWF44 (AIR 33.1) and later AIR-only/modern HARMAN AIR, closed DRM, proprietary browser plugins and regional/private builds are not automatic targets of R01–R48. R49–R55 below define the separate AIR scope. Use original portable fixtures and only lawfully obtained reference materials.

Every complex operation uses one C ABI shared by interpreter and JIT; verify native entry counts, not merely identical traces. Update version matrices, examples, tutorials, global help and IDE references in both languages. R25 remains a distinct FP13 gate; R48 is final FP32 acceptance. Adobe ended support 2020-12-31; its playback block from 2021-01-12 is not required for an independent player.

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
  desktop OpenGL and Android GLES/EGL follow. SDL3 GPU and Clutter/Cogl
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
AIR APIs were in historical Player 9–32 profiles. Extend real ABC lowering and the linker, preserving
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

## Cross-stage deferred and follow-up work

This register supplements the numbered series rather than closing them. Keep
the current [progress](SWF13_3D_PROGRESS.md) and [limitations ledger](SWF_HOST_LIMITS.md)
as the evidence of completed substeps and unavailable tests.

| Area | State and next evidence |
| --- | --- |
| R14–R17 graphics | Bound AGAL1/CPU color, D24S8, RTT, readback and implicit mip LOD exist. [2x/4x/8x native sample-rate backbuffer and RTT resolve](GRAPHICS_MULTISAMPLE.md) exist. [AS3 0/2/4/8 backbuffer](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) and [RTT admission](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) are wired; [Native legacy/v2/v3 2D raw ATF DXT1/DXT5, ETC1 RGB/dual ETC1 alpha PVRTC1 RGB/RGBA and v3 ETC2/EAC import](GRAPHICS_ATF.md) exists; [independent ATF decode and owner publication](FVM_GRAPHICS_ATF_IMAGE_DECODE.md) exists; [bounded native background queue](FVM_GRAPHICS_ATF_QUEUE_CREATE.md) exists; [synchronous and bounded asynchronous AS3 ATF tag 3 DXT1/ETC1/PVRTC1](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md) and logical AGAL formats are wired; [guest COMPRESSED_ALPHA (FP11.4/R23)](AVM2_CONTEXT3D_TEXTURE_FORMAT.md) is wired for legacy raw ATF tag 5 in both upload modes; [Progressive mip residency](AVM2_STAGE3D_STREAMING.md) implemented on CPU; async GPU transfer/streaming, extended cubes/JPEG XR/LZMA, ASC acceptance, hardware and historical equivalence remain; [graphics backend choices](GRAPHICS_BACKEND_CHOICES.md) keeps Cogl native first, Vulkan research, optional bgfx/ANGLE, Zink, Diligent Engine and SDL GPU. Import required source closure and licenses only; do not confuse Noop with a renderer.  [Native mip ranges](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE_AT.md); [ATF v2 for SWF21+](AVM2_STAGE3D_ATF_V2.md) wired; guest sparse ATF and v3 remain open. |
| Compute | [Scalar/SIMD FFT](COMPUTE_ACCELERATION.md) and [optional GPU/DMA admission](COMPUTE_PROVIDER.md) exist. Real accelerator, DSP, codecs, crypto/compression, SVE/RVV and throughput/latency tests remain; loader presence is not hardware evidence. |
| Multimedia and AEC | [Enhanced capture](AVM2_MICROPHONE_ENHANCED.md) and optional [five-to-three FFT experiment](MICROPHONE_SPECTRAL.md) exist; test actual conversation, intelligibility, latency and acoustic feedback. Adaptive AEC with playback reference, delay estimation and residual echo suppression remains separate; validate media/camera/TTS/STT platform adapters. |
| ModelIO / CAD | [Format and viewer plan](../../common/modelio/doc/ARCHITECTURE.md): STL, indexed OBJ, bounded planar concave triangulation and trusted STEP exchange exist. [MTL read/write, typed map options and exact lookup](../../common/modelio/doc/MTL.md) exist. [Bounded PLY read/write with vertex/corner UV, face normals/RGBA and explicit colored edges](../../common/modelio/doc/PLY.md) exists. remaining MTL extensions/resource resolution, wider PLY coverage, glTF scene semantics ([GLB container](../../common/modelio/doc/GLB.md) and [embedded triangle extraction](../../common/modelio/doc/GLTF.md) and [single mesh export](../../common/modelio/doc/modelio_gltf_encode_mesh.md) exist), guest scene API and 3D editing remain. The [AS3 viewer in the IDE](../../ide/tutorials/viewer-3d.md) supports separate OBJ and SMD models, camera and IK/FK poses with native GLES3/CPU preview and Graphics fallback. The [Stage3D check](../../ide/tutorials/flash-3d-api-host.md) renders fixture meshes on CPU or verified GLES. A direct ModelIO bridge and wider GPU execution of AGAL remain open. Preserve STEPcode full-build default and four optional schemas; C99 schema descriptors are not a full C runtime. Research exp2c versus exp2cxx; keep OCCT optional/deferred for exact B-rep, Boolean, NURBS and tessellation, not wholesale import. [Static GLB hierarchy](../../common/modelio/doc/modelio_gltf_decode_scene.md) implemented; full scene remains open.  0.2860 · [Portable STEPcode complex names](../../external/stepcode/README.md#portable-names). 0.2875: [GLB cameras and projection matrices](../../common/modelio/doc/modelio_gltf_decode_camera.md). 0.2878: [Core GLB PBR material metadata](../../common/modelio/doc/modelio_gltf_decode_material.md).  0.2884: [GLB texture and sampler metadata](../../common/modelio/doc/modelio_gltf_decode_texture.md). 0.2892: [Borrowed embedded GLB image bytes](../../common/modelio/doc/modelio_gltf_view_image.md). |
| Toolchain / platforms | R20 and R45: complete versioned traits/members, native Coco/R and FIR, all linker formats, IDE target and source maps. Preserve DisVM interoperability, channels, threads, mutex and debugger/JIT. Validate Linux/Windows x64, Android ARM64, ARM/RISC-V and headless plus SDL, Clutter3D, framebuffer/input with explicit physical-device limits (R47). |
| R49–R55 | [AIR plan](AIR_COMPATIBILITY_ROADMAP.md): confirmed SWF44–51/ABC gates, Float/Vector.float, network/files/compression/crypto, local/remote contexts, shared C ABI and optional ANE/FRE. The multirealization cellular format is waiting for the author's specification, not a substitute design. |

0.2918: [Separate OBJ/SMD viewer and FK skeleton](../../ide/tutorials/viewer-3d.md), [EGL/GLES auto selection and live Stage3D switch](STAGE3D_RUNTIME_RENDERERS.md) implemented. ModelIO → SWF/Stage3D, full animated model import and anatomical IK constraints, additional GPU providers and physical acceptance remain open.

0.2919: [Two-link hand/foot IK](../../ide/tutorials/viewer-3d.md) with preserved bone lengths, bounded reach and reset.

**0.2926 · ModelIO / SMD.** [Sparse pose keys](../../ide/tutorials/viewer-3d-time.md#sparse-keys) inherit missing local transforms, accept unordered unique bone rows, and require a complete reference at time 0. Full and sparse clips agree at exact and half-frame times. The independent woman.smd now stores changed rows only.

**0.2922 · ModelIO / SMD.** [Fractional pose time](../../ide/tutorials/viewer-3d-time.md) with shortest-arc quaternion rotation and linear translation. Actual Ctrl+Shift wheel, unequal intervals, exact keys and constant bone length checked.

**0.2921 · R17 / ModelIO.** [Solid viewport with D24 on CPU or GLES3](AVM2_BITMAPDATA_DRAW_MESH_3D.md). [Concave OBJ and ASCII STL](../../ide/tutorials/viewer-3d.md), [complete SMD poses and weighted bind transforms](../../ide/tutorials/viewer-3d-rig.md). CPU and software Mesa verified. Physical adapters, native ModelIO/GLB/STEP integration, arbitrary materials, automatic interpolated playback remain open.

**0.2925 · R55.** [FRE collections](FRE_ADAPTER.md#collections): Array/Vector length and indexed access, distinct roots for extracted objects; tests for sparse indices, typing, fixed size, GC and budgets.

**0.2921 · R55.** [Edit an AVM2 ByteArray in a local FRE callback](FRE_ADAPTER.md#byte-array). Fixed-size copy and explicit release. Shared Worker storage, arbitrary objects and foreign SDK binaries remain outside this adapter.

## AIR continuation: R49–R55 (G8)

R48 remains the independent final international Flash Player 32 acceptance gate. The new stages extend the scope with a separate AIR profile; SWF45–49 are not inferred to be mainstream AIR releases. Details, sources and acceptance: [AIR and SWF 44–51](AIR_COMPATIBILITY_ROADMAP.md).

| Stage | Work and acceptance |
| --- | --- |
| R49 | Baseline SWF44/AIR 33.1: version gates, catalog by SDK build (e.g. permissions, streams, File working directory, StageWebView), bounded header/decompression, descriptor separation and audit 45–49. Verify legacy SWF43 vs 44 admission and unknown-header policy; no fabricated tag or class.  0.2854: [Explicit AIR roots for SWF44, SWF50 and SWF51](AIR_RUNTIME.md#roots). |
| R50 | SWF50/AIR 50.x: descriptor and API deltas, AS nullish coalescing and optional chaining inventory, TimeZone, Screen.safeArea, BitmapData.decode, extension-loading and encryption capabilities by source. Gate each separately; original positive/negative fixtures and unsupported wrapper tests. Syntax lowering in R52, service implementations in R53–R55.  [0.2854](AIR_RUNTIME.md#roots). |
| R51 | SWF51/AIR 51.x: fixture-backed ABC version admission, constant pools, verifier and traits inventory; plan float and `Vector.<float>`, candidate Stage3D float APIs. Keep header/ABC/API gates independent; reject malformed and unsupported instructions safely.  [0.2854](AIR_RUNTIME.md#roots). |
| R52 | AS3/Coco/R, FIR, linker, AVM2 interpreter and native JIT: implement evidenced float instructions and coercions, arithmetic, vector storage, nullish/optional chain short circuit and source mapping. One semantic service per operation, exact IEEE binary32 edge cases, no implicit change to Number; independent SDK fixtures, differential traces and real native entries. No inferred float4 support.  0.2859: [AS3 nullish coalescing and conditional member reads](AIR_RUNTIME.md#nullish). |
| R53 | AIR library inventory and shared runtime services: ByteArray Base64/hex, ZipArchive/ZipEntry, WebSocket, encryption/digest, socket flags and other documented members; verify exact qualified names, version, defaults, errors, events, resource limits and unavailable capabilities. Reuse existing buffers, codecs and network services.  0.2855: [AIR 51 ByteArray Base64 and hex](AIR_RUNTIME.md#binary-text). |
| R54 | AIR-compatible system and multimedia adapters, per-platform availability and user/host permissions; see the detailed AIR plan. Original applications and independent API/host tests, not duplicated OS functions.  0.2857: [AIR capture permissions](AIR_RUNTIME.md#capture-access).  0.2865: [AIR permission constants and trait visibility](AIR_RUNTIME.md#permission-traits).  0.2868: [AIR PermissionEvent](AIR_RUNTIME.md#permission-event). |
| R55 | Extend existing C ABI/context and Dis calls where gaps are demonstrated; optional ANE/FRE adapter. G8 validation of local, threaded, process and remote scenarios, lifetime/failures and both VM modes. Cellular format remains open pending author specification.  0.2856: [Revoking a native callback](AIR_RUNTIME.md#native-leases).  0.2858: [Revoking a group before module unload](AIR_RUNTIME.md#native-group).  0.2862: [Module lifetime across worker contexts](AIR_RUNTIME.md#native-workers).  [0.2866: Negotiated local native table v3](AIR_RUNTIME.md#native-table-v3). 0.2872: [Local native C module loader](AIR_RUNTIME.md#native-module-loader). 0.2874: [Native module owner teardown](AIR_RUNTIME.md#native-module-owner-teardown). 0.2877: [Calling explicitly passed native module functions from AVM2](AIR_RUNTIME.md#native-module-avm2). 0.2880: [Native lease callbacks for Array and Vector](AIR_RUNTIME.md#native-module-collections).  0.2882: [AVM2 event delivery to native lease Functions](AIR_RUNTIME.md#native-module-events).  0.2883: [AS3 timers with native lease Functions](AIR_RUNTIME.md#native-module-timers).  0.2885: [Native lease callbacks for String.replace](AIR_RUNTIME.md#native-module-replace).  0.2889 — [Private Functions from local and DisVM modules](AIR_RUNTIME.md#native-private). |

G8 follows R55: cumulative acceptance of the separately scoped AIR profile, with explicit open limitations and the author-defined cellular format.

## Late Player sources / Источники поздних версий

Release-specific sources and uncertainty: [SWF and Flash Player history](SWF_HISTORY.md#10-sources).

- [Adobe Flash Player EOL](https://www.adobe.com/products/flashplayer/end-of-life.html)
- [FP15 release](https://community.adobe.com/questions-638/9-9-2014-release-flash-player-15-701922)
- [FP19 release](https://community.adobe.com/questions-638/9-21-2015-release-flash-player-19-708651)
- [FP21 release](https://community.adobe.com/questions-638/5-12-2016-release-flash-player-21-711211)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
<!-- source-links:end -->
