# Copyright (c) 2026 bhgv
# EN: Read both patterned pictures through actual mounted DisVM Sys.
# RU: Прочитать оба кадра через настоящий монтированный Sys DisVM.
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


# EN: Read immutable geometry and two sequential pictures with split pixels.
# RU: Прочитать геометрию и два последовательных кадра с делением пикселей.
init()
{
    sys = load Sys Sys->PATH;
    ctl := sys->open("/media/cameractl", Sys->OREAD);
    meta := array[128] of byte;
    check(ctl != nil && sys->read(ctl, meta, len meta) > 0, "metadata");
    input := sys->open("/media/camera", Sys->OREAD);
    check(input != nil, "open");
    status := array[1] of byte;
    check(sys->seek(ctl, big 128, Sys->SEEKSTART) == big 128 &&
        sys->read(ctl, status, 1) == 1 && status[0] == byte 1, "active is not retiring");
    size := 17 * 19 * 4;
    data := array[2*size] of byte;
    pos := 0;
    while (pos < len data) {
        count := 257;
        if (count > len data - pos) {
            count = len data - pos;
        }
        got := sys->read(input, data[pos:], count);
        check(got > 0 && got <= count, "read");
        for (i := 0; i < got; i++) {
            at := (pos+i)%size;
            expected := (at+31+13*((pos+i)/size))%256;
            if (at%4 == 3) {
                expected = 255;
            }
            check(int data[pos+i] == expected, "RGBA continuity");
        }
        pos += got;
    }
    input = nil;
    ctl = nil;
    sys->print("PASS mounted camera RGBA\n");
}
