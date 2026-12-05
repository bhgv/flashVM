# Copyright (c) 2026 bhgv
# EN: Ask the delegated receiver to retain a parsed image without running init.
# RU: Попросить выданного получателя удержать разобранный образ без запуска init.
implement TransferStage;
include "sys.m";
include "vfsnative.m";

TransferStage: module { init: fn(); };

init()
{
    vfs := load Vfsnative Vfsnative->PATH;
    sys := load Sys Sys->PATH;
    path := "/peer/programs/source.dis";
    if (vfs == nil || sys->open(path, Sys->OREAD) == nil)
        raise "missing uploaded image";
    for (i := 0; i < 2; i++) {
        status := vfs->run(path);
        if (status != 1)
            raise sys->sprint("stage failed: %d", status);
    }
    sys->print("transfer receiver retained code\n");
}
