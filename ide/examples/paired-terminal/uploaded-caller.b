# Copyright (c) 2026 bhgv
# EN: Execute one uploaded terminal twice to exercise reuse of its selected FlashVM device.
# RU: Дважды запустить загруженный терминал для проверки повторного использования FlashVM.
implement UploadedCaller;
include "sys.m";
include "vfsnative.m";

UploadedCaller: module {
    init: fn(); # VFS launch caller in the uploader's DisVM.
};


# EN: Check refusal for an absent device, then wait for two successful remote jobs.
# RU: Проверить отказ при отсутствии устройства, затем дождаться двух успешных удалённых задач.
init()
{
    sys := load Sys Sys->PATH;
    vfs := load Vfsnative Vfsnative->PATH;
    if (vfs == nil) {
        raise "missing Vfsnative";
    }
    (available, screen) := sys->stat("/offered-screen");
    if (available == 0 && (screen.mode & Sys->DMDIR) != 0 &&
        sys->bind("/offered-screen", "/.vfs", Sys->MREPL) < 0) {
        raise sys->sprint("cannot grant the uploader's FlashVM device: %r");
    }
    if (vfs->run("/peer/programs/unavailable.dis") != -2) {
        raise "launch with a missing FlashVM device was not refused";
    }
    for (number := 1; number <= 2; number++) {
        result := vfs->run("/peer/programs/job.dis");
        if (result != 1) {
            raise sys->sprint("FlashVM job %d failed with status %d: %r", number, result);
        }
    }
    sys->print("PASS two RAM launches on the same FlashVM session\n");
}
