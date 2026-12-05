# Copyright (c) 2026 bhgv
# EN: Prepare and activate through the owner-provided DisVM VFS using a host gate.
# RU: Подготовить и запустить через выданную VFS DisVM под управлением хоста.
implement TransferActivate;
include "sys.m";
include "vfsnative.m";

TransferActivate: module { init: fn(); };

# EN: Read authorization to commit only after the driver fences the old owner.
# RU: Читать разрешение на commit после завершения исходного владельца.
init()
{
    sys := load Sys Sys->PATH;
    vfs := load Vfsnative Vfsnative->PATH;
    path := "/peer/programs/continuation.dis";
    if (vfs == nil || vfs->runargs(path, array of byte "disvm-transfer-prepare") != 1)
        raise "receiver refused continuation preparation";
    sys->print("transfer receiver prepared\n");
    gate := array[1] of byte;
    if (sys->read(sys->fildes(0), gate, 1) != 1 || gate[0] != byte 'c')
        return;
    if (vfs->runargs(path, array of byte "disvm-transfer-commit") != 1)
        raise "receiver refused continuation commit";
    if (vfs->runargs(path, array of byte "disvm-transfer-commit") == 1)
        raise "receiver accepted a repeated commit";
    sys->print("transfer receiver committed once\n");
}
