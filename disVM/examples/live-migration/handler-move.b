# Copyright (c) 2026 bhgv
# EN: Move a job while a caught exception handler owns its original diagnostic.
# RU: Перенести задачу из обработчика, сохранившего исходное исключение.
implement HandlerMove;
include "sys.m";

HandlerMove: module { init: fn(); };


# EN: Raise from a nested Dis frame so the handler's unwound stack differs from the original.
# RU: Возбудить исключение из вложенного кадра, чтобы обработчик выполнялся с уменьшенным стеком.
thrower(sys: Sys, count: int)
{
    raise sys->sprint("local exception %d", count);
}


# EN: Keep the caught value live until the resumed handler can write in the destination.
# RU: Удержать пойманное значение до записи результата возобновлённым обработчиком.
init()
{
    sys := load Sys Sys->PATH;
    count := 42;
    {
        thrower(sys, count);
    } exception message {
        "local exception*" =>
            sys->print("exception handler ready\n");
            while (sys->open("/proceed", Sys->OREAD) == nil) {
                sys->sleep(20);
            }
            output := sys->open("/provider-result.txt", Sys->OWRITE);
            if (message != "local exception 42" || count != 42 ||
                output == nil || sys->fprint(output, "%s\n", message) != 19) {
                raise "cannot resume exact exception handler";
            }
        * =>
            raise message;
    }
}
