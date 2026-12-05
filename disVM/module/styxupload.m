# Copyright (c) 2026 bhgv
# EN: Stream an image into a reserved DisVM upload slot on a mounted session.
# RU: Передать образ в зарезервированный слот DisVM на смонтированной сессии.
Styxupload: module
{
    PATH: con "styxupload.dis"; # Native runtime package library.

    # EN: Borrow an open source at its current position and send exactly size bytes.
    # RU: Заимствовать источник с текущей позиции и передать ровно size байт.
    put: fn(mount, name: string, source: ref Sys->FD, size: big): int;

    # EN: Open, stat and stream a local VFS file.
    # RU: Открыть локальный файл VFS, получить размер и передать содержимое.
    putfile: fn(mount, name, path: string): int;

    # EN: Submit the named program through the ordinary VFS launch route.
    # RU: Запустить именованную программу обычным маршрутом VFS.
    run: fn(mount, name: string): int;
};
