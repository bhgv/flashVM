# Copyright (c) 2027 bhgv
# EN: Read and order a single open VFS directory using request-local pattern code.
# RU: Упорядочить записи открытого каталога VFS с кодом маски текущего запроса.
Dirrank: module
{
    PATH: con "$Dirrank"; # Native adapter / Нативный адаптер.

    # EN: Read the current cursor to EOF and return count plus the requested rows.
    # limit zero selects all rows. At the root, suppress IDE service endpoints.
    # prefix is the length of the directory path plus its joining slash, in scalars.
    # On a rejected mask, read failure or bound violation return "!".
    # RU: Прочитать текущий курсор до конца. Вернуть число и запрошенные строки.
    # Нулевой limit означает весь снимок. В корне скрыть служебные узлы IDE.
    # prefix — длина каталога с разделителем в символах. При ошибке вернуть "!".
    read: fn(fd: ref Sys->FD, mask: array of byte, order, offset, limit, root, prefix: int): string;
};
