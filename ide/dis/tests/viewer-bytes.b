# Copyright (c) 2027 bhgv
# EN: Check native slices and the actual IDE file paths against independent snapshots.
# RU: Сверка нативных срезов и штатного чтения IDE с независимыми образцами.
implement ViewerBytes;
include "sys.m";
include "draw.m";
include "idefileops.m";


# EN: Dis entry without a graphical owner.
# RU: Точка входа Dis без графического контекста.
ViewerBytes: module
{
    init: fn(nil: ref Draw->Context, nil: list of string);
};
include "desktop-file-edit.b";
include "desktop-viewer-files.b";


# EN: The caller owns all buffers. Check overlapping slices, short output,
# oversized input, unequal lengths, mismatch and untouched sentinel bytes.
# RU: Все буферы принадлежат вызывающему. Проверить перекрытие, неверные
# размеры, различие данных и сохранность байтов за границей результата.
checkblocks(blocks: Filebytes)
{
    data := array of byte "!abc!?";
    biginput := array[Filebytes->Block + 1] of byte;
    if (blocks == nil || blocks->equal(nil, nil) != 1 || blocks->encode64(nil, nil) != 0 ||
        blocks->equal(data[1:4], array of byte "abc") != 1 ||
        blocks->equal(data[1:4], array of byte "abC") != 0 ||
        blocks->equal(data[1:4], data[1:3]) != 0 ||
        blocks->equal(biginput, biginput) != -1 ||
        blocks->encode64(data[1:4], data[2:5]) != -1 || string data != "!abc!?" ||
        blocks->encode64(biginput, array[2052] of byte) != -1 ||
        blocks->encode64(data[1:4], data[1:5]) != 4 || string data != "!YWJj?") {
        raise "fail: file byte block contract";
    }
}


# EN: Read samples with the installed module and report the active route to the host.
# RU: Прочитать образцы установленным модулем и сообщить хосту выбранный путь.
init(nil: ref Draw->Context, nil: list of string)
{
    sys := load Sys Sys->PATH;
    files := load Idefileops Idefileops->PATH;
    if (files == nil) {
        raise "fail: file module";
    }
    blocks := load Filebytes Filebytes->PATH;
    if (blocks == nil) {
        sys->print("portable Limbo loop\n");
    }
    else {
        checkblocks(blocks);
        sys->print("native Filebytes\n");
    }
    (rc, source) := files->readbytes(sys, "input.bin", 4096);
    if (rc != Idefileops->Ok || len source != 3074) {
        raise "fail: input";
    }
    sizes := array[] of {1, 2, 3, 1535, 1536, 1537, 1538, 3071, 3072, 3073, 3074};
    for (i := 0; i < len sizes; i++) {
        n := sizes[i];
        (status, expected) := files->read(sys, "answer-" + string n, 8192);
        if (status != Idefileops->Ok || librarybase64(source[:n]) != expected) {
            raise "fail: encoding";
        }
    }
    (valid, text) := files->read(sys, "valid.txt", 4096);
    (bad, rejected) := files->read(sys, "bad.txt", 4096);
    if (valid != Idefileops->Ok || len text != 3071 || text[1535] != 'Я' ||
        bad != Idefileops->Invalid || len rejected != 0) {
        raise "fail: UTF-8 crossing a block boundary";
    }
    sys->print("PASS file blocks, Base64 and UTF-8\n");
}
