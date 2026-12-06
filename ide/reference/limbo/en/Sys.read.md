# Sys.read

[Русский](../ru/Sys.read.md)

Read bytes from the current position of an open file or stream into a supplied array.

## Syntax

```limbo
read: fn(fd: ref FD, buf: array of byte, n: int): int;
```

## Parameters

- `fd` — A live [Sys.FD](Sys.FD.md) with the appropriate access mode. Keep a reference for the operation.
- `buf` — Mutable byte array that receives the confirmed prefix from element zero onwards.
- `n` — Byte count. DisVM bounds a nonnegative request to the array length and the native signed count range.

## Result and errors

Returns the bytes copied. Zero at EOF means no bytes remain. A short positive read is valid. An I/O failure before progress returns `-1` and sets a diagnostic. When some bytes arrived before a cancellation or error, the confirmed prefix can still be returned. Read can block on the provider. Keep the destination stable until the call returns.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

## Example

Add `include "sys.m";` and load `sys := load Sys Sys->PATH;` in `init()` before this code. Provide `notes.txt`. A successful call prints its first read count.

```limbo
fd := sys->open("notes.txt", Sys->OREAD);
if(fd == nil) {
    sys->print("open: %r\n");
    return;
}
buffer := array[64] of byte;
n := sys->read(fd, buffer, len buffer);
sys->print("read %d bytes\n", n);
fd = nil;
```

[Sys.readn](Sys.readn.md) · [Sys.seek](Sys.seek.md) · [Sys.dirread](Sys.dirread.md) · [DisVM file contract](../../../../disVM/runtime/CHUNK-IO.md) · [Implementation](../../../../disVM/runtime/read_sys.c) · [Official reference](https://inferno-os.org/inferno/man/2/sys-read.html)
