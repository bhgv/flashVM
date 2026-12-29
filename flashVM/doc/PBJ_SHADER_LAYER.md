# Native retained PBJ raster layers

[Русский](PBJ_SHADER_LAYER.ru.md) · [Native C filter API](FVM_PBJ_FILTER_RENDER_RGBA8.md) · [Tutorial](../examples/embedding/pbj_shader_layer/README.md)

A detached movie raster recording owns its paint commands and numeric filter
settings independently of the VM that originally authored the scene. The
native PBJ layer variant now carries copied program bytes, exact uniforms,
the XY coordinate offset, primary texture index and signed pixel margins.
It uses the common [fvm_pbj_filter_render_rgba8](FVM_PBJ_FILTER_RENDER_RGBA8.md)
C90 service for execution; it never stores a managed Shader, ShaderData,
BitmapData or callback into ActionScript.

## Pipeline

1. A native caller initializes an internal [`FVM_DisplayFilter`](../src/render/display_effects.hpp#L89) of kind
   [`FVM_FILTER_SHADER`](../src/render/display_effects.hpp#L28) and supplies source-generated PBJ code, copied
   input cells, coordinate offset or sentinel, source index and extensions.
2. The internal [`fvm_movie_raster_effect`](../src/render/movie_raster.hpp#L100) takes the ordered filter list into
   the recording. The record's memory accounting includes program bytes
   and uniforms. The native cache key contains the full payload, not a
   borrowed address.
3. The recorder sizes the work layer conservatively using positive margins
   on each side. The whole source is replayed before offscreen output
   clipping. If a necessary work plane cannot be obtained, fail instead of
   substituting a viewport-clipped source.
4. The [native layer adapter](../src/render/display_filter_shader.cpp)
   measures the current nonzero-alpha coverage, treats that rectangle as
   its source, compiles the copied PBJ program and asks the C service to
   compute the extended grid into a transparent private raster.
5. The filter replaces the isolated plane only after success, including
   clearing old pixels removed by negative extensions. Row padding is
   untouched. Composition and the existing retained cache then use the
   completed pixels.

## Current finite profile and boundaries

Since 0.2621 the owner-thread adapter also serves
`DisplayObject.filters = [new ShaderFilter(shader)]`. The setter captures
the private execution Shader rather than the public mutable reference,
validates the finite plan and stores its code, effective uniform cells,
signed extensions, coordinate cell and source index in the shared scene
record. A replacement is published only after the whole list is accepted.
Ordinary filters may be mixed in the same list. The getter recreates a
typed ShaderFilter and Shader with original wire metadata and effective
numeric arrays; the primary input is unbound (the layer supplies it).
The returned list, Shader and arrays are independent; reassign the
Shader to the filter after editing its parameters, then reassign the list.
The public Shader identity and arbitrary dynamic fields are not preserved.
The copied scene shader payload is bounded by the existing 32 KiB filter-list
limit, counted as program bytes, exact double uniform cells, and since
0.2623 packed additional texture cells (four bytes each plus ten bytes per
descriptor). This is an existing aggregate payload bound, not a file
permission or sandbox rule.

See the owner adapter `read_shader_layer` and `make_shader_layer` in [source](../src/avm2/shader_filter_layer.cpp),
portable record [`fvm_clip_shader_store`](../src/standard/clip_shader_state.cpp#L224) / [`fvm_clip_shader_restore`](../src/standard/clip_shader_state.cpp#L256) in [source](../src/standard/clip_shader_state.cpp), and
[AS3 walkthrough](../examples/actionscript/swf10_shader_filter_layer/README.md).
The source-built program exercises mixed order, signed margins, independent
getters, rejected replacement, GC, actual source sampling and reassigning
a reconstructed shader in interpreter and JIT.

The source is the tight nonzero-alpha rectangle of the current isolated
raster, in device pixels. Empty coverage is a no-op; an empty output
extent clears the layer. The layer profile accepts a four-channel primary texture and RGB/RGBA output,
with copied uniform cells and explicit source index. Since 0.2622, a native
record may also own packed additional textures with 1–4 declared channels,
admitted by [the shared C binding set](FVM_PBJ_FILTER_TEXTURE_SET_INIT.md).
Each copied texture contributes to the recording budget and exact cache key;
the [sample callback](FVM_PBJ_FILTER_TEXTURE_SET_SAMPLE.md) uses ZERO border.
Insufficient cache-key capacity selects ordinary replay, never stale output.
Since 0.2623 the AS3 setter captures every nonprimary declared texture
through the same owner-local snapshot service used by ShaderJob. The first
texture in declaration order is the four-channel layer source, even if its
wire index is larger than another index. Other inputs accept BitmapData,
little-endian binary32 ByteArray, or Vector.<Number> with valid finite cells
and dimensions. Missing or invalid inputs reject the entire assignment.
Contents are captured when assigning the display list: mutations after
constructing a ShaderFilter but before assigning the list are visible;
mutations afterwards do not change the retained layer.

The portable scene record stores optional packed LE words (index, channels,
width, height, binary32 cells), with exact finite values and no VM reference.
On reading filters each additional input is a new little-endian ByteArray
with reconstructed dimensions and position zero; original input type and
identity are not preserved. Reassign the list after editing the copy to
publish new texture content. The [multi-texture AS3 tutorial](../examples/actionscript/swf10_shader_filter_layer_textures/README.md)
demonstrates declaration order, bitmap and vector capture, getter ByteArray,
reassignment, missing input refusal, zero border and GC. The adapter uses
the existing checked finite plan, straight RGBA and zero outside the
source; no GPU or certified historical alpha/geometry parity. The native
plane axis limit is 4096; private raster and float storage consume the
existing replay scratch budget. Decoder/plan allocation is separately
bounded by the C PBJ parser and compiler limits. Native replay is synchronous. Since 0.2624 the public
[polled raster C ABI](FVM_MOVIE_RASTER_DRAW_SHADER_POLL.md) allows a host
to refuse any actual PBJ output sample while preserving the previous
destination frame. Synchronous owner-local replay uses the same poll
with the existing work counter and worker-cancellation check. Cache
hits do no sample work; other painting and plan compilation are not
polled by this adapter.
These boundaries are recorded in [the host/compatibility journal](SWF_HOST_LIMITS.md).

The new [runnable C++98 tutorial](../examples/embedding/pbj_shader_layer/README.md)
uses an entirely offscreen red rectangle and an original shader forcing
opaque alpha, so two black pixels appear inside the viewport after
expansion. The [regression](../tests/display_shader_filter.cpp) also checks
negative margins, atomic budget refusal, preserved padding and cache
invalidation after bytecode modification. The core filter service is C90;
the internal C++ append API remains private, while the opaque capture/replay lifecycle is now public C90. Next: historical source bounds/alpha and GPU profile comparisons, broader cancellation outside PBJ samples and larger resource profiles.

Owner-local replay also charges decoder/plan preparation and the static decoded operation count per sample, as described in [PBJ preparation polling](PBJ_PREPARE_POLL.md). Detached sample-only polling is unchanged. The [extended C API](FVM_MOVIE_RASTER_DRAW_SHADER_WORK_POLL.md) lets a standalone host independently poll preparation and account for sample work.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_clip_shader_restore` | function | [src/standard/clip_shader_state.cpp:256](../src/standard/clip_shader_state.cpp#L256) |
| `fvm_clip_shader_store` | function | [src/standard/clip_shader_state.cpp:224](../src/standard/clip_shader_state.cpp#L224) |
| `FVM_DisplayFilter` | struct | [src/render/display_effects.hpp:89](../src/render/display_effects.hpp#L89) |
| `FVM_FILTER_SHADER` | enum constant | [src/render/display_effects.hpp:28](../src/render/display_effects.hpp#L28) |
| `fvm_movie_raster_effect` | function | [src/render/movie_raster.hpp:100](../src/render/movie_raster.hpp#L100) |
| `fvm_pbj_filter_render_rgba8` | function | [include/flashvm/pbj_filter_render.h:60](../include/flashvm/pbj_filter_render.h#L60) |
<!-- source-links:end -->
