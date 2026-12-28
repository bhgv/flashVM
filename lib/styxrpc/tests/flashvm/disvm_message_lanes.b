# Copyright (c) 2026 bhgv
# EN: Send and verify two ordered streams through the native mounted Unibus binding.
# RU: Передать и проверить два упорядоченных потока через смонтированный Unibus.
implement Guest;
include "sys.m";
include "unibus.m";

Guest: module { init: fn(); };
sys: Sys;          # Process diagnostics and timed yielding.
bus: Unibus;       # The mounted exchange binding.

Count: con 64;     # Messages per application tag.
Size: con 279;     # Payload bytes before S-record framing.
First: con 65536;  # First independent tag.


# EN: Build one exact guest frame in the public mixed-exchange wire representation.
# RU: Собрать точную запись гостя в открытом формате смешанного обмена.
makeframe(stream, seq: int): array of byte
{
    body := array[Size] of byte;
    for (j := 0; j < Size - 1; ++j) {
        body[j] = byte (seq * 7 + j + stream * 19);
    }
    body[Size - 1] = byte (stream + 65);
    wire := bus->srecordpack(big (First + stream), body);
    frame := array[1 + len wire] of byte;
    frame[0] = byte 7;
    frame[1:] = wire;
    return frame;
}


# EN: Compare complete canonical frames, including tag, checksum and body.
# RU: Сверить канонические записи целиком, включая тег, контрольную сумму и тело.
same(a, b: array of byte): int
{
    if (len a != len b)
        return 0;
    for (i := 0; i < len a; ++i) {
        if (a[i] != b[i])
            return 0;
    }
    return 1;
}


# EN: Enqueue interleaved traffic, then verify every echoed frame in its stream order.
# RU: Поставить чередующиеся записи и проверить каждый ответ по порядку своего потока.
init()
{
    sys = load Sys Sys->PATH;
    bus = load Unibus Unibus->PATH;
    port := bus->rpcopen("/.rpc-lanes");
    if (port <= 0)
        raise "adaptive exchange did not open";
    frames := array[2 * Count] of array of byte;
    for (i := 0; i < 2 * Count; ++i) {
        frames[i] = makeframe(i % 2, i / 2);
    }
    for (i = 0; i < 2 * Count; ++i) {
        sent := bus->rpcsend(port, frames[i]);
        for (wait := 0; sent == 1 && wait < 3000; ++wait) {
            sys->sleep(1);
            sent = bus->rpcsend(port, frames[i]);
        }
        if (sent != 0)
            raise "adaptive send failed";
        if (i == 1)
            sys->sleep(400);
    }

    next := array[2] of {0, 0};
    for (i = 0; i < 2 * Count; ++i) {
        data := bus->rpcrecv(port);
        for (wait := 0; data == nil && wait < 3000; ++wait) {
            sys->sleep(1);
            data = bus->rpcrecv(port);
        }
        if (data == nil || len data <= Size)
            raise "adaptive receive timed out";
        stream := int data[len data - 1] - 65;
        if (stream < 0 || stream > 1 || !same(data, makeframe(stream, next[stream])))
            raise "adaptive frame changed order or bytes";
        ++next[stream];
    }
    if (next[0] != Count || next[1] != Count || bus->rpcclose(port) != 0)
        raise "adaptive exchange did not retire";
    if (bus->rpcopen("/.rpc-lanes") > 0)
        raise "adaptive key was reused";
    sys->print("PASS DisVM mounted adaptive UniBus exchange\n");
}
