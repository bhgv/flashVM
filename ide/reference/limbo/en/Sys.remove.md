# Sys.remove

[Русский](../ru/Sys.remove.md)

Remove an ordinary file, native symbolic link or empty directory from the calling namespace.

## Syntax

```limbo
remove: fn(s: string): int;
```

## Parameters

- `s` — Path of an entry selected for removal. Use a valid nonempty path in a provider with removal support.

## Result and errors

Returns `0` on success or `-1` with a diagnostic on failure. Removal selects the parent and basename once, then applies the native operation to that selection. Nonempty directories and protected roots fail. A cancelled operation may have already applied its effect. Native Unix file descriptors can remain usable after unlink.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

## Example

Add `include "sys.m";` and load `sys := load Sys Sys->PATH;` in `init()` before this code. Use a writable directory with the fresh name free. The sample removes only its own created file and prints `remove 0`.

```limbo
fd := sys->create("reference-delete.txt", Sys->OWRITE | Sys->OEXCL, 8r666);
if(fd != nil) {
    fd = nil;
    result := sys->remove("reference-delete.txt");
    sys->print("remove %d\n", result);
}
```

[Sys.create](Sys.create.md) · [Sys.wstat](Sys.wstat.md) · [DisVM contract](../../../../disVM/runtime/NAMESPACE-REMOVE.md) · [Implementation](../../../../disVM/runtime/vfs/remove.c) · [Official reference](https://inferno-os.org/inferno/man/2/sys-remove.html)
