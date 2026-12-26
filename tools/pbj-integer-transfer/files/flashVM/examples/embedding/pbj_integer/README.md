# Checked signed32 operations in C90 PBJ

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_FLOAT_PLAN.md) · [AS3 tutorial](../../actionscript/swf10_shader_integer/README.md)

The [native example](main.c) loads two signed32 immediates, divides -7 by 3 (truncating toward zero), applies the historical bitwise NOT to -2 and converts both results to float for public output. Temporary integer registers remain independent of the float bank.

## Build and run from the repository root

```sh
cc -std=c90 -pedantic-errors -IflashVM/include \
  flashVM/src/capi/pbj.c flashVM/src/capi/pbj_scan.c \
  flashVM/src/capi/pbj_binary32.c flashVM/src/capi/pbj_float_decode.c \
  flashVM/src/capi/pbj_float_plan.c flashVM/src/capi/pbj_float_eval.c \
  flashVM/src/capi/pbj_float_flow.c flashVM/src/capi/pbj_float_typed.c \
  flashVM/examples/embedding/pbj_integer/main.c -lm -o /tmp/pbj-integer
/tmp/pbj-integer
```

Expected output: `-7 / 3 = -2; NOT = 1`.

1. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.md) copies the source program and validates framing.
2. [fvm_pbj_float_plan_create](../../../doc/FVM_PBJ_FLOAT_PLAN_CREATE.md) checks independent bank assignments, arity, register range and operand types. Free the original source with [fvm_pbj_close](../../../doc/FVM_PBJ_CLOSE.md).
3. [fvm_pbj_float_plan_run](../../../doc/FVM_PBJ_FLOAT_PLAN_RUN.md) executes checked signed32 operations. Binary operators read the previous destination and all source lanes before storing; division by zero or range error returns failure without publishing output.
4. [fvm_pbj_float_plan_destroy](../../../doc/FVM_PBJ_FLOAT_PLAN_DESTROY.md) releases the compiled plan after use, including on failure.

The C90 service is shared by ShaderJob in interpreted and JIT ABC. [Regression](../../../tests/pbj_integer.c) compares exact signed integer results inside the int bank rather than through rounded float values.
