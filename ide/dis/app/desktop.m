# Copyright (c) 2026 bhgv
# EN: Entry points for the native and paired MovieClip desktop hosts.
# RU: Точки входа в рабочий стол MovieClip для локального и парного хоста.


# EN: Both entry points own the desktop event loop until shutdown.
# RU: Обе точки входа владеют циклом событий рабочего стола до завершения.
DesktopIDE: module
{
    PATH: con "desktop-ide.dis";  # Entry module resource / Путь к модулю рабочего стола.


    # EN: Run with native geometry. Returns after owner shutdown. Startup and I/O may fail.
    # RU: Запустить с локальной геометрией. Возврат после остановки владельцев. Возможны ошибки запуска и ввода-вывода.
    init: fn();


    # EN: Run with paired UniBus presentation. Returns after owner shutdown. Startup and I/O may fail.
    # RU: Запустить с парным представлением UniBus. Возврат после остановки владельцев. Возможны ошибки запуска и ввода-вывода.
    initpaired: fn();
};
