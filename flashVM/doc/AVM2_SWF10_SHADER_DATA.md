# SWF 10 Shader descriptors

[Русский](AVM2_SWF10_SHADER_DATA.ru.md) · [PBJ typed C API](PBJ_INFO.md) · [Tutorial](../examples/actionscript/swf10_shader_data/README.md)

## Available classes and members

| Class (flash.display) | Admitted operations |
| --- | --- |
| Shader | Construction with optional ByteArray; data get/set; byteCode write; precisionHint get/set, default full. |
| ShaderData | Construction from ByteArray; dynamic program name, metadata, input parameters and textures. |
| ShaderParameter | index and type (read-only), value (Array or null), dynamic name and metadata. |
| ShaderInput | index and channels (read-only), width/height (int), input (Object or null), dynamic name. |
| ShaderParameterType | FLOAT, FLOAT2–4, INT, INT2–4, BOOL, BOOL2–4, MATRIX2X2, MATRIX3X3, MATRIX4X4. |
| ShaderPrecision | FULL and FAST (selection stored, not used to render yet). |

These classes are admitted at SWF 10, not SWF 9. Native registration and
property lookup use the existing AVM2 class and execution dispatch;
no separate JIT implementation or injected ActionScript definitions.

## Native path and ownership

The constructor opens the same [immutable PBJ record directory](PBJ_RECORDS.md)
used by the C API. Typed metadata is read using [fvm_pbj_parameter_info](FVM_PBJ_PARAMETER_INFO.md)
and [fvm_pbj_metadata_info](FVM_PBJ_METADATA_INFO.md). Finite numeric
conversion uses [fvm_pbj_binary32_number](FVM_PBJ_BINARY32_NUMBER.md).
The source ByteArray is read from the beginning of its visible bytes,
without changing its cursor or endian. The managed data object has
a private independent byte copy. On failure it is not published.

Global int scalar metadata becomes a number, string metadata is a
counted string, other numeric metadata is an Array. Register parameters
and texture inputs each have their own zero-based index (not the wire
register/texture index). Output and _OutCoord are not public fields.
defaultValue becomes the initial value Array of a register parameter.
The parameter object and all values of dynamic and fixed properties
are normal managed graph edges. Replacing Shader.byteCode retains the
previous data if parsing/materialization fails.

## Verification

The [source movie](../examples/actionscript/swf10_shader_data/ShaderDataMovie.as)
builds its PBJ through ByteArray writes, inspects identity, metadata,
dynamic members, readonly fields, assignment and transactional replacement.
A [second movie](../tests/fixtures/avm2/swf10_shader_gc/ShaderGCMovie.as)
retains the graph across explicit collections in the timeline runner.
CI compiles optimized and unoptimized ABC and wraps each in a real
SWF; interpreter and native JIT must agree, with no interpreter
fallback in the native run. Class admission is separately checked at SWF 9.

## Scope

This layer provides descriptor access. See the [synchronous ShaderJob adapter](AVM2_SWF10_SHADER_JOB.md); it does not itself execute
ShaderFilter, BitmapData, graphics fills or any rendering backend.
Texture input validation and snapshots belong to the [ShaderJob adapter](AVM2_SWF10_SHADER_JOB.md#texture-inputs). No renderer precision behavior,
nonfinite AS metadata, texture-owned metadata or complete historical
reflection/prototype compatibility is claimed. C inspection preserves
nonfinite raw bits. See the [roadmap](SWF13_3D_ROADMAP.md) and
[limits log](SWF_HOST_LIMITS.md).

The shared [diagnostic decoder](FVM_PBJ_OPEN_DIAGNOSTIC.md) reports EOFError #2030 for a missing record payload, and ArgumentError #2004 for empty or otherwise rejected input. A complete unsupported NOP is not admitted.

A structurally valid stream without an output declaration is rejected here with ArgumentError #2004, not by the raw record decoder. Only qualifier 2 is output; all other qualifier bytes become input parameters. Every output declaration remains hidden. [Last output query](FVM_PBJ_LAST_OUTPUT.md) and [tutorial](../examples/actionscript/swf10_shader_declarations/README.md).

The [IF/SELECT bank check](FVM_PBJ_VALIDATE_CONTROL_BANKS.md) rejects float conditions and mixed SELECT result/choice banks before publication with ArgumentError #2004. This does not imply full plan validation. [Tutorial](../examples/actionscript/swf10_shader_control/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_binary32_number` | function | [include/flashvm/pbj_info.h:160](../include/flashvm/pbj_info.h#L160) |
| `fvm_pbj_metadata_info` | function | [include/flashvm/pbj_info.h:142](../include/flashvm/pbj_info.h#L142) |
| `fvm_pbj_parameter_info` | function | [include/flashvm/pbj_info.h:119](../include/flashvm/pbj_info.h#L119) |
<!-- source-links:end -->
