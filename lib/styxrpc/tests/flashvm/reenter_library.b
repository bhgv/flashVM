# Copyright (c) 2026 bhgv
# EN: Call a FlashVM file from one export while another export stays callable.
# RU: Вызвать файл FlashVM из одного экспорта, сохранив доступность другого.
implement Reenter;
include "sys.m";

Reenter: module
{
    ask: fn(value: int): int; # Outer call waits for two exact callback bytes.
    bump: fn(value: int): int; # Separate scalar export on the same loaded instance.
    caption: fn(value: string): string; # Managed export invoked inside the callback.
};


# EN: Read the callback result and make one reverse write before replying to the caller.
# RU: Прочитать результат колбэка и сделать встречную запись перед ответом.
ask(value: int): int
{
    sys := load Sys Sys->PATH;
    file := sys->open("/peer/roundtrip/answer", Sys->OREAD);
    bytes := array[2] of byte;
    if (file == nil || sys->read(file, bytes, len bytes) != len bytes) {
        raise sys->sprint("cannot read paired callback: %r");
    }
    report := sys->open("/peer/roundtrip/report", Sys->OWRITE);
    output := array[] of {byte 33};
    if (report == nil || sys->write(report, output, len output) != len output) {
        raise sys->sprint("cannot write paired callback: %r");
    }
    return value + 100*int bytes[0] + int bytes[1];
}


# EN: Return one exact scalar while ask is waiting on the reverse mount.
# RU: Вернуть скаляр, пока ask ждёт чтения на встречном подключении.
bump(value: int): int
{
    return value+1;
}


# EN: Preserve the string value and add a deterministic prefix for the result check.
# RU: Сохранить строковое значение и добавить известный префикс для проверки.
caption(value: string): string
{
    if (value == "outer") {
        return "round:" + string ask(5);
    }
    return "inner:" + value;
}
