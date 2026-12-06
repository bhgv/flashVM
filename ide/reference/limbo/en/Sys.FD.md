# Sys.FD

[Русский](../ru/Sys.FD.md)

Reference-counted descriptor returned by [open](Sys.open.md), [create](Sys.create.md) and other Sys calls.

## Syntax

```limbo
FD: adt {
    fd: int;
};
```

## Result and errors

Pass a live `ref Sys->FD` to I/O. Assignment can give several variables the same handle. Setting one variable to `nil` releases its reference. The last reference closes the native resource. A duplicated file descriptor can share the underlying cursor.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

[Sys.open](Sys.open.md) · [Sys.fstat](Sys.fstat.md) · [DisVM file contract](../../../../disVM/runtime/FILESYSTEM.md) · [Implementation](../../../../disVM/upstream/module/sys.m)
