# Copyright (c) 2026 bhgv
# EN: Read focused SDL events from real DisVM, including signed coordinates/text.
# RU: Читать SDL-события через DisVM, включая знаковые координаты/текст.
implement Mounted;
include "sys.m";

Mounted: module { init: fn(); };
sys: Sys; # Hosted Sys module.


# EN: Stop on incorrect wire state; include phase and Sys error.
# RU: Завершить при ошибке потока с фазой и ошибкой Sys.
check(ok: int, phase: string)
{
    if (!ok) {
        raise sys->sprint("%s: %r", phase);
    }
}


# EN: Decode exact signed 32-bit little-endian across Dis word widths.
# RU: Декодировать знаковый 32-битный LE при любой ширине слова Dis.
word(b: array of byte, p: int): int
{
    high := int b[p+3];
    if (high >= 128) {
        high -= 256;
    }
    return int b[p] | (int b[p+1] << 8) | (int b[p+2] << 16) | (high << 24);
}


# EN: Probe mounted control and exact ordered events using 7-byte slices.
# RU: Проверить смонтированные ctl/события, используя порции по 7 байт.
init()
{
    sys = load Sys Sys->PATH;
    ctl := sys->open("/media/inputctl", Sys->OREAD);
    meta := array[128] of byte;
    check(ctl != nil && sys->read(ctl, meta, len meta) == 20 &&
        string meta[0:20] == "enc dvi1\ncontacts 2\n", "metadata");
    input := sys->open("/media/input", Sys->OREAD);
    check(input != nil, "open");
    data := array[64] of byte;
    kinds := array[] of {2,1,1,1,1,1,4,2,6,2,6,6,6,6,3,5,1};
    phases := array[] of {1,1,1,1,0,0,0,2,1,3,3,1,2,3,0,0,1};
    codes := array[] of {1,16,65,65,65,16,0,1,1,1,1,1,1,1,0,0,66};
    for (event := 0; event < len kinds; event++) {
        pos := 0;
        while (pos < len data) {
            count := 7;
            if (count > len data-pos) {
                count = len data-pos;
            }
            got := sys->read(input, data[pos:], count);
            check(got > 0 && got <= count, "short read");
            pos += got;
        }
        check(string data[0:4] == "DVI1" && int data[4] == kinds[event] &&
            int data[5] == phases[event] && word(data, 8) == codes[event], "order");
        x := 0;
        y := 0;
        value := 0;
        flags := 0;
        if (event < 6) {
            x = -20;
            y = -10;
            if (event >= 2 && event <= 4) {
                value = 65;
            }
        } else if (event > 6 && event < 15) {
            x = 160;
            y = 80;
            if (event == 12 || event == 13) {
                x = 260;
            }
            if (kinds[event] == 6) {
                value = 32768;
                if (event >= 11) {
                    flags = 1;
                }
            } else if (event == 14) {
                value = -384;
            }
        } else if (event == 16) {
            value = 98;
        }
        check(word(data, 12) == x*256 && word(data, 16) == y*256 &&
            word(data, 20) == value && int data[6] == flags, "payload");
        if (event == 6) {
            check(int data[7] == 6 && int data[32] == 208 && int data[33] == 150 &&
                int data[34] == 240 && int data[35] == 159 &&
                int data[36] == 153 && int data[37] == 130, "committed UTF8");
        }
    }
    input = nil;
    ctl = nil;
    sys->print("PASS mounted SDL DVI1\n");
}
