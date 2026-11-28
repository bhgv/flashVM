# Copyright (c) 2026 bhgv
# EN: Launch the compiled AS2 fixture and wait for its confirmed ADT checks.
# RU: Запустить собранный SWF AS2 и дождаться подтверждения проверок ADT.
implement Client;
include "sys.m";

Client: module { init: fn(); };
sys: Sys; # System I/O for the paired FlashVM session.

include "named_movie_upload.b";


# EN: Wait for AS to confirm named ref writes and alias identity within one call.
# RU: Дождаться подтверждения обратной записи ref и алиасов в одном вызове.
init()
{
    sys = load Sys Sys->PATH;
    start("named-adt.swf");
    began := sys->millisec();
    while (sys->millisec() - began < 5000) {
        (status, nil) := sys->stat("/named-adt-done");
        if (status == 0) {
            sys->print("PASS native named-adt RPC paired VMs\n");
            return;
        }
        sys->sleep(5);
    }
    raise "AS did not confirm the named ADT calls";
}
