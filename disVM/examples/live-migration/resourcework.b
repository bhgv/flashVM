# Copyright (c) 2026 bhgv
# EN: Hold a cross-module stack and read from the original cursor after migration.
# RU: Удержать межмодульный стек и прочитать исходный курсор после переноса.
implement Resourcework;
include "sys.m";
include "resourcework.m";

saved: int;

# EN: Wait in Dis code, then read the next byte from the retained launch descriptor.
# RU: Дождаться в коде Dis и прочитать следующий байт исходного дескриптора.
start(sys: Sys, position: ref Sys->FD): int
{
    saved = 17;
    sys->print("mounted continuation ready\n");
    for (i := 0; i < 250000; i++)
        saved += 2;
    bytes := array[1] of byte;
    if (sys->read(position, bytes, 1) != 1)
        raise "missing original cursor";
    return int bytes[0];
}

# EN: Read the module data of this exact instance after its callee returned.
# RU: Прочитать данные этого экземпляра после возврата вложенного вызова.
value(): int
{
    return saved;
}
