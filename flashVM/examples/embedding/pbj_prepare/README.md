# Cancel & retry PBJ preparation in C90

[Русский](README.ru.md) · [C API contract](../../../doc/PBJ_PREPARE_POLL.md)

## Introduction

A host can interrupt lengthy shader preparation before handing the
compiled immutable plan to the evaluator. Neither a partial decoder nor
a partial plan is published. The example uses its own scalar PBJ program
written as source-level wire records, without a managed VM or binary file.

## Build and run

From the repository root:

```sh
gcc -std=c90 -pedantic-errors -Wall -Wextra -Werror \
    -IflashVM/include flashVM/src/capi/pbj*.c \
    flashVM/examples/embedding/pbj_prepare/main.c \
    -lm -o /tmp/pbj-prepare
/tmp/pbj-prepare
```

In a configured FlashVM build, CMake 3.10 also registers
`flashvm_examples_embedding_pbj_prepare_main`.

## Walkthrough

1. [main.c](main.c) declares version 1, scalar x and y, and MOV from x to y.
   Open by [`fvm_pbj_open_diagnostic_poll`](../../../include/flashvm/pbj.h#L126); the two scan stages print byte
   offsets. The actual program is published only on success.
   Right after opening, query the [last output](../../../doc/FVM_PBJ_LAST_OUTPUT.md)
   and [IF/SELECT banks](../../../doc/FVM_PBJ_VALIDATE_CONTROL_BANKS.md):
   record index 2 and valid banks. Both queries reuse the summary
   constructed during the fill pass, with no additional traversal.

2. Keep the local cancellation flag and pass its address as opaque. The
   callback prints stage and progress, and returns [`FVM_ERROR`](../../../include/flashvm/flashvm.h#L45) before
   compile record 1 when the flag is set. No plan is published.
3. Clear the flag, then call [`fvm_pbj_number_plan_create_profile_poll`](../../../include/flashvm/pbj_number_plan.h#L155)
   again using the same immutable decoder. The compiler visits all four
   records and the one operation in the padding feasibility pass. No
   padding scan is needed for this program.
4. Release the decoder with [`fvm_pbj_close`](../../../include/flashvm/pbj.h#L134). Run the independent plan
   using [`fvm_pbj_number_plan_run`](../../../include/flashvm/pbj_number_plan.h#L37) with 2.5 as the input. Verify the result
   and free the plan through [`fvm_pbj_float_plan_destroy`](../../../include/flashvm/pbj_float.h#L65). Both success
   and error paths release any published allocations.

Expected key lines, among the progress lines:

```text
directory: output record 2, valid control banks
cancelled: no plan published
retry: 2.5
```

The [regression](../../../tests/pbj_prepare.c) also exercises both scans,
all padding passes, nested branches, output preservation and repeated
preparation. The shared interpreter/JIT adapter uses the same polling
contract, charging the existing owner execution-work budget.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../../../include/flashvm/flashvm.h#L45) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../../../include/flashvm/pbj.h#L134) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../../../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_plan_create_profile_poll` | function | [include/flashvm/pbj_number_plan.h:155](../../../include/flashvm/pbj_number_plan.h#L155) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../../../include/flashvm/pbj_number_plan.h#L37) |
| `fvm_pbj_open_diagnostic_poll` | function | [include/flashvm/pbj.h:126](../../../include/flashvm/pbj.h#L126) |
<!-- source-links:end -->
