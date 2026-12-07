# vfs.newTable

[Русский](../ru/vfs.newTable.md)

Create an empty hybrid Table with separate numeric and string key domains.

## Syntax

```actionscript
vfs.newTable():Object
```

## Result and behavior

The table belongs to the current context. It can store cycles and participates in normal collection. Allocation occurs locally without I/O.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

```actionscript
var table = vfs.newTable();
table[2] = 7;
table["2"] = "name";
trace(table[2]); // 7
trace(table["2"]); // name
```

## See also

[vfs](vfs.md) · [vfs.pack](vfs.pack.md) · [vfs.unpack](vfs.unpack.md) · [vfs.packSparse](vfs.packSparse.md) · [FlashVM implementation guide](../../../flashVM/doc/STYX_RPC_NEW_TABLE.md)
