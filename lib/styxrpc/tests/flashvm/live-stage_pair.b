# Copyright (c) 2026 bhgv
# EN: Check typed RPC and script visibility with a real native record in the mounted tree.
# RU: Проверить типизированный RPC и видимость для SWF при наличии нативной записи в дереве.
implement Client;
include "sys.m";
include "vfsexport.m";

Client: module { init: fn(); };
sys: Sys; # Local system I/O and rendezvous with the movie.
exports: Vfsexport; # Native capability constructors and mount operations.
Directory: con "/live/.var"; # Private publication for the file visibility check.

include "named_movie_upload.b";


# EN: Wait for a positive marker from the movie, with a bounded startup budget.
# RU: Дождаться положительной метки фильма с ограниченным сроком.
await(path: string)
{
    began := sys->millisec();
    while (sys->millisec() - began < 5000) {
        (ok, nil) := sys->stat(path);
        if (ok == 0) {
            return;
        }
        sys->sleep(5);
    }
    raise "missing live-stage marker " + path;
}


# EN: Mount a native record, run the SWF checks and verify that the cell stayed private.
# RU: Смонтировать нативную запись, выполнить проверки SWF и сверить исходное значение.
init()
{
    sys = load Sys Sys->PATH;
    exports = load Vfsexport Vfsexport->PATH;
    original := exports->intvar(-17);
    root := exports->record(("counter", original) :: nil);
    if (root == nil || exports->mount(root, Directory, Sys->MREPL, 0) != 0) {
        raise "cannot publish live record";
    }
    start("live-stage.swf");
    await("/live-stage-done");
    (ok, value) := exports->intget(original);
    if (!ok || value != -17) {
        raise "private variable was changed";
    }
    sys->print("PASS native live-stage RPC paired VMs\n");
}
