# Sys.open

[Русский](../ru/Sys.open.md)

Open an existing file or directory in the caller’s namespace.

## Syntax

```limbo
open: fn(s: string, mode: int): ref FD;
```

## Parameters

- `s` — Path of an existing entry. A relative path uses the caller’s working directory and namespace bindings.
- `mode` — Open mode. DisVM accepts `Sys->OREAD` (0), `Sys->OWRITE` (1) or `Sys->ORDWR` (2). The native read/write mode uses a shared position starting at zero. Use read mode for directory enumeration.

## Result and errors

Returns a live [FD](Sys.FD.md) or `nil` on an access, lookup or unsupported-mode error. Print `%r` immediately after failure to read the diagnostic. DisVM’s existing-file modes preserve the file contents on open. Create a file explicitly with [Sys.create](Sys.create.md). The last FD reference closes it.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

## Example

Add `include "sys.m";` and load `sys := load Sys Sys->PATH;` in `init()` before this code. Run in a directory with a readable `notes.txt`.

```limbo
fd := sys->open("notes.txt", Sys->OREAD);
if(fd == nil) {
    sys->print("open: %r\n");
    return;
}
sys->print("opened\n");
fd = nil;
```

[Sys.create](Sys.create.md) · [Sys.read](Sys.read.md) · [DisVM file contract](../../../../disVM/runtime/PROVIDER-EVENT-FILES.md) · [Implementation](../../../../disVM/runtime/host_runtime/system_entries.inc) · [Official reference](https://inferno-os.org/inferno/man/2/sys-open.html)
