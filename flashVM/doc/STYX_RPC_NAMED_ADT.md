# Pass a Limbo ADT as an ActionScript Object

[Русский](STYX_RPC_NAMED_ADT.ru.md) · [Live Dis loading](STYX_RPC_LIVE_DIS.md) · [Graph copy-back](STYX_RPC_GRAPH.md) · [Metadata format and C SDK](../../lib/styxrpc/REF_NAMES.md)

A loaded Dis method can accept an ordinary AS2 `Object` for a value ADT or `ref ADT`. The compiler records the field names and types at each applicable argument and result position. DisVM publishes these names in `.ref-names` on the held module directory. FlashVM verifies the metadata against `.interface` and encodes the declared fields in their original order. See the [value and channel example](../../lib/styxrpc/examples/disvm/LIVE_STAGE.md#limbo-values-in-as2-code).

## Declare the type and open the module

The example exports this declaration from `Library`. The owner adds one value received from `input`, then returns the updated reference and a new channel. [Limbo declaration and implementation](../../lib/styxrpc/tests/flashvm/live-stage_library.b#L7-L16)

```limbo
Box: adt {
    value: big;
};
combine: fn(box: ref Box, input: chan of int): (ref Box, chan of big);
```

Build the library with the hosted 64-bit Limbo bootstrap. The field names are retained by default. Mount the peer using [live Dis loading](STYX_RPC_LIVE_DIS.md). The load verifies the module before making `combine` callable. [Compiler metadata](../../tools/limbo-bootstrap/STYX-TYPE-TABLE.md#compressed-metadata)

```actionscript
var file = vfs.open("/named-adt-library.dis"); // Capture the Dis image.
var proxy = file.load();                    // Keep an independent module binding.
file.close();                               // Release the original file handle.
var box = { value: "-9223372036854775808" }; // A decimal string preserves big exactly.
var input = vfs.localChannel("i", 1);        // Give DisVM one buffered int.
if (input.send(7, channel.NOWAIT)) {
    var reply = proxy.combine(box, input);  // Writes back to box.value on success.
    var output = reply[1];                  // The leased chan of big.
    trace(box.value);                       // "-9223372036854775801"
    trace(reply[0] === box);                 // true, the original Object.
    trace(output.recv());                   // "-9223372036854775801"
    output.close();                         // Release the result channel.
}
input.close();                              // Release the original local channel.
os.unload(proxy);                           // Release the loaded module.
```

This excerpt uses ordinary AS2 syntax. The runnable View fixture builds the same `Object` with `_global.Object()` and assigns `box.value` separately. It also checks nested references and two equal wire layouts with different field names. [Runnable fixture and command](../../lib/styxrpc/examples/disvm/LIVE_STAGE.md#named-adt-calls)

## Field access and copy-back

| Part of the call | Behavior |
| --- | --- |
| Named argument | Use own data properties for every declared field. The bridge reads them in Limbo declaration order. Additional properties stay local. |
| Positional argument | A dense `Array` with one slot per declared field remains valid. A returned alias to that argument keeps the original `Array`. |
| Returned reference | An alias to an argument preserves that object's identity. A new reference from a named position becomes a new `Object`. Nil becomes `null`. |
| Nested ADT | Nested references use their own field names, even when two ADTs have the same wire shape. Tuples and typed sequences retain their existing `Array` representation. |
| Failed validation | A missing field, callback-backed object, conflicting named alias or invalid reply causes the call to fail. Changed fields are staged. If a destination is read-only or changed locally during the call, the bridge refuses the entire local copy-back. |
| Positional module | A module without names continues to use positional `Array` arguments and results. |

The method runs synchronously on the FlashVM context owner. Names and argument identities remain valid through reply validation. Updates take effect when the checked reply commits. For ongoing access to remote storage, use [live VFS values](STYX_RPC_LIVE_VARIABLES.md).

The named mapping applies to ordinary managed, graph and scoped methods on a loaded proxy, within their supported shapes. The ordinary `Object` representation accepts up to eight direct ADT fields per reference. The compiled names are case-sensitive. In SWF 4–6, the normal Flash property lookup rules apply, and a call refuses a layout that resolves two fields to one slot. A native resource, watched object, accessor-backed object or virtual `__proto__` field is ineligible for named copy-back. [Call and graph limits](STYX_RPC_VALUE_TYPES.md)
