# Copyright (c) 2026 bhgv
# EN: DQP1 playback controls on a real ordinary mounted DisVM fid.
# RU: Управление воспроизведением DQP1 на настоящем смонтированном fid DisVM.
implement Mounted;
include "sys.m";

Mounted: module { init: fn(); };
sys: Sys;

check(ok: int, phase: string)
{
    if (!ok) {
        raise sys->sprint("%s: %r", phase);
    }
}

# EN: Decode the bounded little-endian fields.
# RU: Декодировать ограниченные little-endian поля.
word(b: array of byte, p: int): int
{
    return int b[p] | (int b[p+1] << 8) | (int b[p+2] << 16) | (int b[p+3] << 24);
}

# EN: The native Sys runtime currently exposes seek/read/write. Keep the
# cursor exclusive to this process rather than composing calls across owners.
# RU: Native Sys пока предоставляет seek/read/write. Курсор принадлежит
# только одному процессу, без составных вызовов от разных владельцев.
pread(f: ref Sys->FD, b: array of byte, n: int, off: big): int
{
    check(sys->seek(f, off, Sys->SEEKSTART) == off, "read seek");
    return sys->read(f, b, n);
}

pwrite(f: ref Sys->FD, b: array of byte, n: int, off: big): int
{
    check(sys->seek(f, off, Sys->SEEKSTART) == off, "write seek");
    return sys->write(f, b, n);
}

# EN: Read a stable snapshot in two ordinary positional reads.
# RU: Прочитать устойчивый снимок двумя обычными позиционными чтениями.
snapshot(f: ref Sys->FD): array of byte
{
    b := array[40] of byte;
    check(pread(f, b, 7, big 0) == 7, "status head");
    check(pread(f, b[7:], 33, big 7) == 33, "status tail");
    check(string b[0:4] == "DQP1" && word(b, 4) == 48000 && word(b, 8) == 2, "format");
    return b;
}

init()
{
    sys = load Sys Sys->PATH;
    f := sys->open("/media/audioqueue", Sys->ORDWR);
    check(f != nil, "open");
    b := snapshot(f);
    check(word(b, 12) == 1 && word(b, 16) == 1024 && word(b, 20) == 0, "paused and empty");
    pcm := array[4096] of byte;
    for (i := 0; i < len pcm; i++) {
        pcm[i] = byte i;
    }
    # The fixture has 4096 bytes of capacity; use deliberately uneven chunks.
    pos := 0;
    while (pos < len pcm) {
        count := len pcm - pos;
        if (count > 257) {
            count = 257;
        }
        n := pwrite(f, pcm[pos:], count, big pos);
        check(n > 0 && n <= count, "stage");
        pos += n;
    }
    b = snapshot(f);
    check(word(b, 20) == 0 && word(b, 24) == 4096, "not yet submitted");
    base := big 1 << 62;
    one := array[] of {byte 1};
    check(pwrite(f, one, 1, base) == 1, "commit");
    b = snapshot(f);
    check(word(b, 20) == 1024 && word(b, 24) == 0, "committed");
    check(pwrite(f, one, 1, base + big 2) == 1, "resume");
    b = snapshot(f);
    check(word(b, 12) == 0, "running");
    check(pwrite(f, one, 1, base + big 1) == 1, "pause");
    check(pwrite(f, one, 1, base + big 3) == 1, "clear");
    b = snapshot(f);
    check(word(b, 12) == 1 && word(b, 20) == 0 && word(b, 24) == 0 && word(b, 32) == 4096, "cleared");
    f = nil;
    sys->print("PASS mounted DQP1\n");
}
