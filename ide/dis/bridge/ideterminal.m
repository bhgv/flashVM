# Copyright (c) 2026 bhgv
# EN: Start a shell terminal as an independent desktop pane owner.
# RU: Запуск терминала shell как отдельного владельца окна.
Ideterminal: module
{
    PATH: con "ideterminal.dis"; # Matched terminal controller.

    # EN: Start sh and its I/O residents. notices receives identity when new
    # output needs repainting. Return a pane endpoint or nil on setup failure.
    # RU: Запустить sh и потоки ввода-вывода. notices получает identity для
    # перерисовки по новому выводу. Вернуть endpoint либо nil при ошибке.
    start: fn(notices: chan of int, identity: int): chan of Idedeskpane->Request;

    # EN: Start a Dis image in its own console window. The image is borrowed
    # through launch. Return a pane endpoint or nil on setup failure.
    # RU: Запустить образ Dis в отдельном окне консоли. Образ заимствуется
    # до запуска. Вернуть endpoint либо nil при ошибке.
    startbuffer: fn(notices: chan of int, identity: int, title: string,
                    image: array of byte): chan of Idedeskpane->Request;

    # EN: Start a paused local run. Return the console, PID, scope and replacement channel.
    # RU: Запустить остановленную задачу. Вернуть окно, PID, ключ и канал замены.
    startdebug: fn(notices: chan of int, identity: int, title: string, image, symbols: array of byte):
                  (chan of Idedeskpane->Request, int, string, chan of Idedebug->LocalRequest);
};
