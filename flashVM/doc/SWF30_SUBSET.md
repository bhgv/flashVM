# SWF30 and Flash Player 19 (R31)

[Русский](SWF30_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF29](SWF29_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2843 — SWF30 and FP19 collection edits

AUTO selects FP19 (1900) for SWF30. An explicit [FP19 profile](../include/flashvm/avm2_api_profile.h) cannot upgrade SWF29. The native AS3 compiler, Limbo bridge and SWL 0.3.43 accept the exact target. SWF31+ is excluded at this checkpoint. The container matrix covers 23,232 combinations. Compiler playback covers 216 FWS/CWS/ZWS inputs in both modes.

| Method | Effect |
| --- | --- |
| `insertAt(index:int, element:T):void` | Insert before the specified position and return undefined. Array accepts any value. Vector converts to its element type. |
| `removeAt(index:int):T` | Remove and return one element. A missing Array slot returns undefined. Out-of-bounds Vector removal raises RangeError 1125. |

```actionscript
var a:Array = [10, 30];
a.insertAt(-1, 20);           // [10, 20, 30]
var last:* = a.removeAt(-1);  // 30
var v:Vector.<int> = new Vector.<int>();
v.insertAt(0, 12.75);         // stores 12
v.fixed = true;               // removeAt(0) now raises 1126
```

[Array](../src/avm2/array_members.cpp) uses the existing sparse splice transaction. [Vector](../src/avm2/vector_splice.cpp) charges work before moving the suffix and checks length and fixed state after coercion, including reentrant valueOf. Negative indices count from the end. FlashVM clamps insertion to the nearest end and leaves an out-of-range Array removal unchanged. These extreme-index choices still require independent Player comparison. The signed Array mover rejects lengths above 2,147,483,647 and growth beyond that limit. The older Vector.splice fixed-length rule remains separate.

The guest tests cover public and AS3 calls, membership, method arity, error IDs 1006/1063/1069/1125/1126, holes versus explicit undefined, cycles across GC and seven Vector specializations. Both root orders, three profiles and interpreter/native JIT are exercised. Historical GPU error diagnostics and full compatibility remain open.

[Array](https://airsdk.dev/reference/actionscript/3.0/Array.html) · [Vector](https://airsdk.dev/reference/actionscript/3.0/Vector.html) · [SDK](PLAYERGLOBAL_FP13_20.csv) · [ABC](../tests/avm2_collection_edit.cpp)
