# Copyright (c) 2026 bhgv
# EN: Read normalized native evdev records over a real DisVM mount.
# RU: Прочитать нормализованные записи evdev через настоящий маунт DisVM.
implement Mounted;
include "sys.m";

Mounted: module { init: fn(); };
sys: Sys; # Hosted Sys module.


# EN: Fail with phase and native error.
# RU: Ошибка с названием фазы и причиной.
check(ok: int, phase: string)
{
    if (!ok) {
        raise sys->sprint("%s: %r", phase);
    }
}


# EN: Decode the signed little-endian 32-bit field from an exact DVI1 record.
# RU: Декодировать знаковое 32-битное поле из точной записи DVI1.
word(b: array of byte, p: int): int
{
    # Sign-extend the wire byte for both 32- and 64-bit Limbo words.
    high := int b[p+3];
    if (high >= 128) {
        high -= 256;
    }
    return int b[p] | (int b[p+1] << 8) | (int b[p+2] << 16) | (high << 24);
}


# EN: Read every event in deliberately uneven pieces; refuse sync loss.
# RU: Читать каждое событие неровными кусками; проверить отказ при потере синхронизации.
init()
{
    sys = load Sys Sys->PATH;
    ctl := sys->open("/media/inputctl", Sys->OREAD);
    meta := array[128] of byte;
    check(ctl != nil && sys->read(ctl, meta, len meta) == 20 && string meta[0:20] == "enc dvi1\ncontacts 0\n", "metadata");
    input := sys->open("/media/input", Sys->OREAD);
    check(input != nil, "open");
    data := array[64] of byte;
    kinds := array[] of {1,1,1,1,1,2,2,2,2,2,2,2,3};
    phases := array[] of {1,1,1,0,0,1,2,1,3,2,3,3,0};
    codes := array[] of {16,65,65,65,16,1,1,1,1,2,2,3,0};
    for (event := 0; event < len kinds; event++) {
        pos := 0;
        while (pos < len data) {
            count := 9;
            if (count > len data-pos) {
                count = len data-pos;
            }
            got := sys->read(input, data[pos:], count);
            check(got > 0 && got <= count, "short read");
            pos += got;
        }
        check(string data[0:4] == "DVI1" && int data[4] == kinds[event] &&
            int data[5] == phases[event] && word(data, 8) == codes[event], "order");
        x := 60;
        y := 39;
        if (event < 5) {
            x = 50;
            y = 40;
        } else if (event < 7) {
            x = 57;
            y = 35;
        }
        check(word(data, 12) == x*256 && word(data, 16) == y*256, "coordinate");
        value := 0;
        if (event >= 1 && event <= 3) {
            value = 65;
        } else if (event == 12) {
            value = -512;
        }
        check(word(data, 20) == value, sys->sprint("value event %d got %d expected %d", event, word(data, 20), value));
    }
    check(sys->read(input, data, len data) < 0, "sync loss");
    input = nil;
    ctl = nil;
    sys->print("PASS mounted evdev DVI1\n");
}
