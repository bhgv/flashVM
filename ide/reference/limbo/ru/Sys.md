# Sys

[English](../en/Sys.md)

Интерфейс Limbo к файловым дескрипторам, пространствам имён, управлению процессами и другим системным службам. Встроенный модуль загружается по объявленному пути.

## Синтаксис

```limbo
include "sys.m";
sys := load Sys Sys->PATH;
```

## Результат и ошибки

Используйте [open](Sys.open.md) или [create](Sys.create.md) для получения [FD](Sys.FD.md), [stat](Sys.stat.md) для метаданных пути и [dirread](Sys.dirread.md) для записей открытого каталога.

## Доступность

Штатный интерфейс Inferno Limbo Sys. Указанные режимы и результаты относятся к DisVM в поставке DesktopIDE.

[Sys.read](Sys.read.md) · [Sys.write](Sys.write.md) · [Sys.seek](Sys.seek.md) · [Sys.remove](Sys.remove.md) · [Sys.wstat](Sys.wstat.md) · [Контракт файлов DisVM](../../../../disVM/runtime/FILESYSTEM.md) · [Реализация](../../../../disVM/upstream/module/sys.m)
