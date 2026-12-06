# Sys.readn

[Русский](../ru/Sys.readn.md)

Read repeatedly to fill a requested extent or reach the end of the input.

## Syntax

```limbo
readn: fn(fd: ref FD, buf: array of byte, n: int): int;
```

## Parameters

- `fd` — A live [Sys.FD](Sys.FD.md) with the appropriate access mode. Keep a reference for the operation.
- `buf` — Mutable byte array receiving a contiguous prefix starting at element zero.
- `n` — Byte count. DisVM bounds a nonnegative request to the array length and the native signed count range.

## Result and errors

Returns the confirmed byte count. EOF, cancellation, failure after a prefix or a whole-record boundary can end reading early. An I/O failure before progress returns `-1`. The call can wait for additional fragments. For a single read, use [Sys.read](Sys.read.md).

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

## Example

Add `include "sys.m";` and load `sys := load Sys Sys->PATH;` in `init()` before this code. Use a `notes.txt` containing four or more bytes. A regular file returns `4`.

```limbo
fd := sys->open("notes.txt", Sys->OREAD);
if(fd == nil) {
    sys->print("open: %r\n");
    return;
}
buffer := array[4] of byte;
n := sys->readn(fd, buffer, len buffer);
sys->print("readn %d bytes\n", n);
fd = nil;
```

[Sys.read](Sys.read.md) · [DisVM file contract](../../../../disVM/runtime/CHUNK-IO.md) · [Implementation](../../../../disVM/runtime/read_sys.c) · [Official reference](https://inferno-os.org/inferno/man/2/sys-read.html)
