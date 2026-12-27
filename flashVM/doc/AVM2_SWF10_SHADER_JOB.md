# SWF 10 ShaderJob: synchronous and cooperative raw/bitmap targets

[Русский](AVM2_SWF10_SHADER_JOB.ru.md) · [ShaderData](AVM2_SWF10_SHADER_DATA.md) · [C grid API](PBJ_GRID.md) · [Tutorial](../examples/actionscript/swf10_shader_job/README.md)

In this CPU-only profile, create a ShaderJob with a Shader, a ByteArray
or Vector.<Number> target, positive width and height, or a live BitmapData target (dimensions taken from the bitmap). The constructor
and properties shader, target, width and height retain managed values.
Call start(true) to execute synchronously, or start(false) / start() to enqueue a cooperative job. progress is initially zero and reaches one only after successful publication. cancel() is a no-op when idle. A queued job delivers [ShaderEvent.COMPLETE](AVM2_SWF10_SHADER_EVENT.md) after publication; filters have a separate [adapter](AVM2_SWF10_SHADER_FILTER.md).

## Execution

The original private ShaderData bytes feed the same C record decoder,
[numeric plan](PBJ_NUMBER_PLAN.md) and
[fvm_pbj_number_grid_run_range](FVM_PBJ_NUMBER_GRID_RUN_RANGE.md) used by C hosts. A job that declares textures also uses the [sampled plan and grid](PBJ_SAMPLE_PLAN.md).
The job packs input cells in declaration order. Float1–4 and integer/bool
1–4 consume their declared number of numeric Array cells. A matrix2x2/3x3/4x4
consumes 4/9/16 cells in column-major order; see the [matrix tutorial](../examples/actionscript/swf10_shader_matrix/README.md). Missing own cells and short arrays supply zero; extra cells are ignored. Integer/bool numbers in the signed16 range truncate toward zero. Nonfinite, nonnumeric or out-of-range cells fail. Replacing/removing the ShaderParameter descriptor, or null/undefined in its value, uses the original defaultValue metadata or zero, not the replacement dynamic property. See the [numeric conversion contract](PBJ_NUMBER_PLAN.md). The hidden _OutCoord input, when
present, must be float2. The initial CPU coordinate convention uses
(x + 0.5, y + 0.5); wider historical comparisons remain open.

All target sizes are checked before allocating detached staging storage.
The common execution-work budget is charged per sample and decoded
operation. An invalid parameter, cancellation/limit or numerical failure
does not publish partial target contents. The same native service is
called from interpreted and JIT-compiled ABC.

Preparation is separate from execution: the [native execution state](../src/avm2/shader_grid_execution.cpp) owns the C plan, uniform and texture snapshots and private output, without retaining managed references. Synchronous ShaderJob and ShaderFilter run slices of at most 64 samples in the same work budget and publish only the complete successful result. The [owner queue](../src/avm2/shader_job_async.cpp) uses the same range executor.

## Queued execution (since 0.2612)

| Member | Contract |
| --- | --- |
| start(waitForCompletion:Boolean=false):void | true runs synchronously, without an automatic event; false admits and snapshots the job, then returns before computing. A second start while queued is explicitly rejected as IllegalOperationError. |
| progress:Number | Read-only. For queued jobs: zero after admission, completed samples / total after each incomplete slice, one only after successful publication. |
| cancel():void | Unlink the queued job, drop snapshots and pins; leave the last progress and original target contents unchanged; no completion event. |

One 64-sample slice per owner frame or [fvm_timers_poll](TIMERS.md); incomplete jobs move to the tail, so multiple jobs make progress in FIFO round-robin order. The owner scheduler reports an immediate wake while there is queued work. The existing per-context byte staging limit is shared by queued reservations (raw output, texture descriptors and cells, and anticipated target copy); this is not a new unrelated global heap quota. The owner takes a fresh execution-work budget for each tick/poll. A native work or allocation failure terminates the current job and is returned by the host poll/tick; it does not dispatch COMPLETE. Historical async error events and cancellation/progress timing are not yet independently verified.

