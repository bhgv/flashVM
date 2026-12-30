# Copyright (c) 2026 bhgv
# EN: Verify that authorization metadata does not imply a usable evdev device.
# RU: Проверить, что метаданные допуска не означают наличие evdev устройства.
implement Mounted;
include "sys.m";

Mounted: module { init: fn(); };
sys: Sys; # Hosted Sys module.


# EN: Admit metadata but refuse missing physical device.
# RU: Допустить метаданные, отказать отсутствующему устройству.
init()
{
    sys = load Sys Sys->PATH;
    ctl := sys->open("/media/inputctl", Sys->OREAD);
    meta := array[128] of byte;
    if (ctl == nil || sys->read(ctl, meta, len meta) != 20 ||
        string meta[0:20] != "enc dvi1\ncontacts 0\n") {
        raise sys->sprint("metadata: %r");
    }
    input := sys->open("/media/input", Sys->OREAD);
    if (input != nil) {
        raise "unexpected evdev source";
    }
    sys->print("PASS absent native evdev refusal\n");
}
