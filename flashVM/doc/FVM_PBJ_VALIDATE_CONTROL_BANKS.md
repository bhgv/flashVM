# fvm_pbj_validate_control_banks

[Русский](FVM_PBJ_VALIDATE_CONTROL_BANKS.ru.md) · [ShaderData](AVM2_SWF10_SHADER_DATA.md) · [Tutorial](../examples/embedding/pbj_player10/README.md)

Header: [flashvm/pbj.h](../include/flashvm/pbj.h). Library: flashvm; C90/C++98, since v0.2613.

Check historical IF and SELECT bank compatibility without compiling or executing PBJ. [Source](../src/capi/pbj_control.c).

## Syntax and parameters

```c
FVM_Result fvm_pbj_validate_control_banks(const FVM_Pbj *program);
```

- **program:** live borrowed immutable [catalogue](FVM_PBJ_OPEN.md); remains unchanged.

## Results and lifetime

[`FVM_OK`](../include/flashvm/flashvm.h#L44): every IF condition is int-bank; every SELECT condition is int-bank and the destination and both choices use the same bank. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): null input, malformed control record or incompatible banks. No allocations, callbacks or I/O. Since 0.2628, the fill pass retains
the bank-check result in the immutable catalogue. Reading the result takes
constant time, without an additional traversal. The first failing record
cannot be masked by a later valid one. A refused fill never publishes the
summary.

This is a narrow historical check, not a proof of initialization, supported instructions, valid dataflow or finite results. A program may pass here and fail during plan creation or execution. The raw catalogue remains available even for a rejected control combination. AS3 ShaderData performs this check before publishing descriptors; invalid combinations raise ArgumentError #2004. See [profile plan](FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_validate_control_banks` | function | [include/flashvm/pbj.h:161](../include/flashvm/pbj.h#L161) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
