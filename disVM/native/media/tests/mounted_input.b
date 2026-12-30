# Copyright (c) 2026 bhgv
# EN: Read fragmented normalized events through real mounted DisVM Sys.
# RU: Прочитать раздробленные события через настоящий Sys DisVM.
implement Mounted;
include "sys.m";

Mounted: module { init: fn(); };
sys: Sys; # Hosted Sys module.


# EN: Abort with explanation on any unexpected event.
# RU: Завершить с пояснением при неожиданном событии.
check(ok: int, phase: string)
{
    if (!ok) {
        raise sys->sprint("%s: %r", phase);
    }
}


# EN: Read the admitted stream one ordinary read at a time, checking
# version bytes, exact event order and final held key without native driver.
# RU: Читать выданный поток обычными чтениями, проверяя сигнатуру,
# порядок и последнюю удерживаемую клавишу без нативного драйвера.
init()
{
    sys = load Sys Sys->PATH;
    ctl := sys->open("/media/inputctl", Sys->OREAD);
    meta := array[128] of byte;
    check(ctl != nil && sys->read(ctl, meta, len meta) == 20, "metadata");
    input := sys->open("/media/input", Sys->OREAD);
    check(input != nil, "open");
    data := array[64] of byte;
    for (event := 0; event < 141; event++) {
        pos := 0;
        while (pos < len data) {
            count := 11;
            if (count > len data-pos) {
                count = len data-pos;
            }
            got := sys->read(input, data[pos:], count);
            check(got > 0 && got <= count, "short read");
            pos += got;
        }
        check(data[0] == byte 'D' && data[1] == byte 'V' &&
            data[2] == byte 'I' && data[3] == byte '1', "version");
        kind := 2;
        if (event < 2 || event == 10 || event == 140) {
            kind = 1;
        } else if (event == 4) {
            kind = 3;
        } else if (event >= 6 && event <= 8) {
            kind = 6;
        } else if (event == 9) {
            kind = 4;
        } else if (event == 11) {
            kind = 5;
        }
        check(int data[4] == kind, "event order");
        if (event != 9 && event != 11) {
            coord := (int data[13]) + (int data[14])*256;
            check(coord == 100+event, "coordinate");
        }
    }
    check(data[8] == byte 66 && data[5] == byte 1, "final key");
    input = nil;
    ctl = nil;
    sys->print("PASS mounted DVI1 input\n");
}
