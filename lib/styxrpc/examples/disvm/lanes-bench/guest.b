# Copyright (c) 2026 bhgv
# EN: Measure comparable mounted round trips and echoed payload throughput.
# RU: Сопоставимые замеры круговой задержки и полезной скорости обмена.
implement Bench;
include "sys.m";
include "unibus.m";

Bench: module { init: fn(); };
sys: Sys;          # Monotonic millisecond clock and timed yielding.
bus: Unibus;       # Mounted mixed exchange interface.

Warm: con 4;       # Unmeasured initial probes.
Quiet: con 32;     # Measured quiescent round trips.
Rounds: con 64;    # Independent measured windows.
PerTag: con 16;    # Records per data tag in each window.
DataSize: con 384; # Unframed bytes in a data S-record.
ProbeSize: con 16; # Unframed bytes in a probe S-record.
First: con 65536;  # Two data tags followed by one probe tag.
Taken: con 5000;   # Retry or pending polls per operation.


# EN: Make immutable, identifiable input ahead of timing. The last byte identifies the stream.
# RU: Подготовить неизменные данные до замера. Последний байт обозначает поток.
frame(stream, seq, size: int): array of byte
{
    body := array[size] of byte;
    for (i := 0; i < size - 1; ++i) {
        body[i] = byte (seq * 7 + (seq / 256) * 13 + i * 11 + stream * 19);
    }
    body[0] = byte seq;
    body[1] = byte (seq / 256);
    body[size - 1] = byte (65 + stream);
    wire := bus->srecordpack(big (First + stream), body);
    result := array[1 + len wire] of byte;
    result[0] = byte 7;
    result[1:] = wire;
    return result;
}


# EN: Require an exact echo, including framing and all application bytes.
# RU: Сверить весь ответ, включая обрамление и байты приложения.
check(actual, expected: array of byte)
{
    if (len actual != len expected)
        raise "benchmark echo length mismatch";
    for (i := 0; i < len expected; ++i) {
        if (actual[i] != expected[i])
            raise "benchmark echo data or order mismatch";
    }
}


# EN: Retry the same guest frame until the owner copies it or fails.
# RU: Повторять ту же запись, пока владелец не скопирует её либо не сообщит о сбое.
send(port: int, data: array of byte)
{
    for (i := 0; i < Taken; ++i) {
        result := bus->rpcsend(port, data);
        if (result == 0)
            return;
        if (result != 1)
            raise "benchmark send rejected";
        sys->sleep(1);
    }
    raise "benchmark send timed out";
}


# EN: Poll one response, yielding the guest between empty polls.
# RU: Получить один ответ, уступая исполнение между пустыми опросами.
recv(port: int): array of byte
{
    for (i := 0; i < Taken; ++i) {
        got := bus->rpcrecv(port);
        if (got != nil)
            return got;
        sys->sleep(1);
    }
    raise "benchmark receive timed out";
}


# EN: Measure a probe with no data in flight.
# RU: Измерить круговой обмен без других передаваемых записей.
roundtrip(port: int, probe: array of byte): int
{
    start := sys->millisec();
    send(port, probe);
    got := recv(port);
    elapsed := sys->millisec() - start;
    check(got, probe);
    return elapsed;
}


# EN: Send interleaved data with a probe halfway through the window. Verify each tag independently.
# RU: Передать чередующиеся записи с замером в середине окна. Сверить порядок каждого тега.
window(port: int, data: array of array of byte, offset: int, probe: array of byte): int
{
    start := 0;
    for (i := 0; i < 2 * PerTag; ++i) {
        if (i == PerTag) {
            start = sys->millisec();
            send(port, probe);
        }
        send(port, data[offset + i]);
    }
    next := array[2] of {0, 0};
    elapsed := -1;
    for (i = 0; i <= 2 * PerTag; ++i) {
        got := recv(port);
        stream := int got[len got - 1] - 65;
        if (stream == 2 && elapsed == -1) {
            elapsed = sys->millisec() - start;
            check(got, probe);
        } else if (stream >= 0 && stream < 2 && next[stream] < PerTag) {
            check(got, data[offset + 2 * next[stream] + stream]);
            ++next[stream];
        } else {
            raise "unexpected benchmark echo";
        }
    }
    if (elapsed < 0 || next[0] != PerTag || next[1] != PerTag)
        raise "incomplete benchmark window";
    return elapsed;
}


# EN: Print all samples after the measured exchanges. Setup and teardown stay outside the timer.
# RU: Вывести выборки после замеров. Подготовка и завершение исключены из времени обмена.
init()
{
    sys = load Sys Sys->PATH;
    bus = load Unibus Unibus->PATH;
    data := array[2 * PerTag * Rounds] of array of byte;
    probes := array[Warm + Quiet + Rounds] of array of byte;
    for (i := 0; i < len data; ++i)
        data[i] = frame(i % 2, i / 2, DataSize);
    for (i = 0; i < len probes; ++i)
        probes[i] = frame(2, i, ProbeSize);

    port := bus->rpcopen("/.rpc-lanes");
    if (port <= 0)
        raise "cannot open benchmark exchange";
    for (i = 0; i < Warm; ++i)
        roundtrip(port, probes[i]);
    idle := array[Quiet] of int;
    loaded := array[Rounds] of int;
    for (i = 0; i < Quiet; ++i)
        idle[i] = roundtrip(port, probes[Warm + i]);
    start := sys->millisec();
    for (i = 0; i < Rounds; ++i)
        loaded[i] = window(port, data, i * 2 * PerTag, probes[Warm + Quiet + i]);
    elapsed := sys->millisec() - start;
    if (elapsed <= 0 || bus->rpcclose(port) != 0)
        raise "benchmark did not complete";
    sys->print("MEASURE %d %d %d %d %d\n", len data, DataSize, len probes, elapsed, len loaded);
    for (i = 0; i < len idle; ++i)
        sys->print("IDLE %d\n", idle[i]);
    for (i = 0; i < len loaded; ++i)
        sys->print("LOADED %d\n", loaded[i]);
}
