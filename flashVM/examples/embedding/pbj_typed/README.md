# Typed registers in the C90 Pixel Bender plan

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_FLOAT_PLAN.md) · [AS3 tutorial](../../actionscript/swf10_shader_typed/README.md)

This example evaluates a small source-defined PBJ program in a native host without an AVM or display. Its one public float input is converted to an integer, compared with a loaded integer immediate (3), and returned as a float boolean. The register-bank bit (0x8000) distinguishes integer temporaries from float registers.

## Build and run

From the repository root, with a C90 compiler and the C math library:

```sh
cc -std=c90 -pedantic-errors -IflashVM/include \
  flashVM/src/capi/pbj.c flashVM/src/capi/pbj_scan.c \
  flashVM/src/capi/pbj_binary32.c flashVM/src/capi/pbj_float_decode.c \
  flashVM/src/capi/pbj_float_plan.c flashVM/src/capi/pbj_float_eval.c \
  flashVM/src/capi/pbj_float_flow.c flashVM/src/capi/pbj_float_typed.c \
  flashVM/examples/embedding/pbj_typed/main.c -lm -o /tmp/pbj-typed
/tmp/pbj-typed
```

Expected output: `round(1.5) < 3 = 1`.

## Control flow

1. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.md) owns an immutable copy of the source records.
2. [fvm_pbj_float_plan_create](../../../doc/FVM_PBJ_FLOAT_PLAN_CREATE.md) checks both register banks and creates a reusable plan. Release the original source immediately with [fvm_pbj_close](../../../doc/FVM_PBJ_CLOSE.md).
3. [fvm_pbj_float_plan_run](../../../doc/FVM_PBJ_FLOAT_PLAN_RUN.md) evaluates the single input: FLOAT_INT rounds 1.5 to 2, LOAD writes 3 into another integer register, LESS writes 1 into i0.r, and INT_FLOAT publishes a finite float. Incorrect bank/arity or uninitialized reads are rejected before execution; conversion overflow leaves the output unchanged.
4. [fvm_pbj_float_plan_destroy](../../../doc/FVM_PBJ_FLOAT_PLAN_DESTROY.md) releases the plan after its readers finish, including on failure.

The same C90 executor processes ShaderJob from interpreter and JIT. No graphics or GPU dependency is required; the public ABI is still float cells.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../../../include/flashvm/pbj.h#L134) |
| `fvm_pbj_float_plan_create` | function | [include/flashvm/pbj_float.h:43](../../../include/flashvm/pbj_float.h#L43) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../../../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_float_plan_run` | function | [include/flashvm/pbj_float.h:57](../../../include/flashvm/pbj_float.h#L57) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
<!-- source-links:end -->
