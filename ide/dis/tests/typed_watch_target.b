# Copyright (c) 2026 bhgv
# EN: Keep inline values, shared references and a pick variant alive at one stop.
# RU: Удерживать встроенные значения, общие ссылки и вариант pick на одной остановке.
implement Typed;
include "sys.m";
Typed: module {init: fn();};
Inner: adt { count: int; weight: real; };
Outer: adt { inner: Inner; pair: (byte, big); label: string; };
Packet: adt { code: int; pick { Payload or Data => amount: real; Error => note: string; } };


# EN: Mutate one nested field per iteration so Watch can compare consecutive stops.
# RU: Менять одно вложенное поле за итерацию для сравнения двух остановок в Watch.
init()
{
    sys := load Sys Sys->PATH;
    inner := Inner(42, -1.5);
    record := Outer(inner, (byte 3, big -42), "watch");
    shared := ref Outer(record);
    alias := shared;
    values := array[2] of Outer;
    values[0] = record;
    refs := array[2] of ref Outer;
    refs[0] = alias;
    selected: ref Packet = ref Packet.Data(7, -2.25);
    for (;;) {
        sys->sleep(20); # watch stop
        record.inner.count++;
        shared.inner.count = record.inner.count;
        if (selected.code == 0) {
            return;
        }
    }
}
