# FlashVM C89/C++98 API index

**0.3189 · R55.** [Register a native FRE status wake](FVM_FRE_EXTENSION_STATUS_NOTIFY.md) · [Read the number of pending status events](FVM_FRE_EXTENSION_STATUS_PENDING.md).

**0.3113 · AIR 50/51.** [ExtensionContext.getExtensionInfo and ExtensionInfo.load](AIR_EXTENSION_INFO.md) expose registration status, descriptor text and on-demand activation. For translations the first nonempty XML entry in document order wins.

**0.3111 · AIR 50/51.** For activation via `ExtensionContext.loadExtension(id, null)` the host can register a [verified ANE](FVM_FRE_EXTENSION_DEFER_ANE.md) or [FRE callbacks](FVM_FRE_EXTENSION_DEFER.md) ahead of time. Before activation createExtensionContext returns null and [fvm_fre_context_create](../include/flashvm/fre.h#L101) returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

[fvm_fre_extension_publish](FVM_FRE_EXTENSION_PUBLISH.md) makes a trusted factory available to AIR code in one VM.

[fvm_fre_context_object](FVM_FRE_CONTEXT_OBJECT.md) · [fvm_fre_context_dispatcher](FVM_FRE_CONTEXT_DISPATCHER.md)

[fvm_fre_extension_open_ane](FVM_FRE_EXTENSION_OPEN_ANE.md) binds the verified ANE library pair to host callbacks.

[StyxTerminal.previewModelGLB](STYX_TERMINAL_PREVIEW_MODEL_GLB.md) opens both static scenes and skinned meshes.

[GLB in the IDE with StyxTerminal.previewGLB](STYX_TERMINAL_PREVIEW_GLB.md)

[BitmapData.drawModelWire3D](AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.md)

[Direct 3D output into a shared GLES3 texture](MODEL_TEXTURE.md)

[FRECallObjectMethod: native ByteArray operations](FRECALLOBJECTMETHOD.md)

[fvm_bitmap_set_model_glb](FVM_BITMAP_SET_MODEL_GLB.md)

[PCM through DisVM VFS](STYX_RPC_PCM.md) · [open](FVM_STYXRPC_PCM_OPEN.md) · [recv](FVM_STYXRPC_PCM_RECV.md) · [send](FVM_STYXRPC_PCM_SEND.md) · [output](FVM_STYXRPC_PCM_OUTPUT.md) · [close](FVM_STYXRPC_PCM_CLOSE.md)

[Controllable paired PCM queue](STYX_RPC_PCM_QUEUE.md) · [Command worker](STYX_RPC_PCM_QUEUE_WORKER.md)

[Asynchronous PCM output](STYX_RPC_PCM_ASYNC.md) · [start](FVM_STYXRPC_PCM_ASYNC_START.md) · [output](FVM_STYXRPC_PCM_ASYNC_OUTPUT.md) · [status](FVM_STYXRPC_PCM_ASYNC_STATUS.md) · [destroy](FVM_STYXRPC_PCM_ASYNC_DESTROY.md)


[BitmapData.drawMesh3D](AVM2_BITMAPDATA_DRAW_MESH_3D.md) · [BitmapData.setModel3D](AVM2_BITMAPDATA_SET_MODEL_3D.md) · [BitmapData.setSmdSkin3D](AVM2_BITMAPDATA_SET_SMD_SKIN_3D.md) · [BitmapData.drawModel3D](AVM2_BITMAPDATA_DRAW_MODEL_3D.md) · [fvm_stage3d_mesh_renderer_info](FVM_STAGE3D_MESH_RENDERER_INFO.md)

[FREAcquireByteArray](FREACQUIREBYTEARRAY.md) · [FREReleaseByteArray](FRERELEASEBYTEARRAY.md)

[FREAcquireBitmapData](FREACQUIREBITMAPDATA.md) · [FREAcquireBitmapData2](FREACQUIREBITMAPDATA2.md) · [FREInvalidateBitmapDataRect](FREINVALIDATEBITMAPDATARECT.md) · [FREReleaseBitmapData](FRERELEASEBITMAPDATA.md)

[FREGetArrayLength](FREGETARRAYLENGTH.md) · [FREGetArrayElementAt](FREGETARRAYELEMENTAT.md) · [FRESetArrayLength](FRESETARRAYLENGTH.md) · [FRESetArrayElementAt](FRESETARRAYELEMENTAT.md)

[FRENewObject](FRENEWOBJECT.md) · [FREGetObjectProperty](FREGETOBJECTPROPERTY.md) · [FRESetObjectProperty](FRESETOBJECTPROPERTY.md)

[Runtime provider probe and live switching](STAGE3D_RUNTIME_RENDERERS.md).

[R17 · Automatic GPU selection and Stage3D checks](STAGE3D_GLES.md) · [fvm_stage3d_set_renderer](FVM_STAGE3D_SET_RENDERER.md) · [fvm_stage3d_renderer_info](FVM_STAGE3D_RENDERER_INFO.md)

[R55 · Exact 32-bit integers in FRE](FRE_ADAPTER.md#integers) · [FREGetObjectAsInt32](FREGETOBJECTASINT32.md) · [FRENewObjectFromInt32](FRENEWOBJECTFROMINT32.md) · [FREGetObjectAsUint32](FREGETOBJECTASUINT32.md) · [FRENewObjectFromUint32](FRENEWOBJECTFROMUINT32.md)

[R55 · Asynchronous FRE events for AVM2](FRE_ADAPTER.md#status) · [FREDispatchStatusEventAsync](FREDISPATCHSTATUSEVENTASYNC.md) · [fvm_fre_context_poll_status](FVM_FRE_CONTEXT_POLL_STATUS.md) · [fvm_fre_context_dispatch_status](FVM_FRE_CONTEXT_DISPATCH_STATUS.md)

[R55 · Retain ActionScript values across FRE calls](FRE_ADAPTER.md#script-data) · [FRESetContextActionScriptData](FRESETCONTEXTACTIONSCRIPTDATA.md) · [FREGetContextActionScriptData](FREGETCONTEXTACTIONSCRIPTDATA.md)

[R55 · FRE callbacks and revocable functions](FRE_ADAPTER.md)

[fvm_fre_extension_open](FVM_FRE_EXTENSION_OPEN.md) · [fvm_fre_context_create](FVM_FRE_CONTEXT_CREATE.md) · [fvm_fre_context_function](FVM_FRE_CONTEXT_FUNCTION.md) · [fvm_fre_context_dispose](FVM_FRE_CONTEXT_DISPOSE.md) · [fvm_fre_extension_close](FVM_FRE_EXTENSION_CLOSE.md) · [FREGetContextNativeData](FREGETCONTEXTNATIVEDATA.md) · [FRESetContextNativeData](FRESETCONTEXTNATIVEDATA.md) · [FREGetObjectType](FREGETOBJECTTYPE.md) · [FREGetObjectAsDouble](FREGETOBJECTASDOUBLE.md) · [FRENewObjectFromDouble](FRENEWOBJECTFROMDOUBLE.md) · [FREGetObjectAsBool](FREGETOBJECTASBOOL.md) · [FRENewObjectFromBool](FRENEWOBJECTFROMBOOL.md) · [FREGetObjectAsUTF8](FREGETOBJECTASUTF8.md) · [FRENewObjectFromUTF8](FRENEWOBJECTFROMUTF8.md)

[GLB surface and five PBR maps](../../common/modelio/doc/modelio_gltf_decode_surface.md). The caller owns the mesh and borrows embedded images from the GLB. TEXCOORD_0 is supported. Pixel decoding and rendering remain open.

[R55 · Read the selected ANE libraries](FVM_ANE_READ_LIBRARY.md).

[R55: Select ANE platform metadata](FVM_ANE_SELECT_PLATFORM.md).

[R55: Read the ANE XML descriptor](FVM_ANE_READ_DESCRIPTOR.md).

[One AS3 button with interchangeable C and DisVM handlers](../examples/embedding/lease_button/README.md) — Source-built SWF, real DSO, DisVM, handler replacement and revocation: a click-driven lesson in both VM modes.

[Borrowed embedded GLB image bytes](../../common/modelio/doc/modelio_gltf_view_image.md) — PNG/JPEG declared type and bounded BIN range; no URI resolution or pixel decoding.

[Private Functions from local and DisVM modules](AIR_RUNTIME.md#native-private)

[fvm_native_lease_create](FVM_NATIVE_LEASE_CREATE.md) · [fvm_native_module_function](FVM_NATIVE_MODULE_FUNCTION.md) · [fvm_styxrpc_module_lease](FVM_STYXRPC_MODULE_LEASE.md) · [fvm_styxrpc_module_unload](FVM_STYXRPC_MODULE_UNLOAD.md)

[Native lease callbacks for String.replace](AIR_RUNTIME.md#native-module-replace).

[GLB texture and sampler metadata](../../common/modelio/doc/modelio_gltf_decode_texture.md).

[AS3 timers with native lease Functions](AIR_RUNTIME.md#native-module-timers).

[AVM2 event delivery to native lease Functions](AIR_RUNTIME.md#native-module-events).

[Native lease callbacks for Array and Vector](AIR_RUNTIME.md#native-module-collections).

[Core GLB PBR material metadata](../../common/modelio/doc/modelio_gltf_decode_material.md).

[Calling explicitly passed native module functions from AVM2](AIR_RUNTIME.md#native-module-avm2).

[GLB cameras and projection matrices](../../common/modelio/doc/modelio_gltf_decode_camera.md) · [modelio_gltf_camera_projection](../../common/modelio/doc/modelio_gltf_camera_projection.md).

[Native module owner teardown](AIR_RUNTIME.md#native-module-owner-teardown).

[R55: Local native C module loader](AIR_RUNTIME.md#native-module-loader).

[R53: AIR 51 String, Array and Vector queries](AIR_RUNTIME.md#air51-sequences).

[R54: AIR PermissionEvent](AIR_RUNTIME.md#permission-event).

[R55: Negotiated local native table v3](AIR_RUNTIME.md#native-table-v3).

[R55: Module lifetime across worker contexts](AIR_RUNTIME.md#native-workers).

[Portable STEPcode complex names](../../external/stepcode/README.md#portable-names).

[R52: AS3 nullish coalescing and conditional member reads](AIR_RUNTIME.md#nullish).

[R55: Revoking a group before module unload](AIR_RUNTIME.md#native-group).

[R54: AIR capture permissions](AIR_RUNTIME.md#capture-access).

[R55: Revoking a native callback](AIR_RUNTIME.md#native-leases).

[R53: AIR 51 ByteArray Base64 and hex](AIR_RUNTIME.md#binary-text).

[R49: Explicit AIR roots for SWF44, SWF50 and SWF51](AIR_RUNTIME.md#roots).

[R44: SWF39–43 in the AS3 toolchain and VM](SWF43_SUBSET.md#targets).

[R39: SWF38 and approved audio output changes](SWF38_SUBSET.md#targets).

[R38: SWF37 and portable vector print pages](SWF37_SUBSET.md#targets).

[R37: SWF36 and capture by movie URL](SWF36_SUBSET.md#targets).

[R36: SWF35 and spherical video metadata](SWF35_SUBSET.md#targets).

[R35: SWF34, FP23 and local AVM2 policy](SWF34_SUBSET.md#targets).

[R34: SWF32–33, GPU memory and Loader recovery](SWF33_SUBSET.md#targets).

[R32: SWF31, FP20 and StageVideo orientation](SWF31_SUBSET.md#targets).

[R31: SWF30 and FP19 collection edits](SWF30_SUBSET.md#targets).

[R30: Stage3D pixel density and browser zoom](SWF29_SUBSET.md#scale).

[R30: SWF29 and raw ATF v3](SWF29_SUBSET.md#targets).

[R29: SWF28, FP17 and historical SDK comparison](SWF28_SUBSET.md#targets).

[R28: Standard Constrained on the CPU](SWF27_SUBSET.md#limited).

[R28: SWF27 toolchain and FP16 ceiling](SWF27_SUBSET.md#targets).

[R27: Stage zoom and device coordinates](SWF26_SUBSET.md#zoom).

[R27: FP15 texture clear and D24S8 reuse](SWF26_SUBSET.md#preserve).

[R27: SWF26 targets and FP15 caller profiles](SWF26_SUBSET.md#targets).

[R26: SWF25 Standard multiple render targets](GRAPHICS_AGAL2.md#guest-mrt-02831).

[R26: Guest RGBA16F textures and SWF25 draw](GRAPHICS_AGAL2.md#guest-half-02829).

[R26: SWF25 Standard CPU opt-in and guest AGAL2](GRAPHICS_AGAL2.md#guest-standard-02828).

[R26: Multisampled MRT and per-output blending](GRAPHICS_AGAL2.md#mrt-msaa-02827).

[R26: Scoped and multisampled RGBA16F targets](GRAPHICS_AGAL2.md#half-scope-02826).

[R26: RGBA16F blending](GRAPHICS_AGAL2.md#half-blend-02825).

[R26: Mixed RGBA16F native MRT](GRAPHICS_AGAL2.md#rgba16f-mrt-02823).

[R26: Native RGBA16F storage and sampling](GRAPHICS_AGAL2.md#rgba16f-storage-02822).

[fvm_graphics_texture_layout_half](FVM_GRAPHICS_TEXTURE_LAYOUT_HALF.md) · [fvm_graphics_texture_upload_half](FVM_GRAPHICS_TEXTURE_UPLOAD_HALF.md) · [fvm_graphics_texture_read_half](FVM_GRAPHICS_TEXTURE_READ_HALF.md).

[R26: Converged flow mip sampling](GRAPHICS_AGAL2.md#converged-flow-mip-02821).

[R26: Same-sample derivative quads with MSAA](GRAPHICS_AGAL2.md#derivative-msaa-02818).

[R26: Atomic CPU multi-target raster](GRAPHICS_AGAL2.md#mrt-draw-02817).

[R26: Complete MRT fragment results](GRAPHICS_AGAL2.md#mrt-results-02816).

[R26: Programmable AGAL2 fragment depth](GRAPHICS_AGAL2.md#fragment-depth-02815).

[R26: Discard after quad dependencies](GRAPHICS_AGAL2.md#derivative-kill-02814).

[R26: Derivatives after reconverged AGAL2 flow](GRAPHICS_AGAL2.md#derivative-reconvergence-02813).

[R26: Aligned implicit mip in derivative quads](GRAPHICS_AGAL2.md#derivative-mip-02812).

[R26: Non-mip texture derivatives](GRAPHICS_AGAL2.md#derivative-textures-02811).

[R26: Aligned fragment derivatives](GRAPHICS_AGAL2.md#derivatives-02810).

[R26: Non-mip TEX in AGAL2 structured flow](GRAPHICS_AGAL2.md#flow-tex-02808).

[R26: AGAL2 bounded CPU shader visits](GRAPHICS_AGAL2.md#draw-work-02807).

[fvm_graphics_texture_bind2](FVM_GRAPHICS_TEXTURE_BIND2.md) · [fvm_graphics_texture_get_bound2](FVM_GRAPHICS_TEXTURE_GET_BOUND2.md) · [fvm_graphics_program_sampler2](FVM_GRAPHICS_PROGRAM_SAMPLER2.md) · [fvm_graphics_program_sampler_encoding2](FVM_GRAPHICS_PROGRAM_SAMPLER_ENCODING2.md) · [fvm_graphics_program_set_sampler_state2](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE2.md) · [fvm_graphics_program_get_sampler_state2](FVM_GRAPHICS_PROGRAM_GET_SAMPLER_STATE2.md).

[R26: AGAL2 sixteen fragment samplers](GRAPHICS_AGAL2.md#samplers-02806).

[fvm_graphics_program_run2](FVM_GRAPHICS_PROGRAM_RUN2.md) · [fvm_graphics_program_run_bound2](FVM_GRAPHICS_PROGRAM_RUN_BOUND2.md) · [fvm_graphics_program_run_bound_vertex2](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX2.md).
[fvm_graphics_program_run_fragment2](FVM_GRAPHICS_PROGRAM_RUN_FRAGMENT2.md) · [fvm_graphics_program_run_bound_fragment2](FVM_GRAPHICS_PROGRAM_RUN_BOUND_FRAGMENT2.md).
[fvm_graphics_device_draw_triangles_mrt2](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.md).

[R26: AGAL2 ten varying registers and full-record C ABI](GRAPHICS_AGAL2.md#varyings-02804).

[R26: AGAL2 1024-token stages and exact retained storage](GRAPHICS_AGAL2.md#tokens-02802).

[R26: Structured AGAL2 flow](GRAPHICS_AGAL2.md#flow-02801).

[R26: AGAL2 full vertex constant bank](GRAPHICS_AGAL2.md#vc-02800).

[R26: AGAL2 extended fc bank](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS_OPTIONS.md).

[R16: AS3 vertex attribute binding](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.md).

[R16: vertex attributes and AGAL invocation](GRAPHICS_VERTEX.md).

[R16: AS3 program selection and constants](AVM2_STAGE3D_PROGRAMS.md).

[R16: program binding and constant banks](FVM_GRAPHICS_PROGRAM_BIND.md).

[AS3 programs (R14)](AVM2_STAGE3D_PROGRAMS.md).


[Native AGAL1 programs (R14/R15)](GRAPHICS_PROGRAM.md) · [C90 tutorial](../examples/embedding/graphics_program/README.md).


[Native C API table v1 (R55)](NATIVE_API.md) · [C89 tutorial](../examples/extending/native_api/README.md).

[Base64/hex binary text: common C API (R53)](BINARY_TEXT.md) · [C90 tutorial](../examples/embedding/binary_text/README.md).

[RGBA8 texture staging](GRAPHICS_TEXTURE.md). [RGBA8 reference sampler](GRAPHICS_SAMPLER.md). [AGAL tex and slots](GRAPHICS_AGAL_TEXTURE.md). [Native render-to-texture](GRAPHICS_RENDER_TEXTURE.md).

[Graphics provider choices](GRAPHICS_BACKEND_CHOICES.md).
[Graphics source dependency group](../../external/graphics/README.md).

- Graphics device / Графическое устройство: [EN](GRAPHICS_DEVICE.md) / [RU](GRAPHICS_DEVICE.ru.md).
- Graphics device submit / Пакет команд: [EN](FVM_GRAPHICS_DEVICE_SUBMIT.md) / [RU](FVM_GRAPHICS_DEVICE_SUBMIT.ru.md).
- Typed graphics buffers / Типизированные буферы графики: [create](FVM_GRAPHICS_BUFFER_CREATE_TYPED.md) · [info](FVM_GRAPHICS_BUFFER_INFO.md) · [upload](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md).
- Stage3D and Context3D software lifecycle / Жизненный цикл Stage3D: [EN](AVM2_STAGE3D.md) / [RU](AVM2_STAGE3D.ru.md).
- [AS3 geometry buffers](AVM2_STAGE3D_BUFFERS.md).
- [AS3 textures](AVM2_STAGE3D_TEXTURES.md).
- Stage3D host info and readback / Снимки хоста: [info](FVM_STAGE3D_INFO.md) · [readback](FVM_STAGE3D_READBACK.md).
- Graphics pipeline state / Состояние pipeline: [EN](FVM_GRAPHICS_DEVICE_SET_PIPELINE.md) / [RU](FVM_GRAPHICS_DEVICE_SET_PIPELINE.ru.md).
- MovieClip.isPlaying / GraphicsPath.cubicCurveTo: [EN](AVM2_TIMELINE_PATHS.md) / [RU](AVM2_TIMELINE_PATHS.ru.md).
- System.pauseForGCIfCollectionImminent: [EN](AVM2_GC_HINT.md) / [RU](AVM2_GC_HINT.ru.md).
- NetStream.dispose: [EN](AVM2_NET_STREAM_DISPOSE.md) / [RU](AVM2_NET_STREAM_DISPOSE.ru.md).
- DisplayObjectContainer.stopAllMovieClips: [EN](AVM2_STOP_ALL_MOVIE_CLIPS.md) / [RU](AVM2_STOP_ALL_MOVIE_CLIPS.ru.md).
- DisplayObjectContainer.removeChildren: [EN](AVM2_REMOVE_CHILDREN.md) / [RU](AVM2_REMOVE_CHILDREN.ru.md).

- [Dedicated FFT and DMA admission](COMPUTE_PROVIDER.md): [fvm_runtime_create_with_compute](FVM_RUNTIME_CREATE_WITH_COMPUTE.md) · [fvm_runtime_compute_info](FVM_RUNTIME_COMPUTE_INFO.md).

- [Runtime compute acceleration](COMPUTE_ACCELERATION.md): [fvm_runtime_acceleration](FVM_RUNTIME_ACCELERATION.md) · [fvm_runtime_copy_backend](FVM_RUNTIME_COPY_BACKEND.md) · [fvm_runtime_copy_bytes](FVM_RUNTIME_COPY_BYTES.md).

- Linux SWF file window and independent IDE widgets: [EN](LINUX_SWF_FILE_WINDOW.md) / [RU](LINUX_SWF_FILE_WINDOW.ru.md).
- SWF 1–43 and Flash Player 1–32 history: [EN](SWF_HISTORY.md) / [RU](SWF_HISTORY.ru.md).
- SWF 10–51 / FP32 + AIR roadmap (R01–R55): [EN](SWF13_3D_ROADMAP.md) / [RU](SWF13_3D_ROADMAP.ru.md).

[AIR and SWF 44–51: R49–R55, C ABI, DisVM and ANE/FRE](AIR_COMPATIBILITY_ROADMAP.md)
- Limitations and access ledger: [EN](SWF_HOST_LIMITS.md) / [RU](SWF_HOST_LIMITS.ru.md).
- Enhanced microphone, confirmed adapter and owner mailbox: [EN](AVM2_MICROPHONE_ENHANCED.md) / [RU](AVM2_MICROPHONE_ENHANCED.ru.md).
  - [fvm_avm1_microphone_enhanced_init](FVM_AVM1_MICROPHONE_ENHANCED_INIT.md) · [fvm_avm1_microphone_enhanced_adapter](FVM_AVM1_MICROPHONE_ENHANCED_ADAPTER.md) · [fvm_avm1_microphone_enhanced_read](FVM_AVM1_MICROPHONE_ENHANCED_READ.md) · [fvm_avm1_microphone_enhanced_request](FVM_AVM1_MICROPHONE_ENHANCED_REQUEST.md) · [fvm_avm1_microphone_enhanced_take](FVM_AVM1_MICROPHONE_ENHANCED_TAKE.md) · [fvm_avm1_microphone_enhanced_complete](FVM_AVM1_MICROPHONE_ENHANCED_COMPLETE.md) · [fvm_avm1_microphone_enhanced_report_voice](FVM_AVM1_MICROPHONE_ENHANCED_REPORT_VOICE.md).

- Stage3D ATF v2: [EN](AVM2_STAGE3D_ATF_V2.md) / [RU](AVM2_STAGE3D_ATF_V2.ru.md).
- SWF21–24 container / Контейнер: [EN](SWF24_SUBSET.md) / [RU](SWF24_SUBSET.ru.md).
- SWF18–20 container / Контейнер: [EN](SWF20_SUBSET.md) / [RU](SWF20_SUBSET.ru.md).
- Stage3D streamingLevels: [EN](AVM2_STAGE3D_STREAMING.md) / [RU](AVM2_STAGE3D_STREAMING.ru.md).
- RectangleTexture / NPOT: [EN](AVM2_RECTANGLE_TEXTURE.md) / [RU](AVM2_RECTANGLE_TEXTURE.ru.md).
- [fvm_graphics_texture_layout_rectangle](../include/flashvm/graphics_texture.h#L169): [EN](FVM_GRAPHICS_TEXTURE_LAYOUT_RECTANGLE.md) / [RU](FVM_GRAPHICS_TEXTURE_LAYOUT_RECTANGLE.ru.md).
- [fvm_graphics_texture_create_rectangle](../include/flashvm/graphics_texture.h#L171): [EN](FVM_GRAPHICS_TEXTURE_CREATE_RECTANGLE.md) / [RU](FVM_GRAPHICS_TEXTURE_CREATE_RECTANGLE.ru.md).
- [fvm_graphics_texture_is_rectangle](../include/flashvm/graphics_texture.h#L176): [EN](FVM_GRAPHICS_TEXTURE_IS_RECTANGLE.md) / [RU](FVM_GRAPHICS_TEXTURE_IS_RECTANGLE.ru.md).
- Context3DBufferUsage, createVertexBuffer/createIndexBuffer: [EN](AVM2_CONTEXT3D_BUFFER_USAGE.md) / [RU](AVM2_CONTEXT3D_BUFFER_USAGE.ru.md).
- [fvm_graphics_buffer_create_typed_usage](../include/flashvm/graphics_buffer.h#L66): [EN](FVM_GRAPHICS_BUFFER_CREATE_TYPED_USAGE.md) / [RU](FVM_GRAPHICS_BUFFER_CREATE_TYPED_USAGE.ru.md); [fvm_graphics_buffer_usage](../include/flashvm/graphics_buffer.h#L75): [EN](FVM_GRAPHICS_BUFFER_USAGE.md) / [RU](FVM_GRAPHICS_BUFFER_USAGE.ru.md).
- Stage3D.requestContext3DMatchingProfiles, Context3D.profile, Context3DProfile.BASELINE_EXTENDED: [EN](AVM2_STAGE3D_PROFILE_MATCHING.md) / [RU](AVM2_STAGE3D_PROFILE_MATCHING.ru.md).
- Context3DProfile: [EN](AVM2_CONTEXT3D_PROFILE.md) / [RU](AVM2_CONTEXT3D_PROFILE.ru.md).
- Native ByteArray consumers: [EN](AVM2_BYTE_ARRAY_NATIVE_CONSUMERS.md) / [RU](AVM2_BYTE_ARRAY_NATIVE_CONSUMERS.ru.md).
- Shared ByteArray codecs: [EN](AVM2_BYTE_ARRAY_SHARED_CODECS.md) / [RU](AVM2_BYTE_ARRAY_SHARED_CODECS.ru.md).
- ByteArray.shareable: [EN](AVM2_BYTE_ARRAY_SHAREABLE.md) / [RU](AVM2_BYTE_ARRAY_SHAREABLE.ru.md).
- ByteArray CAS: [EN](AVM2_BYTE_ARRAY_ATOMIC.md) / [RU](AVM2_BYTE_ARRAY_ATOMIC.ru.md).
- Mutex / Condition: [EN](AVM2_STANDARD_SYNC.md) / [RU](AVM2_STANDARD_SYNC.ru.md).
- MessageChannel / Каналы сообщений: [EN](AVM2_MESSAGE_CHANNEL.md) / [RU](AVM2_MESSAGE_CHANNEL.ru.md).
- Standard Worker / Стандартный Worker: [EN](AVM2_STANDARD_WORKERS.md) / [RU](AVM2_STANDARD_WORKERS.ru.md).
- ByteArray compression / Сжатие ByteArray: [EN](AVM2_BYTE_ARRAY_COMPRESSION.md) / [RU](AVM2_BYTE_ARRAY_COMPRESSION.ru.md).
- AVM2 API name profiles / Профили имён API: [EN](AVM2_API_PROFILE.md) / [RU](AVM2_API_PROFILE.ru.md).
- Socket output progress / Ход записи Socket: [EN](AVM2_OUTPUT_PROGRESS.md) / [RU](AVM2_OUTPUT_PROGRESS.ru.md); [fvm_avm2_socket_pending](FVM_AVM2_SOCKET_PENDING.md).
- SWF 13 bounded ZWS / Ограниченный ZWS: [EN](SWF13_ZWS.md) / [RU](SWF13_ZWS.ru.md). [Linker encoder](../../linker/swl_encode_zws.md).
- TouchEvent and explicit host contacts / TouchEvent и явные контакты хоста: [EN](AVM2_TOUCH_EVENT.md) / [RU](AVM2_TOUCH_EVENT.ru.md); [shared FIFO / общая FIFO](INPUT_QUEUE.md).
- Multitouch host capabilities and mode / Возможности и режим касаний: [EN](AVM2_MULTITOUCH.md) / [RU](AVM2_MULTITOUCH.ru.md).
  - [fvm_input_set_max_touch_points](FVM_INPUT_SET_MAX_TOUCH_POINTS.md) · [fvm_input_get_max_touch_points](FVM_INPUT_GET_MAX_TOUCH_POINTS.md) · [fvm_input_set_multitouch_mode](FVM_INPUT_SET_MULTITOUCH_MODE.md) · [fvm_input_get_multitouch_mode](FVM_INPUT_GET_MULTITOUCH_MODE.md).
- Gesture events / События жестов: [EN](AVM2_GESTURE_EVENTS.md) / [RU](AVM2_GESTURE_EVENTS.ru.md).
  - [fvm_input_dispatch_gesture_event](FVM_INPUT_DISPATCH_GESTURE_EVENT.md) · [fvm_input_enqueue_gesture_event](FVM_INPUT_ENQUEUE_GESTURE_EVENT.md) · [fvm_input_set_gesture_event_mask](FVM_INPUT_SET_GESTURE_EVENT_MASK.md) · [fvm_input_get_gesture_event_mask](FVM_INPUT_GET_GESTURE_EVENT_MASK.md).

- DisVM → FlashVM · AS3 [EN](DIS_AS3_PLAYBACK.md) / [RU](DIS_AS3_PLAYBACK.ru.md).
- SWF 10 ContentElement, TextElement, GraphicElement / Элементы содержимого FTE: [EN](AVM2_SWF10_CONTENT_ELEMENT.md) / [RU](AVM2_SWF10_CONTENT_ELEMENT.ru.md).
- SWF 10 ElementFormat / Формат текста [EN](AVM2_SWF10_ELEMENT_FORMAT.md) / [RU](AVM2_SWF10_ELEMENT_FORMAT.ru.md).
- SWF 10 FontMetrics / Метрики шрифта: [EN](AVM2_SWF10_FONT_METRICS.md) / [RU](AVM2_SWF10_FONT_METRICS.ru.md) · [getFontMetrics](AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.md).
- SWF 10 GroupElement / Составное содержимое FTE: [EN](AVM2_SWF10_GROUP_ELEMENT.md) / [RU](AVM2_SWF10_GROUP_ELEMENT.ru.md).
- SWF 10 TextBlock, TabStop, TextJustifier / Настройки абзаца FTE: [EN](AVM2_SWF10_TEXT_BLOCK.md) / [RU](AVM2_SWF10_TEXT_BLOCK.ru.md).
- FTE logical atoms and validity / Атомы FTE и validity: [EN](AVM2_FTE_ATOMS.md) / [RU](AVM2_FTE_ATOMS.ru.md).
- TextBlock navigation / Навигация TextBlock: [EN](AVM2_FTE_BOUNDARY.md) / [RU](AVM2_FTE_BOUNDARY.ru.md).
- Homogeneous FTE group layout / Компоновка однородных групп FTE: [EN](AVM2_FTE_GROUP_LAYOUT.md) / [RU](AVM2_FTE_GROUP_LAYOUT.ru.md).
- FTE mixed faces and sizes / Разные шрифты и размеры FTE: [EN](AVM2_FTE_MIXED_FACES.md) / [RU](AVM2_FTE_MIXED_FACES.ru.md).
- FTE mixed colors and opacity / Разные цвета и прозрачность FTE: [EN](AVM2_FTE_MIXED_PAINT.md) / [RU](AVM2_FTE_MIXED_PAINT.ru.md).
- FTE START tab stops / Позиции табуляции START: [EN](AVM2_FTE_START_TABS.md) / [RU](AVM2_FTE_START_TABS.ru.md).
- Native TextLine scene and chain / Нативные строки TextLine: [EN](AVM2_SWF10_TEXT_LINE.md) / [RU](AVM2_SWF10_TEXT_LINE.ru.md).
- Native FTE first line composition / Нативная компоновка строки: [EN](AVM2_FTE_LINE_LAYOUT.md) / [RU](AVM2_FTE_LINE_LAYOUT.ru.md).
- SWF 10 FontDescription · CFF [EN](AVM2_SWF10_FONT_DESCRIPTION.md) / [RU](AVM2_SWF10_FONT_DESCRIPTION.ru.md).
- SWF 10 flash.text.engine / Параметры FTE: [EN](AVM2_SWF10_TEXT_OPTIONS.md) / [RU](AVM2_SWF10_TEXT_OPTIONS.ru.md).
- SWF 10 DefineFont4 / Встроенные шрифты CFF: [EN](AVM2_SWF10_FONT4.md) / [RU](AVM2_SWF10_FONT4.ru.md).
  - [fvm_swf_font4_open](FVM_SWF_FONT4_OPEN.md) · [Font4Movie](../examples/actionscript/swf10_font4/README.md).
- SWF 10 typed containers and AMF3 / Типизированные контейнеры и AMF3: [EN](AVM2_SWF10_CONTAINERS.md) / [RU](AVM2_SWF10_CONTAINERS.ru.md).
- SWF 10 SampleDataEvent / Аудиособытие SampleDataEvent: [EN](AVM2_SWF10_SAMPLE_DATA_EVENT.md) / [RU](AVM2_SWF10_SAMPLE_DATA_EVENT.ru.md).
- SWF 10 Sound.extract / Извлечение PCM Sound: [EN](AVM2_SWF10_SOUND_EXTRACT.md) / [RU](AVM2_SWF10_SOUND_EXTRACT.ru.md).
  - [Sound.extract](AVM2_SOUND_EXTRACT.md), [fvm_sound_pcm_extract](FVM_SOUND_PCM_EXTRACT.md).
- SWF 10 dynamic Sound / Динамический звук: [EN](AVM2_SWF10_DYNAMIC_SOUND.md) / [RU](AVM2_SWF10_DYNAMIC_SOUND.ru.md).
  - [Sound.play](AVM2_SOUND_PLAY.md), [fvm_sound_sample_data_pcm](FVM_SOUND_SAMPLE_DATA_PCM.md).
- SWF 10 FileReference.load / Локальная загрузка файла: [EN](AVM2_SWF10_FILE_LOAD.md) / [RU](AVM2_SWF10_FILE_LOAD.ru.md).
  - Native Linux GTK / Нативный GTK Linux: [EN](LINUX_FILE_REFERENCE_LOAD.md) / [RU](LINUX_FILE_REFERENCE_LOAD.ru.md).
  - [FileReference.load()](AVM2_FILE_REFERENCE_LOAD.md), [FileReference.data](AVM2_FILE_REFERENCE_DATA.md).
  - [fvm_avm1_set_file_host_ex](FVM_AVM1_SET_FILE_HOST_EX.md), [fvm_avm2_file_load_complete](FVM_AVM2_FILE_LOAD_COMPLETE.md).
- SWF 10 FileReference.save / Запись снимка: [AS3](AVM2_FILE_REFERENCE_SAVE.md), [C API](FVM_AVM2_FILE_SAVE_VIEW.md).
  - [Linux native SAVE / Локальная запись](LINUX_FILE_REFERENCE_SAVE.md).
- SWF 10 spatial geometry / Пространственная геометрия: [EN](AVM2_SWF10_GEOMETRY.md) / [RU](AVM2_SWF10_GEOMETRY.ru.md). [ Method reference](AVM2_SWF10_GEOMETRY_REFERENCE.md).
- Spatial transform C API / C API пространственных преобразований: [EN](SCENE3D_MATH.md) / [RU](SCENE3D_MATH.ru.md).
  - [fvm_scene3d_compose](FVM_SCENE3D_COMPOSE.md) — Compose a parent and a local transform.
  - [fvm_scene3d_from_affine](FVM_SCENE3D_FROM_AFFINE.md) — Embed a two-dimensional transform.
  - [fvm_scene3d_project](FVM_SCENE3D_PROJECT.md) — Project a local point to Stage pixels.
  - [fvm_scene3d_relative](FVM_SCENE3D_RELATIVE.md) — Calculate a relative spatial transform.
  - [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.md) — Recover a point on the local plane.
  - [fvm_scene3d_project_centerline_device](FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.md) — Clip and project stroke centerlines.
  - [fvm_scene3d_screen_stroke_outline_device](FVM_SCENE3D_SCREEN_STROKE_OUTLINE_DEVICE.md) — Shared screen coverage for rendering and hit tests.
- [Live native clip poses](SCENE3D_CLIP.md) / [RU](SCENE3D_CLIP.ru.md).
  - [fvm_scene3d_clip_get_pose](FVM_SCENE3D_CLIP_GET_POSE.md) — Get an independent authored pose.
  - [fvm_scene3d_clip_relative_pose](FVM_SCENE3D_CLIP_RELATIVE_POSE.md) — Relative matrix of live clips.
  - [fvm_scene3d_clip_set_pose](FVM_SCENE3D_CLIP_SET_POSE.md) — Set or clear an authored spatial pose.
  - [fvm_scene3d_clip_set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.md) — Atomic 2D/spatial transition.
  - [fvm_scene3d_clip_world_pose](FVM_SCENE3D_CLIP_WORLD_POSE.md) — Compose the live native world pose.
  - [fvm_scene3d_clip_subtree_projection_state](FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.md) — Projection for a drawing subtree.
- [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md), [Transform.getRelativeMatrix3D](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.md) — SWF 10 profile.


[Player 9 host services](FVM_PLAYER9_SET_CALLBACK.md)

- [Resource frames](PLAYER_RESOURCE_FRAMES.md) / [RU](PLAYER_RESOURCE_FRAMES.ru.md): bounded copied RGBA, session-owned leases and chunked reads.
- [Player resource state](PLAYER_RESOURCE_STATE.md) / [RU](PLAYER_RESOURCE_STATE.ru.md): owner snapshots, root epochs and independent READY/TICK/policy observations.
- [Resource 9P2000](RESOURCE_9P.md) / [RU](RESOURCE_9P.ru.md): `r9p.h`, bounded device-message adapter with host-owned transport.
- [Resource files](RESOURCE_FILES.md) / [RU](RESOURCE_FILES.ru.md): `rfs.h`, native open/read/write/close over dispatcher resources.

- [Hybrid heartbeat](HYBRID_HEARTBEAT.md) / [RU](HYBRID_HEARTBEAT.ru.md): `rheartbeat.h`, separate UDP/TCP policy and checked hints.

- [Resource debugger](RESOURCE_DEBUGGER.md) / [RU](RESOURCE_DEBUGGER.ru.md): `rdebug.h`, owner commands, copied frames and multiple observers.

- [Resource observers](RESOURCE_EVENTS.md) / [RU](RESOURCE_EVENTS.ru.md): `revents.h`, independent event queues, discovery and disconnect.

- `include/flashvm/gc.h`: collection, mode, pinning, introspection.
- `include/flashvm/value.h`: primitive and object values.
- `include/flashvm/table.h`: indexed elements and metatables.
- `include/flashvm/channel.h`: raw channel transport.
- `include/flashvm/transfer.h`: graph send/receive across queue/file/TCP channels.
- `include/flashvm/property.h`: property flags, deletion and enumerable-name snapshots.
- `include/flashvm/function.h`: first-class native/AVM1 functions, invoke/construct.
- `include/flashvm/avm1.h`: actions, rooted trace/URL sinks and borrowed active-target introspection.
- [avm1_data.h](../include/flashvm/avm1_data.h) defines the [GET request sink](FVM_AVM1_SET_DATA_REQUEST.md) and [owner-thread delivery](FVM_AVM1_DATA_UPDATE.md) for XML and LoadVars.
- [stage.h](../include/flashvm/stage.h): host background/quality plus [fvm_stage_request_update](../include/flashvm/stage.h#L110), [fvm_stage_get_update](../include/flashvm/stage.h#L115) and [fvm_stage_take_update](../include/flashvm/stage.h#L121) ([EN](UPDATE_AFTER_EVENT.md) / [RU](UPDATE_AFTER_EVENT.ru.md)).
- [`fvm_stage_prepare_render`](../include/flashvm/stage.h#L128) delivers pending AS3 render events before a fresh stage capture ([EN](FVM_STAGE_PREPARE_RENDER.md) / [RU](FVM_STAGE_PREPARE_RENDER.ru.md)).
- [`fvm_stage_get_frame_rate`](FVM_STAGE_GET_FRAME_RATE.md) reads the effective playback clock in frames per second. [Русский](FVM_STAGE_GET_FRAME_RATE.ru.md)
- [StageVideo objects, viewport, NetStream and Camera](AVM2_STAGE_VIDEO.md) ([Русский](AVM2_STAGE_VIDEO.ru.md)).
- [StageVideo source crop: read](FVM_STAGE_VIDEO_GET_SAMPLING.md) · [set](FVM_STAGE_VIDEO_SET_SAMPLING.md) · [Camera attachment](FVM_STAGE_VIDEO_ATTACH_CAMERA.md).
- [StageVideo event classes and owner notifications](AVM2_STAGE_VIDEO_EVENTS.md) ([Русский](AVM2_STAGE_VIDEO_EVENTS.ru.md)).
- [Native video planes](STAGE_VIDEO_PLANES.md): shared owner C API for NetStream and Camera frame presentation, viewport and revisioned RGBA snapshots. [Русский](STAGE_VIDEO_PLANES.ru.md)
- [clip_actions.h](../include/flashvm/clip_actions.h): [fvm_movieclip_dispatch_clip_actions](../include/flashvm/clip_actions.h#L58), [`fvm_movieclip_dispatch_clip_input`](../include/flashvm/clip_actions.h#L76) for retained scene records, [`fvm_movieclip_dispatch_input`](../include/flashvm/clip_actions.h#L93) for records plus methods ([EN](CLIP_INPUT_METHODS.md) / [RU](CLIP_INPUT_METHODS.ru.md)), and individual FVM_CLIP_EVENT_* selectors ([EN](CLIP_ACTIONS.md) / [RU](CLIP_ACTIONS.ru.md)).
- [movieclip.h](../include/flashvm/movieclip.h): host-authored clip frames, vector rendering and [fvm_movieclip_advance](../include/flashvm/movieclip.h#L167) ([EN ticks](MOVIECLIP_TICKS.md) / [RU](MOVIECLIP_TICKS.ru.md)).
- `include/flashvm/standard.h`: standard installation and primitive conversion.
- [timers.h](../include/flashvm/timers.h): [fvm_timers_poll](../include/flashvm/timers.h#L22), explicit owning-thread scheduled callback delivery ([EN](TIMERS.md) / [RU](TIMERS.ru.md)).
- `include/flashvm/capability.h`: TCP resource authority and imports.

All public headers must remain valid C89 and usable from C++98. No STL types cross the C ABI.

Object graph coverage and limitations: [EN](STANDARD_OBJECTS.md), [RU](STANDARD_OBJECTS.ru.md).

`value.h`: ABI 3 counted UTF-8/WTF-8 and UTF-16 creation/query/copy helpers.

[`fvm_movieclip_swf_document_info`](../include/flashvm/movieclip.h#L42) — [SWF document metadata / метаданные SWF](SWF_DOCUMENT_METADATA.md), `include/flashvm/movieclip.h`.

## Runtime and context

Initialize [`FVM_Config`](../include/flashvm/flashvm.h#L55) with [`fvm_config_init`](../include/flashvm/flashvm.h#L70), create the runtime with
[`fvm_runtime_create`](../include/flashvm/flashvm.h#L74), then create its context with [`fvm_context_create`](../include/flashvm/flashvm.h#L82).
Check each returned [`FVM_Result`](../include/flashvm/flashvm.h#L42) before using an output handle. Destroy the
context with [`fvm_context_destroy`](../include/flashvm/flashvm.h#L86) before [`fvm_runtime_destroy`](../include/flashvm/flashvm.h#L78). Each context
owns its managed object graph; do not access one context concurrently from
multiple threads. Worker examples create independent contexts and exchange
values through the documented transport API.

Сначала инициализируйте конфигурацию, затем создайте runtime и context.
Проверяйте результаты до использования выходных handles; уничтожайте context
раньше runtime. Контекст владеет своим графом объектов и используется его
VM-потоком. Точные декларации: [flashvm.h](../include/flashvm/flashvm.h).

## Values and borrowed views

[`FVM_Value`](../include/flashvm/value.h#L26) carries a type tag and its corresponding payload. Use the
`fvm_value_*` helpers instead of leaving cells uninitialized. A borrowed string
or object view does not transfer ownership. Keep backing bytes valid for the
operation that borrows them; use counted string APIs when embedded NUL matters.
Managed objects retained by the host across GC safe points need explicit roots;
see [GC API](GARBAGE_COLLECTION.md#api). Cross-context object transfer uses
serialization/resource interfaces, not copying `FVM_Object *` pointers.

Ячейка [FVM_Value](../include/flashvm/value.h#L26) хранит тег и значение. Заимствованное представление не передаёт
владение; время жизни конкретного результата определяется вызванной функцией.
Для строк со встроенным NUL используйте API с длиной, для объектов через точки
GC — явные корни. Декларации и границы lifetime: [value.h](../include/flashvm/value.h).

## Native calls and metatables

[`fvm_register_function`](../include/flashvm/value.h#L153) installs a named native callback; [`fvm_call`](../include/flashvm/value.h#L204) invokes a
named function and [`fvm_object_call`](../include/flashvm/value.h#L184) invokes a named method with a receiver.
Check the current declarations in [value.h](../include/flashvm/value.h), and
[AVM1 function contracts](AVM1_FUNCTIONS.md) for script invocation. Registration
userdata belongs to the host; a callback must respect the owning VM thread.

[`fvm_table_set_metatable`](../include/flashvm/table.h#L34) attaches a table; [`fvm_meta_register`](../include/flashvm/metamethod.h#L22) registers a
metamethod. The explicit [`fvm_meta_call`](../include/flashvm/meta_call.h#L22) API invokes native __call with owner,
defining metatable and a fresh indexed argument table (user argument zero is at
index zero). This operation has its own callback convention; it does not imply
implicit AVM1 closure dispatch. See [meta_call.h](../include/flashvm/meta_call.h),
[metamethod.h](../include/flashvm/metamethod.h) and the
[annotated meta-call description](../examples/extending/meta_call/README.ru.md).

Именованные native-функции, методы с receiver и явный meta-call — разные
соглашения вызова. Выбирайте API по примеру и не переносите правила аргументов
одного соглашения на другое. Stack callbacks описаны отдельно в [STACK_API.md](STACK_API.md).
Documentation maintenance / Ведение документации: [rules and workflow](DOCUMENTATION_GUIDELINES.md).

Stage policy: [`fvm_stage_get_quality`](../include/flashvm/stage.h#L72), [`fvm_stage_set_quality`](../include/flashvm/stage.h#L77), [`fvm_stage_toggle_quality`](../include/flashvm/stage.h#L82)
— [STAGE_QUALITY.md](STAGE_QUALITY.md), including parameters, statuses, lifetime,
ToggleQuality transitions and renderer limits.
## Multimedia and devices / Мультимедиа и устройства

[Bridge API and detailed contracts](MULTIMEDIA_BRIDGES.md); [public header](../include/flashvm/multimedia.h).
Decoder/capture sessions, synchronous PCM/RGBA output, native input and future sensor providers.
Native/interpreter StopSounds equivalence: [JIT_SOUND.md](JIT_SOUND.md).

The host can [read an AVM1 camera mode request](FVM_AVM1_CAMERA_TAKE_MODE.md)
and [grant a single RTMP application](FVM_AVM1_ENABLE_RTMP_ENDPOINT.md).
[Запрос режима камеры](FVM_AVM1_CAMERA_TAKE_MODE.ru.md) · [Разрешение адреса RTMP](FVM_AVM1_ENABLE_RTMP_ENDPOINT.ru.md)

Persistent RTMP receiver [setup](FVM_AVM1_SET_RTMP_TRANSPORT.md) and
[event delivery](FVM_AVM1_RTMP_UPDATE.md).
Постоянный приём RTMP · [Настройка](FVM_AVM1_SET_RTMP_TRANSPORT.ru.md) ·
[Доставка событий](FVM_AVM1_RTMP_UPDATE.ru.md)

Microphone capture [setup](AVM1_MICROPHONE.md),
[source registration](FVM_AVM1_SET_MICROPHONE_SOURCE.md),
[capture rate](FVM_AVM1_MICROPHONE_RATE.md) and [PCM block](FVM_AVM1_MICROPHONE_FRAME.md). [Echo request](FVM_AVM1_MICROPHONE_ECHO_REQUESTED.md) · [PCM reference](FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.md).
[Microphone FFT mode](MICROPHONE_SPECTRAL.md) · [set](FVM_AVM1_MICROPHONE_SET_SPECTRAL_MODE.md) · [get](FVM_AVM1_MICROPHONE_GET_SPECTRAL_MODE.md).
Захват микрофона · [Настройка](AVM1_MICROPHONE.ru.md) ·
[Регистрация](FVM_AVM1_SET_MICROPHONE_SOURCE.ru.md) ·
[Частота](FVM_AVM1_MICROPHONE_RATE.ru.md) · [Блок PCM](FVM_AVM1_MICROPHONE_FRAME.ru.md).

Root streaming-sound segments, frame blocks and bounded PCM reads:
[SWF_STREAM_SOUND.md](SWF_STREAM_SOUND.md), [MP3 prefix/encoded snapshots](SWF_STREAM_MP3.md), [swf_stream_sound.h](../include/flashvm/swf_stream_sound.h).

Context audio registration and script stopping: [AUDIO_CHANNELS.md](AUDIO_CHANNELS.md).
[`fvm_audio_channel_create`](../include/flashvm/multimedia.h#L100), [`fvm_audio_channel_write`](../include/flashvm/multimedia.h#L104), [`fvm_audio_channel_stop`](../include/flashvm/multimedia.h#L108),
[`fvm_audio_channel_close`](../include/flashvm/multimedia.h#L112), [`fvm_audio_channel_active`](../include/flashvm/multimedia.h#L116) and [`fvm_audio_stop_all`](../include/flashvm/multimedia.h#L120)
provide copied output tables, explicit ownership and shared StopSounds semantics.

Native Linux output: [`fvm_audio_linux_alsa_open`](../include/flashvm/multimedia.h#L91), [`fvm_audio_linux_alsa_close`](../include/flashvm/multimedia.h#L95) —
[static ALSA provider contracts](ALSA_AUDIO_OUTPUT.md).

Loaded SWF audio resource/StartSound inspection and explicit PCM output: [`FVM_SWFSoundInfo`](../include/flashvm/swf_sound.h#L16),
[`fvm_swf_sound_count`](../include/flashvm/swf_sound.h#L165), [`fvm_swf_sound_at`](../include/flashvm/swf_sound.h#L169), [`fvm_swf_sound_info`](../include/flashvm/swf_sound.h#L173),
[`fvm_swf_sound_read_pcm`](../include/flashvm/swf_sound.h#L189), [`fvm_swf_sound_submit`](../include/flashvm/swf_sound.h#L200) —
[SWF_SOUND_RESOURCES.md](SWF_SOUND_RESOURCES.md), [public header](../include/flashvm/swf_sound.h).
Copied timeline metadata: [`FVM_SWFSoundEvent`](../include/flashvm/swf_sound.h#L41), [`FVM_SWFSoundEnvelope`](../include/flashvm/swf_sound.h#L55),
[`fvm_swf_sound_event_count`](../include/flashvm/swf_sound.h#L69), [`fvm_swf_sound_event_at`](../include/flashvm/swf_sound.h#L73), [`fvm_swf_sound_event_envelope`](../include/flashvm/swf_sound.h#L77) —
[StartSound contracts](SWF_SOUND_RESOURCES.md#root-startsound-records--события-startsound).
These inspect controls without automatically scheduling playback.
[`fvm_swf_sound_event_submit`](../include/flashvm/swf_sound.h#L195) applies one bounded styled voice to a dedicated
channel: [playback contract](SWF_SOUND_PLAYBACK.md).

Prepared independent sequential voices: [`FVM_SWFSoundVoice`](../src/swf/sound_voice.cpp#L15), [`FVM_SWFSoundVoiceInfo`](../include/flashvm/swf_sound.h#L82),
[`fvm_swf_sound_voice_open`](../include/flashvm/swf_sound.h#L99), [`fvm_swf_sound_voice_read`](../include/flashvm/swf_sound.h#L157), [`fvm_swf_sound_voice_info`](../include/flashvm/swf_sound.h#L141),
[`fvm_swf_sound_voice_close`](../include/flashvm/swf_sound.h#L161) — [incremental voice contracts](SWF_SOUND_VOICES.md).
Source PCM is retained once; snapshot reads allocate nothing and outlive the VM.

Portable bounded S16 summing: [`fvm_audio_mix_s16`](../include/flashvm/multimedia.h#L179), [`FVM_MEDIA_AUDIO_MIX_MAX_INPUTS`](../include/flashvm/multimedia.h#L19) —
[AUDIO_MIXING.md](AUDIO_MIXING.md). Caller-aligned blocks, final-only saturation,
short-tail silence and no allocation/implicit device or clock.

## Speech / Речевые службы

[Detailed TTS/STT API and per-OS preparation](SPEECH_BRIDGES.md); [public speech.h](../include/flashvm/speech.h).
Separate explicit voice and microphone sessions, replaceable native providers, retained UTF-8 transcript query/copy.


Prepared PCM stream snapshots / Независимые индексированные снимки PCM: [SWF_STREAM_SOUND.md](SWF_STREAM_SOUND.md#prepared-immutable-pcm-index--подготовленный-неизменяемый-индекс-pcm). Six C89 functions copy/index one validated root PCM segment; indexed reads survive source VM destruction without allocation. Preparation is explicitly budgeted; compressed codecs and automatic MovieClip audio clocks remain unsupported.


Windows x64 backend selection, W^X and OS unwind-table ownership / выбор Windows x64 backend, W^X и время жизни unwind: [JIT_WINDOWS_X64.md](JIT_WINDOWS_X64.md). Native Windows acceptance is pending / нативная приёмка Windows ещё не выполнена.


macOS Intel classic JIT memory policy, frame chain and host preparation / память JIT, цепочка кадров и подготовка host: [JIT_MACOS_X64.md](JIT_MACOS_X64.md). Apple Silicon/MAP_JIT and native macOS acceptance remain open / Apple Silicon/MAP_JIT и нативная приёмка остаются открытыми.
## Desktop host and authored stage

[`fvm_swf_stage_bounds`](../include/flashvm/swf.h#L45) reads authored signed-twip geometry;
[`fvm_movieclip_render_view`](../include/flashvm/movieclip.h#L189) projects rendering without modifying script poses.
Full parameters, ownership, errors and restrictions:
[EN](DESKTOP_FRONTEND.md#new-public-vm-api) / [RU](DESKTOP_FRONTEND.ru.md#новые-публичные-функции-vm).
Native StageVideo: [plane ownership and C API](STAGE_VIDEO_PLANES.md) /
[РУ](STAGE_VIDEO_PLANES.ru.md); [fvm_stage_video_composite](FVM_STAGE_VIDEO_COMPOSITE.md)
places snapshots beneath the display list ([RU](FVM_STAGE_VIDEO_COMPOSITE.ru.md)).

## Incremental StartSound mixing

[`fvm_swf_sound_mixer_create`](../include/flashvm/swf_sound_mixer.h#L88), [`fvm_swf_sound_mixer_submit`](../include/flashvm/swf_sound_mixer.h#L95),
[`fvm_swf_sound_mixer_read`](../include/flashvm/swf_sound_mixer.h#L157), [`fvm_swf_sound_mixer_info`](../include/flashvm/swf_sound_mixer.h#L176),
[`fvm_swf_sound_mixer_stop_all`](../include/flashvm/swf_sound_mixer.h#L180), [`fvm_swf_sound_mixer_close`](../include/flashvm/swf_sound_mixer.h#L184):
[full individual contracts](SWF_SOUND_MIXER.md) /
[русское руководство](SWF_SOUND_MIXER.ru.md),
[annotated C89 tutorial](../examples/multimedia/swf_event_mixer/README.md).
## MovieClip root sound notifications

[`fvm_movieclip_set_sound_callback`](../include/flashvm/movieclip.h#L26) and [`FVM_MovieClipSoundCallback`](../include/flashvm/movieclip.h#L21) connect actual
root StartSound entry to host mixing, before DoAction. [EN contracts](MOVIECLIP_SOUND.md) /
[RU](MOVIECLIP_SOUND.ru.md). Sprite sound and automatic device-clock scheduling remain unsupported.
## Explicit mixer rate/channel conversion

[`fvm_swf_sound_mixer_create_configured`](../include/flashvm/swf_sound_mixer.h#L69), [`fvm_swf_sound_mixer_get_config`](../include/flashvm/swf_sound_mixer.h#L83),
[`FVM_SWFSoundMixerConfig`](../include/flashvm/swf_sound_mixer.h#L33), [`FVM_SWF_SOUND_MIXER_CONVERT`](../include/flashvm/swf_sound_mixer.h#L24):
[individual EN contracts](SWF_SOUND_CONVERSION.md) / [RU](SWF_SOUND_CONVERSION.ru.md).
Legacy strict creation and info ABI remain unchanged; conversion is opt-in.

## PCM output queue and consumed-frame clock

[`FVM_AudioQueueBackend`](../include/flashvm/swf_sound_output.h#L18), [`FVM_SWFSoundOutputInfo`](../include/flashvm/swf_sound_output.h#L38), [`fvm_swf_sound_output_create`](../include/flashvm/swf_sound_output.h#L56),
[`fvm_swf_sound_output_pump`](../include/flashvm/swf_sound_output.h#L148), [`fvm_swf_sound_output_pause`](../include/flashvm/swf_sound_output.h#L174), [`fvm_swf_sound_output_info`](../include/flashvm/swf_sound_output.h#L178),
[`fvm_swf_sound_output_stop`](../include/flashvm/swf_sound_output.h#L184), [`fvm_swf_sound_output_close`](../include/flashvm/swf_sound_output.h#L201), [`fvm_audio_sdl_queue_open`](../include/flashvm/swf_sound_output.h#L210)
and [`fvm_audio_sdl_queue_close`](../include/flashvm/swf_sound_output.h#L232): [individual EN contracts](SWF_SOUND_OUTPUT.md) /
[RU](SWF_SOUND_OUTPUT.ru.md), [C89 tutorial](../examples/multimedia/swf_audio_queue/README.md).
Host-owned queue integration and software FIFO clock; automatic desktop A/V
synchronization and exact hardware position remain open.

## Player test packages and host extensions

[Linux/Windows/Android build and HostInput contracts](PLAYER_TEST_BUILDS.md) /
[RU](PLAYER_TEST_BUILDS.ru.md), [two runnable SWF demos](../examples/player/animation_audio/README.md).
This is host integration of the existing C ABI; HostInput is not the complete
standard Flash Key/Mouse API. Native foreign-platform acceptance remains open.

## Prepared output stop registration and device geometry

- [`fvm_audio_stop_binding_create`](../include/flashvm/audio_stop.h#L19): context-owned stop registration; callbacks, ownership, errors and reentry in [AUDIO_STOP_BINDINGS.md](AUDIO_STOP_BINDINGS.md).
- [`fvm_audio_stop_binding_close`](../include/flashvm/audio_stop.h#L24): detach without invoking stop; same [contract](AUDIO_STOP_BINDINGS.md).
- [`fvm_audio_sdl_queue_info`](../include/flashvm/swf_sound_output.h#L228): copy immutable obtained rate/channels/device quantum; [SWF_SOUND_OUTPUT.md](SWF_SOUND_OUTPUT.md#obtained-device-geometry-v0583).

## Optional player release (v0.587)

- [`FVM_SWF_SOUND_MIXER_DECLICK`](../include/flashvm/swf_sound_mixer.h#L26): stop-by-ID voice envelope; [contract](PLAYER_AUDIO_RELEASE.md#stop-by-resource-voices).
- [`fvm_swf_sound_output_set_release`](../include/flashvm/swf_sound_output.h#L188): transactional optional history configuration before submission; [arguments/status/ownership](PLAYER_AUDIO_RELEASE.md#fvm_swf_sound_output_set_release).
- [`fvm_swf_sound_output_stop_release`](../include/flashvm/swf_sound_output.h#L196): running queue replacement and bounded tail; [errors/retry/limits](PLAYER_AUDIO_RELEASE.md#fvm_swf_sound_output_stop_release).


[Keyboard snapshot and Key polling / клавиатурный снимок и опрос Key](KEYBOARD.md) ([RU](KEYBOARD.ru.md)): [`fvm_input_set_keyboard`](../include/flashvm/keyboard.h#L73), [`fvm_input_get_keyboard`](../include/flashvm/keyboard.h#L77), [`fvm_input_reset_keyboard`](../include/flashvm/keyboard.h#L81), [`fvm_standard_keyboard_install`](../include/flashvm/keyboard.h#L127).


[Keyboard listeners / слушатели клавиатуры](KEYBOARD_LISTENERS.md) ([RU](KEYBOARD_LISTENERS.ru.md)): [`fvm_input_add_key_listener`](../include/flashvm/keyboard.h#L88), [`fvm_input_remove_key_listener`](../include/flashvm/keyboard.h#L92), [`fvm_input_dispatch_keyboard`](../include/flashvm/keyboard.h#L108).


[Explicit host keyboard focus / Явный выбор клипа](KEYBOARD_FOCUS.md) ([RU](KEYBOARD_FOCUS.ru.md)): [`fvm_input_set_keyboard_focus`](../include/flashvm/keyboard.h#L97), [`fvm_input_get_keyboard_focus`](../include/flashvm/keyboard.h#L102).

[Selection MovieClip subset / Скриптовый выбор клипа](SELECTION.md) ([RU](SELECTION.ru.md)): [`fvm_standard_selection_install`](../include/flashvm/keyboard.h#L123).


Observer-only scene composition v0.627: [`fvm_input_dispatch_key_listeners`](../include/flashvm/keyboard.h#L117) publishes
the validated snapshot and notifies registered Key listeners, without an implicit
focused-clip call. The original [`fvm_input_dispatch_keyboard`](../include/flashvm/keyboard.h#L108) is unchanged. Use the
new route before whole-scene methods to avoid duplicate focus delivery. Explicit
listener registration remains independent. [EN](CLIP_INPUT_METHODS.md) /
[RU](CLIP_INPUT_METHODS.ru.md).


KeyPress v0.628: [`fvm_input_clip_key_code`](../include/flashvm/keyboard.h#L68) validates a copied transition and maps
special/printable selectors without allocation or state mutation.
[`fvm_movieclip_dispatch_key_press`](../include/flashvm/clip_actions.h#L106) separately broadcasts exact retained selectors.
[EN contract](CLIP_KEYPRESS.md) / [RU](CLIP_KEYPRESS.ru.md).
[Atomic native MovieClip unloading and attachment query](MOVIE_UNLOAD.md) / [RU](MOVIE_UNLOAD.ru.md).
[Standalone image replacement / Изображения в клипе](IMAGE_LOADING.md).

[Named MovieClip dimensions / Именованные размеры](MOVIECLIP_NAMED_PROPERTIES.md) / [RU](MOVIECLIP_NAMED_PROPERTIES.ru.md).

[Committed content metadata / Сведения о содержимом](MOVIECLIP_CONTENT_INFO.md) / [RU](MOVIECLIP_CONTENT_INFO.ru.md).

[Owner playback commands / Управление воспроизведением](PLAYBACK_CONTROL.md) / [RU](PLAYBACK_CONTROL.ru.md).
[Thread-safe playback mailbox / Межпоточный ящик команд](PLAYBACK_MAILBOX.md) / [RU](PLAYBACK_MAILBOX.ru.md).
[RGBA frame observation / Наблюдение RGBA-кадров](FRAME_CAPTURE.md) / [RU](FRAME_CAPTURE.ru.md).
Windowless logical-stage adapter / Адаптер без окна: [EN](OFFSCREEN_PLAYER.md) / [RU](OFFSCREEN_PLAYER.ru.md).
Binary S-record codec / Двоичный codec: [EN](SRECORD.md) / [RU](SRECORD.ru.md).
Accepted resource/filesystem design / Принятый план ФС ресурсов: [EN](RESOURCE_NAMESPACE.md) / [RU](RESOURCE_NAMESPACE.ru.md).
Resource dispatcher / Диспетчер: [EN](RESOURCE_DISPATCH.md) / [RU](RESOURCE_DISPATCH.ru.md).

[Indexed reference color draw](GRAPHICS_DRAW.md).
[Reference D24S8](GRAPHICS_DEPTH.md) · [Reference stencil](GRAPHICS_STENCIL.md) · [AS3 stencil](AVM2_CONTEXT3D_STENCIL.md).

[AS3 color pipeline edits](AVM2_CONTEXT3D_PIPELINE.md). · [fvm_graphics_device_set_blend_factors](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.md).

- [fvm_graphics_texture_layout_extended](FVM_GRAPHICS_TEXTURE_LAYOUT_EXTENDED.md) / [RU](FVM_GRAPHICS_TEXTURE_LAYOUT_EXTENDED.ru.md).
- [fvm_graphics_texture_create_extended](FVM_GRAPHICS_TEXTURE_CREATE_EXTENDED.md) / [RU](FVM_GRAPHICS_TEXTURE_CREATE_EXTENDED.ru.md).
- [fvm_stage3d_configure_extended_reference](FVM_STAGE3D_CONFIGURE_EXTENDED_REFERENCE.md) / [RU](FVM_STAGE3D_CONFIGURE_EXTENDED_REFERENCE.ru.md).
- [fvm_stage3d_configure_standard_reference](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.md) / [RU](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.ru.md).

- [fvm_graphics_program_upload_options](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.md) / [RU](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.ru.md).

- [fvm_graphics_program_set_sampler_state](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE.md) / [RU](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE.ru.md).
- [fvm_graphics_program_get_sampler_state](FVM_GRAPHICS_PROGRAM_GET_SAMPLER_STATE.md) / [RU](FVM_GRAPHICS_PROGRAM_GET_SAMPLER_STATE.ru.md).

[fvm_host_stage_transform](FVM_HOST_STAGE_TRANSFORM.md) · [Stage](SWF26_SUBSET.md#zoom).

[fvm_stage_set_display_scale](FVM_STAGE_SET_DISPLAY_SCALE.md) · [Stage3D HiDPI / zoom](SWF29_SUBSET.md#scale).

StageVideo orientation — [fvm_stage_video_set_rotation](FVM_STAGE_VIDEO_SET_ROTATION.md) · [fvm_stage_video_get_rotation](FVM_STAGE_VIDEO_GET_ROTATION.md).

[fvm_stage3d_memory](FVM_STAGE3D_MEMORY.md)

[fvm_graphics_device_memory](FVM_GRAPHICS_DEVICE_MEMORY.md)

Local AVM2 policy — [fvm_context_set_avm2_local_sandbox](FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.md).

Source MP4 metadata — [fvm_avm2_net_stream_set_mp4_metadata](FVM_AVM2_NET_STREAM_SET_MP4_METADATA.md).

Scope acquisition by movie URL — [fvm_avm2_set_camera_source_for_movie](AVM2_CAPTURE_GRANTS.md) · [fvm_avm2_set_microphone_source_for_movie](AVM2_CAPTURE_GRANTS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_audio_channel_active` | function | [include/flashvm/multimedia.h:116](../include/flashvm/multimedia.h#L116) |
| `fvm_audio_channel_close` | function | [include/flashvm/multimedia.h:112](../include/flashvm/multimedia.h#L112) |
| `fvm_audio_channel_create` | function | [include/flashvm/multimedia.h:100](../include/flashvm/multimedia.h#L100) |
| `fvm_audio_channel_stop` | function | [include/flashvm/multimedia.h:108](../include/flashvm/multimedia.h#L108) |
| `fvm_audio_channel_write` | function | [include/flashvm/multimedia.h:104](../include/flashvm/multimedia.h#L104) |
| `fvm_audio_linux_alsa_close` | function | [include/flashvm/multimedia.h:95](../include/flashvm/multimedia.h#L95) |
| `fvm_audio_linux_alsa_open` | function | [include/flashvm/multimedia.h:91](../include/flashvm/multimedia.h#L91) |
| `fvm_audio_mix_s16` | function | [include/flashvm/multimedia.h:179](../include/flashvm/multimedia.h#L179) |
| `fvm_audio_sdl_queue_close` | function | [include/flashvm/swf_sound_output.h:232](../include/flashvm/swf_sound_output.h#L232) |
| `fvm_audio_sdl_queue_info` | function | [include/flashvm/swf_sound_output.h:228](../include/flashvm/swf_sound_output.h#L228) |
| `fvm_audio_sdl_queue_open` | function | [include/flashvm/swf_sound_output.h:210](../include/flashvm/swf_sound_output.h#L210) |
| `fvm_audio_stop_all` | function | [include/flashvm/multimedia.h:120](../include/flashvm/multimedia.h#L120) |
| `fvm_audio_stop_binding_close` | function | [include/flashvm/audio_stop.h:24](../include/flashvm/audio_stop.h#L24) |
| `fvm_audio_stop_binding_create` | function | [include/flashvm/audio_stop.h:19](../include/flashvm/audio_stop.h#L19) |
| `FVM_AudioQueueBackend` | struct | [include/flashvm/swf_sound_output.h:18](../include/flashvm/swf_sound_output.h#L18) |
| `fvm_avm1_microphone_enhanced_adapter` | function | [include/flashvm/avm1_microphone.h:140](../include/flashvm/avm1_microphone.h#L140) |
| `fvm_avm1_microphone_enhanced_complete` | function | [include/flashvm/avm1_microphone.h:180](../include/flashvm/avm1_microphone.h#L180) |
| `fvm_avm1_microphone_enhanced_init` | function | [include/flashvm/avm1_microphone.h:128](../include/flashvm/avm1_microphone.h#L128) |
| `fvm_avm1_microphone_enhanced_read` | function | [include/flashvm/avm1_microphone.h:150](../include/flashvm/avm1_microphone.h#L150) |
| `fvm_avm1_microphone_enhanced_report_voice` | function | [include/flashvm/avm1_microphone.h:187](../include/flashvm/avm1_microphone.h#L187) |
| `fvm_avm1_microphone_enhanced_request` | function | [include/flashvm/avm1_microphone.h:160](../include/flashvm/avm1_microphone.h#L160) |
| `fvm_avm1_microphone_enhanced_take` | function | [include/flashvm/avm1_microphone.h:170](../include/flashvm/avm1_microphone.h#L170) |
| `fvm_avm1_set_file_host_ex` | function | [include/flashvm/avm1_file_reference.h:107](../include/flashvm/avm1_file_reference.h#L107) |
| `fvm_avm2_file_load_complete` | function | [include/flashvm/avm1_file_reference.h:136](../include/flashvm/avm1_file_reference.h#L136) |
| `fvm_avm2_net_stream_set_mp4_metadata` | function | [include/flashvm/avm2_net_stream.h:44](../include/flashvm/avm2_net_stream.h#L44) |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
| `fvm_avm2_socket_pending` | function | [include/flashvm/avm2_socket.h:27](../include/flashvm/avm2_socket.h#L27) |
| `fvm_bitmap_set_model_glb` | function | [include/flashvm/model_preview.h:36](../include/flashvm/model_preview.h#L36) |
| `fvm_call` | function | [include/flashvm/value.h:204](../include/flashvm/value.h#L204) |
| `FVM_Config` | struct | [include/flashvm/flashvm.h:55](../include/flashvm/flashvm.h#L55) |
| `fvm_config_init` | function | [include/flashvm/flashvm.h:70](../include/flashvm/flashvm.h#L70) |
| `fvm_context_create` | function | [include/flashvm/flashvm.h:82](../include/flashvm/flashvm.h#L82) |
| `fvm_context_destroy` | function | [include/flashvm/flashvm.h:86](../include/flashvm/flashvm.h#L86) |
| `fvm_context_set_avm2_local_sandbox` | function | [include/flashvm/avm2_api_profile.h:71](../include/flashvm/avm2_api_profile.h#L71) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_context_dispatch_status` | function | [include/flashvm/fre.h:219](../include/flashvm/fre.h#L219) |
| `fvm_fre_context_dispatcher` | function | [include/flashvm/fre.h:228](../include/flashvm/fre.h#L228) |
| `fvm_fre_context_dispose` | function | [include/flashvm/fre.h:121](../include/flashvm/fre.h#L121) |
| `fvm_fre_context_function` | function | [include/flashvm/fre.h:111](../include/flashvm/fre.h#L111) |
| `fvm_fre_context_object` | function | [include/flashvm/fre.h:237](../include/flashvm/fre.h#L237) |
| `fvm_fre_context_poll_status` | function | [include/flashvm/fre.h:210](../include/flashvm/fre.h#L210) |
| `fvm_fre_extension_close` | function | [include/flashvm/fre.h:128](../include/flashvm/fre.h#L128) |
| `fvm_fre_extension_open` | function | [include/flashvm/fre.h:63](../include/flashvm/fre.h#L63) |
| `fvm_fre_extension_open_ane` | function | [include/flashvm/fre.h:93](../include/flashvm/fre.h#L93) |
| `fvm_fre_extension_publish` | function | [include/flashvm/fre.h:161](../include/flashvm/fre.h#L161) |
| `fvm_graphics_buffer_create_typed_usage` | function | [include/flashvm/graphics_buffer.h:66](../include/flashvm/graphics_buffer.h#L66) |
| `fvm_graphics_buffer_usage` | function | [include/flashvm/graphics_buffer.h:75](../include/flashvm/graphics_buffer.h#L75) |
| `fvm_graphics_device_draw_triangles_mrt2` | function | [include/flashvm/graphics_render_mrt.h:65](../include/flashvm/graphics_render_mrt.h#L65) |
| `fvm_graphics_device_memory` | function | [include/flashvm/graphics_device.h:148](../include/flashvm/graphics_device.h#L148) |
| `fvm_graphics_device_set_blend_factors` | function | [include/flashvm/graphics_device.h:412](../include/flashvm/graphics_device.h#L412) |
| `fvm_graphics_program_get_sampler_state` | function | [include/flashvm/graphics_program.h:110](../include/flashvm/graphics_program.h#L110) |
| `fvm_graphics_program_get_sampler_state2` | function | [include/flashvm/graphics_program2.h:149](../include/flashvm/graphics_program2.h#L149) |
| `fvm_graphics_program_run2` | function | [include/flashvm/graphics_program2.h:47](../include/flashvm/graphics_program2.h#L47) |
| `fvm_graphics_program_run_bound2` | function | [include/flashvm/graphics_program2.h:92](../include/flashvm/graphics_program2.h#L92) |
| `fvm_graphics_program_run_bound_fragment2` | function | [include/flashvm/graphics_program2.h:84](../include/flashvm/graphics_program2.h#L84) |
| `fvm_graphics_program_run_bound_vertex2` | function | [include/flashvm/graphics_program2.h:103](../include/flashvm/graphics_program2.h#L103) |
| `fvm_graphics_program_run_fragment2` | function | [include/flashvm/graphics_program2.h:75](../include/flashvm/graphics_program2.h#L75) |
| `fvm_graphics_program_sampler2` | function | [include/flashvm/graphics_program2.h:124](../include/flashvm/graphics_program2.h#L124) |
| `fvm_graphics_program_sampler_encoding2` | function | [include/flashvm/graphics_program2.h:131](../include/flashvm/graphics_program2.h#L131) |
| `fvm_graphics_program_set_sampler_state` | function | [include/flashvm/graphics_program.h:108](../include/flashvm/graphics_program.h#L108) |
| `fvm_graphics_program_set_sampler_state2` | function | [include/flashvm/graphics_program2.h:141](../include/flashvm/graphics_program2.h#L141) |
| `fvm_graphics_program_upload_options` | function | [include/flashvm/graphics_program.h:96](../include/flashvm/graphics_program.h#L96) |
| `fvm_graphics_texture_bind2` | function | [include/flashvm/graphics_program2.h:110](../include/flashvm/graphics_program2.h#L110) |
| `fvm_graphics_texture_create_extended` | function | [include/flashvm/graphics_texture.h:96](../include/flashvm/graphics_texture.h#L96) |
| `fvm_graphics_texture_create_rectangle` | function | [include/flashvm/graphics_texture.h:171](../include/flashvm/graphics_texture.h#L171) |
| `fvm_graphics_texture_get_bound2` | function | [include/flashvm/graphics_program2.h:116](../include/flashvm/graphics_program2.h#L116) |
| `fvm_graphics_texture_is_rectangle` | function | [include/flashvm/graphics_texture.h:176](../include/flashvm/graphics_texture.h#L176) |
| `fvm_graphics_texture_layout_extended` | function | [include/flashvm/graphics_texture.h:88](../include/flashvm/graphics_texture.h#L88) |
| `fvm_graphics_texture_layout_half` | function | [include/flashvm/graphics_texture_half.h:21](../include/flashvm/graphics_texture_half.h#L21) |
| `fvm_graphics_texture_layout_rectangle` | function | [include/flashvm/graphics_texture.h:169](../include/flashvm/graphics_texture.h#L169) |
| `fvm_graphics_texture_read_half` | function | [include/flashvm/graphics_texture_half.h:48](../include/flashvm/graphics_texture_half.h#L48) |
| `fvm_graphics_texture_upload_half` | function | [include/flashvm/graphics_texture_half.h:37](../include/flashvm/graphics_texture_half.h#L37) |
| `fvm_host_stage_transform` | function | [include/flashvm/host.h:38](../include/flashvm/host.h#L38) |
| `fvm_input_add_key_listener` | function | [include/flashvm/keyboard.h:88](../include/flashvm/keyboard.h#L88) |
| `fvm_input_clip_key_code` | function | [include/flashvm/keyboard.h:68](../include/flashvm/keyboard.h#L68) |
| `fvm_input_dispatch_gesture_event` | function | [include/flashvm/gesture_event.h:62](../include/flashvm/gesture_event.h#L62) |
| `fvm_input_dispatch_key_listeners` | function | [include/flashvm/keyboard.h:117](../include/flashvm/keyboard.h#L117) |
| `fvm_input_dispatch_keyboard` | function | [include/flashvm/keyboard.h:108](../include/flashvm/keyboard.h#L108) |
| `fvm_input_enqueue_gesture_event` | function | [include/flashvm/input_queue.h:63](../include/flashvm/input_queue.h#L63) |
| `fvm_input_get_gesture_event_mask` | function | [include/flashvm/gesture_event.h:71](../include/flashvm/gesture_event.h#L71) |
| `fvm_input_get_keyboard` | function | [include/flashvm/keyboard.h:77](../include/flashvm/keyboard.h#L77) |
| `fvm_input_get_keyboard_focus` | function | [include/flashvm/keyboard.h:102](../include/flashvm/keyboard.h#L102) |
| `fvm_input_get_max_touch_points` | function | [include/flashvm/touch.h:69](../include/flashvm/touch.h#L69) |
| `fvm_input_get_multitouch_mode` | function | [include/flashvm/touch.h:78](../include/flashvm/touch.h#L78) |
| `fvm_input_remove_key_listener` | function | [include/flashvm/keyboard.h:92](../include/flashvm/keyboard.h#L92) |
| `fvm_input_reset_keyboard` | function | [include/flashvm/keyboard.h:81](../include/flashvm/keyboard.h#L81) |
| `fvm_input_set_gesture_event_mask` | function | [include/flashvm/gesture_event.h:70](../include/flashvm/gesture_event.h#L70) |
| `fvm_input_set_keyboard` | function | [include/flashvm/keyboard.h:73](../include/flashvm/keyboard.h#L73) |
| `fvm_input_set_keyboard_focus` | function | [include/flashvm/keyboard.h:97](../include/flashvm/keyboard.h#L97) |
| `fvm_input_set_max_touch_points` | function | [include/flashvm/touch.h:68](../include/flashvm/touch.h#L68) |
| `fvm_input_set_multitouch_mode` | function | [include/flashvm/touch.h:77](../include/flashvm/touch.h#L77) |
| `FVM_MEDIA_AUDIO_MIX_MAX_INPUTS` | macro / define | [include/flashvm/multimedia.h:19](../include/flashvm/multimedia.h#L19) |
| `fvm_meta_call` | function | [include/flashvm/meta_call.h:22](../include/flashvm/meta_call.h#L22) |
| `fvm_meta_register` | function | [include/flashvm/metamethod.h:22](../include/flashvm/metamethod.h#L22) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:167](../include/flashvm/movieclip.h#L167) |
| `fvm_movieclip_dispatch_clip_actions` | function | [include/flashvm/clip_actions.h:58](../include/flashvm/clip_actions.h#L58) |
| `fvm_movieclip_dispatch_clip_input` | function | [include/flashvm/clip_actions.h:76](../include/flashvm/clip_actions.h#L76) |
| `fvm_movieclip_dispatch_input` | function | [include/flashvm/clip_actions.h:93](../include/flashvm/clip_actions.h#L93) |
| `fvm_movieclip_dispatch_key_press` | function | [include/flashvm/clip_actions.h:106](../include/flashvm/clip_actions.h#L106) |
| `fvm_movieclip_render_view` | function | [include/flashvm/movieclip.h:189](../include/flashvm/movieclip.h#L189) |
| `fvm_movieclip_set_sound_callback` | function | [include/flashvm/movieclip.h:26](../include/flashvm/movieclip.h#L26) |
| `fvm_movieclip_swf_document_info` | function | [include/flashvm/movieclip.h:42](../include/flashvm/movieclip.h#L42) |
| `FVM_MovieClipSoundCallback` | callback typedef | [include/flashvm/movieclip.h:21](../include/flashvm/movieclip.h#L21) |
| `fvm_native_lease_create` | function | [include/flashvm/native_lease.h:38](../include/flashvm/native_lease.h#L38) |
| `fvm_native_module_function` | function | [include/flashvm/native_module.h:175](../include/flashvm/native_module.h#L175) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../include/flashvm/value.h#L184) |
| `fvm_register_function` | function | [include/flashvm/value.h:153](../include/flashvm/value.h#L153) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_runtime_acceleration` | function | [include/flashvm/acceleration.h:26](../include/flashvm/acceleration.h#L26) |
| `fvm_runtime_compute_info` | function | [include/flashvm/compute_provider.h:82](../include/flashvm/compute_provider.h#L82) |
| `fvm_runtime_copy_backend` | function | [include/flashvm/acceleration.h:33](../include/flashvm/acceleration.h#L33) |
| `fvm_runtime_copy_bytes` | function | [include/flashvm/acceleration.h:44](../include/flashvm/acceleration.h#L44) |
| `fvm_runtime_create` | function | [include/flashvm/flashvm.h:74](../include/flashvm/flashvm.h#L74) |
| `fvm_runtime_create_with_compute` | function | [include/flashvm/compute_provider.h:72](../include/flashvm/compute_provider.h#L72) |
| `fvm_runtime_destroy` | function | [include/flashvm/flashvm.h:78](../include/flashvm/flashvm.h#L78) |
| `fvm_scene3d_clip_get_pose` | function | [include/flashvm/scene3d.h:134](../include/flashvm/scene3d.h#L134) |
| `fvm_scene3d_clip_relative_pose` | function | [include/flashvm/scene3d.h:362](../include/flashvm/scene3d.h#L362) |
| `fvm_scene3d_clip_set_pose` | function | [include/flashvm/scene3d.h:126](../include/flashvm/scene3d.h#L126) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_subtree_projection_state` | function | [include/flashvm/scene3d.h:640](../include/flashvm/scene3d.h#L640) |
| `fvm_scene3d_clip_world_pose` | function | [include/flashvm/scene3d.h:148](../include/flashvm/scene3d.h#L148) |
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:77](../include/flashvm/scene3d.h#L77) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:70](../include/flashvm/scene3d.h#L70) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_project_centerline_device` | function | [include/flashvm/scene3d.h:601](../include/flashvm/scene3d.h#L601) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:87](../include/flashvm/scene3d.h#L87) |
| `fvm_scene3d_screen_stroke_outline_device` | function | [include/flashvm/scene3d.h:620](../include/flashvm/scene3d.h#L620) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `fvm_sound_pcm_extract` | function | [include/flashvm/sound_pcm_extract.h:40](../include/flashvm/sound_pcm_extract.h#L40) |
| `fvm_sound_sample_data_pcm` | function | [include/flashvm/sound_sample_data.h:39](../include/flashvm/sound_sample_data.h#L39) |
| `fvm_stage3d_configure_extended_reference` | function | [include/flashvm/stage3d.h:88](../include/flashvm/stage3d.h#L88) |
| `fvm_stage3d_configure_standard_reference` | function | [include/flashvm/stage3d.h:97](../include/flashvm/stage3d.h#L97) |
| `fvm_stage3d_memory` | function | [include/flashvm/stage3d.h:27](../include/flashvm/stage3d.h#L27) |
| `fvm_stage3d_mesh_renderer_info` | function | [include/flashvm/stage3d_renderer.h:72](../include/flashvm/stage3d_renderer.h#L72) |
| `fvm_stage3d_renderer_info` | function | [include/flashvm/stage3d_renderer.h:47](../include/flashvm/stage3d_renderer.h#L47) |
| `fvm_stage3d_set_renderer` | function | [include/flashvm/stage3d_renderer.h:40](../include/flashvm/stage3d_renderer.h#L40) |
| `fvm_stage_get_frame_rate` | function | [include/flashvm/stage.h:61](../include/flashvm/stage.h#L61) |
| `fvm_stage_get_quality` | function | [include/flashvm/stage.h:72](../include/flashvm/stage.h#L72) |
| `fvm_stage_get_update` | function | [include/flashvm/stage.h:115](../include/flashvm/stage.h#L115) |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:128](../include/flashvm/stage.h#L128) |
| `fvm_stage_request_update` | function | [include/flashvm/stage.h:110](../include/flashvm/stage.h#L110) |
| `fvm_stage_set_display_scale` | function | [include/flashvm/stage.h:54](../include/flashvm/stage.h#L54) |
| `fvm_stage_set_quality` | function | [include/flashvm/stage.h:77](../include/flashvm/stage.h#L77) |
| `fvm_stage_take_update` | function | [include/flashvm/stage.h:121](../include/flashvm/stage.h#L121) |
| `fvm_stage_toggle_quality` | function | [include/flashvm/stage.h:82](../include/flashvm/stage.h#L82) |
| `fvm_stage_video_composite` | function | [include/flashvm/stage_video.h:173](../include/flashvm/stage_video.h#L173) |
| `fvm_stage_video_get_rotation` | function | [include/flashvm/stage_video.h:120](../include/flashvm/stage_video.h#L120) |
| `fvm_stage_video_set_rotation` | function | [include/flashvm/stage_video.h:113](../include/flashvm/stage_video.h#L113) |
| `fvm_standard_keyboard_install` | function | [include/flashvm/keyboard.h:127](../include/flashvm/keyboard.h#L127) |
| `fvm_standard_selection_install` | function | [include/flashvm/keyboard.h:123](../include/flashvm/keyboard.h#L123) |
| `fvm_styxrpc_module_lease` | function | [include/flashvm/styxrpc_module.h:90](../include/flashvm/styxrpc_module.h#L90) |
| `fvm_styxrpc_module_unload` | function | [include/flashvm/styxrpc_module.h:100](../include/flashvm/styxrpc_module.h#L100) |
| `fvm_swf_font4_open` | function | [include/flashvm/swf_font4.h:34](../include/flashvm/swf_font4.h#L34) |
| `fvm_swf_sound_at` | function | [include/flashvm/swf_sound.h:169](../include/flashvm/swf_sound.h#L169) |
| `fvm_swf_sound_count` | function | [include/flashvm/swf_sound.h:165](../include/flashvm/swf_sound.h#L165) |
| `fvm_swf_sound_event_at` | function | [include/flashvm/swf_sound.h:73](../include/flashvm/swf_sound.h#L73) |
| `fvm_swf_sound_event_count` | function | [include/flashvm/swf_sound.h:69](../include/flashvm/swf_sound.h#L69) |
| `fvm_swf_sound_event_envelope` | function | [include/flashvm/swf_sound.h:77](../include/flashvm/swf_sound.h#L77) |
| `fvm_swf_sound_event_submit` | function | [include/flashvm/swf_sound.h:195](../include/flashvm/swf_sound.h#L195) |
| `fvm_swf_sound_info` | function | [include/flashvm/swf_sound.h:173](../include/flashvm/swf_sound.h#L173) |
| `fvm_swf_sound_mixer_close` | function | [include/flashvm/swf_sound_mixer.h:184](../include/flashvm/swf_sound_mixer.h#L184) |
| `FVM_SWF_SOUND_MIXER_CONVERT` | macro / define | [include/flashvm/swf_sound_mixer.h:24](../include/flashvm/swf_sound_mixer.h#L24) |
| `fvm_swf_sound_mixer_create` | function | [include/flashvm/swf_sound_mixer.h:88](../include/flashvm/swf_sound_mixer.h#L88) |
| `fvm_swf_sound_mixer_create_configured` | function | [include/flashvm/swf_sound_mixer.h:69](../include/flashvm/swf_sound_mixer.h#L69) |
| `FVM_SWF_SOUND_MIXER_DECLICK` | macro / define | [include/flashvm/swf_sound_mixer.h:26](../include/flashvm/swf_sound_mixer.h#L26) |
| `fvm_swf_sound_mixer_get_config` | function | [include/flashvm/swf_sound_mixer.h:83](../include/flashvm/swf_sound_mixer.h#L83) |
| `fvm_swf_sound_mixer_info` | function | [include/flashvm/swf_sound_mixer.h:176](../include/flashvm/swf_sound_mixer.h#L176) |
| `fvm_swf_sound_mixer_read` | function | [include/flashvm/swf_sound_mixer.h:157](../include/flashvm/swf_sound_mixer.h#L157) |
| `fvm_swf_sound_mixer_stop_all` | function | [include/flashvm/swf_sound_mixer.h:180](../include/flashvm/swf_sound_mixer.h#L180) |
| `fvm_swf_sound_mixer_submit` | function | [include/flashvm/swf_sound_mixer.h:95](../include/flashvm/swf_sound_mixer.h#L95) |
| `fvm_swf_sound_output_close` | function | [include/flashvm/swf_sound_output.h:201](../include/flashvm/swf_sound_output.h#L201) |
| `fvm_swf_sound_output_create` | function | [include/flashvm/swf_sound_output.h:56](../include/flashvm/swf_sound_output.h#L56) |
| `fvm_swf_sound_output_info` | function | [include/flashvm/swf_sound_output.h:178](../include/flashvm/swf_sound_output.h#L178) |
| `fvm_swf_sound_output_pause` | function | [include/flashvm/swf_sound_output.h:174](../include/flashvm/swf_sound_output.h#L174) |
| `fvm_swf_sound_output_pump` | function | [include/flashvm/swf_sound_output.h:148](../include/flashvm/swf_sound_output.h#L148) |
| `fvm_swf_sound_output_set_release` | function | [include/flashvm/swf_sound_output.h:188](../include/flashvm/swf_sound_output.h#L188) |
| `fvm_swf_sound_output_stop` | function | [include/flashvm/swf_sound_output.h:184](../include/flashvm/swf_sound_output.h#L184) |
| `fvm_swf_sound_output_stop_release` | function | [include/flashvm/swf_sound_output.h:196](../include/flashvm/swf_sound_output.h#L196) |
| `fvm_swf_sound_read_pcm` | function | [include/flashvm/swf_sound.h:189](../include/flashvm/swf_sound.h#L189) |
| `fvm_swf_sound_submit` | function | [include/flashvm/swf_sound.h:200](../include/flashvm/swf_sound.h#L200) |
| `fvm_swf_sound_voice_close` | function | [include/flashvm/swf_sound.h:161](../include/flashvm/swf_sound.h#L161) |
| `fvm_swf_sound_voice_info` | function | [include/flashvm/swf_sound.h:141](../include/flashvm/swf_sound.h#L141) |
| `fvm_swf_sound_voice_open` | function | [include/flashvm/swf_sound.h:99](../include/flashvm/swf_sound.h#L99) |
| `fvm_swf_sound_voice_read` | function | [include/flashvm/swf_sound.h:157](../include/flashvm/swf_sound.h#L157) |
| `fvm_swf_stage_bounds` | function | [include/flashvm/swf.h:45](../include/flashvm/swf.h#L45) |
| `FVM_SWFSoundEnvelope` | struct | [include/flashvm/swf_sound.h:55](../include/flashvm/swf_sound.h#L55) |
| `FVM_SWFSoundEvent` | struct | [include/flashvm/swf_sound.h:41](../include/flashvm/swf_sound.h#L41) |
| `FVM_SWFSoundInfo` | struct | [include/flashvm/swf_sound.h:16](../include/flashvm/swf_sound.h#L16) |
| `FVM_SWFSoundMixerConfig` | struct | [include/flashvm/swf_sound_mixer.h:33](../include/flashvm/swf_sound_mixer.h#L33) |
| `FVM_SWFSoundOutputInfo` | struct | [include/flashvm/swf_sound_output.h:38](../include/flashvm/swf_sound_output.h#L38) |
| `FVM_SWFSoundVoice` | struct | [src/swf/sound_voice.cpp:15](../src/swf/sound_voice.cpp#L15) |
| `FVM_SWFSoundVoiceInfo` | struct | [include/flashvm/swf_sound.h:82](../include/flashvm/swf_sound.h#L82) |
| `fvm_table_set_metatable` | function | [include/flashvm/table.h:34](../include/flashvm/table.h#L34) |
| `fvm_timers_poll` | function | [include/flashvm/timers.h:22](../include/flashvm/timers.h#L22) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