The original target, program, dimensions and inputs are captured at start; later assignments to the job affect the next admission only. The receiver and original target are GC-pinned until cancel, completion, failure or context reset/destruction. Target shape/type/state is revalidated before publication (for example a disposed BitmapData or a resized fixed Vector); an invalid target fails without partial output. On success progress becomes one and exactly one nonbubbling, noncancelable ShaderEvent.COMPLETE is delivered with the original target in its corresponding typed field, others null. The receiver is no longer queued when the listener executes, so the listener may start a new job on it. [Runnable example](../examples/actionscript/swf10_shader_async/README.md) and [native owner/GC test](../tests/avm2_shader_job_async.cpp).

## Output

- ByteArray: packed little-endian binary32 words in row-major order from
  offset zero, preserving any existing trailing bytes, cursor and endian
  selector. Existing domain-memory length restrictions still apply.
- Vector.<Number>: replace with the widened float values, in the same order.
  A fixed Vector must already have exactly the required length.
- BitmapData: output float3/4 only (other arity raises ArgumentError #2162), dimensions from the raster rather than job fields. Convert to straight RGBA8 via [fvm_pbj_float_rgba8](FVM_PBJ_FLOAT_RGBA8.md), alpha 255 for RGB/opaque targets, then use the existing BitmapData alpha-rounding and presentation helper. Disposed target fails with #2015; other incompatible targets with #2004. Lock/unlock semantics are inherited. See [bitmap tutorial](../examples/actionscript/swf10_shader_bitmap/README.md).

## Texture inputs

A ShaderInput may bind BitmapData, little-endian ByteArray or Vector.<Number>. Each declared input is snapshotted as finite packed float cells before execution. BitmapData supplies its own size and first 1–4 normalized straight RGBA channels. Raw inputs use the ShaderInput width/height and require at least the declared number of cells; ByteArray words start at offset zero independently of its cursor. Invalid raw dimensions or insufficient data raise #2165; nonfinite cells are rejected. A source may be its own target. All snapshots and target staging share the native bound. ShaderJob uses the common nearest/linear sampler with edge-clamp policy.

[Typed int/bool temporaries](../examples/actionscript/swf10_shader_typed/README.md) use the same C plan. [Numeric uniforms](PBJ_NUMBER_PLAN.md) admit signed16 numeric int/bool arrays with truncation toward zero, preserving raw default metadata. No implicit resizing of fixed Vector, unsupported AS3 coercions,
matrix output, loops, unlisted integer/logical opcodes, nonfinite results, GPU submission, general historical texture-edge/color/alpha/rounding parity,
independent asynchronous worker or full historical compatibility claim. Unsupported execution is explicit.

[Source movie](../examples/actionscript/swf10_shader_job/ShaderJobMovie.as)
generates a coordinate-add shader, tests both raw targets and checks
preservation on invalid inputs, fixed-size target, queued cancellation
and original defaults.

[Texture tutorial](../examples/actionscript/swf10_shader_texture/README.md).

For several float1–4 output declarations, select the last declaration: its arity controls raw targets and BitmapData admission. Earlier outputs remain internal register claims. The [declaration tutorial](../examples/actionscript/swf10_shader_declarations/README.md) checks both target types and rollback.

The shared [numeric profile](FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.md) initializes the selected last output to zero at every sample (including filter, raw and bitmap targets). Earlier outputs and temporary registers are not generally initialized. The strict C constructor is unchanged. See [control tutorial](../examples/actionscript/swf10_shader_control/README.md).

[Affine PBJ grid](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md) · [Retained Shader painting](AVM2_SWF10_GRAPHICS_SHADER_FILL.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_rgba8` | function | [include/flashvm/pbj_rgba.h:28](../include/flashvm/pbj_rgba.h#L28) |
| `fvm_pbj_number_grid_run_range` | function | [include/flashvm/pbj_number_plan.h:68](../include/flashvm/pbj_number_plan.h#L68) |
| `fvm_timers_poll` | function | [include/flashvm/timers.h:22](../include/flashvm/timers.h#L22) |
<!-- source-links:end -->
