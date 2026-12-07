# vfs.packSparse

[Русский](../ru/vfs.packSparse.md)

Convert a sparse Array to a typed length and list of occupied slots. Holes, including trailing holes, remain distinct from stored values.

## Syntax

```actionscript
vfs.packSparse(array:Array):Array
```

## Parameters

- `array` — Owner-local native Array with length 0–2147483647 and at most 2048 own indexed data slots. User accessors and watchers are rejected.

## Result and behavior

Returns [length, [[index, value], …]] in increasing index order. Named or inherited fields are ignored. A typed call encodes the slot values separately with its declared T.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

```actionscript
var sparse = new Array(6);
sparse[3] = "ready";
var packed = vfs.packSparse(sparse);
trace(packed[0]); // 6
trace(packed[1][0][0]); // 3
```

## See also

[vfs](vfs.md) · [vfs.unpackSparse](vfs.unpackSparse.md) · [vfs.pack](vfs.pack.md) · [FlashVM implementation guide](../../../flashVM/doc/STYX_RPC_PACK_SPARSE.md)
