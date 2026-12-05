# Copyright (c) 2026 bhgv
# EN: Upload a runnable image or an ordinary RAM file on a mounted session.
# RU: Загрузить запускаемый образ или обычный файл в память в смонтированной сессии.
Styxupload: module
{
    PATH: con "styxupload.dis"; # Native runtime package library.

    # EN: Borrow an open source at its current position and send exactly size bytes.
    # RU: Заимствовать источник с текущей позиции и передать ровно size байт.
    put: fn(mount, name: string, source: ref Sys->FD, size: big): int;

    # EN: Open, stat and stream a local VFS file.
    # RU: Открыть локальный файл VFS, получить размер и передать содержимое.
    putfile: fn(mount, name, path: string): int;

    # EN: Send size bytes from the current source position as a new ordinary RAM file.
    # RU: Передать size байт с текущей позиции источника как новый обычный файл в памяти.
    putram: fn(mount, name: string, source: ref Sys->FD, size: big): int;

    # EN: Stat and upload a local VFS file to the peer's RAM directory.
    # RU: Получить размер локального файла VFS и загрузить его в каталог RAM получателя.
    putramfile: fn(mount, name, path: string): int;

    # EN: Submit the named program through the ordinary VFS launch route.
    # RU: Запустить именованную программу обычным маршрутом VFS.
    run: fn(mount, name: string): int;
};
