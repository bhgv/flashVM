# vfs.opendir

[English](../en/vfs.opendir.md)

Открыть fid каталога и перечислять записи в порядке провайдера.

## Синтаксис

```actionscript
vfs.opendir(path:String):Object
```

## Параметры

- `path` — Путь каталога от корня подключения или от текущего рабочего каталога. Нужны права на чтение.

## Результат и ошибки

Возвращает объект каталога. `next_file()` выдаёт один объект метаданных или `undefined` при EOF. `rewind()` начинает чтение заново для того же объекта каталога. `close()` освобождает fid. Записи могут измениться при перечислении. Ошибка возникает при отказе провайдера, неверном ответе или закрытом fid.

## Доступность

Расширение FlashVM для AS1/AS2 с подключённой сессией Styx. Парная DesktopIDE использует для этой сессии DisVM.

## Пример

Выведет имя первой записи, если смонтированный корень непуст.

```actionscript
var directory = vfs.opendir("/");
var entry = directory.next_file();
if (entry) {
    trace(entry.name);
}
directory.close();
```

[vfs.attr](vfs.attr.md) · [fs.list](fs.list.md) · [Руководство по реализации](../../../flashVM/doc/STYX_VFS_DIR_REWIND.ru.md) · [Реализация](../../../flashVM/src/styxrpc/os_open.c)
