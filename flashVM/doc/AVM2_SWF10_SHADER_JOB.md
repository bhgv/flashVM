# SWF 10 synchronous ShaderJob: finite raw targets

[Русский](AVM2_SWF10_SHADER_JOB.ru.md) · [ShaderData](AVM2_SWF10_SHADER_DATA.md) · [C grid API](PBJ_GRID.md) · [Tutorial](../examples/actionscript/swf10_shader_job/README.md)

In this CPU-only profile, create a ShaderJob with a Shader, a ByteArray
or Vector.<Number> target, positive width and height. The constructor
and properties shader, target, width and height retain managed values.
Call start(true) to execute synchronously. progress is initially zero
and becomes one only upon successful publication. cancel() when idle
has no work to cancel. Asynchronous start, filters, graphics fills,
BitmapData target and event delivery are not implemented in this slice.

## Execution

The original private ShaderData bytes feed the same C record decoder,
[finite float plan](PBJ_FLOAT_PLAN.md) and
[fvm_pbj_float_grid_run](FVM_PBJ_FLOAT_GRID_RUN.md) used by C hosts.
The job verifies parameter identity and packs input cells in declaration
order. A float1–4 input expects a dense Array of finite numeric values
with exact arity. Null value uses the original defaultValue metadata or
zero, not an edited dynamic property. The hidden _OutCoord input, when
present, must be float2. The initial CPU coordinate convention uses
(x + 0.5, y + 0.5); wider historical comparisons remain open.

All target sizes are checked before allocating detached staging storage.
The common execution-work budget is charged per sample and decoded
operation. An invalid parameter, cancellation/limit or numerical failure
does not publish partial target contents. The same native service is
called from interpreted and JIT-compiled ABC.

## Output

- ByteArray: packed little-endian binary32 words in row-major order from
  offset zero, preserving any existing trailing bytes, cursor and endian
  selector. Existing domain-memory length restrictions still apply.
- Vector.<Number>: replace with the widened float values, in the same order.
  A fixed Vector must already have exactly the required length.

No implicit resizing of fixed Vector, no texture sampling, no int/bool,
matrix, control flow, nonfinite results, GPU submission, bitmap color
conversion, asynchronous progress/events or full historical compatibility
claim. Unsupported execution is explicit.

[Source movie](../examples/actionscript/swf10_shader_job/ShaderJobMovie.as)
generates a coordinate-add shader, tests both raw targets and checks
preservation on invalid inputs, fixed-size target, rejected async mode
and original defaults.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_grid_run` | function | [include/flashvm/pbj_grid.h:57](../include/flashvm/pbj_grid.h#L57) |
<!-- source-links:end -->
