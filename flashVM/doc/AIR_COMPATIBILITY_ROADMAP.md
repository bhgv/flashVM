# AIR and SWF 44–51: compatibility roadmap R49–R55

**0.3189 · R55.** [Native FRE status wake](FVM_FRE_EXTENSION_STATUS_NOTIFY.md) and [pending count](FVM_FRE_EXTENSION_STATUS_PENDING.md) across manual and guest instances. Default player integration remains open.

**0.3188 · Deferred GC.** [Automatic snapshot disposal](GC_BACKGROUND.md#automatic-snapshot-disposal-03188) transfers canceled drafts, ready or failed results and all-live exact metadata to native lanes; owner capture and stale validation remain open.

**0.3187 · Deferred GC.** [Manual initial and callback traces](GC_BACKGROUND.md#manual-callback-remarks-03187) moved to the native worker, including weak observer bookkeeping at owner acceptance. Automatic stale-snapshot validation remains open.

**0.3186 · Deferred GC.** [Full exact manual trace](GC_BACKGROUND.md#manual-snapshot-trace-03186) uses the worker; callback-affine validation remains open.

**0.3183 · Deferred GC.** [Manual retirement](GC_BACKGROUND.md#manual-retirement-03183) frees detached shells, strings and audited native payloads on the native retirement thread; exact full marking and arbitrary owner-affine callbacks remain separate work.

**0.3181 · R55.** [CAD straight-rail width](CAD_CADSWEEPSECTIONS.md) adds an exact ruled one-section sweep. General curved rail width and multi-face support remain open.

**0.3144 · R55.** [Extension objects and independent contexts](NATIVE_EXTENSION_OBJECTS.md). Common Object/lease layer for V1/V2, linked handlers and proxies. Import `flashvm.Extensions`; 30 CAD object operations.

**0.3141 · R55.** [Exact profiles and placement](CAD_MODULE.md). Circles, ellipses, circular arcs, polynomial Bezier curves, joined wires, planar holes and independent placement transforms.

**0.3140 · R55.** [Exact CAD native module](CAD_MODULE.md). Optional vendored OCCT; exact BRep modeling, sweeps, loft, surface offsets, Boolean, fillets, chamfers, smoothed display mesh.

**0.3139 · R55.** [Stateful stack modules](NATIVE_MODULE_STACK.md). Trusted local V2 stack exports with per-open state and revocation; V1 compatibility.

**0.3136 · R55.** [Constructing an AS3 class](FRENEWOBJECT.md). Create an instance of a public initialized class in the calling movie and capture constructor exceptions.

**0.3135 · R55.** [Public ABC members](FRECALLOBJECTMETHOD.md). Call a public method, read a typed field or use a getter and setter on the same AS3 instance inside an AIR callback.

**0.3130 · R55.** [Structured AVM2 exceptions](FREGETOBJECTPROPERTY.md). Inspect a thrown Error inside an extension. Construct built-in error objects with a counted UTF-8 message and a signed 32-bit code.

**0.3129 · R55.** [Calling ActionScript from an extension](FRECALLOBJECTMETHOD.md). A synchronous AIR call can invoke an explicit ABC closure on its Object argument. The callback shares the script instruction limit.

**0.3128 · R55.** [Vector operations for native extensions](FRECALLOBJECTMETHOD.md). Copy and concatenate typed vectors. Grow and reorder numeric batches with validation before the first write.

**0.3127 · R55.** [Typed vectors in native extensions](FRENEWOBJECT.md). Allocate vertex buffers in a callback, fill them by index and pass them to Matrix3D.

**0.3126 · R55.** [Matrix3D for native extensions](FRECALLOBJECTMETHOD.md). Transform points and vertex batches, exchange typed components and update the pose of a bound MovieClip.

**0.3122 · R55.** [Spatial vectors in native extensions](FRECALLOBJECTMETHOD.md). FRE and AVM2 now evaluate the same 13 numeric Vector3D methods.

**0.3121 · R55.** [Date in native extensions](FRENEWOBJECT.md). Construct a Date, read and change local or UTC fields and exchange timestamps through AMF0 and AMF3.

**0.3119 · R55.** [AMF0 for native extensions](FRECALLOBJECTMETHOD.md). Use ByteArray.objectEncoding 0 to exchange one data record at a time with cursor rollback and bounded decoding.

**0.3115 · R55.** [Build result objects from FRE](FRESETOBJECTPROPERTY.md). Add own fields during the creating callback, retain aliases through GC and round-trip data with AMF3.

**0.3114 · R55.** [Read and write AMF3 records from FRE](FRECALLOBJECTMETHOD.md). Local ByteArray methods use the existing data codec with one transaction per record and no guest callbacks.

**0.3113 · R55.** [Inspect and activate an AIR extension by ID](AIR_EXTENSION_INFO.md). Read eight sealed fields from ExtensionInfo and call load() without aliasing a new registration after close.

**0.3112 · R55.** [Report ExtensionContext.call errors to AS3](FVM_FRE_EXTENSION_PUBLISH.md). Direct and saved calls raise ArgumentError for missing exports and Error for disposed instances and invalid return tokens. C callers keep their original result codes.

**0.3111 · R55.** [Load registered ANE on demand](FVM_FRE_EXTENSION_DEFER_ANE.md). In AIR 50 and 51, loadExtension(id, null) starts a trusted registration at most once.

**0.3107 · R55.** [Dispatch AIR status events during playback](FVM_FRE_EXTENSION_PUBLISH.md). A successful [fvm_advance](../include/flashvm/flashvm.h#L97) delivers up to one notification, rotating among guest instances and extensions.

**0.3106 · R55.** [Create and dispose AIR ExtensionContext instances](FVM_FRE_EXTENSION_PUBLISH.md). Publish an explicit owner-local ID for AS3, with a host-selected limit on simultaneous guests.

**0.3105 · R55.** [FlashVM and DisVM in two processes](G8_LOCAL_BRIDGE.md). Select 90 local CTest cases covering both call directions, channels, VFS, launch and native module lifetime with the flashvm-g8-local label.

**0.3104 · R55.** [Share actionScriptData with FRE](FVM_FRE_CONTEXT_OBJECT.md). Fixed and computed names access the same per-context value as the native getter and setter. Failed writes preserve it.

**0.3101 · R55.** [Native and DisVM exports follow the lease](NATIVE_API.md). One batch removes dead broker targets, including private DisVM methods. Failed batches keep their entries. A saved revoked Function cannot be republished.

**0.3100 · R55.** [Retire exported FRE functions with their context](FVM_FRE_CONTEXT_DISPOSE.md). After broker handoff ends, disposal removes the dispatcher and named functions from the broker without interrupting other contexts.

**0.3099 · R55.** [AS3 calls and status events on one FRE object](FVM_FRE_CONTEXT_OBJECT.md). A host can pass an EventDispatcher with call(name, ...) or a separate revocable Function to the guest.

**0.3098 · R55.** [Bind ANE metadata to a registered FRE extension](FVM_FRE_EXTENSION_OPEN_ANE.md). Check the paired SWF and native image against the requested platform and host registration before entering the trusted initializer.

**0.3095 · R55.** [Draw BitmapData from a local extension](FRECALLOBJECTMETHOD.md). Draw a live bitmap with an affine transform, color, blend, clip and smoothing through the AVM2 sampler.

**0.3091 · R55.** [Typed Matrix in the FRE adapter](FRECALLOBJECTMETHOD.md). Create, inspect and update six affine coefficients. Eleven local methods share AVM2 composition and box calculations and the native affine projection.

**0.3089 · R55.** [Geometry properties in FRE](FREGETOBJECTPROPERTY.md). Read Point.length and BitmapData.rect. Read or set rectangle edges, corners and size with atomic coordinate updates.

**0.3087 · R55.** [Point and Rectangle methods in FRE](FRECALLOBJECTMETHOD.md). Six Point and fourteen Rectangle calls share typed bounds and normalization with AVM2.

**0.3081 · R55.** [Native ColorTransform properties](FREGETOBJECTPROPERTY.md). Read or set eight RGBA fields and packed color from a local extension, then compose with concat and apply the result to BitmapData.

**0.3079 · R55.** [BitmapData.colorTransform from FRE](FRECALLOBJECTMETHOD.md). Construct a local ColorTransform and apply it through the shared AVM2 pixel operation.

**0.3074 · R55.** [AVM2 indexed text and large meshes](STRING_ENCODING_STORAGE.md). Search and slice encoded receivers directly. The shared IDE dialog now loads the 109,728-triangle SMD and plays independent BVH and SMD clips.

**0.3073 · R53–R55 follow-up.** [Encoded resource buffers and lazy String indexing](STRING_ENCODING_STORAGE.md): retain raw input bytes, encoding metadata and lazy access; keep AS index semantics and reuse existing ByteArray/VFS/UniBus. This gate remains open.

**0.3068 · R54.** [Byte-triggered additional UniBus lanes](../../lib/styxrpc/MESSAGE_LANES.md). Encoded bytes, backlog, age and RTT select adaptive lanes. The existing [64-bit byte stream](../../lib/styxrpc/BULK_CONTROL.md) remains the data plane for logical payloads with 64-bit lengths; the ordinary IDE model and named Channel path must automatically select it. No fixed 16 MiB logical transfer ceiling; session memory, in-flight buffering, address space and destination resources are separate admission concerns.

**0.3055 · R55.** [Generate Perlin textures in FRE](FRECALLOBJECTMETHOD.md). AS3 and native callers share octave offsets and reuse the grayscale gradient for all three color channels.

**0.3054 · R55.** [Resume BitmapData.pixelDissolve from a native extension](FRECALLOBJECTMETHOD.md). AS3 and FRE share the clipped pixel order. The extension can pass the returned seed to the next call.

**0.3053 · R55.** [Generate bitmap noise from FRE](FRECALLOBJECTMETHOD.md). The native callback shares the script pixel generator and publishes only a complete image.

**0.3048 · R55.** [Map bitmap channels in native extensions](FRECALLOBJECTMETHOD.md). Native Arrays and AS3 use the same clipped snapshot, color sums and Flash alpha rounding.

**0.3047 · R55.** [Pixel hit tests in FRE](FRECALLOBJECTMETHOD.md). AS3 and native callbacks share the clipped alpha scan for points, rectangles and pairs of bitmaps.

**0.3043 · R55.** [Compare bitmaps inside a native extension](FRECALLOBJECTMETHOD.md). AS3 and FRE share the difference scan. Equal blocks skip pixel arithmetic and only changed images need an output raster.

[Explicit AIR targets in the AS3 compiler and runner](AIR_RUNTIME.md) with cross-profile checks for FWS/CWS.

[SWL 0.3.57](../../linker/swl_link_abc_movie_ex.md) packages ABC 46.16 for AIR 33.1 (SWF 44), 50 and 51. Load it through the matching AIR profile.

**0.3035 · R55.** [BitmapData.threshold from native extensions](FRECALLOBJECTMETHOD.md). ActionScript and FRE share a masked comparison that handles overlapping regions without allocating a pixel copy. Cloning a skinned model charges the retained points and faces.

**0.3033 · R54.** [Live DisVM input filters](STYX_RPC_PLAYER_INPUT.md). Switch the active keyboard, mouse and touch subset within the launch grant, including across pause and resume.

**0.3029 · R55.** [Masked BitmapData bounds through FRE](FRECALLOBJECTMETHOD.md#bitmapdata). The getColorBoundsRect method returns an independent Rectangle.

**0.3028 · R54.** [Filter keyboard, mouse and touch from DisVM](STYX_RPC_PLAYER_INPUT.md#filter-disvm-input).

**0.3024 · R55.** [BitmapData and ByteArray pixel exchange through FRE](FRECALLOBJECTMETHOD.md#bitmapdata). The getPixels and setPixels methods share the AVM2 ARGB conversion.

**0.3023 · R55.** [BitmapData channels through FRE](FRECALLOBJECTMETHOD.md#bitmapdata). The copyChannel and merge methods share allocation-free pixel traversal with ActionScript.

**0.3017 · R55.** [Point and Rectangle](FRENEWOBJECT.md) for [fillRect and copyPixels](FRECALLOBJECTMETHOD.md#bitmapdata) with clipping, alpha masks and overlap.

**0.3014 · R55.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.md#bytearray) supports 29 ByteArray methods including readMultiByte, writeMultiByte and toString.

**0.3012 · R55.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.md#bytearray) supports 26 ByteArray methods including zlib, DEFLATE and LZMA compression and decompression.

**0.3009 · R55.** [BitmapData operations from FRE extensions](FRECALLOBJECTMETHOD.md#bitmapdata). Added clone, scroll and floodFill. Arbitrary guest methods remain open.

**0.2999 · R55.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.md) supports 22 ByteArray methods. The readBytes and writeBytes transfers share AVM2 range checks and overlap-aware copies.

**0.2996 · R55.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.md) supports 20 ByteArray methods including Float, Double, UTF and UTFBytes with checks before modifying data or position.

[Русский](AIR_COMPATIBILITY_ROADMAP.ru.md) · [Full roadmap](SWF13_3D_ROADMAP.md) · [Global help](../../docs/GLOBAL_HELP.md) · [Historical SWF/Player reference](SWF_HISTORY.md) · [Limitations ledger](SWF_HOST_LIMITS.md)

**0.2993 · R55.** [FRECallObjectMethod: native ByteArray operations](FRECALLOBJECTMETHOD.md): 12 exact integer/Boolean methods, endian, atomic growth and result-token boundaries; guest execution and full AIR compatibility remain open.

**0.2972 · R55.** [Persistent local FRE objects](FRE_ADAPTER.md#script-data): GC pins across calls, independent rooted tokens, budget rollback, live and detached finalizers. Remote tokens and ExtensionContext binding remain open.

**0.2966 · R55.** [Ordinary Object properties](FRE_ADAPTER.md#properties): local tokens, own data including indices, readonly/descriptor refusal, GC roots and exact budget; classes, scripted methods and foreign SDK ABI remain open.

**0.2925 · R55.** [FRE collections](FRE_ADAPTER.md#collections): Array/Vector length and indexed access, distinct roots for extracted objects; tests for sparse indices, typing, fixed size, GC and budgets.

**0.2923 · R55.** [BitmapData acquisition](FRE_ADAPTER.md#bitmap) from C: ARGB32 with exact rectangle marking and no direct VM pointer. AIR SWF 51 tests cover JIT, interpreter, memory budget, rollback and lock/unlock. Full AIR ExtensionContext and arbitrary ANE compatibility remain open.

**0.2921 · R55.** [Edit an AVM2 ByteArray in a local FRE callback](FRE_ADAPTER.md#byte-array). Fixed-size copy and explicit release. Shared Worker storage, arbitrary objects and foreign SDK binaries remain outside this adapter.

Progress through R49–R51 is recorded in [AIR runtime](AIR_RUNTIME.md#roots). The following tables describe the complete target. Player and AIR admission remain separate.

## Contents

- [Versions and evidence](#versions-and-evidence)
- [Implementation sequence](#implementation-sequence)
- [R54: system and multimedia adapters](#r54-system-and-multimedia-adapters)
- [R55: native extensions, contexts and DisVM](#r55-native-extensions-contexts-and-disvm)
- [Acceptance G8](#acceptance-g8)
- [Sources](#sources)

## Versions and evidence

HARMAN continued the Adobe AIR runtime/SDK after Adobe ended AIR development. AIR is a standalone application runtime, not the discontinued international Flash Player browser plugin. The AIR runtime release, SWF header version, ABC major/minor, descriptor namespace, compiler release and platform/profile are independent dimensions.

| SWF header | Runtime / evidence | FlashVM target |
| --- | --- | --- |
| 43 | International Adobe Player 32 / AIR 32 | Existing R48; historical profile unchanged |
| 44 | AIR 33.1; multiple builds under one namespace | R49: exact per-build API/descriptor catalog, admission and tests |
| 45 | Intermediate number; no documented mainstream AIR release mapping in the AIR 50 transition notes | R49: evidence ledger, explicit unsupported/unknown-profile behavior |
| 46 | Same; regional Player branches are distinct | R49: no inferred tags or APIs |
| 47 | Same | R49: no inferred tags or APIs |
| 48 | Same | R49: no inferred tags or APIs |
| 49 | Same | R49: no inferred tags or APIs |
| 50 | AIR 50.x; HARMAN enterprise Player numbering is a separate profile | R50: target verified AIR 50 features |
| 51 | AIR 51.x; float requires ABC major 47, minor 16 or newer | R51–R53: container/profile, bytecode, language and services |

AIR 50 release notes explain the jump from SWF44 to SWF50 to avoid collision with regional Flash Player releases. Do not equate 45–49 with five AIR releases or promise unknown version semantics. No complete public post-43 SWF tag/opcode specification has been established here; use official release notes, SDK API catalogs and independently generated fixtures to establish numeric codes and exact introduction versions. Unknown tags must follow documented existing skip/reject policies, not silently enable unknown executable bytecode. Maintain FWS/CWS/ZWS limits and distinguish optional AIR encrypted wrappers from ordinary compression; encrypted content is a separate capability with lawful keys, bounded decoding and explicit rejection if unsupported. No DRM circumvention or proprietary updater is in scope.

## Implementation sequence

| Stage | Work and acceptance |
| --- | --- |
| R49 | Baseline SWF44/AIR 33.1: version gates, catalog by SDK build (e.g. permissions, streams, File working directory, StageWebView), bounded header/decompression, descriptor separation and audit 45–49. Verify legacy SWF43 vs 44 admission and unknown-header policy; no fabricated tag or class. |
| R50 | SWF50/AIR 50.x: descriptor and API deltas, AS nullish coalescing and optional chaining inventory, TimeZone, Screen.safeArea, BitmapData.decode, extension-loading and encryption capabilities by source. Gate each separately; original positive/negative fixtures and unsupported wrapper tests. Syntax lowering in R52, service implementations in R53–R55. |
| R51 | SWF51/AIR 51.x: fixture-backed ABC version admission, constant pools, verifier and traits inventory; plan float and `Vector.<float>`, candidate Stage3D float APIs. Keep header/ABC/API gates independent; reject malformed and unsupported instructions safely. |
| R52 | AS3/Coco/R, FIR, linker, AVM2 interpreter and native JIT: implement evidenced float instructions and coercions, arithmetic, vector storage, nullish/optional chain short circuit and source mapping. One semantic service per operation, exact IEEE binary32 edge cases, no implicit change to Number; independent SDK fixtures, differential traces and real native entries. No inferred float4 support.  [0.2859](AIR_RUNTIME.md#nullish). |
| R53 | AIR library inventory and shared runtime services: ByteArray Base64/hex, ZipArchive/ZipEntry, WebSocket, encryption/digest, socket flags and other documented members; verify exact qualified names, version, defaults, errors, events, resource limits and unavailable capabilities. Reuse existing buffers, codecs and network services. |
| R54 | AIR-compatible adapters to existing DisVM VFS/StyxRPC services in paired mode; retain native backends for standalone mode. Files, sound output, microphone and camera must use the authorized DisVM namespace/streams, with no silent local fallback. Keyboard, mouse and touch select FlashVM (default) or DisVM. Original applications and independent API/host tests, not duplicated OS functions. |
| R55 | Extend existing C ABI/context and Dis calls where gaps are demonstrated; optional ANE/FRE adapter. G8 validation of local, threaded, process and remote scenarios, lifetime/failures and both VM modes. Cellular format remains open pending author specification. |

0.2870 · [AIR 51 String, Array and Vector queries](AIR_RUNTIME.md#air51-sequences).

R53 · [C89](BINARY_TEXT.md) · [AIR 51 ByteArray](AIR_RUNTIME.md#binary-text).

For every feature record introduced/deprecated/removed status and source, exact SDK build and runtime/profile, SWF and ABC gates, existing implementation or gap, test and result (pass/fail/skip/absent). Do not label an implementation as complete simply because the header can load.

## R54: system and multimedia adapters

0.2868 · [AIR PermissionEvent](AIR_RUNTIME.md#permission-event).

[Effective camera and microphone access](AIR_RUNTIME.md#capture-access) · [Permission constants and trait visibility](AIR_RUNTIME.md#permission-traits).

| Area | Reuse / planned compatibility |
| --- | --- |
| Application and filesystem | Existing embedding/host and DisVM VFS; AIR NativeApplication/NativeWindow, File/FileStream, file selection, descriptor/profile and storage permissions; NativeProcess only where supported and authorized. |
| Network and distributed | Existing [StyxRPC](STYX_RPC.md), [UniBus](../../lib/libunibus/README.md), DisVM services and sockets; AIR network/event adapters, timeouts, TLS validation, permissions, cancellation, backpressure. No new distributed runtime. |
| Multimedia and input | Existing [multimedia C API](API_INDEX.md), renderer, audio/video/camera/speech/input, Stage3D and platform frontends. In paired mode acquire and route files, microphone, sound output and camera via DisVM VFS/StyxRPC; selectable direct FlashVM or DisVM keyboard/mouse/touch. Reuse shared codecs, mixer, frame conversion, input dispatch and native device providers; map AIR media, permission status, device changes and lifecycle to existing services. StageVideo/WebView are platform capabilities, not assumed universal. |
| Platform integration | Desktop/mobile windows, safe area, displays, orientation, clipboard, app lifecycle, permission results, accessibility where evidenced. Host owns UI thread and handles; unavailable feature returns documented status. |

**Filesystem authority in the paired deployment:** DisVM and its VFS perform and authorize file operations, including namespace/path resolution and mounts. The FlashVM SWF widgets use the shared native service boundary and display its results. Do not copy the standalone Linux adapter's provisional grants, descriptor rules, UI filters or quotas into the Dis/VFS policy. Any discussion of removed rules waits until the roadmap is implemented and tested, only if the author wants it. Keep UI/resource integrity and VM memory checks distinct. See [development notes](DEFERRED_FILE_POLICY.md).

### Paired resource routing (author clarification, 2026-12-31)

When DisVM is connected, DisVM/VFS is the authority for all guest file operations and for microphone capture, sound output, camera capture. The updated author direction selects keyboard, mouse and touch directly in FlashVM by default, optionally via DisVM. A physical terminal can host device providers and presentation surfaces, but its local devices are not an implicit alternative resource source. The program-facing AIR, AVM1 and AVM2 methods are adapters; do not create a second OS/device or permission infrastructure. Adapter-defined framing must reuse the existing StyxRPC/VFS service contract or be explicitly negotiated through that service. No invented fixed device paths, alternate native transport, or silent fallback after rejection, withdrawal or disconnection. Standalone FlashVM retains independent host adapters.

| Route | Current evidence and remaining work |
| --- | --- |
| File operations and resource reads | [Mounted fs and Channel](STYX_RPC_FILESYSTEM_MOUNT.md), [paired Loader streams](STYX_RPC_PLAYER.md), [DisVM I/O model](../../disVM/runtime/FLASHVM-IO-MODES.md). Test all AIR File/FileStream/FileReference and AVM1/AVM2 data/media loaders against conflicting local/provider paths, including workers, and cover remaining missing adapters. |
| Microphone, sound, camera | Reuse the current capture/PCM/frame/mixer C boundaries. Audit existing DisVM device providers, capability and stream negotiation; bind capture and playback to the selected VFS endpoints. Verify effective permission, partial frames, flush/stop, disconnect and backpressure. Do not equate host-only camera/SDL/ALSA tests with paired device support. |
| Keyboard, mouse and touch | Reuse existing [paired input messages](STYX_RPC_HOST_INPUT.md) and DisVM event routing. [Selectable authority](STYX_RPC_PLAYER_INPUT.md#select-the-input-route): direct FlashVM by default; DisVM VFS delivery when selected. [Filter DisVM records by kind](STYX_RPC_PLAYER_INPUT.md#filter-disvm-input). Independent per-kind source selection remains open. Test duplicate/stale events, device removal, focus, and disconnect; autonomous window rendering remains a host responsibility. |
| Acceptance | For each route test standalone and paired modes independently, local and remote provider placements, absent/refused/disconnected device, cancellation, unchanged standalone behavior, and original SWF examples in interpreter and JIT. Physical device acceptance stays open until measured. |

**0.2979 · R54.** Revalidated [paired input acceptance](STYX_RPC_PLAYER_INPUT.md#test-route-switching) with a source-built native terminal SDK, DisVM and Limbo compiler, Linux x64 and the headless and SDL dummy paths. All six interpreter/JIT AVM2 input, route-switching and window-route cases passed, including five successive runs each. The supervisors now report peer diagnostics on early startup failures; the native launch SDK is an explicit prerequisite. This is not physical device acceptance, per-kind routing or full IME/gesture support.

**0.2960 · R54.** [Selectable input authority](STYX_RPC_PLAYER_INPUT.md#select-the-input-route): FlashVM by default, DisVM by explicit selection, granted paths, `.state` commands/snapshot, paused handover, worker/SDL/VM queue retirement and held button/contact cancellation. Real DisVM and SDL dummy interpreter/JIT round trips including restored native input and orphan release suppression. Independent device routes, filtering, physical devices, other platforms, IME/gestures remain open.

**0.2958 · R54.** [Real AVM2 input through DisVM](STYX_RPC_PLAYER_INPUT.md#real-avm2-process-test): source-built SWF 11, separate DVI1 terminal, mounted font, typed keyboard/mouse/touch and committed UTF-8 callbacks, vetoed text, bounded contacts, retained mode, cancellation for middle press and raw contacts, no orphan releases or false clicks. Actual interpreter/JIT checks; physical devices, SDL-to-AVM2 window path, legacy IDE hostInput and IME/gestures remain open.

**0.2957 · R54.** [Paired window terminal](STYX_RPC_TERMINAL_INPUT.md): explicit input publication with a separate FD and DisVM mount, unbound source before movie, epoch reset, affine stage coordinates and no local fallback. Real DisVM and SDL dummy, AVM1 interpreter/JIT, authored-origin and denied-grant checks. 38 media and 11 paired regression tests pass. Legacy IDE hostInput, physical acceptance, IME/gestures and AVM2 remain open.

**0.2955 · R54.** [Focused SDL2 input provider](../../disVM/native/media/SDL_INPUT.md): selected window, keyboard, mouse, committed UTF-8, touch, focus RESET, revocable DVI1 FIFO. Mounted Styx, DisVM interpreter/JIT and FlashVM AVM1 tests; guard against cross-release of primary presses. Paired player/IDE event loop wiring, physical acceptance on all platforms, IME composition and gestures remain open.

**0.2952 · R54.** [Linux evdev input provider](../../disVM/native/media/EVDEV.md): explicit paths, bounded aggregate keyboard/relative pointer, cancellable poll/read, report coalescing, vertical wheel, terminal sync-loss refusal, no native fallback. Native-record pipe tests through real Styx, DisVM interpreter/JIT and FlashVM AVM1. Physical Linux acceptance, native Windows/macOS/Android, touch/layout/IME and old terminal migration still open.

**0.2951 · R54.** [Input through DisVM VFS](STYX_RPC_PLAYER_INPUT.md): DVI1 ordinary input/inputctl, strict codec, partial reads, cancellation, FIFO without loss, movie-generation-fenced owner, no local fallback with explicit grant. DisVM interpreter/JIT and AVM1. Legacy terminal migration, physical drivers, IME/gestures and complete AVM2 acceptance remain open.

**0.2949 · R54.** [Camera through DisVM VFS](STYX_RPC_PLAYER_CAMERA.md): fixed RGBA8, ordinary camera/cameractl files, exact offsets, cancellation and re-admission, bounded complete-frame exchange, pause and movie replacement. Shared Linux V4L2/YUYV backend without VM in separate provider. Real AVM1 and mounted DisVM interpreter/JIT, format refusal. Hardware, other platforms, dynamic modes/timestamps and scoped AVM2 remain open.

**0.2947 · R54.** [Paired microphone re-admission and monitoring](STYX_RPC_PLAYER_MICROPHONE.md): bounded ordinary PCM open/clunk, optional one-byte retirement observation on the existing ctl, demand-driven AVM1 setLoopBack through DQP1, equal-rate channel conversion emits the exact last available frame. Real separate-process capture/output, pause/reopen, delayed Topen cancellation, retirement timeout, and mounted DisVM interpreter/JIT checks. Physical AEC/reference clock, scoped AVM2, camera and platform acceptance remain open.

**0.2946 · R54.** [Canonical root SWF timeline sound](STYX_RPC_PLAYER_AUDIO.md): explicitly retained root frame PCM only with the paired player queue grant, reuse of timeline mixing and seek/holds, strict/mute defaults retained, invalid movie replacement preserves current generation. Physical A/V clock, compressed-stream acceptance and platform/device verification remain open. A retirement race was also fixed: opened queue clunk completes its bounded worker attempt before replacement, without detached cleanup.

**0.2945 · R54.** [Child MovieClip timeline sound through DisVM](STYX_RPC_PLAYER_AUDIO.md): retained entered-frame PCM, contiguous append and imported seek/preroll, pause/seek/detach/StopSounds, bounded pinned clip table; controller and real Styx/DisVM PCM-tree tests in interpreter/JIT. Root timeline audio, mixed tails, physical playback clock and platform acceptance remain open.

**0.2943 · R54.** [Progressive Sound PCM through DisVM](STYX_RPC_PLAYER_AUDIO.md): bounded START/APPEND/seal, compaction, starvation/refill, per-voice confirmed FIFO completion even with unrelated voices. Root/child timeline streams, paired producer-specific acceptance and physical playback clocks remain open.

**0.2941 · R54.** [ActionScript Sound through DisVM](STYX_RPC_PLAYER_AUDIO.md): finite linked voices and PCM, mixer controls, 64 completion tickets, confirmed software-FIFO dequeue. StopSounds cancels old tickets. AVM1 method test and end-to-end SWF → worker → DisVM PCM tree pass in interpreter/JIT; progressive/timeline streams, selective tails and physical clocks remain open.

**0.2940 · R54.** [Paired player event sound](STYX_RPC_PLAYER_AUDIO.md): explicit DQP1 grant, real mixer, PCM retained until acknowledgement, pause/StopSounds, exact-fid retirement before new open. Real-SWF owner test (interpreter/JIT) and all 21 DisVM media tests pass. Linked Sound, timeline streams, per-ID queued tails, exact clocks and platform acceptance remain open.

**0.2939 · R54.** [DQP1 worker](STYX_RPC_PCM_QUEUE_WORKER.md): one copied operation without owner I/O; consume its acknowledged result separately from admission, clean full-queue refusal, sticky failure and disconnect. 21 Linux media tests pass, including the actual SDL2 dummy provider through mounted Limbo interpreter/JIT. Five DQP1 wire tests pass with ASan/UBSan (LeakSanitizer unavailable in this environment). Automatic SWF mixer and physical clock remain open.

**0.2938 · R54.** [DQP1](STYX_RPC_PCM_QUEUE.md): controllable PCM FIFO on one RDWR fid, actual software queue snapshot, acknowledged pause/resume/clear, atomic staging/commit and full-queue refusal. Legacy audio/audioctl unchanged; OSS does not advertise DQP1. 16 Linux media tests pass, including the C client, real Styx, mounted Limbo interpreter/JIT and pinned SDL2 dummy. Next: worker and SWF mixer integration, physical presentation clock, Sys.pread/pwrite and platform acceptance. No paired local device fallback.

**0.2935 · R54.** [Asynchronous PCM output](STYX_RPC_PCM_ASYNC.md): bounded copied transport queue, existing [FVM_MediaOutput](../include/flashvm/multimedia.h#L80) callbacks, sticky refusal/error, cancellable exact fid and acknowledgement status. Eleven Linux media tests pass including backpressure, terminal write error and disconnect. Physical device queue/presentation clock, pause/clear and automatic SWF mixer integration are still open.

**0.2934 · R54.** [Paired player microphone](STYX_RPC_PLAYER_MICROPHONE.md): explicit delegated paths, demand-driven cancellable reader, continuous mono conversion, bounded queue and movie-generation retirement. Eight native media tests (including the real-wire capture/overrun and deterministic owner lifecycle tests) pass on Linux. Remote mixer/output queue, scoped AVM2 capture, camera, input routing and physical acceptance remain open.

**0.2933 · R54.** [Explicit FlashVM PCM adapter over DisVM VFS](STYX_RPC_PCM.md): C89 header, exact format and selected path validation, native S16, existing media-output table, cancellation and fid retirement without replay. Six Linux tests pass including the real StyxRPC C-adapter test. Automatic paired player I/O worker, mixer/microphone integration and physical acceptance remain open.

**0.2932 · R54.** [DisVM PCM provider and Inferno driver audit](../../disVM/native/media/README.md): ordinary cancellable `audio`/`audioctl` tree, Linux OSS interface and bundled SDL2 for Windows/Linux/macOS/Android. Five Linux tests pass (stream, real StyxRPC, pinned SDL dummy, mounted Limbo interpreter/JIT). The native runtime is still Linux64; actual devices and non-Linux builds are not accepted yet. Bind the FlashVM mixer/microphone to explicit authorized endpoints next, then camera and native input; do not open local devices in the paired player. Preserve all standalone paths.

**0.2929 · R54.** The paired task setup installs an exclusive root for ordinary `fs` and file `Channel` operations, not just `vfs` and `os`; worker-mounted file and directory requests use the existing cancellable StyxRPC calls. AS2 binds `fs` in the worker instead of capturing the native owner object; retained file channels are retired at worker teardown. See [worker filesystem routing](R54_DISVM_WORKER_FILES.md).

Audit existing services first, retain independent C89 APIs and use them from both AVM paths. Use FFmpeg or system codecs under their actual build/license capabilities; distinguish container, codec, hardware acceleration and device support. Physical GPU/audio/camera/IME/mobile tests remain separate from software/emulator results. AIR SDK updates such as GTK3, FFmpeg or platform webview changes are implementation observations, not new SWF tags.

## R55: native extensions, contexts and DisVM

0.2975: [FRENewObject](FRENEWOBJECT.md) creates built-in Object and sparse/packed Array without guest execution. General class construction, method dispatch and foreign SDK ABI remain open.

0.2987: [ByteArray construction](FRENEWOBJECT.md) and [native properties](FRESETOBJECTPROPERTY.md): allocate, bounded resize, fill via FRE and set cursor, endian and AMF encoding without guest execution. General method dispatch, arbitrary classes, ExtensionContext and foreign SDK ABI remain open.

0.2990: [BitmapData construction](FRENEWOBJECT.md) with exact primitive arguments and common RGBA storage; both VM modes, roots, partial write and budget boundary. Arbitrary classes, method dispatch and foreign SDK ABI remain open.

The initial local [function table v1](NATIVE_API.md) reuses existing C API addresses. [Host-local loader](AIR_RUNTIME.md#native-module-loader) supports tracked registrations in one context. 0.2874: [Native module owner teardown](AIR_RUNTIME.md#native-module-owner-teardown); explicit close after owner teardown and independent loads of one library. ANE/FRE and remote contexts remain open. The [v2 table](AIR_RUNTIME.md#native-leases) preserves v1 and adds per-registration revocation. [Batch revocation and a Linux unload test](AIR_RUNTIME.md#native-group). [Worker lifetime and cancellation](AIR_RUNTIME.md#native-workers). [0.2866: Negotiated local native table v3](AIR_RUNTIME.md#native-table-v3).


0.2877: [Calling explicitly passed native module functions from AVM2](AIR_RUNTIME.md#native-module-avm2).

0.2880: [Native lease callbacks for Array and Vector](AIR_RUNTIME.md#native-module-collections).

0.2882: [AVM2 event delivery to native lease Functions](AIR_RUNTIME.md#native-module-events).

0.2883: [AS3 timers with native lease Functions](AIR_RUNTIME.md#native-module-timers).

0.2885: [Native lease callbacks for String.replace](AIR_RUNTIME.md#native-module-replace).

0.2895 — [One AS3 button with interchangeable C and DisVM handlers](../examples/embedding/lease_button/README.md). Source-built SWF, real DSO, DisVM, handler replacement and revocation: a click-driven lesson in both VM modes.

0.2889 — [Private Functions from local and DisVM modules](AIR_RUNTIME.md#native-private).

### Existing foundation (reuse, not replacement)

- [C callback API](EXTENDING_API.md), [value.h](../include/flashvm/value.h), [embedding API](EMBEDDING_API.md): [FVM_NativeFunction](../include/flashvm/value.h#L41), [FVM_Context](../src/core/runtime.hpp#L382), [FVM_Value](../include/flashvm/value.h#L26), [fvm_register_function](../include/flashvm/value.h#L153), rooted registration and [fvm_call](../include/flashvm/value.h#L204). Audit current code/tests rather than treating older prototype prose as the entire implementation.
- [ActionScript extensions](ACTIONSCRIPT_EXTENSIONS.md), [extensions.h](../include/flashvm/extensions.h): installed namespaces, GC, worker-specific contexts, mutexes, channels, cancellation, serialization and leases. Preserve ownership rules and [GC contract](GC_COMPLETION.md).
- [Live Dis calls](STYX_RPC_LIVE_DIS.md), [typed values](STYX_RPC_VALUE_TYPES.md), [channels](STYX_RPC_CHANNELS.md), [hybrid tables](STYX_RPC_HYBRID.md), [independent C SDK](../../lib/styxrpc/README.md), [DisVM](../../disVM/README.md): reuse module discovery/load/call/unload, generation lifetimes, graph/reference/channel transport and reverse service calls. The existing native-cell Dis library mechanism is not a new ANE packaging requirement.

### Lua-like C ABI direction

Keep existing C callback shape and portable C89 public headers (core C++98). A small versioned function-table/registration adapter, if required by the audit, extends the existing API without breaking source or binary compatibility; use size/version negotiation, explicit ABI/architecture checks and capability discovery. C extensions should be as easy to register as ordinary callbacks; do not require ANE, XML, ZIP, generated stubs or a new stack ABI. Audit dynamic loading, rooted values, per-context registration, teardown and export visibility; add only missing pieces. C++ exceptions never cross C ABI boundaries. In-process native code is trusted, not sandboxed merely by having an opaque context.

The caller context is opaque to the extension; a local [FVM_Context](../src/core/runtime.hpp#L382) pointer is valid only in its owning address space and under its ownership contract. For a different thread, process or machine, pass an opaque local proxy/capability representing caller identity, session, generation and authorized operations, never serialize a raw pointer. A context reference may route through the existing transport to its owner. Keep local direct calls fast; route foreign calls via the existing queues/DisVM/StyxRPC/UniBus where appropriate. Preserve copied vs live-reference/channel semantics; distinguish delivery failure from remote execution failure, and do not retry side effects implicitly.

Specify retain/release or equivalent existing lease operation, cancellation, deadlines, request IDs, bounded arguments/results, authentication and authorization for remote sessions, revocation on shutdown/disconnect, stale generation detection and explicit error mapping. Marshal VM operations to owner thread, root any queued managed values, avoid holding rendering/GC locks across remote waits, and guard reentrancy. Do not invent final public symbol names or wire IDs before auditing existing contracts. The same semantics apply to interpreter and JIT.

### ANE/FRE compatibility adapter

**0.2897:** [Read the XML descriptor from ANE](FVM_ANE_READ_DESCRIPTOR.md) without granting execution. Remaining adapter work below is open.

**0.2898:** [Select exact platform in the limited XML subset](FVM_ANE_SELECT_PLATFORM.md); full descriptor compatibility and FRE loading remain open.

**0.2899** · [R55 · Read the selected ANE libraries](FVM_ANE_READ_LIBRARY.md). The host matches an ID and platform against the descriptor in the same archive, then obtains the ActionScript library or native image. SWF inspection checks the AVM2 profile and ABC. ELF64 and PE checks cover header structure and target architecture. Success does not establish trust, exports or FRE compatibility.

**0.2901** · [R55 · FRE callbacks and revocable functions](FRE_ADAPTER.md). The host supplies trusted code directly. Initializers, named tables and finalizers integrate with existing Function objects. Number, Boolean, String, null and native context data are available. ExtensionContext binding, events, ByteArray and BitmapData locking and loading foreign ABIs remain open.

**0.2902** · [R55 · Retain ActionScript values across FRE calls](FRE_ADAPTER.md#script-data). Each context keeps a private copy of one primitive. Each callback receives a fresh token, including the finalizer after VM teardown. The native pointer is independent. Objects and arrays remain unsupported.

**0.2903** · [R55 · Asynchronous FRE events for AVM2](FRE_ADAPTER.md#status). An extension thread posts two UTF-8 strings using a token. The owner reads an event in C or delivers it as an AVM2 StatusEvent. The host chooses the dispatcher. ExtensionContext class binding and automatic AIR event pumping remain open.

**0.2904** · [R55 · Exact 32-bit integers in FRE](FRE_ADAPTER.md#integers). FlashVM stores integers as Number and preserves all 32 bits. Reads also accept Boolean as 0 or 1. A fraction, NaN, infinity or an out-of-range value is rejected without changing the result.

ANE is an external AIR archive carrying ActionScript library definitions and platform implementations/resources; FRE is its native API. Import ANE metadata, match platform/architecture/ABI, select the supported implementation and bind to the existing native callback/host service machinery. Handle ExtensionContext.createExtensionContext, call, dispose, context/actionscript data and async status events; evaluate FRE initializer/finalizer, function tables, object/value conversions, ByteArray/bitmap locking, owner-thread constraints and error mapping against SDK headers. For AIR 50+ assess ExtensionContext.loadExtension separately. Prevent archive traversal, unbounded decompression, duplicate or untrusted native modules and ABI mismatch; no automatic execution on document open. In-process native crashes are not confined; isolated routes are a FlashVM option, not claimed stock FRE semantics. Record OS-specific ANEs that cannot work and do not promise arbitrary binary compatibility.

**Author-defined multi-implementation cellular extension format: open.** Preserve any existing format/mechanism and do not specify a replacement container, metadata schema, XML manifest or filename extension until the author supplies the description. ANE parsing is restricted to that compatibility adapter; it does not define the native FlashVM package format.

## Acceptance G8

R48/G7 remains the independent Player 32 gate; R55/G8 adds the AIR scope. Run version/profile boundary and malformed-input tests, per-feature documented API tests, original applications, actual interpreter and native JIT paths, source debugging, and native-extension local/direct, worker, subprocess and two-machine scenarios with real DisVM service calls in both directions. Check context teardown/revocation, remote failure, cancellation, timeouts, stale generations, GC roots, version mismatch, ANE lifecycle and explicit unsupported platform behavior. A mock or loopback is not proof of two-machine or physical-device support. Record omissions and constraints in the [ledger](SWF_HOST_LIMITS.md); author approval is required for exclusions, including any scope dependent on the still-open cellular format. Update RU/EN API docs, fixtures, editable examples and global IDE help/catalog/full-text search at each series. No unsupported capability is silently advertised.

## Sources

- [AIR SDK 33.1.1.300 release notes](https://airsdk.harman.com/api/versions/33.1.1.300/release-notes/Release_Notes_AIR_SDK_33.1.1.300.pdf)
- [AIR SDK 50.0.1.1 release notes, section 1.1](https://airsdk.harman.com/api/versions/50.0.1.1/release-notes/Release_Notes_AIR_SDK_50.0.1.1.pdf)
- [AIR AS3 API additions by version](https://airsdk.dev/reference/actionscript/3.0/whatsnew.html)
- [AS3 float / ABC 47.16](https://airsdk.dev/reference/actionscript/3.0/float.html) · [Operators](https://airsdk.dev/reference/actionscript/3.0/operators.html)
- [AIR encryption](https://airsdk.dev/docs/tools/building/encryption)
- [AIR native extensions](https://airsdk.dev/docs/building/using-native-extensions) · [ExtensionContext](https://airsdk.dev/reference/actionscript/3.0/flash/external/ExtensionContext.html)
- [AIR SDK distributions and release notes](https://airsdk.harman.com/) · [AIR 51.2 release](https://airsdk.dev/news/2025/04/17/air-release) · [AIR 51.4 release](https://airsdk.dev/news/2026/09/23/release-51.4.1.1)

These are scope and evidence sources, not a complete future conformance catalog. Pin exact SDK, header and fixture provenance as work proceeds.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_call` | function | [include/flashvm/value.h:204](../include/flashvm/value.h#L204) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_MediaOutput` | struct | [include/flashvm/multimedia.h:80](../include/flashvm/multimedia.h#L80) |
| `FVM_NativeFunction` | callback typedef | [include/flashvm/value.h:41](../include/flashvm/value.h#L41) |
| `fvm_register_function` | function | [include/flashvm/value.h:153](../include/flashvm/value.h#L153) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
