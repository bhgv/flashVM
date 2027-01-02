# GC modes

- `0`: normal threshold, 1000 allocations.
- `-100`: threshold 1900; `100`: threshold 100.
- `101` ([`FVM_GC_SUSPENDED`](../include/flashvm/gc.h#L23)): skip automatic steps.
- `102` ([`FVM_GC_FULL`](../include/flashvm/gc.h#L26)): one forced pass, preserving prior mode.

At the threshold, AVM1, JIT and player safe points schedule
[background collection](GC_BACKGROUND.md). Explicit
[`fvm_gc_step`](../include/flashvm/gc.h#L116) checks the threshold and performs
a synchronous pass when due. It reports the objects collected by that call.
Full GC (also when suspended) waits for its own native retirement receipt;
complete snapshots and post-callback remarks are traced on the native worker;
arbitrary callbacks and special bookkeeping remain on the owner.
If worker startup or batch allocation fails, it returns OUT_OF_MEMORY.
[Manual trace](GC_BACKGROUND.md#manual-callback-remarks-03187).
Objects and buffers in traced-string mode count as allocations. The same
threshold is also checked against a separate possible object-reference loss
counter; neither counter is a time-based interval.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GC_FULL` | macro / define | [include/flashvm/gc.h:26](../include/flashvm/gc.h#L26) |
| `fvm_gc_step` | function | [include/flashvm/gc.h:116](../include/flashvm/gc.h#L116) |
| `FVM_GC_SUSPENDED` | macro / define | [include/flashvm/gc.h:23](../include/flashvm/gc.h#L23) |
<!-- source-links:end -->
