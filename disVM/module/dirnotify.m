# Copyright (c) 2027 bhgv
# EN: Read event-driven invalidations for an authorized open directory.
# RU: Получать события изменения уже открытого с разрешением каталога.
Dirnotify: module
{
    PATH: con "$Dirnotify"; # Native adapter / Нативный адаптер.

    # EN: Open a cancellable notification stream for folder, or return nil
    # if its provider or OS cannot supply directory events. The returned FD
    # produces one byte per batch of changes to the directory or its entries.
    # RU: Открыть отменяемый поток событий folder либо вернуть nil, если
    # поставщик или ОС не поддерживает его. FD выдаёт байт на порцию изменений.
    watch: fn(folder: ref Sys->FD): ref Sys->FD;
};
