# Stage3D: context and owner boundary (FP11.0 / SWF 13)

**0.3060.** [Context3D.maxBackBufferWidth / maxBackBufferHeight](AVM2_CONTEXT3D_BUFFER_LIMITS.md). The FP15 limits apply per axis and belong to one context.

[AS3 programs (R14)](AVM2_STAGE3D_PROGRAMS.md).

[Русский](AVM2_STAGE3D.ru.md) · [Graphics device ABI](GRAPHICS_DEVICE.md) · [Runnable AS3 tutorial](../examples/actionscript/swf13_stage3d/README.md)

[AS3 geometry buffers](AVM2_STAGE3D_BUFFERS.md)
[AS3 textures](AVM2_STAGE3D_TEXTURES.md).

[Constrained Stage3D profile](AVM2_CONTEXT3D_PROFILE.md) (FP11.4; added in 0.2770).
[Stage3D profile matching](AVM2_STAGE3D_PROFILE_MATCHING.md) (0.2775, FP11.8/12).
[Buffer usage hint](AVM2_CONTEXT3D_BUFFER_USAGE.md) (0.2776, FP12).
[RectangleTexture](AVM2_RECTANGLE_TEXTURE.md) (0.2777, FP11.8).

## Architecture

Stage3D introduces a presentation plane distinct from the ordinary display list.
R13–R18 provide zero to four portable planes on the active main Stage.
An embedding context defaults to one; the desktop selects four.
The plane and its Context3D are managed native values. The VM keeps their
identities through GC; the Context3D owns an actual graphics device, not a
synthetic driver string. Both the interpreter and native JIT invoke the same
C API for configuration, clear, present and resource destruction.

Class names, the typed vector and `Event.CONTEXT3D_CREATE` require the FP11.0
profile in SWF 13. The caller must belong to the same Stage origin, consistent
with the existing StageVideo handle access. No new file or network permissions
are introduced.

## Supported API

| Name | Contract |
| --- | --- |
| `Stage.stage3Ds:Vector.<Stage3D>` | Fresh fixed vector of host-configured length, with stable handles for surviving indices. No direct construction of a native plane. |
| `Stage3D.context3D:Context3D` | Read-only; null until creation and after disposal. |
| `Stage3D.x, y:Number` | Mutable placement in Stage pixels; starts at 0. Used by the host compositor for the presented layer. |
| `Stage3D.visible:Boolean` | Initially true; stored independently of context and rendering. |
| `Stage3D.requestContext3D(mode:String = "auto"):void` | Queue an owner request; auto [probes GLES](STAGE3D_GLES.md), software selects CPU; unknown mode raises ArgumentError. Every accepted request has its own completion boundary; each plane's pending queue is bounded to 1024. One request per render boundary, round-robin across planes. |
| `Context3DRenderMode.AUTO, SOFTWARE` | Read-only strings auto and software. |
| `Event.CONTEXT3D_CREATE` | String context3DCreate, delivered on the plane after a context exists. |
| `ErrorEvent.ERROR` | Delivered on the plane on device-creation failure. |
| `Context3D.driverInfo:String` | [Driver and counters](FVM_STAGE3D_RENDERER_INFO.md). A live context reports CPU, hybrid OpenGL ES 3 or diagnostic software GLES. A retired handle reports "Disposed". |
| [Context3D.configureBackBuffer](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) · [fvm_stage_set_display_scale](FVM_STAGE_SET_DISPLAY_SCALE.md) | Positive pixels ≤ 4096 and within the device's 32 MiB logical budget. [antiAlias](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) accepts 0, 2, 4 or 8; true (default) allocates D24S8 per sample, false allocates color only; other counts raise Error. Prior surfaces survive refused configuration. |
| `Context3D.clear(red:Number=0,green:Number=0,blue:Number=0,alpha:Number=1,depth:Number=1,stencil:uint=0,mask:uint=0xffffffff):void` | Fill the active render target; components clamp to [0,1] and round to RGBA8, NaN to zero. Mask bits 0/1/2 select color/depth/stencil. Absent attachments have no effect. Requires configured surface. |
| `Context3D.present():void` | Copy back to front, end a selected texture scope and advance the native presentation serial. Request a host redraw. |
| `Context3D.dispose(recreate:Boolean=true):void` | Release surfaces and handles immediately. If recreate is true, queue a new context at the next owner boundary; false leaves null. Disposal cancels queued requests. Old references remain disposed. |

## Ownership and calling order

1. Register the plane's listener before requesting a context. The request returns
   without calling guest code. The embedding owner calls
   [fvm_stage_prepare_render](FVM_STAGE_PREPARE_RENDER.md) at the next
   presentation boundary, never from an already running ActionScript handler.
2. On completion, the managed context is published before the event; a request
   from a listener is serviced only on a later boundary. Requesting again with
   an existing context of the same requested profile notifies using the existing identity. Since 0.2770 a different admitted profile creates a new generation.
