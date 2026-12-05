# Copyright (c) 2026 bhgv
# EN: Keep a nested stateful Dis frame live while the native owner is paused.
# RU: Удерживать вложенный кадр Dis с состоянием во время остановки владельца.
implement TransferSource;
include "sys.m";

TransferSource: module { init: fn(); };

init()
{
    sys := load Sys Sys->PATH;
    spin(sys);
}

# EN: Announce the loaded image, then execute real arithmetic in a callee.
# RU: Сообщить о загрузке, затем выполнять арифметику во вложенном кадре.
spin(sys: Sys)
{
    sys->print("transfer-source ready\n");
    value := 17;
    for (;;) {
        value = (value * 3 + 1) & 1048575;
        if (value == 197668)
            value = 17;
    }
}
