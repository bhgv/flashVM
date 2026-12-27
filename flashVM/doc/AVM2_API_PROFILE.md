# AVM2 API name profiles (R02/R09)

[Русский](AVM2_API_PROFILE.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[C tutorial](../examples/embedding/avm2_api_profile/README.md) ·
[AS3 tutorial](../examples/actionscript/swf10_api_profile/README.md)

SWF 10 is shared by Player 10.0 and 10.1. The originating SWF container and
the requested native-name profile are retained separately in each
verified AVM2 plan, including separate movies and copies in script workers.
The opaque context owns the selection without changing ABI 4 or
[FVM_Config](../include/flashvm/flashvm.h#L55).

## C interface

Include [flashvm/avm2_api_profile.h](../include/flashvm/avm2_api_profile.h).

| Selection | Effective catalogue for SWF 9 | For SWF 10 |
| --- | --- | --- |
| [`FVM_AVM2_API_AUTO`](../include/flashvm/avm2_api_profile.h#L16) (0) | 9 | 10.0 |
| [`FVM_AVM2_API_FP9`](../include/flashvm/avm2_api_profile.h#L17) (900) | 9 | 9 |
| [`FVM_AVM2_API_FP10_0`](../include/flashvm/avm2_api_profile.h#L18) (1000) | 9 | 10.0 |
| [`FVM_AVM2_API_FP10_1`](../include/flashvm/avm2_api_profile.h#L19) (1001) | 9 | 10.1 selection |

The last row selects the separate 10.1 profile: the 10.0 catalogue is
extended with [TouchEvent](AVM2_TOUCH_EVENT.md) and
[Multitouch / MultitouchInputMode](AVM2_MULTITOUCH.md) and
[gesture event classes](AVM2_GESTURE_EVENTS.md). The full 10.1 catalogue
is not implemented yet. AUTO deliberately preserves existing behavior.

- `fvm_context_set_avm2_api_profile(context, profile)`: owner-thread only,
  before a canonical movie, live AVM2 domain or active task/import exists.
  Returns [FVM_OK](../include/flashvm/flashvm.h#L44) or [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Failure preserves the selection.
- `fvm_context_get_avm2_api_profile(context, &profile)`: read the requested
  selection, not the effective level of any particular movie. Null
  arguments fail without writing the output.

```c
FVM_AVM2ApiProfile profile;
FVM_Result status = fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP10_1);
if (status == FVM_OK)
{
    status = fvm_context_get_avm2_api_profile(context, &profile);
}
```

The same gate is used before binding static ABC native names and when
resolving dynamic definitions, including getDefinitionByName and
ApplicationDomain.hasDefinition. The existing generic-vector name gate
also applies when selecting catalogue 9. Both engines use the same
verified plan and C++98 core dispatch. Worker replay retains each plan's
selection, and the worker inherits the owner's default for subsequent
movies. Independent contexts have independent defaults.

## Limits

This is native class/generic/option name admission, not full historical API
emulation. Complete 10.0/10.1 catalogues, member and opcode versioning,
later SWF levels, and external mixed-version libraries remain open.
SWF tag admission and AVM1 are unchanged. No new file, network or browser
access checks; capabilities and access remain the responsibility of the
host/Dis VFS. Static names outside the selected catalogue fail with
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) before execution; absent dynamic names retain the existing
lookup failure behavior.

## Validation

The source-only ASC runner compiles static SampleDataEvent and string-only
reflection movies with and without optimization, wraps identical ABC as
SWF 9 and SWF 10, and evaluates all four selections in both engines.
The mixed-plan and worker tests check profile retention after GC and
require actual native entries without fallback when JIT is available.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_AUTO` | enum constant | [include/flashvm/avm2_api_profile.h:16](../include/flashvm/avm2_api_profile.h#L16) |
| `FVM_AVM2_API_FP10_0` | enum constant | [include/flashvm/avm2_api_profile.h:18](../include/flashvm/avm2_api_profile.h#L18) |
| `FVM_AVM2_API_FP10_1` | enum constant | [include/flashvm/avm2_api_profile.h:19](../include/flashvm/avm2_api_profile.h#L19) |
| `FVM_AVM2_API_FP9` | enum constant | [include/flashvm/avm2_api_profile.h:17](../include/flashvm/avm2_api_profile.h#L17) |
| `FVM_AVM2ApiProfile` | enum | [include/flashvm/avm2_api_profile.h:14](../include/flashvm/avm2_api_profile.h#L14) |
| `FVM_Config` | struct | [include/flashvm/flashvm.h:55](../include/flashvm/flashvm.h#L55) |
| `fvm_context_get_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:36](../include/flashvm/avm2_api_profile.h#L36) |
| `fvm_context_set_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:30](../include/flashvm/avm2_api_profile.h#L30) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
