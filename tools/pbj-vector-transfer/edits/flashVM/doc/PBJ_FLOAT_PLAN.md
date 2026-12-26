# Pixel Bender finite float execution plan

[Русский](PBJ_FLOAT_PLAN.ru.md) · [Record decoder](PBJ_RECORDS.md) · [Tutorial](../examples/embedding/pbj_float/README.md)

The CPU layer compiles the immutable record directory into a straight-line
float plan and executes one sample using private registers. It is independent
of display, GPU, AVM2 object lifetime and ABC dispatch. It is a reusable C90
backend for [ShaderJob](AVM2_SWF10_SHADER_JOB.md) via the [C grid API](PBJ_GRID.md), not a second ABC interpreter.

## Admission

- Explicit wire version 1, all declarations/metadata before instructions, exactly
  one float1–float4 output and at least one operation. Output cells must be
  written before completion.
- Float registers 0–255, up to 256 input cells and 4,096 operations. Float
  declaration masks must have precisely the number of lanes of the type;
  overlapping declarations reject. No implicit default metadata or automatic
  coordinate binding; provide all inputs in declaration order, packed R/G/B/A
  (highest mask bit first).
- Immediate LOAD uses a big-endian finite binary32 value and writes each selected
  lane. MOV, RCP, ABS, FLOOR, CEIL, SIGN, FRACT, SIN, COS, TAN, ASIN, ACOS,
  ATAN, EXP, EXP2, LOG, LOG2, SQRT and RSQRT read the swizzled source;
  ADD, SUB, MUL, DIV, MIN, MAX, ATAN2, POW, MOD and STEP read destination
  as left operand. STEP returns zero if old destination is below the source edge,
  otherwise one. MOD is the signed truncating remainder (fmod), FRACT is x-floor(x). Source lane count must equal
  selected destination lane count except LENGTH. No matrix or padding extensions.
- NORMALIZE divides selected lanes by their Euclidean length; zero length fails.
  LENGTH admits independently one to four input and output lanes, replicating
  length over selected output lanes. DISTANCE and DOT read the old destination
  as first vector and replicate the scalar result. CROSS takes exactly three
  components from each vector and computes the ordinary cross product.
  All reads precede writes, including self-swizzle. [Test](../tests/pbj_vector.c) ·
  [C tutorial](../examples/embedding/pbj_vector/README.md) · [AS3](../examples/actionscript/swf10_shader_vector_math/README.md).
- Every register read must be initialized by explicit input or earlier write.
  Source lanes are selected using high two swizzle bits first; calculate all
  lane results before storing them, even for self-swizzles.
- Finite arithmetic profile on conventional binary32 float and sufficiently
  wide double hosts. Double intermediates convert to float at each operation;
  div/rcp/mod by zero, negative square root, inverse square root/log of nonpositive
  values, asin/acos outside [-1,1], atan2 at (0,0), negative pow bases or zero with
  nonpositive exponent, and out-of-finite-range results fail, no silent clamp.
  Transcendentals use C90 libm and double intermediates; log2 is log(x)/log(2),
  exp2 is pow(2,x). Underflow to finite zero is admitted. Bit-for-bit GPU math
  equivalence is not claimed. [Math test](../tests/pbj_math.c) · [C tutorial](../examples/embedding/pbj_math/README.md) · [AS3 tutorial](../examples/actionscript/swf10_shader_math/README.md).
  Signed zero, NaN, infinity, subnormal handling and exact rounding relative
  to historical GPU/Player have not been compared. No texture, integer,
  bool, matrix, control-flow or GPU execution in this profile.

The plan owns a bounded decoded instruction array and input/output maps,
independent of the source directory. Compile once, reuse per sample.
An invocation uses private stack registers and no allocations. Complete all
operations before copying output cells, permitting overlap of input/output.
No renderer/color packing, dimensions, async events or shader cancellation
are provided yet.

The shared [binary32 conversion](FVM_PBJ_BINARY32_NUMBER.md) is used by the finite float plan decoder and [PBJ metadata](PBJ_INFO.md).

## API

| Function | Contract |
| --- | --- |
| [fvm_pbj_float_plan_create](FVM_PBJ_FLOAT_PLAN_CREATE.md) | Validate semantics and create independent plan plus arity. |
| [fvm_pbj_float_plan_run](FVM_PBJ_FLOAT_PLAN_RUN.md) | Run one finite sample transactionally with exact cell counts. |
| [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.md) | Release plan after its readers finish. |

[Regression](../tests/pbj_float.c) builds independent source-generated
programs and optionally reads the four `pixelbender_outputs` external
reference fixtures from the [pinned Ruffle corpus](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_outputs).
The latter define scalar through float4 raw values. Historical Flash tests
distinguish BitmapData target admission from raw output; our raw native
execution does not claim ShaderJob target compatibility.
External PBJ is read only in transient CI/test output; it is not copied into
FlashVM Git or releases.
[Sampled extension](PBJ_SAMPLE_PLAN.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_plan_create` | function | [include/flashvm/pbj_float.h:43](../include/flashvm/pbj_float.h#L43) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_float_plan_run` | function | [include/flashvm/pbj_float.h:57](../include/flashvm/pbj_float.h#L57) |
<!-- source-links:end -->
