# Copyright (c) 2026 bhgv
# EN: A live local call with module data, scalar locals and an aliased managed graph.
# RU: Вложенный вызов с данными модуля, скалярами и общими ссылками на граф.
implement TransferContinuation;
include "sys.m";
include "launchcontext.m";

TransferContinuation: module { init: fn(); };

# EN/RU: Keep a cycle, an array and a Unicode string. / Держать цикл, массив и строку Unicode.
Payload: adt {
    value: int;
    label: string;
    numbers: array of byte;
    again: cyclic ref Payload;
};

offset: int;

# EN: Test the destination's return into the original caller, without a second init.
# RU: Проверить возврат получателя в исходный кадр без повторного init.
init()
{
    sys := load Sys Sys->PATH;
    offset = 913;
    numbers := array[9437184] of byte;
    numbers[3] = byte 19;
    numbers[len numbers - 1] = byte 209;
    state := ref Payload(7, "данные λ", numbers, nil);
    state.again = state;
    total := work(sys, state);
    if (state.again != state || state.value != 20 || state.numbers[3] != byte 19 ||
        len state.numbers != 9437184 || state.numbers[len state.numbers - 1] != byte 209)
        raise "restored alias or data mismatch";
    launch := load Launchcontext Launchcontext->PATH;
    image := sys->open("/" + launch->name(), Sys->OREAD);
    if (image == nil || len launch->arguments() != 0)
        raise "missing restored image in the destination VFS";
    result := sys->open("/provider-result.txt", Sys->OWRITE);
    if (result == nil || sys->fprint(result, "transfer resumed %s %d\n", state.label, total + offset) < 1)
        raise "cannot report continuation on provider";
    state.again = nil;
}

# EN: The receiver must finish this already active call and use its return destination.
# RU: Получатель должен завершить уже активный вызов и записать результат в прежнюю цель.
work(sys: Sys, state: ref Payload): int
{
    value := state.value;
    sys->print("transfer continuation ready\n");
    for (i := 0; i < 100000; i++)
        value += 3;
    state.again.value = value % 31;
    return value;
}
