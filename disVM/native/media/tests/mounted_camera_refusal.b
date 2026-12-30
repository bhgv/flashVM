# Copyright (c) 2026 bhgv
# EN: A published V4L2 grant does not imply actual hardware; refuse absent device.
# RU: Публикация V4L2 не означает наличие оборудования; отказ отсутствующего устройства.
implement Mounted;
include "sys.m";

Mounted: module { init: fn(); };
sys: Sys; # The actual hosted Sys module.


# EN: The real provider admits ctl but not a missing V4L2 data source.
# RU: Настоящий провайдер допускает ctl, но не отсутствующее устройство V4L2.
init()
{
    sys = load Sys Sys->PATH;
    ctl := sys->open("/media/cameractl", Sys->OREAD);
    meta := array[128] of byte;
    if (ctl == nil || sys->read(ctl, meta, len meta) <= 0) {
        raise sys->sprint("metadata: %r");
    }
    input := sys->open("/media/camera", Sys->OREAD);
    if (input != nil) {
        raise "unexpected camera source";
    }
    sys->print("PASS absent native camera refusal\n");
}
