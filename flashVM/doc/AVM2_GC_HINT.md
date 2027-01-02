# System.pauseForGCIfCollectionImminent (FP11.0 / SWF13)

[Русский](AVM2_GC_HINT.ru.md) · [Tutorial](../examples/actionscript/swf13_gc_hint/README.md)

[Historical AS3 API reference](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/system/System.html).

## Syntax

```actionscript
public static function pauseForGCIfCollectionImminent(imminence:Number = 0.75):void
```

This optional scheduling hint is useful between application scenes, when
the user is waiting for the next screen. It does not impose a memory limit
or specify how many objects must be reclaimed. The value is numeric:
default and NaN select 0.75; a negative value selects 0.25; a value above 1
selects 1. Collection occurs only when the current pressure exceeds the
normalized threshold. The function returns no value.

FlashVM uses its own collector rather than Adobe's incremental marking
algorithm. Pressure is the larger of the native allocation and possible reference-loss debts divided by the current
background scheduling threshold, capped at 1. The threshold is shared with
the actual background scheduler, including its live-heap growth allowance.
This is a documented compatibility approximation, not Adobe's internal
marking percentage. When the threshold is exceeded at an owner safe point,
the existing precise collection runs; outstanding private background GC
work is canceled through the existing API without waiting for the worker.
A suspended or busy collector does nothing.

The guest trait is admitted by the active movie's FP11.0 profile in SWF13.
The same native operation is used by interpreter and real JIT.

## Host API

[`fvm_gc_collect_if_imminent`](../include/flashvm/gc.h#L149) takes the owner context, the numeric hint and two optional outputs:
whether collection ran and the number of reclaimed objects. Outputs are
zero after a no-op; errors do not modify them. The caller must be on the
owner thread. The C ABI is independent of historical SWF profiles.

Example after unloading a view:

```actionscript
System.pauseForGCIfCollectionImminent(0.5);
```

The tests cover deterministic allocation deltas, default normalization,
suspension, native barriers and managed locals across the actual guest
call. Physical pause durations and a differential comparison with the
Adobe collector are separate work.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_gc_collect_if_imminent` | function | [include/flashvm/gc.h:149](../include/flashvm/gc.h#L149) |
<!-- source-links:end -->
