# Sys.fstat

[Русский](../ru/Sys.fstat.md)

Read metadata for the exact object held by an open file or directory descriptor.

## Syntax

```limbo
fstat: fn(fd: ref FD): (int, Dir);
```

## Parameters

- `fd` — Live [FD](Sys.FD.md) returned by ordinary file or directory open. The hosted metadata adapter expects a native file or directory handle.

## Result and errors

Returns `(0, info)` on success and `(-1, emptyRecord)` on an I/O failure, with the reason in `%r`. The query preserves logical cursors. The displayed basename may be the name recorded at open. The query follows the held identity if the pathname subsequently resolves elsewhere.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

## Example

Add `include "sys.m";` and load `sys := load Sys Sys->PATH;` in `init()` before this code. Use an existing `notes.txt`.

```limbo
fd := sys->open("notes.txt", Sys->OREAD);
if(fd != nil) {
    (status, info) := sys->fstat(fd);
    if(status == 0) {
        sys->print("open file: %bd bytes\n", info.length);
    }
    fd = nil;
}
```

[Sys.stat](Sys.stat.md) · [Sys.Dir](Sys.Dir.md) · [DisVM contract](../../../../disVM/runtime/FILESYSTEM.md) · [Implementation](../../../../disVM/runtime/filesystem_sys.c) · [Official reference](https://inferno-os.org/inferno/man/2/sys-stat.html)
