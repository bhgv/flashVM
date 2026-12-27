# Historical partial PBJ result in C90

[Русский](README.ru.md) · [Numeric guide](../../../doc/PBJ_NUMBER_PLAN.md) · [AS3 tutorial](../../actionscript/swf10_shader_control/README.md)

[main.c](main.c) describes a float4 result with only green and alpha written. The strict C constructor rejects the unwritten channels; the explicit historical profile initializes them. No binary input file is required.

## Build and run from the repository root

```sh
cc -std=c90 -pedantic-errors -IflashVM/include \
  flashVM/src/capi/pbj*.c flashVM/examples/embedding/pbj_player10/main.c \
  -lm -o /tmp/pbj-player10
/tmp/pbj-player10
```

Expected output: `RGBA = 0 0.5 0 1`.

1. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.md) copies and validates the wire records.
2. [fvm_pbj_validate_control_banks](../../../doc/FVM_PBJ_VALIDATE_CONTROL_BANKS.md) is a separate narrow early check of IF/SELECT banks.
3. [fvm_pbj_number_plan_create_profile](../../../doc/FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.md) compiles with ZERO_OUTPUT. The program can then be [closed](../../../doc/FVM_PBJ_CLOSE.md).
4. [fvm_pbj_number_plan_run](../../../doc/FVM_PBJ_NUMBER_PLAN_RUN.md) writes all four cells on success. Each sample starts with the selected result zeroed, regardless of the previous destination values.
5. [fvm_pbj_float_plan_destroy](../../../doc/FVM_PBJ_FLOAT_PLAN_DESTROY.md) releases the owned plan.

The [native regression](../../../tests/pbj_player10.c) also checks strict compatibility, repeated samples, unknown flags, uninitialized temporaries and all select bank combinations.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../../../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_plan_create_profile` | function | [include/flashvm/pbj_number_plan.h:143](../../../include/flashvm/pbj_number_plan.h#L143) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../../../include/flashvm/pbj_number_plan.h#L37) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
| `fvm_pbj_validate_control_banks` | function | [include/flashvm/pbj.h:161](../../../include/flashvm/pbj.h#L161) |
<!-- source-links:end -->
