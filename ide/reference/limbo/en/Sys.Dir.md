# Sys.Dir

[Русский](../ru/Sys.Dir.md)

Metadata value returned by [stat](Sys.stat.md), [fstat](Sys.fstat.md) and [dirread](Sys.dirread.md). Its text and scalar fields survive descriptor closure.

## Syntax

```limbo
Dir: adt;
```

## Result and errors

`name` is the basename. `length` is size in bytes as `big`. `mode` carries permission and file-kind bits such as `Sys->DMDIR`. `qid` expresses the identity supplied by the provider. `atime` and `mtime` are signed Unix seconds in the native DisVM port. The interface also carries `uid`, `gid`, `muid`, `dtype` and `dev`. Owner and device fields depend on the provider.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

[Sys.stat](Sys.stat.md) · [Sys.fstat](Sys.fstat.md) · [Sys.dirread](Sys.dirread.md) · [DisVM contract](../../../../disVM/runtime/FILESYSTEM.md) · [Implementation](../../../../disVM/upstream/module/sys.m) · [Official reference](https://inferno-os.org/inferno/man/2/sys-stat.html)
