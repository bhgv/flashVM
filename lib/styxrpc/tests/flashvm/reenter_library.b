# Copyright (c) 2026 bhgv
# EN: Call a FlashVM file from one export while the same export stays callable.
# RU: Вызвать файл FlashVM из одного экспорта, сохранив доступность того же экспорта.
implement Reenter;
include "sys.m";

Reenter: module
{
    ask: fn(value: int): int; # Outer call waits for two exact callback bytes.
    magnitude: fn(value: big): big; # Wide variant using the same reverse read.
    caption: fn(value: string): string; # Managed export invoked inside the callback.
};


# EN: Read the callback result and make one reverse write before replying to the caller.
# RU: Прочитать результат колбэка и сделать встречную запись перед ответом.
ask(value: int): int
{
    if (value == -1) {
        raise "reenter test error";
    }
    if (value == -2) {
        sys := load Sys Sys->PATH;
        pending := sys->open("/peer/roundtrip/paused", Sys->OREAD);
        bytes := array[1] of byte;
        if (pending == nil || sys->read(pending, bytes, 1) != 1) {
            raise "paused callback interrupted";
        }
        return int bytes[0];
    }
    if (value != 5) {
        return value+1;
    }
    sys := load Sys Sys->PATH;
    delta := read_answer(sys);
    report := sys->open("/peer/roundtrip/report", Sys->OWRITE);
    output := array[] of {byte 33};
    if (report == nil || sys->write(report, output, len output) != len output) {
        raise sys->sprint("cannot write paired callback: %r");
    }
    return value+delta;
}


# EN: Read and combine two callback bytes through the borrowed Sys module.
# RU: Прочитать и объединить два байта колбэка через заимствованный Sys.
read_answer(sys: Sys): int
{
    file := sys->open("/peer/roundtrip/answer", Sys->OREAD);
    bytes := array[2] of byte;
    if (file == nil || sys->read(file, bytes, len bytes) != len bytes) {
        raise sys->sprint("cannot read paired callback: %r");
    }
    return 100*int bytes[0] + int bytes[1];
}


# EN: The minimum big reads the callback. Other values return the next big.
# RU: Минимальный big читает колбэк. Для остальных значений вернуть следующий big.
magnitude(value: big): big
{
    if (value == big "-9223372036854775808") {
        return value+big read_answer(load Sys Sys->PATH);
    }
    return value+big 1;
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
