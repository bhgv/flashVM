# Copyright (c) 2026 bhgv
# EN: Keep an open FlashVM terminal through a DisVM move, including a reply in flight.
# RU: Сохранить открытый терминал FlashVM при переносе DisVM вместе с ответом в пути.
implement PairedMove;
include "sys.m";
include "unibus.m";

PairedMove: module { init: fn(); };


# EN: Upload and commit the sample SWF through the paired mount before opening its terminal.
# RU: Загрузить и подтвердить пример SWF через парный маунт перед открытием терминала.
upload(sys: Sys)
{
    movie := sys->open("terminal.swf", Sys->OREAD);
    if (movie == nil) {
        raise sys->sprint("open terminal.swf: %r");
    }
    (status, entry) := sys->fstat(movie);
    if (status < 0 || entry.length <= big 0 || entry.length > big 1048576) {
        raise "invalid terminal.swf size";
    }
    size := int entry.length;
    target := sys->open("/rpc/.upload", Sys->OWRITE);
    header := array[] of {byte (size >> 24), byte (size >> 16), byte (size >> 8), byte size};
    if (target == nil || sys->write(target, header, len header) != len header) {
        raise sys->sprint("upload SWF header: %r");
    }
    buffer := array[4096] of byte;
    while (size > 0) {
        count := size;
        if (count > len buffer) {
            count = len buffer;
        }
        if (sys->readn(movie, buffer, count) != count || sys->write(target, buffer, count) != count) {
            raise sys->sprint("upload SWF data: %r");
        }
        size -= count;
    }
}


# EN: Start the committed movie. Keep the control fid private to this call.
# RU: Запустить подтверждённый фильм. Оставить управляющий fid внутри вызова.
start(sys: Sys)
{
    state := sys->open("/rpc/.state", Sys->OWRITE);
    if (state == nil || sys->write(state, array of byte "start", 5) != 5) {
        raise sys->sprint("start terminal.swf: %r");
    }
}


# EN: Check one reply before the cut and two after it without opening a fresh terminal.
# RU: Проверить один ответ до переноса и два после, сохраняя исходный терминал.
init()
{
    sys := load Sys Sys->PATH;
    bus := load Unibus Unibus->PATH;
    input := chan of array of byte;
    output := chan of array of byte;
    upload(sys);
    if (bus == nil || bus->attach(input, output) != 0) {
        raise "attach paired Unibus";
    }
    start(sys);
    first := "fvd1:000000020000002a00000000000000000000004100000000Я48";
    pending := "fvd1:000000020000002a00000000000000000000004200000000Я64";
    last := "fvd1:000000020000002a00000000000000000000004300000000界96";
    output <-= array of byte first;
    if (string <-input != first + " AS2") {
        raise "initial FlashVM reply differs";
    }
    output <-= array of byte pending;
    sys->print("mounted paired player ready\n");
    while (sys->open("/proceed", Sys->OREAD) == nil) {
        sys->sleep(20);
    }
    if (string <-input != pending + " AS2") {
        raise "pending FlashVM reply differs after restore";
    }
    output <-= array of byte last;
    if (string <-input != last + " AS2") {
        raise "new FlashVM reply differs after restore";
    }
    bus->detach();
    result := sys->open("/provider-result.txt", Sys->OWRITE);
    line := "same terminal after transfer\n";
    if (result == nil || sys->fprint(result, "%s", line) != len line) {
        raise "cannot report continuing FlashVM terminal";
    }
}
