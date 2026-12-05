# Copyright (c) 2026 bhgv
# EN: Keep an exact FlashVM VFS grant while DisVM moves over a second Styx mount.
# RU: Удержать точную выдачу VFS FlashVM при переносе DisVM через второй маунт Styx.
implement PlayerLink;
include "sys.m";
include "vfsexport.m";

PlayerLink: module { init: fn(); };


# EN: Read the original player's state through the given capability. The test starts an idle player.
# RU: Прочитать состояние исходного плеера по заданной выдаче. Тест запускает плеер без фильма.
checkplayer(sys: Sys, api: Vfsexport, player: ref Vfsexport->Root)
{
    state := api->open(player, ".", Sys->OREAD);
    bytes := array[12] of byte;
    if (state == nil || sys->read(state, bytes, len bytes) != len bytes || string bytes != "state=empty\n") {
        raise sys->sprint("original player state is unavailable: %r");
    }
}


# EN: Hold the source grant across the cut and reopen the same node on the receiver.
# RU: Удержать выдачу источника при переносе и открыть тот же узел на получателе.
init()
{
    sys := load Sys Sys->PATH;
    api := load Vfsexport Vfsexport->PATH;
    player := api->capture("/rpc/.state", 0, Vfsexport->Read);
    checkplayer(sys, api, player);
    sys->print("mounted primary player ready\n");
    while (sys->open("/proceed", Sys->OREAD) == nil) {
        for (i := 0; i < 2000; i++) {
        }
    }
    checkplayer(sys, api, player);
    result := sys->open("/provider-result.txt", Sys->OWRITE);
    line := "same player after transfer\n";
    if (result == nil || sys->fprint(result, "%s", line) != len line) {
        raise "cannot report retained primary session";
    }
}
