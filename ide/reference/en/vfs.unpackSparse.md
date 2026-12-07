# vfs.unpackSparse

[Русский](../ru/vfs.unpackSparse.md)

Rebuild a sparse native Array from its logical length and typed indexed pairs.

## Syntax

```actionscript
vfs.unpackSparse(value:Array):Array
```

## Parameters

- `value` — Two-slot array [length, pairs] with length 0–2147483647 and at most 2048 two-slot pairs. Indices must be unique, increasing and less than length.

## Result and behavior

Returns a separate owner-local Array with exactly that length. Omitted slots remain holes. Invalid shape raises an error before a result is published.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

```actionscript
var tuple = [6, [[3, "ready"]]];
var restored = vfs.unpackSparse(tuple);
trace(restored.length); // 6
trace(restored[3]); // ready
```

## See also

[vfs](vfs.md) · [vfs.packSparse](vfs.packSparse.md) · [vfs.unpack](vfs.unpack.md) · [FlashVM implementation guide](../../../flashVM/doc/STYX_RPC_UNPACK_SPARSE.md)
