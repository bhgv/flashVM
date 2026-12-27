# C90 PBJ preparation polling

[Русский](PBJ_PREPARE_POLL.ru.md) · [Record decoder](PBJ_RECORDS.md) · [Numeric plan](PBJ_NUMBER_PLAN.md) · [C tutorial](../examples/embedding/pbj_prepare/README.md)

The existing finite CPU PBJ service can be interrupted during preparation,
before an immutable program or plan is published. Use the same functions on
a host without a managed VM, or through the shared owner-local interpreter
and JIT implementation. The original C ABI functions retain their behavior.

## Interface and ownership

Headers: [flashvm/pbj.h](../include/flashvm/pbj.h) and
[flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h).

```c
FVM_Result fvm_pbj_open_diagnostic_poll(const unsigned char *data, size_t size,
    FVM_Pbj **out, size_t *error_offset, FVM_PbjOpenIssue *issue,
    FVM_PbjPreparePoll poll, void *opaque);

FVM_Result fvm_pbj_number_plan_create_profile_poll(const FVM_Pbj *source,
    unsigned int flags, FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info,
    FVM_PbjPreparePoll poll, void *opaque);
```

| Argument | Meaning |
| --- | --- |
| data, size | Borrowed PBJ bytes; up to the existing one-MiB input limit. Keep them stable until return. |
| source | Live immutable decoded PBJ program, borrowed until plan creation returns. |
| flags | Existing numeric-plan profile flags, sampled and zero-output; unknown bits reject. |
| out, info | Required writable output slots; independent, unchanged on any preparation refusal. |
| error_offset, issue | Optional structural-error diagnostics. Unchanged when the callback refuses, even if its result equals an input-error code. |
| poll, opaque | Optional synchronous callback and borrowed user state; null callback is identical to the existing unpolled entry. |

Only successful open transfers program ownership; release with
[`fvm_pbj_close`](../include/flashvm/pbj.h#L134). Only successful plan creation transfers plan ownership;
release with [`fvm_pbj_float_plan_destroy`](../include/flashvm/pbj_float.h#L65). A successful plan no longer
needs its decoder. A refusal frees the unpublished candidate and temporary
branch snapshots. Previous objects in output slots remain caller-owned.
Do not mutate/reenter preparation, alter borrowed data or write output
slots from the callback. No callback pointer survives the call.

## Progress and refusal

The callback is `[FVM_Result](../include/flashvm/flashvm.h#L42) (*[FVM_PbjPreparePoll](../include/flashvm/pbj.h#L114))(void *,
[FVM_PbjPrepareStage](../include/flashvm/pbj.h#L94), size_t completed, size_t total)`. It runs before
the indicated unit; return [`FVM_OK`](../include/flashvm/flashvm.h#L44) or any other result to stop. The
first refusal returns unchanged, not converted to a structural or
numerical failure. No guaranteed completion notification.

| Stage | completed / total |
| --- | --- |
| [FVM_PBJ_PREPARE_COUNT](../include/flashvm/pbj.h#L95) | Next record byte offset / input byte length, count only. |
| [FVM_PBJ_PREPARE_FILL](../include/flashvm/pbj.h#L96) | Next record byte offset / input byte length, directory fill. |
| [FVM_PBJ_PREPARE_COMPILE](../include/flashvm/pbj.h#L97) | Record index / record count. |
| [FVM_PBJ_PREPARE_CHECK](../include/flashvm/pbj.h#L98) | Operation index / compiled operation count, check padding eligibility. |
| [FVM_PBJ_PREPARE_FORWARD](../include/flashvm/pbj.h#L99) | Operation index / operation count, forward padding provenance. |
| [FVM_PBJ_PREPARE_BACKWARD](../include/flashvm/pbj.h#L100) | Visited operation count / operation count, reverse liveness. |

The domains restart at zero for each pass. Scan offsets advance by the
size of each complete record. The compiler does not necessarily visit
all later passes: ineligible padding or absent synthetic lanes may stop
the analysis successfully. Polls are not required inside a single
record, the bounded initial byte copy, a register-mask operation,
allocation or release. The existing byte, record, branch-depth and
operation limits remain in place.

## Managed execution

The [owner adapter](../src/core/pbj_work.hpp) charges one unit per visited
preparation record or operation. ShaderData construction, private shader
snapshot, ShaderGrid and the captured ShaderFilter's setter/getter all
borrow that same owner work scope. The isolated renderer also charges
preparation and one unit per executed sample **plus the static number of
decoded operations**, identical to the existing ShaderGrid conservative
upper bound (including skipped branch operations). Nested AVM2 calls do
not reset the shared scope. Its existing worker-stop poll remains active.

The public [sample-only atomic raster poll](FVM_MOVIE_RASTER_DRAW_SHADER_POLL.md)
continues to call its original host callback once per actual output sample;
no extra preparation callbacks are inserted into that ABI. Completed
cache hits do not execute or compile the shader. Other raster work,
binding processing outside the charged owner paths, and GPU execution
are not covered by this preparation API.

## Verification

The [C90 regression](../tests/pbj_prepare.c) refuses first and last visits
in all six passes, preserves all output sentinels, retries, checks exact
numeric output, and refuses while two nested IF snapshots are live.
The [owner raster regression](../tests/display_shader_filter.cpp) verifies
preparation refusal and failure in the last sample's operation charge, with
identical interpreter/JIT rendering infrastructure and no partial isolated
layer publication.

The [work-aware detached raster entry](FVM_MOVIE_RASTER_DRAW_SHADER_WORK_POLL.md) optionally exposes this preparation callback to autonomous hosts without altering the sample-only ABI.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../include/flashvm/pbj.h#L134) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_plan_create_profile_poll` | function | [include/flashvm/pbj_number_plan.h:155](../include/flashvm/pbj_number_plan.h#L155) |
| `fvm_pbj_open_diagnostic_poll` | function | [include/flashvm/pbj.h:126](../include/flashvm/pbj.h#L126) |
| `FVM_PBJ_PREPARE_BACKWARD` | enum constant | [include/flashvm/pbj.h:100](../include/flashvm/pbj.h#L100) |
| `FVM_PBJ_PREPARE_CHECK` | enum constant | [include/flashvm/pbj.h:98](../include/flashvm/pbj.h#L98) |
| `FVM_PBJ_PREPARE_COMPILE` | enum constant | [include/flashvm/pbj.h:97](../include/flashvm/pbj.h#L97) |
| `FVM_PBJ_PREPARE_COUNT` | enum constant | [include/flashvm/pbj.h:95](../include/flashvm/pbj.h#L95) |
| `FVM_PBJ_PREPARE_FILL` | enum constant | [include/flashvm/pbj.h:96](../include/flashvm/pbj.h#L96) |
| `FVM_PBJ_PREPARE_FORWARD` | enum constant | [include/flashvm/pbj.h:99](../include/flashvm/pbj.h#L99) |
| `FVM_PbjFloatInfo` | struct | [include/flashvm/pbj_float.h:29](../include/flashvm/pbj_float.h#L29) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_PbjOpenIssue` | enum | [include/flashvm/pbj.h:76](../include/flashvm/pbj.h#L76) |
| `FVM_PbjPreparePoll` | callback typedef | [include/flashvm/pbj.h:114](../include/flashvm/pbj.h#L114) |
| `FVM_PbjPrepareStage` | enum | [include/flashvm/pbj.h:94](../include/flashvm/pbj.h#L94) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
