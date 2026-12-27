# Pixel Bender typed parameter and metadata inspection

[Русский](PBJ_INFO.ru.md) · [Record decoder](PBJ_RECORDS.md) · [Float plan](PBJ_FLOAT_PLAN.md) · [Tutorial](../examples/embedding/pbj_info/README.md)

ShaderData will need parameter declarations, parameter-bound metadata and
program-wide metadata independently of the chosen renderer. The immutable
PBJ directory already checked the framing and association. This layer
decodes typed views of those same records, not another wire parser, and
does not yet construct AVM2 objects or run a shader.

The [AS3 ShaderData descriptor layer](AVM2_SWF10_SHADER_DATA.md) uses this C API.

## Declarations

A register parameter exposes its input/output qualifier, exact wire type,
15-bit index, bank bit, raw vector mask or matrix dimension and counted
name. A texture has a separate category, index and channel count; its type
is NONE and register fields zero. The record index identifies the
directory entry, **not** the future public ShaderParameter.index (which
excludes output and internal coordinate parameters).

## Metadata

Metadata queries preserve owner_record (the last declaration, or NO_OWNER
for program metadata), counted raw key, type, value and numeric cell count.
Float scalar/vector/matrix values are exact unsigned 32-bit binary32 words
in wire order. Signed int and bool values are 16-bit cells sign-extended to
long; nonzero bool payloads are **not** silently canonicalized. A string is
a counted byte view, not an implicitly converted Unicode string; the NUL
delimiter is excluded. Matrix cells remain in wire order, without
transposition. No semantic metadata policy such as default/min/max,
duplicate property names or AS coercion is applied here.

Finite binary32-to-double conversion is shared with the CPU immediate
decoder. It preserves all finite numeric values on sufficiently wide binary
double hosts. NaN and infinity are preserved as raw words by metadata
inspection, but rejected by the finite conversion. No IEEE host casts,
unaligned accesses or allocation are required.

## Public C ABI

| Function | Contract |
| --- | --- |
| [fvm_pbj_parameter_info](FVM_PBJ_PARAMETER_INFO.md) | Typed declaration by directory record. |
| [fvm_pbj_last_output](FVM_PBJ_LAST_OUTPUT.md) | Last output descriptor in declaration order. |
| [fvm_pbj_metadata_info](FVM_PBJ_METADATA_INFO.md) | Metadata value and owner by directory record. |
| [fvm_pbj_type_name](FVM_PBJ_TYPE_NAME.md) | Static type spelling. |
| [fvm_pbj_binary32_number](FVM_PBJ_BINARY32_NUMBER.md) | Convert finite raw float bits to double. |

Read-only queries may run concurrently on a live directory. Borrowed names
and strings expire when the directory closes. Copied numeric values do not
depend on the lifetime of the directory. All queries leave caller output
unchanged on failure.

The [native tests](../tests/pbj_info.c) generate all 16 metadata types,
including exact nonfinite float bits, signed int/bool, raw non-ASCII strings,
matrices and texture ownership. Their optional external fixture is
`pixelbender_shaderdata/shader.pbj` in the
[pinned Ruffle corpus](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_shaderdata).
It is read transiently, not included in FlashVM source history. The tests
verify two texture declarations, vector and scalar metadata, ownership and
finite values; they do not establish full historical Flash Player
ShaderData/ShaderJob compatibility.

[fvm_pbj_last_output](FVM_PBJ_LAST_OUTPUT.md) traverses the immutable directory backwards. Register qualifiers have normalized semantics (only 2 is output); original bytes remain in the record view. The C plan uses exactly the same typed descriptors for input and output mapping.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_binary32_number` | function | [include/flashvm/pbj_info.h:160](../include/flashvm/pbj_info.h#L160) |
| `fvm_pbj_last_output` | function | [include/flashvm/pbj_info.h:133](../include/flashvm/pbj_info.h#L133) |
| `fvm_pbj_metadata_info` | function | [include/flashvm/pbj_info.h:142](../include/flashvm/pbj_info.h#L142) |
| `fvm_pbj_parameter_info` | function | [include/flashvm/pbj_info.h:119](../include/flashvm/pbj_info.h#L119) |
| `fvm_pbj_type_name` | function | [include/flashvm/pbj_info.h:150](../include/flashvm/pbj_info.h#L150) |
<!-- source-links:end -->
