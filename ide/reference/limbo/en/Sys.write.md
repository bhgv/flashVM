# Sys.write

[Русский](../ru/Sys.write.md)

Write bytes from a supplied array at the file or stream’s current position.

## Syntax

```limbo
write: fn(fd: ref FD, buf: array of byte, n: int): int;
```

## Parameters

- `fd` — A live [Sys.FD](Sys.FD.md) with the appropriate access mode. Keep a reference for the operation.
- `buf` — Byte array with the outgoing prefix in its first elements.
- `n` — Byte count. DisVM bounds a nonnegative request to the array length and the native signed count range.

## Result and errors

Returns the confirmed byte count, which can be shorter than requested. Check the count before sending the rest. A failure before progress returns `-1` with a diagnostic. A failure after a confirmed prefix can return that positive count. The call may block for native write admission or provider I/O.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

## Example

Add `include "sys.m";` and load `sys := load Sys Sys->PATH;` in `init()` before this code. Use a writable directory with this name free. A full write prints `wrote 3 bytes`.

```limbo
fd := sys->create("reference-out.txt", Sys->OWRITE | Sys->OEXCL, 8r666);
if(fd == nil) {
    sys->print("create: %r\n");
    return;
}
text := array of byte "42\n";
n := sys->write(fd, text, len text);
sys->print("wrote %d bytes\n", n);
fd = nil;
sys->remove("reference-out.txt");
```

[Sys.create](Sys.create.md) · [Sys.seek](Sys.seek.md) · [DisVM file contract](../../../../disVM/runtime/CHUNK-IO.md) · [Implementation](../../../../disVM/runtime/write_sys.c) · [Official reference](https://inferno-os.org/inferno/man/2/sys-read.html)
