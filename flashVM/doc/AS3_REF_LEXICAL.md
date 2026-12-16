# flashvm.Ref.lexical(name)

[Русский](AS3_REF_LEXICAL.ru.md) · [Live references](AS_VARIABLE_REFS.md#as3-in-swf-9)

Bind a `Ref` to a named AVM2 activation slot from precompiled ABC. Import
`flashvm.Ref` and call `Ref.lexical(name)` in a SWF 9 method or closure. The
[Flex declaration](../../lib/styxrpc/tests/flashvm/fixtures/avm2/stubs/flashvm/Ref.as#L13)
can be compiled into an external SWC. FlashVM supplies the implementation.

```actionscript
import flashvm.Ref;

function bind():Object {
    var count:int = 7;
    var read:Function = function():int { return count; };
    return {read: read, count: Ref.lexical("count")};
}

var pair:Object = bind();
pair.count.value = 19.75;
trace(pair.read());
```

`name` is a case-sensitive short name. The call searches the innermost
activation first, then the active closure's retained scopes. The winning
scope must contain a single matching writable slot. The method ignores
dynamic `with` scopes. In the example the ordinary closure makes Flex store
`count` in an activation trait. The write through `Ref.value` uses that
trait's `int` type, so the trace prints `19` after `bind` returns. An ABC
local kept only in a register has no named activation slot.

| Condition | Result |
| --- | --- |
| Unique writable match | A new `Ref` to the same storage used by the lexical variable. |
| No match | `ReferenceError`, ID 1065. |
| Const, isolated capture or ambiguous name in the nearest matching activation | `ReferenceError`, ID 1074. |
| Argument count differs from one | `ArgumentError`, ID 1063. |
| Argument has a value type other than String | `TypeError`, ID 1034. |

The reference retains the activation until collection. The lookup runs in
the calling VM under its execution budget and accesses only activation traits.
Transfers follow the [cell lifetime and type rules](AS_VARIABLE_REFS.md#as3-in-swf-9).
The interpreter and JIT use the same lookup.

[Native dispatch](../src/avm2/core_calls.inc#L93) ·
[Activation slots](../src/avm2/activation_slots.cpp#L342) ·
[Flex playback test](../tests/fixtures/avm2/demo/LexicalRefMovie.as)
