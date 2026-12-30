# Copyright (c) 2026 bhgv
# EN: Read/write PCM over the actual DisVM Sys namespace.
# RU: Чтение и запись PCM через настоящий namespace DisVM Sys.
implement Mounted;
include "sys.m";

Mounted: module { init: fn(); };
sys: Sys; # The actual hosted Sys module.


# EN: Report exact error/phase and stop the mounted test.
# RU: Сообщить об ошибке и этапе; остановить тест маунта.
check(ok: int, phase: string)
{
    if (!ok) {
        raise sys->sprint("%s: %r", phase);
    }
}


# EN: Open independent input/output fids and verify uneven byte chunks.
# RU: Открыть независимые fid ввода/вывода и проверить неравные блоки.
init()
{
    sys = load Sys Sys->PATH;
    ctl := sys->open("/media/audioctl", Sys->OREAD);
    meta := array[128] of byte;
    check(ctl != nil && sys->read(ctl, meta, len meta) > 0, "metadata");
    status := array[1] of byte;
    check(sys->seek(ctl, big 128, Sys->SEEKSTART) == big 128 &&
        sys->read(ctl, status, 1) == 1 && status[0] == byte 1, "retirement observation");
    check(sys->read(ctl, status, 1) == 0, "ordinary EOF after status");
    input := sys->open("/media/audio", Sys->OREAD);
    output := sys->open("/media/audio", Sys->OWRITE);
    check(input != nil && output != nil, "open");
    # Open fids are not retiring fids; keep both active while observing.
    check(sys->seek(ctl, big 128, Sys->SEEKSTART) == big 128 &&
        sys->read(ctl, status, 1) == 1 && status[0] == byte 1, "independent active fids");
    ctl = nil;
    data := array[10000] of byte;
    pos := 0;
    while (pos < len data) {
        count := 257;
        if (count > len data - pos) {
            count = len data - pos;
        }
        got := sys->read(input, data[pos:], count);
        check(got > 0 && got <= count, "read");
        for (i := 0; i < got; i++) {
            check(int data[pos+i] == (pos+i)%256, "PCM continuity");
        }
        sent := 0;
        while (sent < got) {
            n := sys->write(output, data[pos+sent:], got-sent);
            check(n > 0 && n <= got-sent, "write");
            sent += n;
        }
        pos += got;
    }
    input = nil;
    output = nil;
    sys->print("PASS mounted PCM capture and playback\n");
}
