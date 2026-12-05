# Copyright (c) 2026 bhgv
# EN: Run a mounted uploaded file through the normal DisVM VFS route.
# RU: Запустить смонтированный загруженный файл обычным путём DisVM VFS.
implement Ramcaller;
include "sys.m";
include "vfsctl.m";
include "styxupload.m";
include "draw.m";
include "sh.m";

Ramcaller: module { init: fn(); };

init()
{
    sys := load Sys Sys->PATH;
    vfs := load Vfsctl Vfsctl->PATH;
    path := "/peer/programs/large.dis";
    (local, localstat) := sys->stat("/large.dis");
    (remote, remotestat) := sys->stat(path);
    if (vfs == nil || local < 0 || remote < 0 || localstat.length != remotestat.length)
        raise "uploaded executable missing from peer VFS";
    vfs->init();
    for (i := 0; i < 2; i++) {
        result := vfs->run(path);
        if (result != 1)
            raise sys->sprint("RAM launch failed: %d", result);
    }
    upload := load Styxupload "/dis/lib/styxupload.dis";
    if (upload == nil || upload->putfile("/peer", "job.dis", "/job.dis") != 1 ||
        upload->run("/peer", "job.dis") != 1)
        raise "Limbo upload or launch failed";
    sh := load Sh Sh->PATH;
    if (sh == nil)
        raise "missing Inferno sh";
    message := sh->system(nil, "/dis/styxput.dis -r /peer /job.dis shell.dis");
    if (message != nil)
        raise "sh upload or launch failed: " + message;
    check_retry(sys, vfs);
    sys->print("PASS ordinary VFS run of the uploaded image\n");
}


# EN: Prove that a closed partial upload stays unpublished and the slot can be reused.
# RU: Проверить, что закрытая неполная загрузка не публикуется и слот можно использовать снова.
check_retry(sys: Sys, vfs: Vfsctl)
{
    path := "/peer/programs/retry.dis";
    endpoint := "/peer/programs/.upload.retry.dis";
    source := sys->open("/job.dis", Sys->OREAD);
    (status, info) := sys->stat("/job.dis");
    size := int info.length;
    header := array[] of {byte (size >> 24), byte (size >> 16), byte (size >> 8), byte size};
    writer := sys->open(endpoint, Sys->OWRITE);
    data := array[127] of byte;
    huge := array[] of {byte 0, byte 0, byte 0, byte 1, byte 0, byte 0, byte 0, byte 1};
    if (status < 0 || source == nil || writer == nil ||
        sys->write(writer, huge, len huge) != len huge ||
        sys->read(source, data, 1) != 1 || sys->write(writer, data, 1) != 1)
        raise "cannot stage a partial RAM upload";
    if (sys->open(path, Sys->OREAD) != nil || sys->open(endpoint, Sys->OWRITE) != nil ||
        vfs->run(path) == 1)
        raise "an incomplete upload escaped its writer";
    writer = nil;
    writer = sys->open(endpoint, Sys->OWRITE);
    if (writer == nil || sys->seek(source, big 0, Sys->SEEKSTART) != big 0 ||
        sys->write(writer, header, len header) != len header)
        raise "closing an incomplete upload did not free the slot";
    for (used := 0; used < size;) {
        count := sys->read(source, data, len data);
        if (count <= 0 || sys->write(writer, data, count) != count)
            raise "cannot finish retry upload";
        used += count;
    }
    writer = nil;
    if (sys->open(endpoint, Sys->OWRITE) != nil || vfs->run(path) != 1)
        raise "the complete uploaded image was not immutable and executable";
}
