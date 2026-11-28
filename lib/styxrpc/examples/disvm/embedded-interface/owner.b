# Copyright (c) 2026 bhgv
# EN: Hold the process that serves live load requests while the caller runs.
# RU: Удерживать процесс живой загрузки на время работы клиента.
implement Owner; # Give the hosted process its public entry point.
include "sys.m"; # Read the local completion file supplied by the launcher.
Owner: module { init: fn(); }; # Export the host entry point.


# EN: Keep the provider ready for a bounded interval or until completion.
# RU: Удерживать провайдер до подтверждения с ограниченным ожиданием.
init()
{
    sys := load Sys Sys->PATH; # Get clock and filesystem operations.
    began := sys->millisec(); # Bound a failed example from the same clock.
    signal := array[1] of byte; # Read a single completion marker.
    while (sys->millisec()-began < 10000) {
        fd := sys->open("done", Sys->OREAD); # Open again to observe a later write.
        if (fd != nil && sys->read(fd, signal, 1) == 1 && signal[0] == byte '1') {
            return; # Let the runtime retire the reverse service normally.
        }
        sys->sleep(10); # Yield between checks while mounted clients can run.
    }
    raise "client did not finish"; # Keep a timed-out service visibly unsuccessful.
}
