# SWF33 and Flash Player 22 (R34)

[Русский](SWF33_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF32](SWF32_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2846 — SWF32–33, GPU memory and Loader recovery

AUTO maps SWF33 to FP22 (2200). SWL 0.3.46, the C99 Coco/R compiler,
the player and Dis IDE selector admit exact SWF32 and SWF33 targets.
The independent matrix covers 33,750 plans in pairs. Both engines play
252 compiled movies and 71/50 linker files with/without ZWS. The
[shared ByteArray regression](../tests/avm2_shared_byte_array.cpp) uses
guest Loader.loadBytes with SWF18, 31, 32 and 33. It mutates the shared
header after enqueue, collects, loads a truncated replacement, checks
empty content and then recovers on the same Loader.

[SDK audit](PLAYERGLOBAL_FP20_30.csv) · [source SDKs](https://github.com/nexussays/playerglobal)
· [comparison script](../scripts/check_playerglobal_delta.py).
Use a local tree of 20.0 through 30.0 subdirectories, each containing
playerglobal.swc. Configure with `-DFVM_PLAYERGLOBAL_LATE_ROOT=/path/to/playerglobal`
and tests enabled to register `flashvm_playerglobal_delta_late`, or run

```sh
python3 -B flashVM/scripts/check_playerglobal_delta.py --series 20-30 --root /path/to/playerglobal --members build/flashvm_player9_members
```

The FP22 delta has 56 additions and 11 removals. The two additions
under flash.* are AVSegmentedSource.getPeriodInfoWithTagsAcrossIndexes
and removeByVirtualTimeWithReplacement. The remaining changes are in
com.adobe.tvsdk. This audit covers names, kinds, public namespace and
available scalar literals. Signatures and runtime behavior require
separate evidence. AVLoader, streaming services and historical plugin
comparisons are outstanding. AIR HTMLLoader and installers are separate.
