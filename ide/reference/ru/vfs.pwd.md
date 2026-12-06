# vfs.pwd

[English](../en/vfs.pwd.md)

Прочитать текущий каталог подключённой сессии в канонической форме.

## Синтаксис

```actionscript
vfs.pwd():String
```

## Результат и ошибки

Возвращает строку с начальной косой чертой. Начальное значение — `/`. Вызов читает локальное состояние без запроса к другой стороне. Для изменения используйте [cd](vfs.cd.md).

## Доступность

Расширение FlashVM для AS1/AS2 с подключённой сессией Styx. Парная DesktopIDE использует для этой сессии DisVM.

## Пример

Новая сессия выводит `/`.

```actionscript
trace(vfs.pwd());
```

[styxRpc.pwd](styxRpc.pwd.md) · [vfs.open](vfs.open.md) · [Руководство по реализации](../../../flashVM/doc/STYX_VFS_PWD.ru.md) · [Реализация](../../../flashVM/src/styxrpc/session_paths.c)