3. Configure and clear the back buffer; only present changes the host-visible
   front image. The embedding owner can copy it using
   [fvm_stage3d_info](FVM_STAGE3D_INFO.md) and
   [fvm_stage3d_readback](FVM_STAGE3D_READBACK.md).
4. Dispose releases the native device; a successful movie replacement retires
   the old plane even if old managed references survive. Collection or context
   destruction releases the device as a fallback. No native handle escapes.

## Current boundaries

The four-plane limit and CPU backend are explicit portable FlashVM decisions,
not a claim of Adobe desktop GPU equivalence. AGAL triangle drawing with optional D24S8, depth and [stencil](AVM2_CONTEXT3D_STENCIL.md) is available. [Shader texture sampling](GRAPHICS_AGAL_TEXTURE.md) is available in the CPU reference. [Reference AS3 targets](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) support 2D and cube faces, temporary D24S8 and a first-clear gate. See [driver support and remaining limits](STAGE3D_GLES.md). [Stage layer composition](FVM_STAGE3D_COMPOSITE.md) reads front above video and below the 2D display list.
The second profile argument is admitted from FP11.4; later profiles and exact constrained presentation remain in their roadmap stages. The new host readback is a FlashVM extension, not an Adobe API.
The logical budget is per device, not process RSS.

[Lifecycle implementation](../src/avm2/stage3d_objects.cpp) ·
[Common call implementation](../src/avm2/stage3d_calls.cpp) ·
[Native regression](../tests/avm2_stage3d.cpp) ·
[Roadmap R13–R18](SWF13_3D_ROADMAP.md).
[AS3 vertex attributes](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.md) · [Context3DVertexBufferFormat](AVM2_CONTEXT3D_VERTEX_FORMAT.md).

[Reference color triangle drawing](AVM2_CONTEXT3D_DRAW_TRIANGLES.md).

[AS3 color pipeline edits](AVM2_CONTEXT3D_PIPELINE.md) · [Depth API](AVM2_CONTEXT3D_DEPTH.md).

[drawToBitmapData](AVM2_CONTEXT3D_DRAW_TO_BITMAP_DATA.md) captures the active surface without presenting.

See the [C composition API](FVM_STAGE3D_COMPOSITE.md) for visibility, placement, stage-to-raster view and clipping. Up to four independent planes. Physical host validation remains open.

## Multiple planes and hosting

[Configure count and alpha](FVM_STAGE3D_CONFIGURE.md) before SWF load or between frames. Each admitted index has an independent Context3D and its own 32 MiB logical budget. Shrinking drops native resources and cancels pending requests for removed contexts; old handles never revive on growth. Surviving indices retain identity. FlashVM paints lower to higher index with an opaque viewport by default. A standalone application can choose source-over without changing guest ARGB/RGBA rendering or readback. [AIR SDK Stage3D](https://airsdk.dev/reference/actionscript/3.0/flash/display/Stage3D.html) describes historical opacity and the separate layer above StageVideo; exact index order and GPU parity need Adobe comparison.

## Host-reported device loss

The [host loss C call](FVM_STAGE3D_LOSE.md) keeps Stage3D but immediately retires its Context3D and old resources, replacing queued requests with one recreation at a future presentation boundary. Independent planes continue running. The application must rebuild its resources on context3DCreate. This is a testable CPU policy; physical GPU event delivery and Adobe parity remain open.

**0.2778:** [CPU baselineExtended](AVM2_STAGE3D_EXTENDED.md) — explicit opt-in, RGBA8 2D/NPOT up to 4096 and 13 mips; no cube/ATF or GPU expansion.

**0.2779:** [AGAL wrap U/V](AVM2_STAGE3D_WRAP.md) — SWF24/FP13, independent axes for 2D; dynamic setSamplerStateAt and GPU remain open.

**0.2780:** [Native fs state](GRAPHICS_PROGRAM_SAMPLER_STATE.md) — bank, ignoresampler, unified preflight/work; AS3 admission remains open.

**0.2781:** [Guest fs state](AVM2_CONTEXT3D_SET_SAMPLER_STATE.md) — FP11.6/SWF19, three classes, method and AGAL ignoresampler; FP13/SWF24 axes, CPU subset, GPU remains open.

[FP21 · Context3D.totalGPUMemory](SWF32_SUBSET.md#targets).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage3d_info` | function | [include/flashvm/stage3d.h:20](../include/flashvm/stage3d.h#L20) |
| `fvm_stage3d_readback` | function | [include/flashvm/stage3d.h:34](../include/flashvm/stage3d.h#L34) |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:128](../include/flashvm/stage.h#L128) |
| `fvm_stage_set_display_scale` | function | [include/flashvm/stage.h:54](../include/flashvm/stage.h#L54) |
<!-- source-links:end -->
