# vfs.mkdir

[English](../en/vfs.mkdir.md)

Создать один каталог в подключённой VFS.

## Синтаксис

```actionscript
vfs.mkdir(path:String):Boolean
```

## Параметры

- `path` — Свободное обычное имя в существующем доступном для записи родительском каталоге. Относительные пути начинаются с [pwd](styxRpc.pwd.md).

## Результат и ошибки

Возвращает `true` после подтверждения создания. Занятое имя, защищённый путь, отсутствие прав или отказ провайдера приводят к ошибке. Вызов может ждать Styx I/O. Перед повтором неподтверждённого создания проверьте каталог.

## Доступность

Расширение FlashVM для AS1/AS2 с подключённой сессией Styx. Парная DesktopIDE использует для этой сессии DisVM.

## Пример

Используйте доступный для записи корень со свободным именем `reference-folder`. Пример выводит `true` и удаляет созданный пустой каталог.

```actionscript
var created = vfs.mkdir("/reference-folder");
trace(created);
vfs.rm("/reference-folder");
```

[vfs.rm](vfs.rm.md) · [vfs.opendir](vfs.opendir.md) · [Руководство по реализации](../../../flashVM/doc/STYX_VFS_MKDIR.ru.md) · [Реализация](../../../flashVM/src/styxrpc/session_paths.c)
