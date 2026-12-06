# Sys.Dir

[English](../en/Sys.Dir.md)

Значение метаданных от [stat](Sys.stat.md), [fstat](Sys.fstat.md) и [dirread](Sys.dirread.md). Строковые и числовые поля сохраняются после закрытия дескриптора.

## Синтаксис

```limbo
Dir: adt;
```

## Результат и ошибки

`name` — имя без пути. `length` — размер в байтах типа `big`. `mode` содержит права и биты типа файла, включая `Sys->DMDIR`. `qid` описывает идентификатор провайдера. `atime` и `mtime` — знаковые секунды Unix в нативном порте DisVM. Интерфейс также включает `uid`, `gid`, `muid`, `dtype` и `dev`. Поля владельца и устройства зависят от провайдера.

## Доступность

Штатный интерфейс Inferno Limbo Sys. Указанные режимы и результаты относятся к DisVM в поставке DesktopIDE.

[Sys.stat](Sys.stat.md) · [Sys.fstat](Sys.fstat.md) · [Sys.dirread](Sys.dirread.md) · [Контракт DisVM](../../../../disVM/runtime/FILESYSTEM.md) · [Реализация](../../../../disVM/upstream/module/sys.m) · [Официальный справочник](https://inferno-os.org/inferno/man/2/sys-stat.html)
