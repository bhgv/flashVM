# Pixel Bender finite float execution plan

[Русский](PBJ_FLOAT_PLAN.ru.md) · [Record decoder](PBJ_RECORDS.md) · [Tutorial](../examples/embedding/pbj_float/README.md)

The CPU layer compiles the immutable record directory into a bounded
float plan and executes one sample using private registers. It is independent
of display, GPU, AVM2 object lifetime and ABC dispatch. It is a reusable C90
backend for [ShaderJob](AVM2_SWF10_SHADER_JOB.md) via the [C grid API](PBJ_GRID.md), not a second ABC interpreter.

## Admission

- Explicit wire version 1, all declarations/metadata before instructions, at least
  one float1–float4 output and at least one operation. The last output
  declaration in wire order is published; its cells must be written before
  completion. Prior outputs retain their register claims and are not inputs.
- Float registers 0–255, up to 256 input cells and 4,096 operations. Float
  declaration masks normally match the type. A float input with a full
  RGBA mask consumes only the type width; unused declared cells are initialized
  to zero and reserved against overlap. Output masks still match type exactly;
  overlapping declarations reject. No implicit default metadata or automatic
  coordinate binding; provide all inputs in declaration order, packed R/G/B/A
  (highest mask bit first).
- Immediate LOAD uses a big-endian finite binary32 value and writes each selected
  lane. MOV, RCP, ABS, FLOOR, CEIL, SIGN, FRACT, SIN, COS, TAN, ASIN, ACOS,
  ATAN, EXP, EXP2, LOG, LOG2, SQRT and RSQRT read the swizzled source;
  ADD, SUB, MUL, DIV, MIN, MAX, ATAN2, POW, MOD and STEP read destination
  as left operand. STEP returns zero if old destination is below the source edge,
  otherwise one. MOD is the signed truncating remainder (fmod), FRACT is x-floor(x). Source lane count must equal
  selected destination lane count except LENGTH. The ordinary float/int MOV
  final byte is unused; other vector opcode tails remain checked in this slice.
- NORMALIZE divides selected lanes by their Euclidean length; zero length fails.
  LENGTH admits independently one to four input and output lanes, replicating
  length over selected output lanes. DISTANCE and DOT read the old destination
  as first vector and replicate the scalar result. CROSS takes exactly three
  components from each vector and computes the ordinary cross product.
  All reads precede writes, including self-swizzle. [Test](../tests/pbj_vector.c) ·
  [C tutorial](../examples/embedding/pbj_vector/README.md) · [AS3](../examples/actionscript/swf10_shader_vector_math/README.md).
- Matrix2x2, matrix3x3 and matrix4x4 input declarations flatten in column-major
  order. The 2x2 occupies a single RGBA register; 3x3 and 4x4 occupy one
  register per column, RGB or RGBA respectively. Matrix MOV copies all cells;
  MATMAT computes old destination times source, VECMAT old row vector times
  source matrix, MATVEC source matrix times old column vector. Matrix-mode
  source swizzle and padding must be zero; matrix destinations have mask zero,
  vector destinations have exactly the side's lane count. Read every cell before
  writing any destination, including partially overlapping registers. Finite
  double accumulation and transactional float conversion. [C regression](../tests/pbj_matrix.c) ·
  [C tutorial](../examples/embedding/pbj_matrix/README.md) · [AS3](../examples/actionscript/swf10_shader_matrix/README.md).
  Matrix outputs, exact historical Player matrix rounding and additional matrix
  opcodes remain open.
- Independent temporary int registers 0–255 (bank bit 0x8000), each with
  four signed32 lanes. Integer LOAD uses a little-endian 32-bit immediate;
  int MOV preserves source swizzles and reads all lanes before writes.
  FLOAT_INT rounds to nearest with halves away from zero and rejects results
  outside signed32; INT_FLOAT converts to binary32; FLOAT_BOOL returns 0 for
  finite zero, 1 otherwise. Scalar EQ/NE/LT/LE require both operands from the
  same bank and write only i0.r. Each bank has independent definite assignment.
  The legacy float API retains float inputs and outputs. The separate
  [numeric input API](PBJ_NUMBER_PLAN.md) now admits int/bool uniforms in
  the same plan. Vector comparisons remain open.
  [C regression](../tests/pbj_typed.c) · [C tutorial](../examples/embedding/pbj_typed/README.md) ·
  [AS3](../examples/actionscript/swf10_shader_typed/README.md).
