# Native AGAL2 subset (R26)

[Русский](GRAPHICS_AGAL2.ru.md) · [AGAL1](GRAPHICS_PROGRAM.md) ·
[SWF25](SWF25_SUBSET.md) · [Roadmap](SWF13_3D_ROADMAP.md)

0.2796 introduced explicit opt-in via
[`FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET`](../include/flashvm/graphics_program.h#L87) in
[fvm_graphics_program_upload_options](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.md).
The version-2 header is preserved in each stage's immutable checked IR.
The [Adobe AGAL register table](https://help.adobe.com/en_US/as3/dev/as3_devguide.pdf#page=1152)
documents 26 temporary registers in each AGAL2 stage.

| Resource | AGAL1 | Native AGAL2 subset at 0.2796 |
| --- | --- | --- |
| Temporary registers per stage | 8 | 26 |
| Instructions per stage | 200 | 200 (current bound) |
| vc / fc / varyings | 128 / 28 / 8 | Unchanged |
| Color output | 1 | 1 |
| Shader operations | existing AGAL1 subset | same operations |

All direct temporary operands and indirect vertex indices are checked
against the exact stage version, including write masks and initialization.
The same shared evaluator handles direct/bound/raster invocations; source
lowering declares the correct bank in GLSL120 and ESSL100. No public
input/output struct changes. The fixed plan grows only by version metadata;
temporary execution storage remains bounded. A version-one stage never
receives extra registers by setting this flag. Stages are individually
versioned; mixed pairs are permitted if independently verified and linked.
The legacy upload and constrained devices refuse AGAL2; a failure
retains the previous pair. Unknown version and new unsupported opcodes
remain rejected, with no silent demotion to version one. The guest
Program3D path does not set this opt-in.

## Validation

[Generated C90 tests](../tests/graphics_program_agal2.c) cover 162
stage/version/register combinations and 52 uninitialized lane cases,
including legacy upload and constrained refusal. A genuine AGAL2 pair
uses vt25 as a relative vc matrix index and ft25 in tex. The CPU reference
and independent [Mesa EGL oracle](../tests/graphics_program_mesa.py)
on GLSL120 and ESSL100 return the same RGBA (64,96,128,255).
Regression tests: AGAL1 arithmetic, masks, constants, sampler state,
wrap, constrained, draw (mip/RTT), render target, multisample and device.

This is not Standard-profile support. Expanded constant/varying and
instruction budgets, flow control, derivatives, MRT, float textures,
guest admission and real hardware remain open. R25 acceptance remains
open, as do the deferred provider integrations.

## fc (0.2799)

AGAL2 now admits all 64 fragment constants fc0…fc63, including
matrix row masks. AGAL1 remains limited to fc0…fc27. The explicit
[fvm_graphics_program_set_constants_options](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS_OPTIONS.md)
with AGAL2_SUBSET writes the extended bank without requiring a bound
program; the old setter retains its limits. The vertex bank remains
128. Public input/output records are unchanged: the existing
constants[128][4] suffices; the opaque device's fragment bank grows
by 576 bytes. Context loss clears the entire bank. Constrained devices
reject the opt-in write; a failed range or nonfinite lane leaves the
whole bank unchanged.

[Regression](../tests/graphics_program_agal2_constants.c) covers 130
version/index cases, matrix boundary, bound execution, version switching,
a 4×4 raster image and context loss. fc63 now changes the sampled
texel of the previous test pair: CPU, GLSL120 and ESSL100 Mesa agree
on RGBA (17,19,23,255), rather than (64,96,128,255).
Rechecked device, AGAL1, draw, RTT, multisample, Stage3D matching,
ATF v2, sampler, rectangle and wrap. Guest Standard admission, vc250,
varying10, additional AGAL2 instructions/budgets, MRT, float textures
and physical GPUs remain open.


Rebuilt on top of the independent 0.2798 register-JIT checkpoint: 1088 source files; Int32 loop test, SWF9–25 container matrix and the above graphics checks passed.

## vc (0.2800)

Native AGAL2 admits vc0…vc249; AGAL1 has vc0…vc127. The public legacy
constants[128][4] record is unchanged; a direct or relative read outside
its storage returns INVALID_ARGUMENT and preserves output. The new
[fvm_graphics_program_run_extended](FVM_GRAPHICS_PROGRAM_RUN_EXTENDED.md)
with [FVM_GraphicsShaderConstantBank](../include/flashvm/graphics_program.h#L129) supplies 250 float4 rows; exact
wire-stage limits remain independently enforced. Four matrix rows
starting at vc246 are legal, at vc247 they are not. Relative index
truncation, signed offset and row addition precede range checks.
GLSL/ESSL declare referenced direct constants or 128/250 vec4 in an
indirect bank.

AGAL2_SUBSET setter permits 250 device vc rows; the old setter retains
128. Bound evaluation and indexed CPU drawing use the full bank without
overflowing legacy records. Binding/reupload preserves and context loss
clears it. The opaque device grows by another 1952 bytes.

[Regression](../tests/graphics_program_agal2_vertex_constants.c): 502
direct cases, 248 relative cases, record size, rollback, matrix rows,
4×4 RGBA and context loss. The Mesa pair uses vc245 as index 246
for four high matrix rows; CPU, GLSL120 and ESSL100 agree on the prior
RGBA (17,19,23,255). Rechecked graphics and guest regressions and
register-JIT loop test. Varying10, instructions/budgets, MRT, float
textures, guest Standard, physical GPUs and R25 remain open.

## flow (0.2801)

Version-2 native stages admit the structured scalar conditions
`ife`, `ine`, `ifg` (greater or equal), `ifl` (strictly less), followed
by optional `els` and mandatory `eif`. Wire assignments follow the
[AGAL2 opcode table](https://webarchive-beta.loc.gov/playback-services/general/20240224010919mp_/https://www.adobe.com/devnet/flashplayer/articles/what-is-agal.html)
and the [version-2 assembler](https://github.com/Gamua/Starling-Framework/blob/master/starling/src/com/adobe/utils/AGALMiniAssembler.as).
Both comparison operands must be scalar replicated swizzles (xxxx,
yyyy, zzzz or wwww); reserved destination and marker operands are zero.
The [decoder](../src/capi/agal_decode.c) and
[path validator](../src/capi/agal_flow_decode.c) precompute forward
targets and intersect definite temporary, varying and output lane masks
at each join. Inputs used anywhere are tracked conservatively; vertex
varyings written in only one arm may be declared but cannot satisfy
a fragment read. Missing/duplicate markers, invalid operands and
incomplete assignments reject the upload transaction.

The local validation stack admits 16 nested conditions; this is a
FlashVM implementation budget, not an asserted historical hardware
limit. The existing 200-record cap remains. The CPU evaluator runs only
the selected arm, rejects nonfinite condition reads, and does not
publish output on an active arithmetic error. GLSL120/ESSL100 emit
structured scalar if/else. Texture and flow in the same stage remain
UNSUPPORTED (divergent helper sampling and implicit LOD not yet
implemented); texture in the other stage is legal. No public ABI
change, no guest Standard admission, no derivatives, and no new provider
claims.

[Regression](../tests/graphics_program_agal2_flow.c): all four comparisons
with less/equal/greater in both stages (24 cases), non-x swizzles,
nested branches, inactive invalid arithmetic, active error rollback,
path masks, linkage, malformed records, 16/17 nesting and exact
4x4 divergent fragment raster. [Mesa](../tests/graphics_program_mesa.py)
matches both vertex arms (RGBA 17,19,23,255 / 64,96,128,255) and all 16
red/green split-fragment pixels with GLSL120 and ESSL100. Rechecked
AGAL1/2, sampler state, draw, RTT, multisample, device and constrained
profiles. Remaining: 10 varyings, instruction budgets, derivatives,
texture/flow mixing, MRT/float textures, Standard guest/provider admission,
physical GPUs and R25 acceptance.

## tokens (0.2802)

The [AGAL register and token table](https://airsdk.dev/docs/development/appendixes/adobe-graphics-assembly-language-agal/agal-bytecode-format)
specifies 200 AGAL1 and 1024 AGAL2 tokens per shader stage. The
[versioned record-count check](../src/capi/agal_decode.c) now enforces
1…200 (4807 bytes maximum) and 1…1024 (24583 bytes maximum) separately.
The original [FVM_GRAPHICS_AGAL_MAX_SHADER_BYTES](../include/flashvm/graphics_program.h#L14)
remains 4807; the new [FVM_GRAPHICS_AGAL2_MAX_SHADER_BYTES](../include/flashvm/graphics_program.h#L21) exposes the
extended bound only for callers opting into the native subset.
The 7-byte header and 24-byte token are unchanged. Stage mismatch,
trailing bytes, empty or over-limit streams are rejected before allocation.
The guest byte-array path still admits only AGAL1.

[Program storage](../src/capi/graphics_program.c) is now one allocation:
header followed by exactly the two decoded instruction arrays. Creation
charges the header; a successful upload charges the actual retained
pair, not 200/1024 reserved records per stage. Replacement preflights the
shared device byte budget after subtracting the previous pair, and allocates
bounded temporary scratch without publishing anything. On failure,
including allocation, budget or linkage, old code, token, bound state
and used_bytes stay unchanged. Shrink, disposal and loss return retained
bytes. As before the logical budget excludes allocator metadata and
temporary replacement scratch. This changes reported retained memory
for AGAL1 as well, but not its wire or public record ABI.

[Regression](../tests/graphics_program_agal2_budget.c): 32 token
boundaries across versions/stages (0,1,199,200,201,1023,1024,1025),
result of a max-length instruction sequence, 1024-record conditional
jump beyond 8-bit offset, counted GLSL emission, two full banks at
exact retained budget and one byte short, concurrent ordinary buffer,
bound-token preservation, shrink and loss. Reference drawing retains
its existing triangle/sample/texture caps; a separate CPU ALU work
accounting review for larger shaders is open. Mesa comparisons for
the previously admitted short shaders remain green; no claim that
every 1024-token shader compiles on each GPU. Varying10, derivatives,
texture/flow mixing, MRT/float textures, Standard/provider admission
and R25 acceptance remain open.

The changed C modules and both new tests also passed ASan/UBSan; LeakSanitizer was unavailable in the traced host environment.

## varyings (0.2804)

The [AGAL register table](https://airsdk.dev/docs/development/appendixes/adobe-graphics-assembly-language-agal/agal-bytecode-format)
specifies eight varying rows for AGAL1 and ten for AGAL2. Validation now
enforces each stage's version separately. Fragment read masks must be
covered by definitely written vertex lanes, including every arm of a
structured branch. A varying written only conditionally may be declared,
but cannot satisfy an unconditional fragment read.

The original [FVM_GraphicsShaderInputs](../include/flashvm/graphics_program.h#L34) and [FVM_GraphicsShaderOutputs](../include/flashvm/graphics_program.h#L45)
records and eight-row macro are unchanged. The additive
[graphics_program2.h](../include/flashvm/graphics_program2.h) contains
[FVM_GRAPHICS_AGAL2_VARYINGS](../include/flashvm/graphics_program2.h#L16), [FVM_GraphicsShaderInputs2](../include/flashvm/graphics_program2.h#L21) (250 constants,
8 attributes, 10 varyings) and [FVM_GraphicsShaderOutputs2](../include/flashvm/graphics_program2.h#L32) (10 varying
outputs). Use [explicit run2](FVM_GRAPHICS_PROGRAM_RUN2.md),
[bound run2](FVM_GRAPHICS_PROGRAM_RUN_BOUND2.md), or
[bound vertex2](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX2.md).
Old calls reject potential v8/v9 reads or writes with INVALID_ARGUMENT
before evaluation or geometry reads; they never truncate output or
invent missing inputs. Version-one plans retain all existing limits even
with the new records. Only selected source lanes need be finite.

The common evaluator borrows bank views rather than copying full input
records; raster samples now carry only ten varying rows, with constants
borrowed from the owning device. Full results flow through homogeneous
clipping and perspective interpolation; no old record is reinterpreted.
GLSL/ESSL emit the actual used v8/v9 declarations. This does not certify
physical GPU uniform/varying capacity or Standard profile admission.

[Regression](../tests/graphics_program_agal2_varyings.c): 44 independently
versioned pairs, 0…10 varying bounds, partial masks, conditional writes,
failed reupload, legacy explicit/bound/vertex rejection, full direct and
bound execution and wrong-size rollback. Oversized triangle clipped and
drawn with both high rows yields an exact red/green split in 16 pixels;
independent Mesa GLSL120/ESSL100 match. Rechecked 14 older native graphics
programs and eight guest/JIT programs including the independent 0.2803
Number/integer register loop. AGAL2 derivatives, 16 samplers, depth output,
texture/flow mixing, float resources and actual Standard remain open.

<a id="samplers-02806"></a>
## 0.2806 — full 16 fragment sampler slots

AGAL1 limits fs to 0..7. With the explicit AGAL2 wire admission flag and a
version-two fragment, fs0..fs15 are accepted; vertex texture instructions
remain unsupported. The device and decoded per-stage state arrays hold
16 slots. Old APIs continue to enforce 0..7; native callers use the additive
functions below. AGAL1 bytecode still rejects fs8 even when its vertex
partner uses AGAL2, and querying a high fs on an AGAL1 fragment is invalid.

CPU texture preflight, actual fetch, implicit LOD, helper-work accounting,
GLSL/ESSL declarations and active render-target feedback checks share the
expanded bank. Successful bind/reupload publishes declared state except
ignoresampler. Texture disposal invalidates every weak slot, including
high slots; context loss clears all bindings and resets all effective state.
Constrained devices reject high native slots. No guest slot-count, public
record layout, provider ABI, or Standard capability changed.

[fvm_graphics_texture_bind2](FVM_GRAPHICS_TEXTURE_BIND2.md) · [fvm_graphics_texture_get_bound2](FVM_GRAPHICS_TEXTURE_GET_BOUND2.md) · [fvm_graphics_program_sampler2](FVM_GRAPHICS_PROGRAM_SAMPLER2.md) · [fvm_graphics_program_sampler_encoding2](FVM_GRAPHICS_PROGRAM_SAMPLER_ENCODING2.md) · [fvm_graphics_program_set_sampler_state2](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE2.md) · [fvm_graphics_program_get_sampler_state2](FVM_GRAPHICS_PROGRAM_GET_SAMPLER_STATE2.md)

[Regression](../tests/graphics_program_agal2_samplers.c): 34 independent
wire-version/index pairs, malformed high byte, same-slot conflict, negative
legacy/metadata queries, full 16 unique texels, all-active indexed draw,
bound reupload and ignoresampler, invalid state, cube mismatch, read cost,
disposal, real render-target feedback and restore. Both Mesa GLSL120 and
ESSL100 independently linked all 16 active uniforms and matched CPU RGBA
(136,136,16,255) at all 16 pixels. Hardware device capacity is unverified.
Derivatives, depth output, texture/flow mixing, ALU draw budget, float
resources, and guest Standard remain open.

<a id="draw-work-02807"></a>
## 0.2807 — bounded CPU shader work

A native pair containing AGAL2 now shares an independent cap of
[`FVM_GRAPHICS_DRAW_MAX_AGAL2_STEPS`](../include/flashvm/graphics_draw.h#L18) (= 16,777,216 record visits) per
indexed reference draw. This is a conservative implementation budget, not
an AGAL wire/profile limit. One unit per decoded token per evaluated vertex
or fragment, with all static flow records counted (including both arms).
Fragment helpers count the same number of records per helper as the
central invocation; mip read costs remain separately bounded. Repeated
indices are charged again because no invocation cache is assumed.

The gate runs before vertex fetch/execution and before fragment execution,
including depth/stencil updates or later discard. Whole-draw color,
depth/stencil, retained multisample state and texture publication remain
transactional on UNSUPPORTED (cap) or a non-OK caller-work response.
The optional counted API charges the same static record costs in addition
to its existing triangle, bounding-box, copy, texel and resolve units;
previously charged mip helper instructions are not double counted.
Pairs containing only AGAL1 retain their exact prior callback and limits.
No change to direct single-invocation calls, guest profile admission or GPU ABI.

[Regression](../tests/graphics_program_agal2_draw_work.c): independent
version pairs, exact 128 units for a 4x4 five-record fragment, both flow
arms, 192 units with mip helpers, one-short rollback, scoped RTT and MSAA,
hard-cap arithmetic, actual 128x128 draw with 1024 records exceeding the
cap by 12 charged visits (no callback), unchanged target after late denial,
and successful scissored draw. A future GPU backend must independently
define its submission cost and limits. Derivatives, depth output,
texture/flow mixing, float resources and actual Standard remain open.

<a id="flow-tex-02808"></a>
## 0.2808 — non-mip TEX inside structured flow

The native AGAL2 subset now admits texture sampling before, inside and
after scalar if/else blocks in a fragment stage if every declared sampler
uses mip=none. Unlike mip selection, the level-zero sample needs no
cross-lane coordinate derivative. Each invocation follows its own path;
an unselected path never evaluates its arithmetic or TEX coordinates.
Definite-assignment validation and sampler descriptor conflicts still apply
across both paths. All statically referenced textures must still be bound
and compatible, even for an untaken branch; feedback remains forbidden
for all referenced slots.

Declared mip modes other than none are rejected on upload in either
instruction order (including ignoresampler). At execution and counted
draw preflight, a bound sampler override or ignoresampler selecting
nearest/linear mip returns UNSUPPORTED before shader execution or output.
An unbound ordinary shader still uses its declared state. The conservative
draw estimate counts reads from both branches without helper visits.
GLSL/ESSL emit the actual control flow and sampling expressions; consumer
must configure non-mip filtering and matching min/mag filters. No physical
GPU/provider or guest Standard claim. Nonuniform mipmapped flow and explicit
ddx/ddy require a divergent helper-lane implementation and remain open,
as do depth output, float resources and R25 acceptance.

[Regression](../tests/graphics_program_agal2_flow_texture.c): both branches
write a temp, rejection of missing lane, high fs8/fs15 and v8, invalid
declared mip in both orders (existing flow test), unbound/ignored overrides,
missing skipped-slot resource, dynamic mip rejection with output and target
unchanged, and full indexed draw. Mesa GLSL120/ESSL100 independently
produced the exact red/green split at all 16 pixels.

## Aligned screen derivatives (v0.2810)

<a id="derivatives-02810"></a>

Native AGAL2 fragment opcodes 26 (ddx) and 27 (ddy) accept the unary
wire form, ordinary swizzles and destination masks. AGAL1 and vertex
derivatives remain unsupported. The CPU reference runs a complete 2x2
quad aligned to even framebuffer x and bottom-origin y. Neighbor
varyings use the same clipped triangle's perspective interpolation even
outside coverage/scissor; ddx is right minus left, ddy upper minus lower.
Every source is snapshotted across four lanes before writing any
destination, preserving masked and in-place operations. Failure to
interpolate or evaluate a helper rolls back the complete draw.

The subset admits straight-line single-sample rendering (backbuffer or
RTT); TEX, KIL, structured flow and MSAA combinations are unsupported.
Standalone calls without raster context return UNSUPPORTED without
publishing results. Static draw accounting charges four fragment
instruction visits per covered invocation. GLSL120 emits dFdx/dFdy,
ESSL100 explicitly requires GL_OES_standard_derivatives. Consumers must
provide the extension and honor the subset; higher-order derivatives
are not portable GPU behavior. No guest Standard, physical GPU,
derivative-in-divergent-flow or float/MRT acceptance is claimed.

[Regression](../tests/graphics_program_agal2_derivatives.c): stage/version
and operand validation, preserved pair/output, nonlinear high-varying
quad split at all 16 pixels, exact budget and MSAA rollback. Independent
Mesa GLSL120/ESSL100 produced the same 16 pixel colors.

## Texture samples in derivative quads (v0.2811)

<a id="derivative-textures-02811"></a>

Straight-line AGAL2 derivative plans now admit TEX before or after ddx
and ddy for mip=none. Every lane samples its own coordinates; register
snapshots then differentiate the actual sampled values. Both declared
and effective sampler state must disable mip selection. The effective
state is rechecked at draw preflight and execution, including ignored
high slots. Four lanes are charged for each nearest/bilinear sample
(4/16 texel reads per instruction per covered invocation) in addition
to four sets of shader visits. Resource/coordinate/provider failure in
any lane rolls back the full draw. Ordinary explicit invocation still
requires raster context for derivatives.

[CPU regression](../tests/graphics_program_agal2_derivatives.c) now also
differentiates fs15 samples from an asymmetric 4x4 RGBA8 texture,
checks both wire and effective mip rejects, exact budget and MSAA
rollback. Independent GLSL120/ESSL100 Mesa comparisons agree at all
32 ALU/TEX pixels. Implicit mip in derivative plans, KIL, flow and
MSAA remain deferred; guest Standard is not enabled.

## Implicit mip in derivative quads (v0.2812)

<a id="derivative-mip-02812"></a>

Straight-line AGAL2 derivative plans now use the existing implicit
footprint and signed bias calculation for mipnearest/miplinear.
Snapshot all four TEX coordinates before sampling, then calculate each
lane's LOD against its actual x/y partner in the aligned quad rather
than copying center LOD. Coordinates may depend on earlier texture
results. Respect bound sampler overrides and ignoresampler as before.
Non-mip sampling is unchanged. For nearest/bilinear the draw estimate
charges 4/16 reads per covered fragment with one mip level, or 8/32
with linear mip filtering. Missing resources or invalid helper input
still roll back the entire draw. Explicit single invocation, KIL,
structured flow involving derivatives, nonuniform-flow mip and MSAA
remain outside this native subset.

[Regression](../tests/graphics_program_agal2_derivatives.c): 8x8 texture
with different mip contents, 4x4 level-one pattern only, nearest and
linear mip states, exact work limits, missing resource rollback,
different LODs in one quad and helper overflow with unchanged output.
Independent Mesa GLSL120/ESSL100 match CPU on 48 ALU/TEX/mip pixels.
This is not device or guest Standard certification.

## Derivatives after structured reconvergence (v0.2813)

<a id="derivative-reconvergence-02813"></a>

A derivative quad may now contain scalar if/else blocks, including
nested divergent branches and non-mip TEX within branches. Every lane
has its own forward program counter and reads only its selected path.
The decoder admits ddx/ddy outside all condition blocks, not within
them; all four lanes must meet at the derivative operation. Snapshots
then differentiate the reconverged register values. A derivative before
a branch can also feed a condition. Existing definite-write intersection,
static texture binding checks, maximum nesting and conservative per-draw
record and texture budgets are unchanged. Any declared/effective mip in
a flow plan remains unsupported, even outside branches; KIL and MSAA
remain outside derivative plans. No guest Standard certification.

[Regression](../tests/graphics_program_agal2_derivatives.c): nested
divergence within each quad, branch-only temp and division, non-mip
texture result across reconvergence, dynamic mip reject, derivative
inside a condition rejected, full draw and exact budget rollback.
Mesa GLSL120/ESSL100 agree on all 64 ALU/TEX/mip/flow pixels.

## Discard after quad dependencies (v0.2814)

<a id="derivative-kill-02814"></a>

Derivative plans now admit KIL after the final statically present
TEX/ddx/ddy. Any later TEX or derivative after a KIL in the stream is
rejected conservatively, even if branches could be disjoint; this also
prevents an effective mip override from requiring a killed helper.
The four lanes retain their own discard state. A killed helper stops
execution and never publishes, a killed center publishes only discard
and zeroed output, and a surviving center still has the derivatives
computed before discard. Later independent operations and conditions
can execute on surviving lanes. No color, D24 or S8 is changed when
the actual invocation discards. Static work charging is unchanged.

[Regression](../tests/graphics_program_agal2_derivatives.c): one
column discarded and the neighbor in the same quad survives; exact
RGBA8, D24 and S8 values, rejection of KIL followed by derivative or
TEX, counted rollback and MSAA refusal. Mesa GLSL120/ESSL100 agree on
all 80 pixels across ALU, non-mip/mip TEX, flow and KIL fixtures.

### Remaining R26 work

Keep native fragment depth output, float textures/render targets, MRT,
derivatives and mip operations inside divergent conditions, MSAA
derivative semantics and less restrictive discard placement open.
Standard guest negotiation/profile validation and real GL/GLES/GPU
provider acceptance remain separate; R25 cumulative acceptance is also
not closed. The [cross-stage deferred list](SWF13_3D_ROADMAP.md#cross-stage-deferred-and-follow-up-work)
and [AIR R49–R55](AIR_COMPATIBILITY_ROADMAP.md) remain in force:
this checkpoint changes neither their scope nor their acceptance gates.

## Programmable fragment depth (v0.2815)

<a id="fragment-depth-02815"></a>

Native AGAL2 admits fragment output register type 6, index 0,
explicit scalar x mask (od.x). This wire type is documented by Adobe's
AGALMiniAssembler register map. No AGAL1 or vertex admission, depth
source reads, other depth indices or other masks. The decoder tracks
a separate definite depth bit across both branches: a shader writing
depth must write full color and depth on every static path. Conditional
depth writes with no definite value are rejected. The existing
invocation output records and their sizes are unchanged; standalone
legacy/full invocations that cannot return depth reject such a plan.
Raster scratch carries a separate scalar, with the last od write
winning. Finite values are converted to the existing clamped D24
range, not interpolated vertex z. Depth compare and stencil choice
for a depth-writing plan run after the shader and discard, preserving
the existing depth-before-stencil ordering. A disabled depth write
does not bypass depth compare. On failure no color, depth or stencil
scratch is published. With no depth attachment depth is ignored.
Derivative quads publish only the actual selected lane's depth;
other existing helper and shader-work bounds remain.

GLSL120 emits scalar gl_FragDepth, ESSL100 requires GL_EXT_frag_depth
and emits gl_FragDepthEXT. This is native source translation, not
physical GPU or guest Standard certification. Only explicit x mask
is admitted here; the remaining wire/profile forms need separate evidence.

[Regression](../tests/graphics_program_agal2_depth.c): malformed stage,
mask, source and conditional assignment, old invocation rollback,
opposite interpolated/programmed depth decisions, exact RGBA/D24/S8,
disabled depth writes, derivative/discard and failed arithmetic.
Independent Mesa GLSL120/ESSL100 passed 32 pixels each.

<a id="mrt-results-02816"></a>
## v0.2816 — Four color outputs and complete fragment results

AGAL2 fragment destination register type 3 admits indices 0–3. Vertex and
AGAL1 still use only index 0. oc0 must be fully assigned; every other used
output must be fully assigned on **every** static path. Sparse indices and
complementary component masks are permitted. Outputs cannot be sources.
The new [explicit](FVM_GRAPHICS_PROGRAM_RUN_FRAGMENT2.md) and
[bound](FVM_GRAPHICS_PROGRAM_RUN_BOUND_FRAGMENT2.md) calls return color masks,
four float4 values and optional raw od.x; discard clears the complete result.
The previous single-color output APIs and single-target draws reject MRT
without losing any output. Derivatives still need raster helpers. GLSL120
uses gl_FragData; ESSL100 requires GL_EXT_draw_buffers (and GL_EXT_frag_depth
when needed). CPU quad evaluation carries each selected lane's output.

[Native regression](../tests/graphics_program_agal2_mrt.c) checks complete
and sparse masks, branches, invalid upload and invocation rollback, discard,
depth coexistence and selected quad lane. The optional
[Mesa test](../tests/graphics_program_mrt_mesa.py) renders four actual RGBA8
attachments and compares 64 pixels per dialect. Multi-attachment submission,
guest Standard admission, floating targets and physical device acceptance
remain open.

<a id="mrt-draw-02817"></a>
## v0.2817 — Atomic CPU multi-target raster

[fvm_graphics_device_draw_triangles_mrt2](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.md)
admits one to four distinct RGBA8 texture objects on the built-in reference
CPU provider, at equal selected mip dimensions (2D or cube faces). The color
attachment mask must exactly match the shader's output mask, including oc0.
No texture object may be sampled by that draw, even through a different mip.
All targets share one viewport, scissor, cull, color mask, blend and optional
caller-owned D24S8; blend uses each destination's existing pixel. Each
fragment runs once, with one depth/stencil decision and discard for every
attachment. The shader may write od.x or compute derivatives.

Validate all targets, state and indices before allocating copies. Charge
copies per attachment and retain the established shader/texel/sample budgets.
No callback occurs during final publication: after a complete successful
draw, the built-in CPU buffers are copied and residency masks updated, then
depth published. Failure preserves all targets, neighboring levels and depth.
No backbuffer or present required; active texture scopes, custom providers,
compressed/float targets, per-target blend, MSAA and guest MRT are not admitted
by this operation. Existing single-target API rejects multi-output programs.

[Regression](../tests/graphics_program_agal2_mrt_draw.c) exercises 64 target
pixels, depth/stencil, sparse mip and cube targets, discard, derivative
results, blend/write mask, feedback, invalid later triangle, late work refusal,
scope/loss and incorrect selections.

<a id="derivative-msaa-02818"></a>
## v0.2818 — Reference derivatives with 2x/4x/8x MSAA

The existing CPU reference backbuffer and scoped texture multisample paths
now admit the AGAL2 derivative quad. For a covered sample, divide the packed
sample index by the sample count before aligning the pixel into the 2x2
bottom-origin quad. The center's subpixel offset is preserved in each of
the four neighboring pixels. Thus implicit mip footprints (for previously
admitted plans), ddx/ddy, reconverged branches and KIL after dependencies
can run per sample, with the original helper interpolation and work limits.
Coverage, discard, late od.x depth, stencil and blending act on only the
real sample. Resolve averages independently quantized RGBA8 samples.
No additional retained memory or API version is necessary.

The earlier MSAA rejection in historical derivative sections is superseded
for **single color targets** on the built-in CPU provider. Multiple
simultaneous multisampled targets, nonuniform-flow mip, float targets and
physical GPU sample-frequency equivalence remain open. This deterministic
reference policy is not proof of hardware Stage3D conformance.

[Regression](../tests/graphics_program_agal2_msaa.c) checks every individual
sample and all 16 resolved pixels, exact D24/S8 with programmed od and
sample-dependent KIL, both backbuffer and scoped texture, 2/4/8 samples,
and rollback with a one-unit work shortfall. The
[existing derivative suite](../tests/graphics_program_agal2_derivatives.c)
also exercises ALU, TEX, mip, reconvergence and discard with 2 samples.

<a id="converged-flow-mip-02821"></a>
## v0.2821 — Implicit mip before and after reconverged flow

AGAL2 structured flow admits mipmapped TEX at lexically converged instructions,
before the first condition, after EIF, or between closed conditions. The
decoder records each sampler used inside a condition or following any lexical
KIL. With flow, declared and effective mip on those slots remain unsupported,
including ignored sampler state; a slot used in both safe and unsafe locations
must stay non-mip. Previous non-flow behavior is unchanged.

At raster preflight any effective mip in a flow plan selects the aligned 2x2
quad, even without explicit ddx/ddy. The four independent forward PCs converge
at each mip instruction, before snapshotting coordinates and evaluating the
per-lane implicit footprint. Prior non-mip branch samples can feed the
coordinates. Explicit fragment invocations retain LOD zero plus bias; they
do not synthesize raster neighbors. Static preflight still requires all used
textures, including untaken branches. Work charges reserve four conservative
visits for every instruction and texture read; failure preserves all targets.

[Native regression](../tests/graphics_program_agal2_flow_mip.c) checks texture
samples both before and after a divergent branch, declared and ignored state,
mip-nearest selection, exact helper budget, reject inside branch or after KIL,
and both single and 4x sample drawing. [Mesa regression](../tests/graphics_program_flow_mip_mesa.py)
compares all 16 resolved pixels for GLSL120/ESSL100. Mip inside nonuniform flow
remains deliberately unsupported, not a claim of full shader compatibility.

<a id="rgba16f-storage-02822"></a>
## v0.2822 — Native RGBA16F storage and sampling

[RGBA16F](GRAPHICS_TEXTURE.md#rgba16f-storage-02822) stores four little-endian
IEEE binary16 components per texel, 8 bytes, not a byte-normalized substitute.
Native AGAL2 rgba sampler (wire encoding 0) accepts these textures. The C
storage enum [FVM_GRAPHICS_TEXTURE_RGBA16F](../include/flashvm/graphics_texture.h#L65) is not an AGAL wire nibble; AGAL1
and compressed sampler mismatches remain rejected. Values are decoded exactly
to double before nearest, bilinear and mip interpolation, then converted to
float for the invocation. Negative, greater-than-one, finite extreme and
subnormal values survive sampling. No premultiply, color transfer or clamping.

The native CPU reference implementation opts in explicitly; guest Standard,
float render targets, GPU provider creation and nonfinite texture values
remain unsupported. Invalid encoding, size, ATF or nonfinite upload does not
modify storage. The existing byte texture APIs retain their original semantics.

[Regression](../tests/graphics_texture_half.c) checks exact packed mip and cube
layout, byte budget, raw signed zero, finite extremes, all filtering modes,
AGAL1 rejection, AGAL2 direct and scaled raster result. [Mesa](../tests/graphics_texture_half_mesa.py)
uploads a real half texture and checks sixteen pixels per GLSL120/ESSL100.

<a id="rgba16f-mrt-02823"></a>
## v0.2823 — Native finite RGBA16F color targets

[fvm_graphics_device_draw_triangles_mrt2](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.md)
can now attach one to four equal-size levels mixing RGBA8 and RGBA16F.
Each level uses its exact byte stride (4 or 8), and optional shared D24S8
is always four bytes per pixel even when oc0 is half. The entire draw
uses private scratch; no target or depth changes if evaluation, range,
allocation, index validation or work accounting fails.

If any target is RGBA16F, the common pipeline blend must be REPLACE.
Enabled channels are rounded to finite binary16, nearest/ties-even;
values outside [-65504,65504] or NaN are rejected before publication.
Exact computed zero becomes +0, negative nonzero underflow can become -0,
and disabled channels retain their exact prior words. RGBA8 slots still
use their original normalized conversion. No float blend, MSAA MRT,
scoped setRenderToTexture, GPU provider or guest Standard admission yet.

[Native regression](../tests/graphics_texture_half_draw.c) exhaustively
round-trips 63,488 finite words, checks midpoint/subnormal/overflow,
three mixed attachments including a cube mip, masks, exact depth size,
sampling after a draw, budget failure and late rollback.
[Desktop Mesa oracle](../tests/graphics_texture_half_draw_mesa.py) compares
all 48 color pixels of a real half/byte FBO for exactly representable inputs.
It reports GL's midpoint result independently: on the tested Mesa software
driver it chose 1.0009765625, whereas the explicitly defined CPU nearest-even
policy yields 1.001953125. No claim of identical GL rounding or guest semantics.

<a id="half-blend-02825"></a>
## v0.2825 — RGBA16F blending

[MRT draw](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.md) supports the full
[blend selector](../include/flashvm/graphics_device.h) on finite half levels.
Each factor uses the original source and destination. Floating channels
stay signed, including factor complements and values above one. The
[shared color path](../src/capi/graphics_draw_color.inc) computes in double,
then rounds once to half. Byte targets retain normalized saturation.

Straight-alpha source-over uses opacities in [0,1]. Zero source alpha
preserves the original words. A disabled mask skips blending. Invalid
opacity or an enabled half result outside [-65504,65504] fails the draw
with [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) before publication. This replaces the 0.2823
REPLACE restriction. [CPU tests](../tests/graphics_half_blend.inc) cover
signed channels, all pairs, masks and late overflow. The [Mesa oracle](../tests/graphics_half_blend_mesa.py)
checks all 100 pairs using exactly representable inputs and outputs.

<a id="half-scope-02826"></a>
## v0.2826 — Scoped and multisampled RGBA16F targets

The built-in CPU device now supports [one-shot mip draws](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_TO_TEXTURE.md)
and [scoped base faces](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.md)
on finite RGBA16F textures. For P pixels and N > 1, retained color samples
take 8PN bytes. Optional D24S8 always takes 4PN bytes, including N=1.
Each sample uses the same [color rules](#half-blend-02825) and has separate
depth/stencil. On resolve, average in double before rounding to binary16.
Channels identical across samples keep every bit, including negative zero.
The sample cache survives successful draws and is re-expanded after a clear
or upload to that face. Other faces and mip levels stay independent.

Clear maps each byte to its value divided by 255. [Copy to RGBA8](FVM_GRAPHICS_DEVICE_COPY_RENDER_TARGET.md)
saturates each channel to [0,1] and rounds to the nearest byte. For original
physical values use [read_half](FVM_GRAPHICS_TEXTURE_READ_HALF.md).
[Single-sample tests](../tests/graphics_texture_half.c) verify feedback rejection,
mip output and signed HDR. [MSAA tests](../tests/graphics_half_scope.inc)
check per-sample derivatives, discard, depth, stencil, padded snapshots,
exact work limits and rollback. This is native CPU functionality.

<a id="mrt-msaa-02827"></a>
## v0.2827 — Multisampled MRT and per-output blending

[Extended MRT](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT_EX.md) supports mixed
RGBA8/finite RGBA16F levels with independent masks and blend selectors,
one common viewport and 1, 2, 4 or 8 samples. Per-sample depth, stencil,
shader evaluation and discard precede the per-level resolve. The caller
can retain color sample arrays across draws. A failing import, shader,
work callback or resolve discards all private results. This extends
the [single-sample call](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.md)
without changing its layout or defaults. Native CPU only.

<a id="guest-standard-02828"></a>
## v0.2828 — SWF25 Standard CPU opt-in and guest AGAL2

The [host switch](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.md) admits direct
`auto` and `software` requests for `standard` on the CPU reference device.
The executing movie needs SWF25 with effective FP14. Baseline, constrained
and extended devices keep AGAL1 limits. A Standard device accepts the shared
AGAL2 subset in Program3D.upload, up to 1024 instructions per stage. A failed
replacement preserves the bound plan. Vector/Matrix uploads reach vc249
and fc63. Slots fs0–15 have independent managed references, separate from
the render target and pending ATF jobs. Legacy callers cannot bind a program
or draw on Standard. Lower banks retain the old write bounds for those callers.

[Mixed-domain ABC tests](../tests/avm2_stage3d_standard.cpp) execute genuine
SWF24/25 closures in either root order with AUTO/FP13/FP14, interpreter
and JIT. They check constant results, a 1024/1025 boundary, GC, disposal,
loss and the last sampler. [Event tests](../tests/avm2_stage3d_profile_matching.cpp)
cover refusal, reuse and budget changes. This checkpoint exposes single-target
drawing. Guest MRT and float textures, full FP14 behavior and physical GPU
acceptance remain separate work.

<a id="guest-half-02829"></a>
## v0.2829 — Guest RGBA16F textures and SWF25 draw

[Texture format and upload](AVM2_CONTEXT3D_TEXTURE_FORMAT.md#half) ·
[Host policy](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.md).

On opted-in Standard the guest can create, sample and render to RGBA16F
textures. [ABC draw](../tests/avm2_stage3d_standard_draw.inc) submits
geometry with a full-screen triangle, AGAL2, v9 and fs15. A 2D and a cube
target preserve signed and above-one colors after 4× MSAA and D24S8.
[Guest tests](../tests/avm2_stage3d_standard_half.inc) check reflection,
legacy callers, visible byte ranges, failed replacement, BitmapData and GC.
[Native checks](../tests/graphics_texture_half.c) expand all 63,488 finite
binary16 patterns independently, then verify packing, ties and rejection.
The tests use CPU and original generated ABC. Physical GPU parity, guest MRT,
FP14 catalogue completion and R25 acceptance are open.

<a id="guest-mrt-02831"></a>
## v0.2831 — SWF25 Standard multiple render targets

[Guest MRT](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md#mrt) routes
`drawTriangles` through the same CPU transaction as the native extended API.
A scoped submission supplies retained per-output samples, current pipeline
and shared D24S8. Public one-shot calls still reject an active scope.
The [ABC fixture](../tests/avm2_stage3d_standard_mrt.inc) tests four and
sparse mixed targets, cube face 5, stale sample invalidation, old callers,
clear ordering and disposal. A [C regression](../tests/graphics_scoped_mrt.inc)
forces a one-byte budget shortfall on replacement and cancellation in the
last resolve. Resolved textures, samples, depth and flags survive failure.

Linux headless validation covered 33 native and 12 AVM2 groups. Targeted
ASan/UBSan covered four native and two guest tests. Separate software Mesa
checks passed four RGBA8 outputs in GLSL120 and ESSL100, RGBA16F sampling
in both, and desktop mixed targets and all 100 factor pairs. The documented
half-way rounding difference remains. No physical GPU or platform acceptance
is implied. R25, full FP14 catalogue, hardware negotiation and the remaining
R26 compatibility tests are open.

[FP16 Standard Constrained](SWF27_SUBSET.md#limited) uses the same Standard host budget with an independent single-output profile. See the register and texture limits.

<a id="gles-mrt-02961"></a>
## Native RGBA8 MRT (0.2961)

The native [MRT API](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.md) supports GLES for one to four single-sample RGBA8 color planes with common representable state and optional D24S8. Sparse AGAL2 outputs keep their exact locations; the adapter checks driver draw-buffer and attachment limits, stages every readback, and publishes only after all transfers and work accounting succeed. Half-float, MSAA and per-output overrides remain CPU fallback. Standard/Extended guest profile admission is unchanged. The [driver regression](../tests/graphics_gles_mrt.cpp) passed on Mesa llvmpipe; no physical GPU was tested.

<a id="standard-gles-02962"></a>
## v0.2962 — Standard diagnostic GLES

With the [Standard budget](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.md) enabled, the host may set ALLOW_SOFTWARE_GL for a future guest AUTO request or switch an existing plane. Guest SOFTWARE still forces CPU; normal AUTO and Standard hardware matching are unchanged. Sparse RGBA8 MRT uses the driver (exact colors); mixed half targets use CPU. The [guest regression](../tests/avm2_stage3d_standard_gles.inc) exercises both engines and domain orders, queue capture, switching with retained textures and context loss. Physical GPUs and hardware matching remain open.

<a id="gles-indexed-mrt-02963"></a>
## v0.2963 — Indexed MRT state on GLES

In 0.2963 the [extended MRT API](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT_EX.md) applies independent RGBA8 blend factors and write masks to exact output locations, including sparse slots, if the live context advertises GLES 3.2, OES_draw_buffers_indexed or EXT_draw_buffers_indexed and every function of that family resolves. An incomplete dispatch or straight-alpha source-over selects reference CPU. Common state and portable D24/S8 encoding reset indexed state; unsupported transactions do not modify targets. The [regression](../tests/graphics_gles_mrt.cpp) checked independent masks, saturated addition, subsequent common draws, D24/S8 and rollback on Mesa llvmpipe. Physical GPU, half-float targets and MSAA remain open.

<a id="gles-half-mrt-02965"></a>
## v0.2965 — Finite half targets through GLES

Single-sample half color outputs can use GLES when the current context advertises `GL_EXT_color_buffer_float`, the total native-float host staging fits the device byte limit, and each half slot uses REPLACE with direct, fully initialized fragment constants (including swizzles). Other slots may use RGBA8 and the already supported indexed state. Each half plane is attached as a private RGBA32F image to keep binary32 values through rendering; readback is verified per pixel against the original or the final direct constant, then the common CPU packer converts to finite little-endian binary16 (ties to even, no saturation, masked words preserved). Enabled original negative zero, binary32 subnormal constants, out-of-range values, computed outputs, flow/derivatives, half blends, MSAA, missing driver support, or any failed transfer select the CPU. If oc0 is half, a private RGBA8 attachment is used for the portable D24/S8 encoder after color readback. All planes remain transactional. No guest profile or public ABI change. The [regression](../tests/graphics_gles_half_mrt.cpp) checked mixed sparse MRT, masked signed zero, scissored coverage, ties, finite range, underflow, single-target MRT, fallback and atomic overflow on Mesa llvmpipe; physical GPU tests remain open. General half shading and blending remain CPU.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_AGAL2_MAX_SHADER_BYTES` | macro / define | [include/flashvm/graphics_program.h:21](../include/flashvm/graphics_program.h#L21) |
| `FVM_GRAPHICS_AGAL2_VARYINGS` | macro / define | [include/flashvm/graphics_program2.h:16](../include/flashvm/graphics_program2.h#L16) |
| `FVM_GRAPHICS_AGAL_MAX_SHADER_BYTES` | macro / define | [include/flashvm/graphics_program.h:14](../include/flashvm/graphics_program.h#L14) |
| `fvm_graphics_device_draw_triangles_mrt2` | function | [include/flashvm/graphics_render_mrt.h:65](../include/flashvm/graphics_render_mrt.h#L65) |
| `FVM_GRAPHICS_DRAW_MAX_AGAL2_STEPS` | macro / define | [include/flashvm/graphics_draw.h:18](../include/flashvm/graphics_draw.h#L18) |
| `FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET` | macro / define | [include/flashvm/graphics_program.h:87](../include/flashvm/graphics_program.h#L87) |
| `fvm_graphics_program_get_sampler_state2` | function | [include/flashvm/graphics_program2.h:149](../include/flashvm/graphics_program2.h#L149) |
| `fvm_graphics_program_run_extended` | function | [include/flashvm/graphics_program.h:142](../include/flashvm/graphics_program.h#L142) |
| `fvm_graphics_program_sampler2` | function | [include/flashvm/graphics_program2.h:124](../include/flashvm/graphics_program2.h#L124) |
| `fvm_graphics_program_sampler_encoding2` | function | [include/flashvm/graphics_program2.h:131](../include/flashvm/graphics_program2.h#L131) |
| `fvm_graphics_program_set_constants_options` | function | [include/flashvm/graphics_program.h:190](../include/flashvm/graphics_program.h#L190) |
| `fvm_graphics_program_set_sampler_state2` | function | [include/flashvm/graphics_program2.h:141](../include/flashvm/graphics_program2.h#L141) |
| `fvm_graphics_program_upload_options` | function | [include/flashvm/graphics_program.h:96](../include/flashvm/graphics_program.h#L96) |
| `fvm_graphics_texture_bind2` | function | [include/flashvm/graphics_program2.h:110](../include/flashvm/graphics_program2.h#L110) |
| `fvm_graphics_texture_get_bound2` | function | [include/flashvm/graphics_program2.h:116](../include/flashvm/graphics_program2.h#L116) |
| `FVM_GRAPHICS_TEXTURE_RGBA16F` | enum constant | [include/flashvm/graphics_texture.h:65](../include/flashvm/graphics_texture.h#L65) |
| `FVM_GraphicsShaderConstantBank` | struct | [include/flashvm/graphics_program.h:129](../include/flashvm/graphics_program.h#L129) |
| `FVM_GraphicsShaderInputs` | struct | [include/flashvm/graphics_program.h:34](../include/flashvm/graphics_program.h#L34) |
| `FVM_GraphicsShaderInputs2` | struct | [include/flashvm/graphics_program2.h:21](../include/flashvm/graphics_program2.h#L21) |
| `FVM_GraphicsShaderOutputs` | struct | [include/flashvm/graphics_program.h:45](../include/flashvm/graphics_program.h#L45) |
| `FVM_GraphicsShaderOutputs2` | struct | [include/flashvm/graphics_program2.h:32](../include/flashvm/graphics_program2.h#L32) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
<!-- source-links:end -->
