# Copyright (c) 2026 bhgv
# EN: Start the paired SWF and check one nested exchange on its live module.
# RU: Запустить парный SWF и проверить вложенный обмен через живой модуль.
implement Client;
include "sys.m";

Client: module { init: fn(); };
sys: Sys; # Runtime files and monotonic elapsed time.

include "named_movie_upload.b";


# EN: Wait for a verified completion marker after the outer call returns.
# RU: Дождаться метки проверки после завершения внешнего вызова.
init()
{
    sys = load Sys Sys->PATH;
    start("reenter.swf");
    started := sys->millisec();
    while (sys->millisec() - started < 7000) {
        (ok, nil) := sys->stat("/reenter-done");
        if (ok == 0) {
            sys->print("PASS native reenter RPC paired VMs\n");
            return;
        }
        sys->sleep(5);
    }
    raise "missing confirmation of the nested scalar and managed calls";
}
