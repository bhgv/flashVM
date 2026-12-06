# Sys

[Русский](../ru/Sys.md)

The Limbo interface to file descriptors, namespaces, process control and other system services. Load the built-in module via its declared path.

## Syntax

```limbo
include "sys.m";
sys := load Sys Sys->PATH;
```

## Result and errors

Use [open](Sys.open.md) or [create](Sys.create.md) to obtain an [FD](Sys.FD.md), [stat](Sys.stat.md) for path metadata, and [dirread](Sys.dirread.md) for entries in an open directory.

## Availability

Standard Inferno Limbo Sys interface. The covered modes and results are those supported by the hosted DisVM supplied with DesktopIDE.

[Sys.read](Sys.read.md) · [Sys.write](Sys.write.md) · [Sys.seek](Sys.seek.md) · [Sys.remove](Sys.remove.md) · [Sys.wstat](Sys.wstat.md) · [DisVM file contract](../../../../disVM/runtime/FILESYSTEM.md) · [Implementation](../../../../disVM/upstream/module/sys.m)
