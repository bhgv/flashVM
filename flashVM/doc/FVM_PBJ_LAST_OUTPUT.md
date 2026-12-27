# fvm_pbj_last_output

[Русский](FVM_PBJ_LAST_OUTPUT.ru.md) · [Typed descriptor overview](PBJ_INFO.md) · [Source-built tutorial](../examples/embedding/pbj_info/README.md)

Header: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Library: flashvm. C90 / C++98; since 0.2608.

```c
FVM_Result fvm_pbj_last_output(const FVM_Pbj *program,
                              FVM_PbjParameterInfo *out);
```

Find the last declared output in the immutable PBJ record directory. The
historical Player distinguishes qualifier 2 (output) from every other byte
(input). Several outputs may be declared; the last in **wire order**, not the
highest register number, determines the public output. This function is a
typed structural query, not a plan compiler. It also lets a host distinguish
a missing output from a malformed byte stream before creating ShaderData.

| Parameter | Meaning |
| --- | --- |
| program | Required borrowed live immutable handle from [fvm_pbj_open](FVM_PBJ_OPEN.md). |
| out | Required separate writable descriptor storage. On success receives the last output's record index, type, register, mask and borrowed name. See [fvm_pbj_parameter_info](FVM_PBJ_PARAMETER_INFO.md). |

**Result:** [FVM_OK](../include/flashvm/flashvm.h#L44) with a descriptor, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) with no output,
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for a NULL argument. The output remains unchanged
on every error. No allocation, I/O, VM roots or callbacks. Since 0.2628,
the fill pass retains the last output index in an immutable summary: this
query takes constant time, decodes only one descriptor and performs no
additional directory traversal or execution. Parallel reads are allowed while the
program remains live. Name bytes borrow the program until
[fvm_pbj_close](FVM_PBJ_CLOSE.md).

An output descriptor does not guarantee that the register is representable,
initialized or supported by a renderer. The separate
[fvm_pbj_float_plan_create](FVM_PBJ_FLOAT_PLAN_CREATE.md) checks those
properties for the finite CPU profile, and uses the same declaration
interpretation. [ShaderData](AVM2_SWF10_SHADER_DATA.md) reports ArgumentError
#2004 when no output is declared. [AS3 tutorial](../examples/actionscript/swf10_shader_declarations/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../include/flashvm/pbj.h#L134) |
| `fvm_pbj_float_plan_create` | function | [include/flashvm/pbj_float.h:43](../include/flashvm/pbj_float.h#L43) |
| `fvm_pbj_last_output` | function | [include/flashvm/pbj_info.h:133](../include/flashvm/pbj_info.h#L133) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_pbj_parameter_info` | function | [include/flashvm/pbj_info.h:119](../include/flashvm/pbj_info.h#L119) |
| `FVM_PbjParameterInfo` | struct | [include/flashvm/pbj_info.h:60](../include/flashvm/pbj_info.h#L60) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
