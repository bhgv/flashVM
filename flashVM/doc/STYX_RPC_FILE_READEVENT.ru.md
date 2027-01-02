# AS2 file.readEvent()

[English](STYX_RPC_FILE_READEVENT.md) · [Методы файлов](STYX_RPC_OS.ru.md) ·
[VFS задач](ASINC_VFS.ru.md) · [Нативный адаптер](../src/styxrpc/os_file_data.c)

Вызывать без аргументов у открытого файла с поддержкой watch в задаче
AS2 asinc или Async.run. Ждёт один байт без обычного срока передачи.
При получении байта возвращает Number от 0 до 255 и увеличивает смещение
на один; при EOF возвращает undefined. Ошибка передачи обрабатывается
по контракту файловой ошибки. Вызов у владельца фильма, на закрытом файле
или с аргументами недопустим; действует обычный предел смещения.
Отмена сбрасывает ожидающее чтение, закрывает точный fid и завершает задачу
с ошибкой. Не повторяйте чтение обычного файла или отменённого fid.

```actionscript
asinc function listen(path) {
    var events = vfs.open(path);
    while (events.readEvent() == 1) {
        trace("scene changed");
    }
    events.close();
}
```

В потоках событий отладчика байт 1 — уведомление, а не данные снимка.
Текущий снимок читается через другой fid.
[SDK](../../lib/styxrpc/reference/vfs_file_watch_byte.ru.md).
