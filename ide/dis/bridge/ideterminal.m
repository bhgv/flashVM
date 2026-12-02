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
};
