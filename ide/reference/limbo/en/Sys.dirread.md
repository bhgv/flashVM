# Sys.dirread

[Русский](../ru/Sys.dirread.md)

Read the next batch from a directory descriptor’s forward cursor.

## Syntax

```limbo
dirread: fn(fd: ref FD): (int, array of Dir);
```

## Parameters

- `fd` — Directory [FD](Sys.FD.md) opened with `Sys->OREAD`. Use the same handle for subsequent batches.

## Result and errors

Returns `(count, entries)` with at most 32 [Dir](Sys.Dir.md) values per DisVM call. `(0, nil)` is EOF. `(-1, nil)` reports failure. The enumeration excludes dot entries and can see changes made concurrently. Reopen after a failed cursor if you need to restart.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

## Example

Add `include "sys.m";` and load `sys := load Sys Sys->PATH;` in `init()` before this code. The example lists the first batch from the current directory.

```limbo
fd := sys->open(".", Sys->OREAD);
if(fd != nil) {
    (count, entries) := sys->dirread(fd);
    for(i := 0; i < count; i++) {
        sys->print("%s\n", entries[i].name);
    }
    fd = nil;
}
```

[Sys.open](Sys.open.md) · [Sys.Dir](Sys.Dir.md) · [DisVM contract](../../../../disVM/runtime/FILESYSTEM.md) · [Implementation](../../../../disVM/runtime/filesystem_sys.c) · [Official reference](https://inferno-os.org/inferno/man/2/sys-stat.html)
