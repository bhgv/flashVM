# vfs.hexBytes

[Русский](../ru/vfs.hexBytes.md)

Encode bytes as a hexadecimal string for diagnostics or a text envelope. Each input byte supplies exactly two lowercase digits.

## Syntax

```actionscript
vfs.hexBytes(bytes:Array):String
```

## Parameters

- `bytes` — Dense Array of integers 0–255, up to 4 MiB.

## Result and behavior

This is a local conversion. Sparse arrays, invalid bytes and values beyond the size bound fail validation.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

```actionscript
trace(vfs.hexBytes([0, 255])); // 00ff
```

## See also

[vfs](vfs.md) · [vfs.compressSWF](vfs.compressSWF.md) · [vfs.srecordData](vfs.srecordData.md) · [FlashVM implementation guide](../../../flashVM/doc/ASINC_VFS.md)
