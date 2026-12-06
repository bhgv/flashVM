# Sys.wstat

[Русский](../ru/Sys.wstat.md)

Apply a metadata update to a path. Hosted DisVM supports the ordinary same-directory rename form.

## Syntax

```limbo
wstat: fn(s: string, d: Dir): int;
```

## Parameters

- `s` — Source path resolved in the calling namespace.
- `d` — Copy `Sys->nulldir` and set `name` to the new basename. Use a single name within the source directory.

## Result and errors

Returns `0` after a successful same-directory rename and `-1` with the cause on refusal. An existing destination is preserved. The hosted adapter requires a native provider supporting this rename. Other metadata changes are part of the wider Inferno interface and are unavailable through the hosted adapter.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

## Example

Add `include "sys.m";` and load `sys := load Sys Sys->PATH;` in `init()` before this code. Use a writable native directory with both names free. A successful rename prints `rename 0`.

```limbo
fd := sys->create("reference-before.txt", Sys->OWRITE | Sys->OEXCL, 8r666);
if(fd == nil) {
    sys->print("create: %r\n");
    return;
}
fd = nil;
update := Sys->nulldir;
update.name = "reference-after.txt";
result := sys->wstat("reference-before.txt", update);
if(result == 0) {
    sys->remove(update.name);
} else {
    sys->print("rename: %r\n");
    sys->remove("reference-before.txt");
}
sys->print("rename %d\n", result);
```

[Sys.Dir](Sys.Dir.md) · [Sys.stat](Sys.stat.md) · [DisVM contract](../../../../disVM/runtime/NAMESPACE-REMOVE.md) · [Implementation](../../../../disVM/runtime/vfs/wstat.c) · [Official reference](https://inferno-os.org/inferno/man/2/sys-stat.html)
