# Global project help

**0.3189 · R55.** [Native FRE wake](../flashVM/doc/FVM_FRE_EXTENSION_STATUS_NOTIFY.md) and [queue count](../flashVM/doc/FVM_FRE_EXTENSION_STATUS_PENDING.md) for event-driven hosts.

**0.3188 · GC.** [Snapshot disposal on native lanes](../flashVM/doc/GC_BACKGROUND.md#automatic-snapshot-disposal-03188): discard and all-live metadata no longer released on the VM owner.

**0.3187 · GC.** [Manual callback remarks](../flashVM/doc/GC_BACKGROUND.md#manual-callback-remarks-03187): initial and post-callback marking on native worker.

**0.3186 · GC.** [Complete explicit snapshot trace](../flashVM/doc/GC_BACKGROUND.md#manual-snapshot-trace-03186): worker marking with a condition receipt.

**0.3184 · 3D samples.** [Emperor penguin](../ide/as3/models/README.md#penguin-03184): original upright rig, waddle/dive clips, grouped mesh and all matched motion formats; repeated native GLB/glTF/GC regression.

**0.3183 · GC.** [Explicit retirement receipt](../flashVM/doc/GC_BACKGROUND.md#manual-retirement-03183): full GC waits for native physical release; automatic collection stays nonblocking.

**0.3181 · R55.** [Width along straight rails](../flashVM/doc/CAD_CADSWEEPSECTIONS.md#straight-guide-as-a-width-boundary-03181): exact ruled geometry, expanding and shrinking sections, open shells.

**0.3180 · DisVM debugger.** [Frame readiness and event notifications](../disVM/runtime/debugger/debug-events.md): one deadline per active frame, interruptible by shutdown, no idle polling.

**0.3179 · GC.** [Native registrations and lease retirement](../flashVM/doc/GC_BACKGROUND.md) and [timer root loss](../flashVM/doc/TIMERS.md) wake background work on actual removal, not continuing interval delivery.

**0.3178 · R55.** [Guided and support-surface sweeps](../flashVM/doc/CAD_CADSWEEPSECTIONS.md): second guide wire with two correspondence modes, contact and existing surface-edge orientation. [CAD.edgePath](../flashVM/doc/CAD_CADEDGEPATH.md) keeps the edge geometry and its surface representation.

**0.3148 · Event-driven exchange and GC.** [Adaptive lane deadlines](../lib/styxrpc/MESSAGE_LANES.md), [object-reference loss scheduling](../flashVM/doc/GC_BACKGROUND.md), and [DisVM debugger notifications](../disVM/runtime/debugger/debug-events.md).

**0.3147 · x64 register JIT.** [Nested loops](../flashVM/doc/REGISTER_JIT_ROADMAP.md) use bounded machine passages inside ordinary AVM2 methods. The leaf contract and allocator are shared porting components.

**0.3145 · IDE.** [Directory patterns](../ide/as3/FILE_DIALOG.md) compile once for each snapshot. Admitted entries enter a native AVL tree directly from the open DisVM VFS cursor.

**0.3144 · R55.** [Extension objects and independent contexts](../flashVM/doc/NATIVE_EXTENSION_OBJECTS.md). Common Object/lease layer for V1/V2, linked handlers and proxies. Import `flashvm.Extensions`; 30 CAD object operations.

**0.3143 · IDE.** The [file dialog](../ide/as3/FILE_DIALOG.md) receives a complete directory snapshot and subscribes to DisVM changes over StyxRPC.

**0.3142 · IDE.** [CAD flange](../ide/as3/models/README.md). Original exact CAD model, generated through the native extension and saved as text OBJ.

**0.3141 · R55.** [Exact profiles and placement](../flashVM/doc/CAD_MODULE.md). Circles, ellipses, circular arcs, polynomial Bezier curves, joined wires, planar holes and independent placement transforms.

**0.3140 · R55.** [Exact CAD native module](../flashVM/doc/CAD_MODULE.md). Optional vendored OCCT; exact BRep modeling, sweeps, loft, surface offsets, Boolean, fillets, chamfers, smoothed display mesh.

**0.3139 · R55.** [Stateful stack modules](../flashVM/doc/NATIVE_MODULE_STACK.md). Trusted local V2 stack exports with per-open state and revocation; V1 compatibility.

**v0.3138 · Window input, GC, and x64.** The worker builds heap identity tables from published pages. Native input defers automatic capture and acceptance. The register JIT can publish the entry scope directly. [GC](../flashVM/doc/GC_BACKGROUND.md) · [Roadmap](../flashVM/doc/REGISTER_JIT_ROADMAP.md) · [Measurements](../ide/as3/MEASURE.md).

**0.3137 · IDE.** [Full collections during Clip+](../ide/as3/FILE_DIALOG.md). The paired viewer test can now check both full collection passes and report retained objects and string bytes.

**0.3136 · R55.** [Constructing an AS3 class](../flashVM/doc/FRENEWOBJECT.md). Create an instance of a public initialized class in the calling movie and capture constructor exceptions.

**0.3135 · R55.** [Public ABC members](../flashVM/doc/FRECALLOBJECTMETHOD.md). Call a public method, read a typed field or use a getter and setter on the same AS3 instance inside an AIR callback.

**v0.3134 · x64 call returns and display order.** A property result can return directly from a register call. A child-index lookup can reuse the order already built for pointer input. [Roadmap](../flashVM/doc/REGISTER_JIT_ROADMAP.md) · [Tab replay](../ide/as3/MEASURE.md).

**0.3133 · 3D.** [Skinned GLB without image codecs](../flashVM/doc/STYX_TERMINAL_PREVIEW_MODEL_GLB.md). Keep geometry and motion when the optional image decoder is absent.

**0.3132 · IDE.** [Shore crab and jumping spider](../ide/as3/models/README.md). Two eight-legged rigs add walking and defence clips. The viewer now collects temporary data before and after decoding a cached animation.

**0.3131 · IDE.** [DirectX X motion files](../ide/tutorials/viewer-motion.md). Play rigid matrix keys from text AnimationSets on an existing rig. Select another clip from the same file with Clip+.

**0.3130 · R55.** [Structured AVM2 exceptions](../flashVM/doc/FREGETOBJECTPROPERTY.md). Inspect a thrown Error inside an extension. Construct built-in error objects with a counted UTF-8 message and a signed 32-bit code.

**0.3129 · R55.** [Calling ActionScript from an extension](../flashVM/doc/FRECALLOBJECTMETHOD.md). A synchronous AIR call can invoke an explicit ABC closure on its Object argument. The callback shares the script instruction limit.

**0.3128 · R55.** [Vector operations for native extensions](../flashVM/doc/FRECALLOBJECTMETHOD.md). Copy and concatenate typed vectors. Grow and reorder numeric batches with validation before the first write.

**0.3127 · R55.** [Typed vectors in native extensions](../flashVM/doc/FRENEWOBJECT.md). Allocate vertex buffers in a callback, fill them by index and pass them to Matrix3D.

**0.3126 · R55.** [Matrix3D for native extensions](../flashVM/doc/FRECALLOBJECTMETHOD.md). Transform points and vertex batches, exchange typed components and update the pose of a bound MovieClip.

**v0.3125 · Computed x64 receivers.** Property operations share a computed receiver, and ordinary calls can include their local argument staging. [Roadmap](../flashVM/doc/REGISTER_JIT_ROADMAP.md) · [Tab replay](../ide/as3/MEASURE.md).

**0.3124 · IDE.** [Stag beetle and scorpion](../ide/as3/models/README.md). Test a six-legged and an eight-legged walk. Switch to a defensive display with Clip+.

**0.3123 · IDE.** [Inter-Quake Export animation](../ide/tutorials/viewer-motion.md). Play standalone IQE motions and switch between clips of the same snapshot with Clip+.

**0.3122 · R55.** [Spatial vectors in native extensions](../flashVM/doc/FRECALLOBJECTMETHOD.md). FRE and AVM2 now evaluate the same 13 numeric Vector3D methods.

**0.3121 · R55.** [Date in native extensions](../flashVM/doc/FRENEWOBJECT.md). Construct a Date, read and change local or UTC fields and exchange timestamps through AMF0 and AMF3.

**0.3120 · IDE.** [Manta ray and hawksbill](../ide/as3/models/README.md). Open self-contained glTF models, play embedded motion or attach both clips to a matching SMD rig.

**0.3119 · R55.** [AMF0 for native extensions](../flashVM/doc/FRECALLOBJECTMETHOD.md). Use ByteArray.objectEncoding 0 to exchange one data record at a time with cursor rollback and bounded decoding.

**v0.3118 · Tab and shelf target lookup.** The layout records the document slot by control identity. [Tab replay](../ide/as3/MEASURE.md).

**0.3117 · IDE.** [Open and animate successive meshes](../ide/tutorials/viewer-3d.md). Drain cancelled directory replies, release the native preview, collect old poses and reuse large DisVM snapshot buffers.

**0.3116 · Numeric Array keys and MouseDown.** AVM2 reads a plain numeric index directly. x64 combines the read with comparison, and a closed tab menu skips focus lookup. [Register JIT](../flashVM/doc/REGISTER_JIT_ROADMAP.md) · [Tab replay](../ide/as3/MEASURE.md).

**0.3115 · R55.** [Build result objects from FRE](../flashVM/doc/FRESETOBJECTPROPERTY.md). Add own fields during the creating callback, retain aliases through GC and round-trip data with AMF3.

**0.3114 · R55.** [Read and write AMF3 records from FRE](../flashVM/doc/FRECALLOBJECTMETHOD.md). Local ByteArray methods use the existing data codec with one transaction per record and no guest callbacks.

**0.3113 · R55.** [Inspect and activate an AIR extension by ID](../flashVM/doc/AIR_EXTENSION_INFO.md). Read eight sealed fields from ExtensionInfo and call load() without aliasing a new registration after close.

**0.3112 · R55.** [Report ExtensionContext.call errors to AS3](../flashVM/doc/FVM_FRE_EXTENSION_PUBLISH.md). Direct and saved calls raise ArgumentError for missing exports and Error for disposed instances and invalid return tokens. C callers keep their original result codes.

**0.3111 · R55.** [Load registered ANE on demand](../flashVM/doc/FVM_FRE_EXTENSION_DEFER_ANE.md). In AIR 50 and 51, loadExtension(id, null) starts a trusted registration at most once.

**0.3110 · Long x64 call graphs.** Live numbers and the ABC position survive native checkpoints. Loop re-entry uses the same graph. [Register JIT](../flashVM/doc/REGISTER_JIT_ROADMAP.md) · [Tab replay](../ide/as3/MEASURE.md).

**0.3109 · IDE.** [Acclaim AMC motion for SMD and GLB](../ide/tutorials/viewer-motion.md). Load full XYZ tracks from the shared file picker. Generate two independent AMC clips per rig.

**0.3108 · IDE.** [Snowy owl and flying fox](../ide/as3/models/README.md). Use two original wing rigs to compare delayed wingtip motion in steady flight and a banked turn.

**0.3107 · R55.** [Dispatch AIR status events during playback](../flashVM/doc/FVM_FRE_EXTENSION_PUBLISH.md). A successful fvm_advance delivers up to one notification, rotating among guest instances and extensions.

**0.3106 · R55.** [Create and dispose AIR ExtensionContext instances](../flashVM/doc/FVM_FRE_EXTENSION_PUBLISH.md). Publish an explicit owner-local ID for AS3, with a host-selected limit on simultaneous guests.

**0.3105 · R55.** [FlashVM and DisVM in two processes](../flashVM/doc/G8_LOCAL_BRIDGE.md). Select 90 local CTest cases covering both call directions, channels, VFS, launch and native module lifetime with the flashvm-g8-local label.

**0.3104 · R55.** [Share actionScriptData with FRE](../flashVM/doc/FVM_FRE_CONTEXT_OBJECT.md). Fixed and computed names access the same per-context value as the native getter and setter. Failed writes preserve it.

**0.3103 · x64 calls across branches.** Numeric calls on both sides of a branch join run in one register region. [Register JIT](../flashVM/doc/REGISTER_JIT_ROADMAP.md) · [Tab replay](../ide/as3/MEASURE.md).

**0.3102 · IDE.** [One GLB with multiple clips for an SMD](../ide/tutorials/viewer-motion.md). Open Motion once and use Clip+ to cycle the attached file without another VFS transfer.

**0.3101 · R55.** [Native and DisVM exports follow the lease](../flashVM/doc/NATIVE_API.md). One batch removes dead broker targets, including private DisVM methods. Failed batches keep their entries. A saved revoked Function cannot be republished.

**0.3100 · R55.** [Retire exported FRE functions with their context](../flashVM/doc/FVM_FRE_CONTEXT_DISPOSE.md). After broker handoff ends, disposal removes the dispatcher and named functions from the broker without interrupting other contexts.

**0.3099 · R55.** [AS3 calls and status events on one FRE object](../flashVM/doc/FVM_FRE_CONTEXT_OBJECT.md). A host can pass an EventDispatcher with call(name, ...) or a separate revocable Function to the guest.

**0.3098 · R55.** [Bind ANE metadata to a registered FRE extension](../flashVM/doc/FVM_FRE_EXTENSION_OPEN_ANE.md). Check the paired SWF and native image against the requested platform and host registration before entering the trusted initializer.

**0.3097 · R17.** [GLB cubic motion](../flashVM/doc/STYX_TERMINAL_PREVIEW_MOTION_GLB.md). ModelIO and the AS3 viewer preserve Hermite slopes at merged times. The dive clips use cubic position and rotation.

**0.3096 · IDE.** [Orca and hammerhead shark](../ide/as3/models/README.md). Open either rig and compare vertical and lateral tail beats with swim and dive.

**0.3095 · R55.** [Draw BitmapData from a local extension](../flashVM/doc/FRECALLOBJECTMETHOD.md). Draw a live bitmap with an affine transform, color, blend, clip and smoothing through the AVM2 sampler.

**0.3094 · IDE.** [Play clips from the open GLB](../ide/tutorials/viewer-motion.md). Use Play and Clip+ on a rigged GLB without sending the file again. Motion still reads a fresh copy.

**0.3093 · x64 and MouseDown.** Dependent calls across local assignments and comparisons. Allocation-free service identity checks. [Register JIT](../flashVM/doc/REGISTER_JIT_ROADMAP.md) · [Tab replay](../ide/as3/MEASURE.md).

**0.3092 · IDE.** [Playback timeout diagnostics](../ide/tutorials/viewer-motion.md). The paired viewer test records its last phase and clip number. An optional full window capture shows a slow chooser or playback state.

**0.3091 · R55.** [Typed Matrix in the FRE adapter](../flashVM/doc/FRECALLOBJECTMETHOD.md). Create, inspect and update six affine coefficients. Eleven local methods share AVM2 composition and box calculations and the native affine projection.

**0.3090 · R17.** [Independent GLB animation clocks](../flashVM/doc/STYX_TERMINAL_PREVIEW_MOTION_GLB.md). Merge up to 256 distinct times, keep initial holds and mix STEP with LINEAR per joint and path.

**0.3089 · R55.** [Geometry properties in FRE](../flashVM/doc/FREGETOBJECTPROPERTY.md). Read Point.length and BitmapData.rect. Read or set rectangle edges, corners and size with atomic coordinate updates.

**0.3088 · R17.** [Embedded GLB animation](../flashVM/doc/STYX_TERMINAL_PREVIEW_MOTION_GLB.md). Choose the same GLB again in Motion to advance to the next clip. Seven rigged examples each include two clips.

**0.3087 · R55.** [Point and Rectangle methods in FRE](../flashVM/doc/FRECALLOBJECTMETHOD.md). Six Point and fourteen Rectangle calls share typed bounds and normalization with AVM2.

**0.3086 · x64 and input.** Numeric call chains and fewer allocations during input delivery. [Register JIT](../flashVM/doc/REGISTER_JIT_ROADMAP.md) · [Tab replay](../ide/as3/MEASURE.md).

**0.3085 · IDE.** [Red fox and jumping hare](../ide/as3/models/README.md). Generate five quadrupeds as SMD or rigged GLB, each with two independent motions in BVH, SMD and MD5Anim.

**0.3084 · R17.** [CPU preview drawing](../flashVM/doc/AVM2_BITMAPDATA_DRAW_MODEL_3D.md). Packed triangles now use the same clipping, pixel and work rules as indexed drawing.

**0.3083 · R17.** [Pose a GLB skin in the IDE](../flashVM/doc/STYX_TERMINAL_PREVIEW_MODEL_GLB.md). Load an indexed skeleton and embedded colors through the common dialog. Attach separate BVH, SMD or MD5Anim motion and use the same FK and IK tools.

**0.3082 · R17.** [GLB skeletons in ModelIO](../common/modelio/doc/modelio_gltf_decode_skin.md). Decode a rigid bind hierarchy, weighted triangles and a borrowed base color map in one call. The original static importer stays strict.

**0.3081 · R55.** [Native ColorTransform properties](../flashVM/doc/FREGETOBJECTPROPERTY.md). Read or set eight RGBA fields and packed color from a local extension, then compose with concat and apply the result to BitmapData.

**0.3080 · IDE.** [MD5Anim clips for SMD rigs](../ide/tutorials/viewer-motion.md). Load sparse version 10 tracks with the shared Motion dialog. The offline generator adds a basset hound and two MD5Anim clips for each of six skeletons.

**0.3079 · R55.** [BitmapData.colorTransform from FRE](../flashVM/doc/FRECALLOBJECTMETHOD.md). Construct a local ColorTransform and apply it through the shared AVM2 pixel operation.

**0.3078 · x64.** Inline numeric methods with loops and early returns into their caller. [Roadmap](../flashVM/doc/REGISTER_JIT_ROADMAP.md) · [Tab timings](../ide/as3/MEASURE.md).

**0.3077 · 3D.** [Reuse SMD points across triangles](../flashVM/doc/AVM2_BITMAPDATA_SET_SMD_SKIN_3D.md). Coincident bind points with identical influences share pose and software projection work. Colors and face normals remain independent.

**0.3076 · IDE.** [Rank directory results in one native call](../ide/as3/FILE_DIALOG.md). The shared file dialog sorts small result sets by any column and keeps its selection heap for larger scans.

**0.3075 · IDE.** [Validated UTF-8 model records](../ide/as3/FILE_DIALOG.md). Large text models travel from the VFS byte snapshot to ordinary named text records without a complete Limbo string round trip.

**0.3074 · R55.** [AVM2 indexed text and large meshes](../flashVM/doc/STRING_ENCODING_STORAGE.md). Search and slice encoded receivers directly. The shared IDE dialog now loads the 109,728-triangle SMD and plays independent BVH and SMD clips.

**0.3073 · IDE.** [Stream file replies to the common viewer](../ide/as3/FILE_DIALOG.md). One snapshot assembly, real record progress and counted ASCII indexing; high-polygon acceptance and automatic bulk routing remain open.

**0.3072 · x64.** [Inlining numeric methods and passing results to Graphics](../flashVM/doc/REGISTER_JIT_ROADMAP.md). [Three-mode tab replay](../ide/as3/MEASURE.md).

**0.3071 · IDE.** [Faster shared file dialog and model loading](../ide/as3/FILE_DIALOG.md). Native wildcard matching, bounded UTC conversion, retained rows, 120 ms mask coalescing and observed transfer progress.

**0.3070 · x64.** [Scalar assignments and branches after property reads](../flashVM/doc/REGISTER_JIT_ROADMAP.md). [Updating changed bounds, clip depths and tab timing](../ide/as3/MEASURE.md).

**0.3069 · R17/ModelIO.** [Native SMD geometry](../flashVM/doc/AVM2_BITMAPDATA_SET_SMD_SKIN_3D.md). Decode directly into retained weighted geometry before animation; avoid per-vertex AS allocations.

**0.3068 · R54.** [Byte-triggered additional UniBus lanes](../lib/styxrpc/MESSAGE_LANES.md). Encoded bytes, backlog, age and RTT select adaptive lanes. The existing [64-bit byte stream](../lib/styxrpc/BULK_CONTROL.md) remains the data plane for logical payloads with 64-bit lengths; the ordinary IDE model and named Channel path must automatically select it. No fixed 16 MiB logical transfer ceiling; session memory, in-flight buffering, address space and destination resources are separate admission concerns.

**0.3067 · IDE.** [SMD sequence clips](../ide/tutorials/viewer-motion.md). Attach a separate skeleton-only Valve SMD version 1 sequence with the target model’s original units and bind transforms, nominal 30Hz; the example generator emits SMD in addition to BVH.

**0.3066 · x64.** [Register comparisons and direct property reads](../flashVM/doc/REGISTER_JIT_ROADMAP.md). [Pointer bounds tree, editor switching and mouse latency](../ide/as3/MEASURE.md).

**0.3065 · IDE.** [Bulk VFS model replies](../ide/as3/FILE_DIALOG.md). Larger bounded reads and counted local handoff for model files; ordinary source editor records are unchanged.

**0.3064 · IDE.** [Source-generated continuous quadrupeds and detailed human](../ide/as3/models/README.md). Two independent BVH clips per rig; 109728-triangle stress variant and separate textured/rigged GLB exports.

**0.3063 · IDE.** [Apply independent BVH motions](../ide/tutorials/viewer-motion.md). Validated matching rig, timing, seek and looping playback; BIP conversion remains open.

**0.3062 · x64.** [Comparisons and branches without the AVM2 stack](../flashVM/doc/REGISTER_JIT_ROADMAP.md) and [time from click to frame capture](../ide/as3/MEASURE.md).

**0.3061 · IDE.** [Large source and model snapshots](../ide/as3/FILE_DIALOG.md). The common file service checks UTF-8 round trips and encodes binary models in native DisVM blocks when available.

**0.3060 · R27/R30.** [Context3D back buffer limits](../flashVM/doc/AVM2_CONTEXT3D_BUFFER_LIMITS.md). SWF26 and newer callers can bound each axis independently during configuration and display scaling.

**0.3059 · IDE.** [Saving frame scripts after Debug](../ide/as3/MEASURE.md). The SDL replay now selects Save in the Files menu and verifies the AS1 or AS3 edit alongside the other two scripts.

**0.3058 · R17.** [Reuse direct presentation checks on repeated frames](../flashVM/doc/MODEL_TEXTURE.md). The AS3 viewer skips projection for an unchanged pose. Test automatic renderer selection and hardware-only acceptance separately.

**0.3057 · x64.** [Loop exits into Graphics](../flashVM/doc/REGISTER_JIT_ROADMAP.md) and [tab timings](../ide/as3/MEASURE.md). In [Steps.as3](../ide/DEBUGGER.md) a step at line 26 goes straight to 29 when total = 3.

**0.3056 · R04–R05.** [Projective raster tests from SWF 10 through 43](../flashVM/doc/AVM2_SPATIAL_RENDER.md). The native compiler builds three camera scenes for every Player version in the range. SWF 9 must reject GraphicsPathCommand before trace.

**0.3055 · R55.** [Generate Perlin textures in FRE](../flashVM/doc/FRECALLOBJECTMETHOD.md). AS3 and native callers share octave offsets and reuse the grayscale gradient for all three color channels.

**0.3054 · R55.** [Resume BitmapData.pixelDissolve from a native extension](../flashVM/doc/FRECALLOBJECTMETHOD.md). AS3 and FRE share the clipped pixel order. The extension can pass the returned seed to the next call.

**0.3053 · R55.** [Generate bitmap noise from FRE](../flashVM/doc/FRECALLOBJECTMETHOD.md). The native callback shares the script pixel generator and publishes only a complete image.

**0.3052 · IDE.** [Check both editor scrollbars and source marks](../ide/as3/MEASURE.md). The SDL replay follows the source area above Run and Debug and can continue after Copy without an idle repaint.

**0.3051 · R04–R05.** [Native compilation of bitmap and filter movies](../flashVM/doc/AVM2_BITMAP_TIMER.md). Implicit instance access, native package functions and scoped objects run through the source compiler and both VM modes.

**0.3050 · x64.** [Register JIT and Graphics](../flashVM/doc/REGISTER_JIT_ROADMAP.md). How calculated coordinates reach Graphics and when shape.graphics needs the ordinary handler.

**0.3049 · R17.** [One projection check per direct submission](../flashVM/doc/MODEL_TEXTURE.md). The AS3 viewer projects shared points once. A matching GLES texture draw reuses the result.

**0.3048 · R55.** [Map bitmap channels in native extensions](../flashVM/doc/FRECALLOBJECTMETHOD.md). Native Arrays and AS3 use the same clipped snapshot, color sums and Flash alpha rounding.

**0.3047 · R55.** [Pixel hit tests in FRE](../flashVM/doc/FRECALLOBJECTMETHOD.md). AS3 and native callbacks share the clipped alpha scan for points, rectangles and pairs of bitmaps.

**0.3046 · IDE.** [Test scrolling through Ctrl+O and Esc](../ide/DESKTOP-PAIRED.md). The AS3 replay checks the shared chooser and the visible top of the scene before checking the uncovered scene again.

**0.3045 · R17.** [Animated wireframes on GLES3](../flashVM/doc/MODEL_TEXTURE.md). Switching between filled and wireframe views reuses the mesh and the current joint matrices.

**0.3044 · IDE.** [Open project help from the tutorial index](../ide/GLOBAL-HELP-FORMATS.md). The AS3 reader looks up the installed contents by key. Title hits appear while the full-text search continues.

**0.3043 · R55.** [Compare bitmaps inside a native extension](../flashVM/doc/FRECALLOBJECTMETHOD.md). AS3 and FRE share the difference scan. Equal blocks skip pixel arithmetic and only changed images need an output raster.

**0.3042 · R23 / R47.** [Portable signed 32-bit bounds](../flashVM/doc/AVM2_BYTE_ARRAY_ATOMIC_LENGTH.md). ByteArray CAS, AMD64 immediate selection and the StyxRPC adapters use the shared integer bounds even when strict C++98 headers omit C99 limit macros.

**0.3041 · R04–R05.** [Build projected meshes from AS3](../flashVM/doc/AVM2_SPATIAL_RENDER.md). The native compiler resolves SWF 10 graphics classes and Vector conversions. CTest compares masked and near-clipped textured triangles before and after a detached replay.

**0.3040 · R17.** [Skip unchanged desktop uploads around the 3D viewport](../flashVM/doc/MODEL_TEXTURE.md). The SDL compositor redraws every staged mesh and uploads only the changed bands of the two surrounding desktop layers.

**0.3039.** [Skeleton, IK and GLES3 deformation](../ide/tutorials/viewer-3d-rig.md) and [Graphics coordinate expressions in XMM](../flashVM/doc/REGISTER_JIT_ROADMAP.md). Update FlashVM and desktop-view-as3.swf together.

**0.3038 · R49–R51.** [Build and run standalone AIR sources](../flashVM/doc/AIR_RUNTIME.md). The native AS3 compiler and timeline runner accept explicit AIR SWF 44, 50 and 51. The AIR 51 example edits a byte packet and checks its text representation.

**0.3037 · R49–R51.** [Explicit AIR output in SWL 0.3.57](../flashVM/doc/AIR_RUNTIME.md). Link ABC 46.16 with or without a timeline and SWC resources as AIR SWF 44, 50 or 51. Player encodings keep the 9–43 boundary.

**0.3036 · R45.** [Source-built SWF 9–43 coverage](../flashVM/doc/SWF43_SUBSET.md). The stage writer accepts all Player targets emitted by the native AS3 compiler. The runner checks the actual header and pixel trace in both optimization modes.

**0.3035 · R55.** [BitmapData.threshold from native extensions](../flashVM/doc/FRECALLOBJECTMETHOD.md). ActionScript and FRE share a masked comparison that handles overlapping regions without allocating a pixel copy. Cloning a skinned model charges the retained points and faces.

**0.3034 · R17.** [C++98 fence and cache limits](../flashVM/doc/MODEL_TEXTURE.md). Keep all bits set in GPU waits and saturated counters on targets with missing or incompatible SDK macros.

**0.3033 · R54.** [Live DisVM input filters](../flashVM/doc/STYX_RPC_PLAYER_INPUT.md). Switch the active keyboard, mouse and touch subset within the launch grant, including across pause and resume.

**0.3032 · R17.** [Direct SDL presentation in the AS3 viewer](../flashVM/doc/MODEL_TEXTURE.md). A shared EGL context can put the mesh between the desktop and overlapping controls.

**0.3031 · R17.** [Host-owned GLES3 render targets](../flashVM/doc/MODEL_TEXTURE.md). Draw into a bound texture without reading pixels or copying a second color image.

**0.3030.** [x64 JIT Graphics arguments](../flashVM/doc/REGISTER_JIT_ROADMAP.md), [SMD poses](../ide/tutorials/viewer-3d-rig.md) and [navigation during search](../ide/as3/FILE_DIALOG.md). Update FlashVM, desktop-ide.dis and desktop-view-as3.swf together.

**0.3029 · R55.** [Masked BitmapData bounds through FRE](../flashVM/doc/FRECALLOBJECTMETHOD.md#bitmapdata). The getColorBoundsRect method returns an independent Rectangle.

**0.3028 · R54.** [Filter keyboard, mouse and touch from DisVM](../flashVM/doc/STYX_RPC_PLAYER_INPUT.md#filter-disvm-input).

**0.3027 · R17.** [Text STL loading through ModelIO](../ide/tutorials/viewer-3d-stl.md). The CPU and GLES paths share retained geometry and the original source remains available to copy.

**0.3025 · R17.** [3D camera in the IDE](../ide/tutorials/viewer-3d.md). One draw per input turn during orbit, pan, zoom and pose changes. Physical GPU tests and direct SDL composition remain open.

**0.3024 · R55.** [BitmapData and ByteArray pixel exchange through FRE](../flashVM/doc/FRECALLOBJECTMETHOD.md#bitmapdata). The getPixels and setPixels methods share the AVM2 ARGB conversion.

**0.3023 · R55.** [BitmapData channels through FRE](../flashVM/doc/FRECALLOBJECTMETHOD.md#bitmapdata). The copyChannel and merge methods share allocation-free pixel traversal with ActionScript.

**0.3022 · R17.** [GLB and PLY vertex lighting on CPU and GLES](../flashVM/doc/STYX_TERMINAL_PREVIEW_GLB.md). GLB textures and animation remain open.

[Breakpoints and stepping through Steps.as3](../ide/DEBUGGER.md#stepsas3-walkthrough)

[Shared file dialog](../ide/as3/FILE_DIALOG.md) — folder history and layout shortcuts.

**0.3018 · R17.** [On-demand GLES3 depth storage and reusable wire indices](../flashVM/doc/AVM2_BITMAPDATA_DRAW_MODEL_3D.md).

**0.3017 · R55.** [Point and Rectangle](../flashVM/doc/FRENEWOBJECT.md) for [fillRect and copyPixels](../flashVM/doc/FRECALLOBJECTMETHOD.md#bitmapdata) with clipping, alpha masks and overlap.

[Colored PLY models in the IDE](../ide/tutorials/viewer-3d-ply.md)

[Shared point projections for CPU and GLES](../flashVM/doc/AVM2_BITMAPDATA_DRAW_MODEL_3D.md)

ByteArray character sets from extensions via [FRECallObjectMethod](../flashVM/doc/FRECALLOBJECTMETHOD.md#bytearray)

ByteArray compression from extensions via [FRECallObjectMethod](../flashVM/doc/FRECALLOBJECTMETHOD.md#bytearray)

[Binary STL in the IDE](../ide/tutorials/viewer-3d-stl.md)

**0.3010 · R17.** [GLB colors in the viewer and thumbnails](../flashVM/doc/STYX_TERMINAL_PREVIEW_GLB.md)

[BitmapData operations from FRE extensions](../flashVM/doc/FRECALLOBJECTMETHOD.md#bitmapdata)

[Checking the IDE 3D driver](../flashVM/doc/STYX_RPC_PLAYER.md#mesh-renderer)

[Image and model thumbnails](../ide/as3/FILE_DIALOG.md)

[FRE pixel access for BitmapData](../flashVM/doc/FRECALLOBJECTMETHOD.md)

[GLB in the IDE with StyxTerminal.previewGLB](../flashVM/doc/STYX_TERMINAL_PREVIEW_GLB.md)

[Shared IDE and player file dialog](../ide/as3/FILE_DIALOG.md)

[BitmapData.drawModelWire3D](../flashVM/doc/AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.md)

[Direct 3D output into a shared GLES3 texture](../flashVM/doc/MODEL_TEXTURE.md)

[FRECallObjectMethod · 22 ByteArray methods including UTF-8, numeric fields and range transfers](../flashVM/doc/FRECALLOBJECTMETHOD.md)

[Native GLB model import](../flashVM/doc/FVM_BITMAP_SET_MODEL_GLB.md)

[ModelIO · Merge GLB scene geometry](../common/modelio/doc/modelio_gltf_decode_scene_geometry.md)

[R55 · Named Object/Array/ByteArray/BitmapData FRE constructors](../flashVM/doc/FRENEWOBJECT.md) · [ModelIO · Bake static GLB instances](../common/modelio/doc/modelio_gltf_bake_mesh.md).

[BitmapData.drawMesh3D](../flashVM/doc/AVM2_BITMAPDATA_DRAW_MESH_3D.md) · [fvm_stage3d_mesh_renderer_info](../flashVM/doc/FVM_STAGE3D_MESH_RENDERER_INFO.md)

[FREAcquireByteArray](../flashVM/doc/FREACQUIREBYTEARRAY.md) · [FREReleaseByteArray](../flashVM/doc/FRERELEASEBYTEARRAY.md)

[FREAcquireBitmapData](../flashVM/doc/FREACQUIREBITMAPDATA.md) · [FREAcquireBitmapData2](../flashVM/doc/FREACQUIREBITMAPDATA2.md) · [FREInvalidateBitmapDataRect](../flashVM/doc/FREINVALIDATEBITMAPDATARECT.md) · [FREReleaseBitmapData](../flashVM/doc/FRERELEASEBITMAPDATA.md)

[FREGetArrayLength](../flashVM/doc/FREGETARRAYLENGTH.md) · [FREGetArrayElementAt](../flashVM/doc/FREGETARRAYELEMENTAT.md) · [FRESetArrayLength](../flashVM/doc/FRESETARRAYLENGTH.md) · [FRESetArrayElementAt](../flashVM/doc/FRESETARRAYELEMENTAT.md)

[FREGetObjectProperty](../flashVM/doc/FREGETOBJECTPROPERTY.md) · [FRESetObjectProperty](../flashVM/doc/FRESETOBJECTPROPERTY.md)

[R17 · Runtime GPU and CPU selection](../flashVM/doc/STAGE3D_RUNTIME_RENDERERS.md) · [3D viewer](../ide/tutorials/viewer-3d.md).

[R55 · Exact 32-bit integers in FRE](../flashVM/doc/FRE_ADAPTER.md#integers).

[R55 · Asynchronous FRE events for AVM2](../flashVM/doc/FRE_ADAPTER.md#status).

[R55 · Retain ActionScript values across FRE calls](../flashVM/doc/FRE_ADAPTER.md#script-data).

[R55 · FRE callbacks and revocable functions](../flashVM/doc/FRE_ADAPTER.md) · [C89](../flashVM/tests/fre_example.c).

[GLB surface and five PBR maps](../common/modelio/doc/modelio_gltf_decode_surface.md). The caller owns the mesh and borrows embedded images from the GLB. TEXCOORD_0 is supported. Pixel decoding and rendering remain open.

[R55 · Read the selected ANE libraries](../flashVM/doc/FVM_ANE_READ_LIBRARY.md).

[R55: Select ANE platform metadata](../flashVM/doc/FVM_ANE_SELECT_PLATFORM.md).

[R55: Read the ANE XML descriptor](../flashVM/doc/FVM_ANE_READ_DESCRIPTOR.md).

[Borrowed embedded GLB image bytes](../common/modelio/doc/modelio_gltf_view_image.md) — PNG/JPEG declared type and bounded BIN range; no URI resolution or pixel decoding.

[R16: AS3 vertex attribute binding](../flashVM/doc/AVM2_CONTEXT3D_SET_VERTEX_BUFFER.md).

[R16: vertex attributes and AGAL invocation](../flashVM/doc/GRAPHICS_VERTEX.md).

[R16: AS3 program selection and constants](../flashVM/doc/AVM2_STAGE3D_PROGRAMS.md).

[R16: program binding and constant banks](../flashVM/doc/FVM_GRAPHICS_PROGRAM_BIND.md).

[AS3 programs (R14)](../flashVM/doc/AVM2_STAGE3D_PROGRAMS.md).


[Native AGAL1 programs (R14/R15)](../flashVM/doc/GRAPHICS_PROGRAM.md) · [C90 tutorial](../flashVM/examples/embedding/graphics_program/README.md).


[Native C API table v1 (R55)](../flashVM/doc/NATIVE_API.md) · [C89 tutorial](../flashVM/examples/extending/native_api/README.md).

[Base64/hex binary text: common C API (R53)](../flashVM/doc/BINARY_TEXT.md) · [C90 tutorial](../flashVM/examples/embedding/binary_text/README.md).

[Raw ATF legacy/v2/v3 2D DXT/ETC1/PVRTC1/ETC2 RGB and alpha import](../flashVM/doc/GRAPHICS_ATF.md). [Independent ATF decode/publish](../flashVM/doc/FVM_GRAPHICS_ATF_IMAGE_DECODE.md). [Bounded background ATF queue](../flashVM/doc/FVM_GRAPHICS_ATF_QUEUE_CREATE.md). [AS3 COMPRESSED synchronous/asynchronous upload and textureReady](../flashVM/doc/AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md). [Logical texture encodings](../flashVM/doc/FVM_GRAPHICS_TEXTURE_CREATE_ENCODED.md). [RGBA8 texture staging](../flashVM/doc/GRAPHICS_TEXTURE.md). [RGBA8 reference sampler](../flashVM/doc/GRAPHICS_SAMPLER.md). [AGAL tex and slots](../flashVM/doc/GRAPHICS_AGAL_TEXTURE.md). [Native render-to-texture](../flashVM/doc/GRAPHICS_RENDER_TEXTURE.md). [Native ATF mip ranges](../flashVM/doc/FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE_AT.md).

[Graphics provider choices](../flashVM/doc/GRAPHICS_BACKEND_CHOICES.md).
[ModelIO and 3D exchange](../common/modelio/README.md) ([architecture, STEP and AS viewer plan](../common/modelio/doc/ARCHITECTURE.md)). [STEPcode: default build, C schema images and native exchange](../external/stepcode/README.md). [OBJ API and tutorial](../common/modelio/doc/OBJ.md). [OBJ triangulation](../common/modelio/doc/modelio_obj_triangulate.md). [PLY polygon/point exchange, vertex/corner UV, face normals/RGBA and explicit edges](../common/modelio/doc/PLY.md). [MTL materials: read/write, typed map options and exact lookup](../common/modelio/doc/MTL.md). [GLB 2.0 container read/write and tutorial](../common/modelio/doc/GLB.md). [glTF primitive extraction](../common/modelio/doc/GLTF.md). [GLB mesh export](../common/modelio/doc/modelio_gltf_encode_mesh.md). [Static GLB scene metadata](../common/modelio/doc/modelio_gltf_decode_scene.md).
[Graphics source dependency group](../external/graphics/README.md).

[Graphics device: R12 C ABI](../flashVM/doc/GRAPHICS_DEVICE.md) · [Tutorial](../flashVM/examples/embedding/graphics_device/README.md). [Reference multisampling](../flashVM/doc/GRAPHICS_MULTISAMPLE.md).
[Graphics device command batch](../flashVM/doc/FVM_GRAPHICS_DEVICE_SUBMIT.md).
[Typed graphics buffers](../flashVM/doc/FVM_GRAPHICS_BUFFER_CREATE_TYPED.md) · [Tutorial](../flashVM/examples/embedding/graphics_buffers/README.md).
[Stage3D and Context3D](../flashVM/doc/AVM2_STAGE3D.md) · [Tutorial](../flashVM/examples/actionscript/swf13_stage3d/README.md) · [Info](../flashVM/doc/FVM_STAGE3D_INFO.md) · [Readback](../flashVM/doc/FVM_STAGE3D_READBACK.md) · [Stencil](../flashVM/doc/AVM2_CONTEXT3D_STENCIL.md).
[AS3 geometry buffers](../flashVM/doc/AVM2_STAGE3D_BUFFERS.md).
[RectangleTexture](../flashVM/doc/AVM2_RECTANGLE_TEXTURE.md) · [AS3 textures](../flashVM/doc/AVM2_STAGE3D_TEXTURES.md) · [Layout](../flashVM/doc/FVM_GRAPHICS_TEXTURE_LAYOUT.md).
[Graphics pipeline state](../flashVM/doc/FVM_GRAPHICS_DEVICE_SET_PIPELINE.md).
[MovieClip.isPlaying and cubic GraphicsPath FP11.0](../flashVM/doc/AVM2_TIMELINE_PATHS.md) · [Tutorial](../flashVM/examples/actionscript/swf13_timeline_paths/README.md).
[System GC hint FP11.0](../flashVM/doc/AVM2_GC_HINT.md) · [Tutorial](../flashVM/examples/actionscript/swf13_gc_hint/README.md).

[NetStream.dispose FP11.0](../flashVM/doc/AVM2_NET_STREAM_DISPOSE.md) · [Tutorial](../flashVM/examples/actionscript/swf13_net_stream_dispose/README.md).

[FP11.0 display range removal](../flashVM/doc/AVM2_REMOVE_CHILDREN.md) · [Tutorial](../flashVM/examples/actionscript/swf13_remove_children/README.md).

[Dedicated FFT and DMA admission](../flashVM/doc/COMPUTE_PROVIDER.md).

[Runtime compute acceleration](../flashVM/doc/COMPUTE_ACCELERATION.md).

[Enhanced microphone FP10.3](../flashVM/doc/AVM2_MICROPHONE_ENHANCED.md).
[Buffer usage hint](../flashVM/doc/AVM2_CONTEXT3D_BUFFER_USAGE.md) · [Stage3D profile matching](../flashVM/doc/AVM2_STAGE3D_PROFILE_MATCHING.md) · [stopAllMovieClips](../flashVM/doc/AVM2_STOP_ALL_MOVIE_CLIPS.md) · [Progressive mip residency](../flashVM/doc/AVM2_STAGE3D_STREAMING.md) · [Constrained Stage3D profile](../flashVM/doc/AVM2_CONTEXT3D_PROFILE.md) · [Native ByteArray consumers](../flashVM/doc/AVM2_BYTE_ARRAY_NATIVE_CONSUMERS.md) · [Shared ByteArray codecs](../flashVM/doc/AVM2_BYTE_ARRAY_SHARED_CODECS.md) · [ByteArray.shareable](../flashVM/doc/AVM2_BYTE_ARRAY_SHAREABLE.md) · [ByteArray CAS](../flashVM/doc/AVM2_BYTE_ARRAY_ATOMIC.md) · [Mutex/Condition](../flashVM/doc/AVM2_STANDARD_SYNC.md) · [MessageChannel](../flashVM/doc/AVM2_MESSAGE_CHANNEL.md) · [Standard Workers](../flashVM/doc/AVM2_STANDARD_WORKERS.md) · [ByteArray compression](../flashVM/doc/AVM2_BYTE_ARRAY_COMPRESSION.md) · [StageVideo.attachCamera](../flashVM/doc/AVM2_STAGE_VIDEO_ATTACH_CAMERA.md) · [Guest COMPRESSED_ALPHA](../flashVM/doc/AVM2_CONTEXT3D_TEXTURE_FORMAT.md) · [ATF v2 for SWF21+](../flashVM/doc/AVM2_STAGE3D_ATF_V2.md) · [SWF21–24 subset](../flashVM/doc/SWF24_SUBSET.md) · [SWF18–20 subset](../flashVM/doc/SWF20_SUBSET.md) · [SWF14–17 subset](../flashVM/doc/SWF17_SUBSET.md) · [SWF13 ZWS](../flashVM/doc/SWF13_ZWS.md) · [Linker encoder](../linker/swl_encode_zws.md) · [Source example](../flashVM/examples/actionscript/swf13_zws/README.md)

[Русский](GLOBAL_HELP.ru.md) · [Workspace](../README.md) · [IDE](../ide/README.md)

The workspace has one generated navigation tree for its documentation. The
original Markdown sources remain authoritative; independently distributed
components retain their existing README, documentation viewer and API reference.

## Contents by component

- [Workspace build and installation](../BUILDING.md), [native build](../BUILD-NATIVE.md), [first steps](../README-FIRSTSTEPS.en.md)
- [FlashVM player](../flashVM/README.md), [C API index](../flashVM/doc/API_INDEX.md), [SWF and player history](../flashVM/doc/SWF_HISTORY.md), [R01–R55 roadmap](../flashVM/doc/SWF13_3D_ROADMAP.md), [AIR and SWF 44–51: R49–R55, C ABI, DisVM and ANE/FRE](../flashVM/doc/AIR_COMPATIBILITY_ROADMAP.md), [Automatic cursor selection](../flashVM/doc/FVM_INPUT_RESOLVE_CURSOR.md), [CPU StageVideo composition](../flashVM/doc/FVM_STAGE_VIDEO_COMPOSITE.md) · [StageVideo events](../flashVM/doc/AVM2_STAGE_VIDEO_EVENTS.md) · [StageVideo objects](../flashVM/doc/AVM2_STAGE_VIDEO.md) · [Video source sampling](../flashVM/doc/FVM_STAGE_VIDEO_SET_SAMPLING.md) · [StageVideo camera attachment](../flashVM/doc/FVM_STAGE_VIDEO_ATTACH_CAMERA.md) · [Microphone playback reference](../flashVM/doc/FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.md) · [Microphone FFT isolation](../flashVM/doc/MICROPHONE_SPECTRAL.md)
- [Authored, linked, progressive and timeline Sound through DisVM DQP1](../flashVM/doc/STYX_RPC_PLAYER_AUDIO.md)
- [DisVM](../disVM/README.md), [runtime volumes](../disVM/runtime/VFS-VOLUMES.md) · [PCM device service and driver audit](../disVM/native/media/README.md) · [Mounted PCM tutorial](../disVM/native/media/TUTORIAL.md) · [FlashVM PCM adapter](../flashVM/doc/STYX_RPC_PCM.md) · [Paired microphone](../flashVM/doc/STYX_RPC_PLAYER_MICROPHONE.md) · [Paired camera](../flashVM/doc/STYX_RPC_PLAYER_CAMERA.md) · [DisVM camera service](../disVM/native/media/CAMERA.md) · [Microphone.setLoopBack reference](../flashVM/doc/MICROPHONE_SET_LOOP_BACK.md) · [Asynchronous PCM output](../flashVM/doc/STYX_RPC_PCM_ASYNC.md) · [Controllable PCM queue](../flashVM/doc/STYX_RPC_PCM_QUEUE.md) · [PCM command worker](../flashVM/doc/STYX_RPC_PCM_QUEUE_WORKER.md) · [Tutorial](../disVM/native/media/QUEUE_TUTORIAL.md) · [DVI1 keyboard, mouse and touch](../flashVM/doc/STYX_RPC_PLAYER_INPUT.md) · [Select input route](../flashVM/doc/STYX_RPC_PLAYER_INPUT.md#select-the-input-route) · [AVM2 paired input example](../flashVM/doc/STYX_RPC_PLAYER_INPUT.md#as3--avm2-example) · [Linux evdev provider and tutorial](../disVM/native/media/EVDEV.md) · [Focused SDL2 provider and tutorial](../disVM/native/media/SDL_INPUT.md) · [Paired terminal input](../flashVM/doc/STYX_RPC_TERMINAL_INPUT.md)
- [DesktopIDE](../ide/README.md), [source editor](../ide/CODE-EDITOR.md), [language API reference](../ide/reference/README.md), [AS3 course](../ide/as3/course/README.md), [tutorials](../ide/tutorials/README.md)
- [Compilers](../compiler/README.md), [AS1](../compiler/as1/README.md), [AS2](../compiler/as2/README.md), [AS3](../compiler/as3/README.md), [Limbo](../compiler/limbo/README.md)
- [FIR](../fir/README.md), [linker](../linker/README.md)
- [Styx](../lib/styx/README.md), [UniBus](../lib/libunibus/README.md), [Styx RPC](../lib/styxrpc/README.md)
- [Physical carriers](../remote_phy/README.md), [dependencies](../external/README.md)

In the IDE, open **Help → Tutorials → Global reference → Full project
contents**. Select a component and directory; the reader follows local
document links without a network connection. Select **EN** or **RU** to open
the corresponding article. Missing translations display the original text
with an explicit notice; the generator does not invent translations.

**Search help** in the AS3 desktop searches language API declarations and
every complete project article in the selected catalog language. Results
arrive in ranked batches while the remaining index volumes are searched.
The legacy AS2 reference-window live suggestions use titles, source paths,
headings and a bounded excerpt. The original source documents are still
available in that reader.

## Build and maintain

Run from the workspace with Python 3 (build-time only):

```sh
python3 ide/build_desktop_help.py out/global-help
python3 ide/tests/check_global_help.py out/global-help
```

The normal installed IDE build generates the same help volumes. Rebuild and
reinstall the IDE after adding documents or changing the help software.
The package includes tracked Markdown/RST documentation under the workspace
components, including the repository's checked-in upstream Markdown; external
downloaded dependency submodules, build outputs, binary manuals, arbitrary
HTML and unsupported illustrations are not converted into IDE articles.
Links to non-document source files and unsupported local media remain repository
URLs. Existing supported SVG diagrams are bundled through the safe drawing
projection. The root `python3 view_docs.py` opens the workspace help and can
also browse the original source paths.

[Exact compiler targets SWF9–24](../disVM/compiler/dvm_compile_as3_project_ex.md) · [Dis IDE worker](../ide/dis/examples/as3-target/README.md).

**0.2778:** [CPU baselineExtended](../flashVM/doc/AVM2_STAGE3D_EXTENDED.md) — explicit opt-in, RGBA8 2D/NPOT up to 4096 and 13 mips; no cube/ATF or GPU expansion.

**0.2779:** [AGAL wrap U/V](../flashVM/doc/AVM2_STAGE3D_WRAP.md) — SWF24/FP13, independent axes for 2D; dynamic setSamplerStateAt and GPU remain open.

**0.2780:** [Native fs state](../flashVM/doc/GRAPHICS_PROGRAM_SAMPLER_STATE.md) — bank, ignoresampler, unified preflight/work; AS3 admission remains open.

**0.2781:** [Guest fs state](../flashVM/doc/AVM2_CONTEXT3D_SET_SAMPLER_STATE.md) — FP11.6/SWF19, three classes, method and AGAL ignoresampler; FP13/SWF24 axes, CPU subset, GPU remains open.

**0.2782:** [Native GameInput](../flashVM/doc/GAME_INPUT_HOST.md) — context-owned registry, copied descriptors, connection tokens, atomic snapshots; AVM2 and OS adapters remain open.

**0.2783:** [AVM2 GameInput polling](../flashVM/doc/AVM2_GAME_INPUT.md) — FP11.8/SWF21, three classes, identity, enabled and samples; events, caching and OS ports remain open.

**0.2784:** [Typed GameInputEvent](../flashVM/doc/AVM2_GAME_INPUT.md) — fourth FP11.8/SWF21 class, device, three constants, clone, explicit AS3 dispatch and GC; automatic host delivery, CHANGE, caching and OS ports remain open.

**0.2785:** [Automatic GameInput lifecycle](../flashVM/doc/AVM2_GAME_INPUT.md) — owner-poll deviceAdded/deviceRemoved, weak sources, stable identity and coalesced snapshots; DEVICE_UNUSABLE, CHANGE, sampleInterval, caching and OS ports remain open.

**0.2786:** [GameInput control CHANGE](../flashVM/doc/AVM2_GAME_INPUT.md) — one event per changed enabled control per tick, including changes returning to the original value; fresh samples deferred, disable resets; DEVICE_UNUSABLE, sampleInterval, caching and OS ports remain open.

**0.2787:** [GameInput usability events](../flashVM/doc/AVM2_GAME_INPUT.md) — explicit native usability state without detach, typed DEVICE_UNUSABLE, stable identity and enable recovery; sampleInterval, caching, full historical event order and OS ports remain open.

**0.2788:** [GameInput sampling](../flashVM/doc/AVM2_GAME_INPUT.md) — enabled sampleInterval int, bounded monotonic raw offers, latest frame sample at zero and rate-limited positive offers, unchanged direct publication; caching and OS ports remain open.

**0.2896** [One AS3 button: C and DisVM](../ide/tutorials/external-functions.md) — Help → Tutorials → External functions; dedicated Limbo library, editable AS3/Limbo sources and paired execution.

**0.2895** [One AS3 button with interchangeable C and DisVM handlers](../flashVM/examples/embedding/lease_button/README.md) — Source-built SWF, real DSO, DisVM, handler replacement and revocation: a click-driven lesson in both VM modes.

**0.2889** [Private Functions from local and DisVM modules](../flashVM/doc/AIR_RUNTIME.md#native-private).

**0.2885:** [Native lease callbacks for String.replace](../flashVM/doc/AIR_RUNTIME.md#native-module-replace).

**0.2884:** [GLB texture and sampler metadata](../common/modelio/doc/modelio_gltf_decode_texture.md) — Image and sampler indices, exact filters and U/V wrapping, without resource loading.

**0.2883:** [AS3 timers with native lease Functions](../flashVM/doc/AIR_RUNTIME.md#native-module-timers).

**0.2882:** [AVM2 event delivery to native lease Functions](../flashVM/doc/AIR_RUNTIME.md#native-module-events).

**0.2880:** [Native lease callbacks for Array and Vector](../flashVM/doc/AIR_RUNTIME.md#native-module-collections).

**0.2878:** [Core GLB PBR material metadata](../common/modelio/doc/modelio_gltf_decode_material.md) — Core defaults, five texture references, strict preflight and caller-owned output; no image loading or rendering. [C99](../common/modelio/examples/gltf_material/README.md).

**0.2877:** [Calling explicitly passed native module functions from AVM2](../flashVM/doc/AIR_RUNTIME.md#native-module-avm2).

**0.2875:** [GLB cameras and projection matrices](../common/modelio/doc/modelio_gltf_decode_camera.md) — C99 camera extraction, finite/infinite perspective, orthographic projection and checked matrices independent of renderer; example and source-only regression. [modelio_gltf_camera_projection](../common/modelio/doc/modelio_gltf_camera_projection.md) · [C99 example](../common/modelio/examples/gltf_camera/README.md).

**0.2874:** [Native module owner teardown](../flashVM/doc/AIR_RUNTIME.md#native-module-owner-teardown) — Detach host-owned handles after context cleanup; other contexts sharing the library remain operational and the host closes detached handles explicitly.

**0.2872:** [Local native C module loader](../flashVM/doc/AIR_RUNTIME.md#native-module-loader) — Trusted module loading with C ABI v3, export introspection and group revocation before unload.

**0.2870:** [AIR 51 String, Array and Vector queries](../flashVM/doc/AIR_RUNTIME.md#air51-sequences) — Six methods share UTF-16, loose equality, work limits and caller gating.

**0.2868:** [AIR PermissionEvent](../flashVM/doc/AIR_RUNTIME.md#permission-event) — Typed synthetic events reuse the existing payload and dispatch implementation; no OS grant is implied.

**0.2866:** [Negotiated local native table v3](../flashVM/doc/AIR_RUNTIME.md#native-table-v3) — The v3 table retains v1/v2 and exposes the existing transactional batch operation for no-link modules.

**0.2865:** [AIR permission constants and trait visibility](../flashVM/doc/AIR_RUNTIME.md#permission-traits) — Four AIR-only status constants and consistent reflection for capture permissions.

**0.2862:** [Module lifetime across worker contexts](../flashVM/doc/AIR_RUNTIME.md#native-workers) — The host joins two independent callers and a cancelled worker before unloading each generation. UniBus queue tests now build with CMake 3.10.3.

**0.2860:** [Portable STEPcode complex names](../external/stepcode/README.md#portable-names) — The build adapter emits short array initializers for the four STEP profiles. All eight structural/full tables match the raw generator byte for byte on Linux.

**0.2859:** [AS3 nullish coalescing and conditional member reads](../flashVM/doc/AIR_RUNTIME.md#nullish) — The project compiler emits lazy branches for ?? and public ?. reads and calls, preserving false, zero and empty strings.

**0.2858:** [Revoking a group before module unload](../flashVM/doc/AIR_RUNTIME.md#native-group) — The host can revoke several local registrations together. A Linux fixture exercises saved AVM1 functions across real shared-library unloads.

**0.2857:** [AIR capture permissions](../flashVM/doc/AIR_RUNTIME.md#capture-access) — Camera and Microphone report effective access independently, using the same caller and URL checks as acquisition.

**0.2856:** [Revoking a native callback](../flashVM/doc/AIR_RUNTIME.md#native-leases) — V2 retains the v1 table and can revoke a single registration, including saved function objects.

**0.2855:** [AIR 51 ByteArray Base64 and hex](../flashVM/doc/AIR_RUNTIME.md#binary-text) — Six methods reuse the C codec with cursor, shared storage, work limits and caller checks.

**0.2854:** [Explicit AIR roots for SWF44, SWF50 and SWF51](../flashVM/doc/AIR_RUNTIME.md#roots) — R49–R51. Separate bounded inspection and opt-in playback of the existing AVM2 subset in FWS, CWS and ZWS.

**0.2853:** [SWF39–43 in the AS3 toolchain and VM](../flashVM/doc/SWF43_SUBSET.md#targets) — R40–R48 partial checkpoint. Exact FP28–32 ceilings, mixed movies, file selection, media and rollback across the final Player profiles.

**0.2852:** [SWF38 and approved audio output changes](../flashVM/doc/SWF38_SUBSET.md#targets) — FP27 classes, context-owned device lists, input-scoped approval, change reasons and hotplug.

**0.2851:** [SWF37 and portable vector print pages](../flashVM/doc/SWF37_SUBSET.md#targets) — FP26 admission across the compiler, linker and runtime. A host can retain vector pages independently of the VM.

**0.2850:** [SWF36 and capture by movie URL](../flashVM/doc/SWF36_SUBSET.md#targets) — Independent camera and microphone grants bound to the exact HTTP or HTTPS source of the calling AVM2 movie.

**0.2848:** [SWF35 and spherical video metadata](../flashVM/doc/SWF35_SUBSET.md#targets) — FP24 NetStream client callbacks receive copied Spatial Media v1 strings. FP20+ exposes per-source MP4 header matrices through a bounded host adapter.

**0.2847:** [SWF34, FP23 and local AVM2 policy](../flashVM/doc/SWF34_SUBSET.md#targets) — Local network defaults, explicit file and trusted modes, checks before Loader, socket and host dispatch, and isolation of Worker byte images.

**0.2846:** [SWF32–33, GPU memory and Loader recovery](../flashVM/doc/SWF33_SUBSET.md#targets) — FP21 property visibility, CPU budget breakdown, FP20–30 static SDK deltas and malformed shared Loader replacements.

**0.2844:** [SWF31, FP20 and StageVideo orientation](../flashVM/doc/SWF31_SUBSET.md#targets) — SWF9–31 exact targets, 26,450 plan checks, clockwise rotation of shared video frames with a per-plane override and unchanged media clock.

**0.2843:** [SWF30 and FP19 collection edits](../flashVM/doc/SWF30_SUBSET.md#targets) — Array and Vector insertAt/removeAt, sparse storage, coercion and fixed-length errors.

**0.2841:** [Stage3D pixel density and browser zoom](../flashVM/doc/SWF29_SUBSET.md#scale) — Logical placement, caller-gated physical resolution and atomic multi-plane resize.

**0.2840:** [SWF29 and raw ATF v3](../flashVM/doc/SWF29_SUBSET.md#targets) — FP18 caller gating, synchronous and queued ETC2/EAC uploads, exact compiler and linker targets.

**0.2838:** [SWF28, FP17 and historical SDK comparison](../flashVM/doc/SWF28_SUBSET.md#targets) — SWF9–28 exact targets, 17,600 independent plan checks, FP13–20 public member deltas and explicit refusal of unsupported Standard Extended devices.

**0.2837:** [Standard Constrained on the CPU](../flashVM/doc/SWF27_SUBSET.md#limited) — FP16 profile negotiation, eight samplers and varyings, single output, no fragment depth. Both Standard profiles now admit 4096-wide RGBA8 textures.

**0.2835:** [SWF27 toolchain and FP16 ceiling](../flashVM/doc/SWF27_SUBSET.md#targets) — Both engines ran 180 compiler movies and 15,162 independent plan checks across SWF9–27.

**0.2834:** [Stage zoom and device coordinates](../flashVM/doc/SWF26_SUBSET.md#zoom) — Shared host transform for SDL output and input, tested against fractional viewport scales and MovieClip hitTest.

**0.2833:** [FP15 texture clear and D24S8 reuse](../flashVM/doc/SWF26_SUBSET.md#preserve) — Guest draws and capture may skip the first clear. Compatible texture switches reuse depth and stencil across RGBA8/16F at 1/2/4/8 samples.

**0.2832:** [SWF26 targets and FP15 caller profiles](../flashVM/doc/SWF26_SUBSET.md#targets) — Exact SWF9–26 FWS/CWS and SWF13–26 ZWS. Both engines ran 168 compiler movies and 12,960 independent plan checks.

**0.2831:** [SWF25 Standard multiple render targets](../flashVM/doc/GRAPHICS_AGAL2.md#guest-mrt-02831) — The fifth setRenderToTexture argument selects oc0–oc3. Shared depth, sparse outputs, mixed formats and retained MSAA are tested through guest ABC.

**0.2829:** [Guest RGBA16F textures and SWF25 draw](../flashVM/doc/GRAPHICS_AGAL2.md#guest-half-02829) — Stage3D uploads little-endian RGBA32F and BitmapData into finite 2D and cube half storage. ABC draws through fs15 and v9 into 4× MSAA targets.

**0.2828:** [SWF25 Standard CPU opt-in and guest AGAL2](../flashVM/doc/GRAPHICS_AGAL2.md#guest-standard-02828) — Independent host budget, FP14 caller checks and full guest shader banks. Hardware matching remains unavailable on CPU.

**0.2827:** [Multisampled MRT and per-output blending](../flashVM/doc/GRAPHICS_AGAL2.md#mrt-msaa-02827) — Retain individual CPU samples and configure each color mask and blend independently.

**0.2826:** [Scoped and multisampled RGBA16F targets](../flashVM/doc/GRAPHICS_AGAL2.md#half-scope-02826) — One-shot mip rendering and scoped 1/2/4/8-sample CPU targets with independent D24S8, half resolve and byte snapshots.

**0.2825:** [RGBA16F blending](../flashVM/doc/GRAPHICS_AGAL2.md#half-blend-02825) — All 100 factor pairs and straight-alpha source-over on mixed CPU targets.

**0.2823:** [Mixed RGBA16F native MRT](../flashVM/doc/GRAPHICS_AGAL2.md#rgba16f-mrt-02823) — Finite binary16 render targets, exact per-format stride, shared D24S8 and deterministic rounding; guest and GPU admission remain open.

**0.2822:** [Native RGBA16F storage and sampling](../flashVM/doc/GRAPHICS_AGAL2.md#rgba16f-storage-02822) — Finite binary16 mip/cube levels, exact physical budget, AGAL2 unclamped sampling and independent Mesa; float target and guest admission remain open.

**0.2821:** [Converged flow mip sampling](../flashVM/doc/GRAPHICS_AGAL2.md#converged-flow-mip-02821) — AGAL2 mip before/after divergent control flow with independently advancing quad PCs and effective-state guards; inside-branch mip remains open.

**0.2818:** [Same-sample derivative quads with MSAA](../flashVM/doc/GRAPHICS_AGAL2.md#derivative-msaa-02818) — Native single-color backbuffer and texture scopes at 2/4/8 samples, per-sample od/KIL, exact resolve and rollback; MRT MSAA and GPU conformance remain open.

**0.2817:** [Atomic CPU multi-target raster](../flashVM/doc/GRAPHICS_AGAL2.md#mrt-draw-02817) — Up to four RGBA8 levels with one fragment evaluation, shared late D24/S8, per-destination blending, exact feedback/output-mask guards and atomic rollback.

**0.2816:** [Complete MRT fragment results](../flashVM/doc/GRAPHICS_AGAL2.md#mrt-results-02816) — AGAL2 oc0–3, complete explicit/bound results, native quad scratch, independent GLSL/ESSL framebuffer tests; multi-target submission remains open.

**0.2815:** [Programmable AGAL2 fragment depth](../flashVM/doc/GRAPHICS_AGAL2.md#fragment-depth-02815) — Native scalar od.x, separate definite depth output, late D24/S8 after shader/discard; CPU and GLSL/ESSL comparisons without changing public output record sizes.

**0.2814:** [Discard after quad dependencies](../flashVM/doc/GRAPHICS_AGAL2.md#derivative-kill-02814) — AGAL2 KIL after the final derivative/TEX; each killed lane terminates independently, only center discard is published; RGBA/D24S8 and CPU/Mesa tests.

**0.2813:** [Derivatives after reconverged AGAL2 flow](../flashVM/doc/GRAPHICS_AGAL2.md#derivative-reconvergence-02813) — Four independently advancing fragment lanes reconverge for ddx/ddy outside structured conditions; non-mip TEX in branches; exact CPU/Mesa comparison.

**0.2812:** [Aligned implicit mip in derivative quads](../flashVM/doc/GRAPHICS_AGAL2.md#derivative-mip-02812) — Each AGAL2 quad lane computes mip from its own adjacent x/y coordinates; nearest/linear mip, dependent inputs, conservative four-lane accounting; CPU/Mesa comparison.

**0.2811:** [Non-mip texture derivatives](../flashVM/doc/GRAPHICS_AGAL2.md#derivative-textures-02811) — AGAL2 derivative quads admit TEX before and after derivatives with declared/effective mip=none, and charge every helper read; CPU/Mesa comparison.

**0.2810:** [Aligned fragment derivatives](../flashVM/doc/GRAPHICS_AGAL2.md#derivatives-02810) — Native AGAL2 ddx/ddy on complete aligned 2x2 CPU quads; GLSL120/ESSL100 independently tested; straight-line only, without TEX/KIL/MSAA.

**0.2808:** [Non-mip TEX in AGAL2 structured flow](../flashVM/doc/GRAPHICS_AGAL2.md#flow-tex-02808) — Native non-mip sampling on divergent paths; static and effective mip states still rejected before execution.

**0.2807:** [AGAL2 bounded CPU shader visits](../flashVM/doc/GRAPHICS_AGAL2.md#draw-work-02807) — Count vertex, fragment and mip helper record visits, preserve AGAL1-only callback semantics and atomically reject exhausted draws.

**0.2806:** [AGAL2 sixteen fragment samplers](../flashVM/doc/GRAPHICS_AGAL2.md#samplers-02806) — Full native fs bank, additive API, transactional feedback and context lifecycle; legacy and guest limits retained.

**0.2804:** [AGAL2 ten varying registers and full-record C ABI](../flashVM/doc/GRAPHICS_AGAL2.md#varyings-02804) — Independent version gates retain eight for AGAL1; v8/v9 linking, clipping, interpolation, full explicit and bound records, old ABI unchanged. 44 pairs and CPU/Mesa pixels.

**0.2802:** [AGAL2 1024-token stages and exact retained storage](../flashVM/doc/GRAPHICS_AGAL2.md#tokens-02802) — Independent version gates retain AGAL1 200; exact-sized decoded arrays, checked device memory and atomic replacement. 32 boundary cases, 1024-record flow and budget rollback.

**0.2801:** [Structured AGAL2 flow](../flashVM/doc/GRAPHICS_AGAL2.md#flow-02801) — Scalar ife/ine/ifg/ifl, els/eif in both native stages; definite assignments at joins, CPU and GLSL/ESSL execution; texture/flow mixing and other AGAL2 operations remain open.

**0.2800:** [AGAL2 full vertex constant bank](../flashVM/doc/GRAPHICS_AGAL2.md#vc-02800) — 250 vertex constants, separate explicit bank preserving the old ABI, relative and matrix bounds, indexed CPU draw and Mesa. 502 direct and 248 relative cases.

**0.2799:** [AGAL2 extended fc bank](../flashVM/doc/GRAPHICS_AGAL2.md#fc-02799) — 64 fragment constants, explicit C API write, legacy 28 ceiling, CPU/raster/GLSL; 130 cases, matrices, rollback and context loss. Standard still not advertised.

**0.2797:** [Versioned Standard negotiation](../flashVM/doc/AVM2_STAGE3D_PROFILE_MATCHING.md#standard-02797) — FP14/SWF25 STANDARD constant, reflection and exact requests; recognized profile without a provider fails asynchronously, retaining a live generation. 140 mixed guest cases. Actual Standard and GPU fallback remain open.

**0.2796:** [Native AGAL2 admission](../flashVM/doc/GRAPHICS_AGAL2.md) — Explicit native API flag, 26 temporaries, CPU and GLSL/ESSL; 162 version/index cases, 52 uninitialized-lane refusals, Mesa pixel oracle. Other limits and Standard unchanged.

**0.2795:** [SWF25 version admission](../flashVM/doc/SWF25_SUBSET.md) — FWS/CWS/ZWS and exact C99 compiler/linker target, shared FP14 ceiling, independent plans; fix Dis IDE Exact decoding. 10,982 container cases and 312 Coco/R movie executions; Dis execution, AGAL2 and Standard remain open.

**0.2794:** [Masked ranges and underline](../flashVM/doc/TEXT_COLOR_RANGES.md#masked-unicode-ranges-02794) — translate retained logical source spans to display-mask offsets in one scan, without changing text or style; compare detached contours and invalid boundaries.

**0.2793:** [Adjacent UTF-16 units](../flashVM/doc/STANDARD_TEXT.md#adjacent-utf-16-units-02793) — normalize complete WTF-8 pairs for text, htmlText, replaceText and restrict; canonical limits, NUL and transactional refusal; native and four SWF23/24 engine cases; historical parity open.

**0.2792:** [Unicode password geometry](../flashVM/doc/STANDARD_TEXT.md#password-geometry-and-unicode-02792) — corrected scalar/byte mapping for pointer, caret and selection; native font-backed tests, historical parity open.

**0.2791:** [SDL2 guest integration](../flashVM/doc/GAME_INPUT_SDL.md#end-to-end-guest-check-02791) — lock coherent discovery/sample reads; virtual SDL to real ABC lifecycle, CHANGE, frame/interval sampling, ByteArray cache, GC and reconnect in SWF21/24 and both engines.

**0.2790:** [SDL2 GameInput host](../flashVM/doc/GAME_INPUT_SDL.md) — visible standalone player, raw axes/buttons/hats, hotplug, owner sampling and balanced SDL ownership; virtual joystick test, physical devices and other hosts remain open.

**0.2789:** [GameInput caching](../flashVM/doc/AVM2_GAME_INPUT.md) — start/stop/get, up to 32000 bytes per token, selected IDs, binary64/NaN, endian/append, transactional draining; physical adapters and exact historical comparison remain open.
