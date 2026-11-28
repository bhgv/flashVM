# Copyright (c) 2026 bhgv
# EN: Call by-value records and channels using the type in a compiled interface.
# RU: Вызовы со значениями и каналами по типу из скомпилированного интерфейса.
implement Packets;
include "bigtable.m";
include "named-adt-library.dis";

Packets: module {
    Packet: type Library->Packet; # Reuse the compiled public declaration.
    packets: fn(items: array of Packet): array of Packet;
    packetport: fn(first: Packet): chan of Packet;
};


# EN: Return a new array of exactly two value ADTs in reverse order.
# RU: Вернуть новый массив из двух ADT-значений в обратном порядке.
packets(items: array of Packet): array of Packet
{
    if (items == nil || len items != 2) {
        raise "expected two packets";
    }
    return array[] of {items[1], items[0]};
}


# EN: Seed a native FIFO with a changed copy of first and transfer its lease.
# RU: Поместить изменённую копию first в нативную FIFO и выдать её аренду.
packetport(first: Packet): chan of Packet
{
    channel := chan[2] of Packet;
    channel <-= Packet(first.sequence + 1, first.text, first.missing);
    return channel;
}
