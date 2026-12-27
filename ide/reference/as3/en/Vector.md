# Vector

[Русский](../ru/Vector.md)

An indexed collection with an exact element type. SWF 10 and a Player 10 or later catalogue are required in FlashVM.

## Syntax

```actionscript
var names:Vector.<String> = new Vector.<String>(2);
names[0] = "hello";
var rows:Vector.<Vector.<String>> = new Vector.<Vector.<String>>();
rows.push(names);
```

String elements default to null. Assignment uses String coercion. Unlike Array or Vector.<*>, a String vector retains its exact specialization through supported collection methods and reflection. A fixed length does not prevent assignment to existing slots.

AMF3 writes a registered String class alias to preserve the type; an unregistered String vector is decoded as Vector.<Object>. The nested type is not yet serializable by FlashVM.

[push](Vector.push.md) · [API contract](../../../../flashVM/doc/AVM2_SWF10_CONTAINERS.md) · [Runnable example](../../../../flashVM/examples/actionscript/swf10_string_vectors/README.md)
