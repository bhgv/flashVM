# vfs.compressSWF

[Русский](../ru/vfs.compressSWF.md)

Convert consecutive FWS parts into a zlib-compressed CWS movie. Save the returned parts in order to create the full SWF.

## Syntax

```actionscript
vfs.compressSWF(parts:Array):Array
```

## Parameters

- `parts` — Dense Array of byte arrays. The first array starts with the complete eight-byte FWS header. Parts must cover the declared uncompressed length.

## Result and behavior

Returns byte arrays in wire order, keeping the SWF version and uncompressed size in the header. Invalid input fails before any file is written.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

This sample builds a minimal one-frame FWS. 67 is the ASCII code for C at the start of CWS.

```actionscript
var original = [[70, 87, 83, 8, 18, 0, 0, 0], [8, 0, 0, 12, 1, 0], [64, 0, 0, 0]];
var compressed = vfs.compressSWF(original);
trace(compressed[0][0]); // 67
```

## See also

[vfs](vfs.md) · [vfs.hexBytes](vfs.hexBytes.md) · [vfs.write](vfs.write.md) · [FlashVM implementation guide](../../../flashVM/doc/ASINC_VFS.md)
