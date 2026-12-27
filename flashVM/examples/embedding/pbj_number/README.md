# Exact numeric PBJ inputs in C90

[Русский](README.ru.md) · [Guide](../../../doc/PBJ_NUMBER_PLAN.md) · [AS3 tutorial](../../actionscript/swf10_shader_number/README.md)

The [example](main.c) passes 16777217 into an integer register. Float cannot represent this value exactly. Equality against an integer constant is evaluated before conversion to float. B2I converts the canonical comparison result (0/1) to int, then I2F to float: expect one.

## Build and run from the repository root

```sh
cc -std=c90 -pedantic-errors -IflashVM/include \
  flashVM/src/capi/pbj*.c \
  flashVM/examples/embedding/pbj_number/main.c -lm -o /tmp/pbj-number
/tmp/pbj-number
```

Expected output: `input 16777217: exact equality = 1`.

1. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.md) copies and validates the program.
2. [fvm_pbj_number_plan_create](../../../doc/FVM_PBJ_NUMBER_PLAN_CREATE.md) admits numeric inputs. Once successful, close the original program.
3. [fvm_pbj_number_plan_run](../../../doc/FVM_PBJ_NUMBER_PLAN_RUN.md) accepts double in declaration and lane order. Exact signed32 and raw bool are preserved, float rounds to binary32.
4. [fvm_pbj_number_grid_run](../../../doc/FVM_PBJ_NUMBER_GRID_RUN.md) traverses a grid with an input snapshot and budget poll. Coordinates replace only float cells.
5. [fvm_pbj_float_plan_destroy](../../../doc/FVM_PBJ_FLOAT_PLAN_DESTROY.md) releases the same plan.

The [regression](../../../tests/pbj_number.c) checks bounds, independent banks, coordinates, cancellation and legacy float rejection of integer inputs.

The `reductions()` function passes bool4 `[1, 0, 1, 0]` through the same numeric plan. ANY/ALL produce `1 0` in two output lanes. The last reverse-swizzled cell then becomes 2: execution fails and both previous results survive. Expect `reduction any/all = 1 0; atomic = 1`.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../../../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_grid_run` | function | [include/flashvm/pbj_number_plan.h:47](../../../include/flashvm/pbj_number_plan.h#L47) |
| `fvm_pbj_number_plan_create` | function | [include/flashvm/pbj_number_plan.h:22](../../../include/flashvm/pbj_number_plan.h#L22) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../../../include/flashvm/pbj_number_plan.h#L37) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
<!-- source-links:end -->
