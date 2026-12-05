# Copyright (c) 2026 bhgv
# EN: Upload independent files, verify incomplete writes remain hidden, then request the receiver's check.
# RU: Загрузить отдельные файлы, проверить невидимость незавершённых записей и вызвать проверку получателя.
implement RamFilesCaller;
include "sys.m";
include "draw.m";
include "sh.m";
include "styxupload.m";
include "vfsnative.m";

RamFilesCaller: module { init: fn(); };


# EN: Keep an incomplete writer open and prove it excludes other writers for the same name.
# Release it and send a complete file with that name.
# RU: Удержать незавершённую запись и проверить исключение других записей под тем же именем.
# Освободить её и загрузить полный файл под этим именем.
checkretry(sys: Sys, upload: Styxupload)
{
    name := array of byte "retry.bin";
    header := array[10 + len name] of byte;
    header[7] = byte 4;
    header[9] = byte len name;
    header[10:] = name;
    writer := sys->open("/peer/files/.upload", Sys->OWRITE);
    if (writer == nil || sys->write(writer, header, len header) != len header ||
        sys->write(writer, array[] of {byte 117}, 1) != 1) {
        raise "cannot stage a partial RAM file";
    }
    if (sys->open("/peer/files/retry.bin", Sys->OREAD) != nil ||
        upload->putramfile("/peer", "retry.bin", "/small.bin") == 1) {
        raise "the pending RAM writer lost its name or published a partial file";
    }
    writer = nil;
    if (upload->putramfile("/peer", "retry.bin", "/small.bin") != 1 ||
        upload->putramfile("/peer", "retry.bin", "/large.bin") == 1) {
        raise "RAM file retry or immutable publication failed";
    }
}


# EN: Use Limbo and Inferno sh upload APIs. The launcher already sent sample.dis through C.
# RU: Использовать загрузку Limbo и Inferno sh. Лаунчер уже отправил sample.dis через C.
init()
{
    sys := load Sys Sys->PATH;
    upload := load Styxupload "/dis/lib/styxupload.dis";
    sh := load Sh Sh->PATH;
    vfs := load Vfsnative Vfsnative->PATH;
    if (upload == nil || sh == nil || vfs == nil ||
        sys->open("/provider-only.txt", Sys->OREAD) != nil) {
        raise "RAM example requires independent caller and receiver namespaces";
    }
    if (upload->putramfile("/peer", "bulk-данные.bin", "/large.bin") != 1 ||
        upload->putramfile("/peer", "library.raw", "/sample.dis") != 1 ||
        upload->putram("/peer", "empty", nil, big 0) != 1 ||
        upload->putramfile("/peer", "../escaped", "/small.bin") != 0) {
        raise "Limbo RAM file upload failed";
    }
    error := sh->system(nil, "/dis/styxput.dis -f /peer /small.bin shell.dat");
    if (error != nil) {
        raise "sh RAM file upload failed: " + error;
    }
    checkretry(sys, upload);
    (local, image) := sys->stat("/sample.dis");
    (remote, received) := sys->stat("/peer/files/sample.dis");
    if (local < 0 || remote < 0 || image.length != received.length ||
        vfs->run("/peer/files/sample.dis") != 0) {
        raise "RAM library has unexpected metadata or launch authority";
    }
    if (vfs->run("/peer/programs/inspect.dis") != 1) {
        raise sys->sprint("receiving VM did not link and read its RAM files: %r");
    }
    sys->print("PASS receiving VM linked a RAM library and read ordinary files\n");
}
