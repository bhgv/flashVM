# Sys.stat

[Русский](../ru/Sys.stat.md)

Read a path’s metadata in the calling namespace.

## Syntax

```limbo
stat: fn(s: string): (int, Dir);
```

## Parameters

- `s` — Path of the requested entry. Relative paths start at the current directory. Embedded NUL is invalid.

## Result and errors

Returns `(0, info)` on success, with [Sys.Dir](Sys.Dir.md) fields. On lookup or provider failure returns `(-1, emptyRecord)` and sets a diagnostic. Check the status before using the record. Use [fstat](Sys.fstat.md) when you need the exact identity already held by a descriptor.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

## Example

Add `include "sys.m";` and load `sys := load Sys Sys->PATH;` in `init()` before this code. Supply `notes.txt` to print its basename and 64-bit length.

```limbo
(status, info) := sys->stat("notes.txt");
if(status == 0) {
    sys->print("%s %bd bytes\n", info.name, info.length);
} else {
    sys->print("stat: %r\n");
}
```

[Sys.fstat](Sys.fstat.md) · [Sys.Dir](Sys.Dir.md) · [DisVM contract](../../../../disVM/runtime/FILESYSTEM.md) · [Implementation](../../../../disVM/runtime/filesystem_sys.c) · [Official reference](https://inferno-os.org/inferno/man/2/sys-stat.html)