- Checked signed32 ADD/SUB/MUL/DIV/MOD/MIN/MAX, reading the previous
  destination as the left operand, and preserving all source/old destination
  lanes until the result is validated. Division truncates toward zero,
  remainder has the dividend's sign; zero divisor and signed32 range errors
  fail transactionally (including MIN / -1). This checked finite profile
  does not assert historical GPU overflow behavior. Integer AND/OR test
  nonzero and produce 0 or 1. Historical NOT is a 32-bit bitwise complement
  (not C logical negation); I2B preserves the integer and B2F yields zero
  following the [pinned Ruffle renderer](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/render/naga-pixelbender/src/lib.rs).
  NOT also has an [independent historical trace](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_logicalnot).
  For public int/bool input use [the numeric API](PBJ_NUMBER_PLAN.md).
  XOR (0x2f) and B2I (0x3a) admit canonical boolean cells (0 or 1)
  in the int bank, one to four equal-width lanes, with ordinary masks and
  swizzles. XOR reads the previous destination and returns 1 for unequal
  operands; B2I copies the canonical value. Each rejects a noncanonical
  operand at execution with no published output. This finite CPU profile follows
  the [language reference](https://www.mcjones.org/paul/PixelBenderReference.pdf)
  and the [pinned opcode parser](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/render/pixel_bender/src/parser.rs);
  the historical raw-bool behavior is not established by those sources.
  ANY (0x3d) and ALL (0x3e) admit 2–4 canonical int-bank bool cells and write one explicit int-bank lane. All selected swizzle cells are validated even after the result is decided; a late refusal preserves output. Vector comparisons, raw noncanonical values and unlisted conversions remain open. [C regression](../tests/pbj_integer.c) ·
  [C tutorial](../examples/embedding/pbj_integer/README.md) ·
  [AS3](../examples/actionscript/swf10_shader_integer/README.md).
- Structured IF/ELSE/ENDIF and scalar SELECT. IF uses an initialized int-bank
  scalar condition with any nonzero value true; SELECT uses equality to 1,
  both source scalars in the destination bank, and broadcasts over the
  selected lanes. At each IF the compiler captures both banks' assignment
  masks; ELSE restores the entry state and ENDIF intersects both incoming
  paths (entry state is the false path without ELSE). Reject any value
  not initialized on every path, even if a particular input would skip it.
  Forward-only branch PCs are resolved before execution; maximum 64 nested
  IFs and 4,096 decoded operations including all arms. Runtime executes only
  the chosen arm, so skipped numerical/sample failures do not occur. Work
  budgets still charge the static total as a conservative upper bound.
  The [historical padding trace](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_padding_bytes/output.txt)
  establishes that unused bytes must not affect execution. Offsets from the
  beginning of each record (opcode at 0): IF ignores 1–3 and 7; ELSE/ENDIF
  ignore 1–7; SELECT ignores 7, 11, 15; ordinary MOV ignores 7. The same
  MOV encoding is accepted for the int bank. Record sizes, bank selectors,
  masks, swizzles, initialized reads, type checks, and nesting are unchanged.
  Matrix and unverified other opcode encodings retain their checks. The C
  record API still exposes the original bytes intact. The FlashVM C test
  mutates all 22 positions individually, then in combination; the original
  historical fixture changed one byte at a time.
  The IF/SELECT distinction is based on the [pinned Ruffle renderer](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/render/naga-pixelbender/src/lib.rs);
  full historical Player/GPU parity is not claimed.
  [C regression](../tests/pbj_flow.c) · [C tutorial](../examples/embedding/pbj_flow/README.md) ·
  [AS3](../examples/actionscript/swf10_shader_flow/README.md).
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
  to historical GPU/Player have not been compared. No texture in the unsampled plan, unlisted integer/logical opcodes,
  loops or GPU execution in this profile.

The narrow exception for wholly synthetic padding is described in the [sampled plan guide](PBJ_SAMPLE_PLAN.md). It also applies to texture-free plans with explicit padded float uniforms; observed arithmetic and arithmetic using real operands remain checked.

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

The optional independent multiple-output probe can be run with a local pinned Ruffle checkout: `build/flashvm_tests_pbj_float /path/to/ruffle/tests/tests/swfs/avm2/pixelbender_multiple_out_params/multiple_out.pbj`. It validates the four raw cells of the last declared output; the [source-only AS3 tutorial](../examples/actionscript/swf10_shader_declarations/README.md) checks bitmap and scalar output.

The strict rule above remains the default. The separate [numeric profile](FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.md) can initialize the selected result at sample entry; no other uninitialized reads are admitted.

The language behavior of `any`/`all` for bool2–bool4 is defined in [Adobe Pixel Bender Reference](https://www.mcjones.org/paul/PixelBenderReference.pdf). Opcode identities 0x3d/0x3e are cross-checked against the [public Ruffle parser](https://fossies.org/linux/ruffle/render/pixel_bender/src/parser.rs). This is the finite FlashVM CPU profile with one explicit destination lane; independent historical verification of mask forms and raw values remains open.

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
