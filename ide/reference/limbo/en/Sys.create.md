# Sys.create

[Русский](../ru/Sys.create.md)

Create a file or directory and return its open descriptor.

## Syntax

```limbo
create: fn(s: string, mode, perm: int): ref FD;
```

## Parameters

- `s` — New path in a writable parent in the caller’s namespace.
- `mode` — For a file, use `Sys->OWRITE`, adding `Sys->OEXCL` to refuse an existing name. For a directory, use `Sys->OREAD`.
- `perm` — DisVM admits `8r666` for an ordinary file and `Sys->DMDIR | 8r777` for a directory. Actual permissions depend on the provider and host umask.

## Result and errors

Returns [FD](Sys.FD.md), or `nil` with a diagnostic on failure. Ordinary write creation can truncate an existing permitted file. For a fresh name, use the exclusive flag. Closing the last reference retires the FD. A directory can be created only where the provider allows it.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

## Example

Add `include "sys.m";` and load `sys := load Sys Sys->PATH;` in `init()` before this code. Run in a writable directory with the fresh name available.

```limbo
fd := sys->create("reference-new.txt", Sys->OWRITE | Sys->OEXCL, 8r666);
if(fd != nil) {
    fd = nil;
    sys->print("created\n");
    sys->remove("reference-new.txt");
} else {
    sys->print("create: %r\n");
}
```

[Sys.open](Sys.open.md) · [Sys.remove](Sys.remove.md) · [DisVM file contract](../../../../disVM/runtime/MKDIR.md) · [Implementation](../../../../disVM/runtime/host_runtime/system_entries.inc) · [Official reference](https://inferno-os.org/inferno/man/2/sys-open.html)
