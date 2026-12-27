# Structured PBJ conditions in C90

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_FLOAT_PLAN.md) · [AS3 tutorial](../../actionscript/swf10_shader_flow/README.md)

Native hosts can create a bounded conditional PBJ program without AVM or GPU support. The [example](main.c) declares a float3 input (condition, true value, false value), a float1 output, and a forward IF/ELSE block. The wire program intentionally uses nonzero padding in the historical unused IF, ELSE, ENDIF and regular MOV positions. These bytes cannot modify the condition, destination or choice. Both branches assign the output, so the plan compiler can prove it is initialized on every path.

## Build and run from the repository root

```sh
cc -std=c90 -pedantic-errors -IflashVM/include \
  flashVM/src/capi/pbj.c flashVM/src/capi/pbj_scan.c \
  flashVM/src/capi/pbj_binary32.c flashVM/src/capi/pbj_float_decode.c \
  flashVM/src/capi/pbj_float_plan.c flashVM/src/capi/pbj_float_eval.c \
  flashVM/src/capi/pbj_float_flow.c flashVM/src/capi/pbj_float_typed.c \
  flashVM/examples/embedding/pbj_flow/main.c -lm -o /tmp/pbj-flow
/tmp/pbj-flow
```

Expected:

```text
false: 9
true: 7
```

1. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.md) copies the record directory.
2. [fvm_pbj_float_plan_create](../../../doc/FVM_PBJ_FLOAT_PLAN_CREATE.md) checks nesting, validates the condition and computes forward branch targets. Each IF saves both assignment masks; at ELSE it restores entry state, at ENDIF it intersects the incoming paths.
3. [fvm_pbj_close](../../../doc/FVM_PBJ_CLOSE.md) releases the original bytes. The immutable plan owns its decoded operations.
4. [fvm_pbj_float_plan_run](../../../doc/FVM_PBJ_FLOAT_PLAN_RUN.md) executes only one arm. The example reuses the plan with condition 0 and 2, producing 9 and 7 respectively. If the executed arm fails, output is unchanged.
5. [fvm_pbj_float_plan_destroy](../../../doc/FVM_PBJ_FLOAT_PLAN_DESTROY.md) releases plan memory after readers finish.

Nested IFs and scalar SELECT in both banks have separate [regressions](../../../tests/pbj_flow.c). The same native implementation services ShaderJob in interpreter and JIT.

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
