# Sys.seek

[Русский](../ru/Sys.seek.md)

Set the byte cursor of a seekable open file relative to an explicit origin.

## Syntax

```limbo
seek: fn(fd: ref FD, off: big, start: int): big;
```

## Parameters

- `fd` — A live [Sys.FD](Sys.FD.md) with the appropriate access mode. Keep a reference for the operation.
- `off` — Signed `big` offset in bytes. In DisVM it must fit the host’s native signed offset range.
- `start` — `Sys->SEEKSTART` (0) uses the start, `Sys->SEEKRELA` (1) uses the current cursor and `Sys->SEEKEND` (2) uses the end of the file.

## Result and errors

Returns the resulting byte position as `big`, or `big -1` on failure. A directory, ordinary stream without seeking or invalid resulting offset fails. An invalid nil reference raises an exception. Readers using the same open handle share its cursor.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

## Example

Add `include "sys.m";` and load `sys := load Sys Sys->PATH;` in `init()` before this code. On a regular `notes.txt`, the end position is its byte length.

```limbo
fd := sys->open("notes.txt", Sys->OREAD);
if(fd == nil) {
    sys->print("open: %r\n");
    return;
}
position := sys->seek(fd, big 0, Sys->SEEKEND);
sys->print("end %bd\n", position);
fd = nil;
```

[Sys.read](Sys.read.md) · [Sys.fstat](Sys.fstat.md) · [Implementation](../../../../disVM/runtime/seek_sys.c) · [Official reference](https://inferno-os.org/inferno/man/2/sys-seek.html)
