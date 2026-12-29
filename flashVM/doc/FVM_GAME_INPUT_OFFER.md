# fvm_game_input_offer

[Русская версия](FVM_GAME_INPUT_OFFER.ru.md) · [Overview](GAME_INPUT_HOST.md)

Offer real, complete raw controller values for VM-scheduled GameInput
sampling, rather than immediately publishing a completed sample.

## Syntax

```c
#include "flashvm/game_input.h"
FVM_Result fvm_game_input_offer(FVM_Context *context, FVM_GameInputHandle handle,
    double milliseconds, unsigned int count, const double *values);
```

## Arguments

context: live owner context. handle: nonzero live token. milliseconds:
finite nonnegative monotonic host time in ms; it cannot decrease for the
same connection even across enable/interval changes. count: exact
registered control count (0..64), values: pointer to that many doubles in
descriptor order, NULL permitted only with count 0. All values must be
finite and within their respective bounds.

## Result and errors

OK means valid offer, not necessarily a sampled value. An enabled device
with interval zero stores the latest valid raw offer until a real frame.
Positive interval accepts the first offer and then only when elapsed time
since last acceptance reaches the requested interval. Skipped offers do
not affect accepted values, but advance the monotonic validation clock.
INVALID_ARGUMENT for invalid context/token/time/count/values;
NOT_FOUND for stale token; UNSUPPORTED for effectively disabled device.
No state changes on failure.

## Ownership and threading

Available from 0.2788, C89/C++98, flashvm library. Owner thread only, outside
collection and teardown. No allocation per offer or guest callback. Values
are copied before return for frame mode; no borrowed pointer is retained.
No native driver or independent clock thread is created.

## Example

After [querying sampling](FVM_GAME_INPUT_GET_SAMPLING.md), offer the current
complete physical snapshot with the host's monotonic clock. For a requested
10 ms interval, valid offers at times 100, 105, 110 accept 100 and 110;
105 is skipped. Do not mix with already scheduled [publish](FVM_GAME_INPUT_PUBLISH.md)
unless deliberately replacing pending raw state.

[Guest API](AVM2_GAME_INPUT.md) · [ABC fixture](../tests/avm2_game_input_sampling_test.inc) ·
[implementation](../src/multimedia/input/game_input_sampling.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `fvm_game_input_offer` | function | [include/flashvm/game_input.h:136](../include/flashvm/game_input.h#L136) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
