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


# EN: Cross native capture and wire boundaries with UTF-8. Reject incomplete
# sequences, overlong encodings, surrogates and scalars above U+10FFFF.
# RU: Проверить стыки буферов и записей. Отклонить обрывки, избыточные
# последовательности, суррогаты и символы за границей U+10FFFF.
checkutf8(blocks: Filebytes)
{
    data := array[ViewerUtf8Part+5] of byte;
    face := array[] of {byte 16rf0, byte 16r9f, byte 16r99, byte 16r82};
    data[Filebytes->Block-2:] = face;
    if (blocks->utf8(nil) != 1 || blocks->utf8(data[:Filebytes->Block]) != 0 ||
        blocks->utf8(array[] of {byte 16r80}) != 0 ||
        blocks->utf8(array[] of {byte 16rc0, byte 16r80}) != 0 ||
        blocks->utf8(array[] of {byte 16re0, byte 16r9f, byte 16rbf}) != 0 ||
        blocks->utf8(array[] of {byte 16red, byte 16ra0, byte 16r80}) != 0 ||
        blocks->utf8(array[] of {byte 16rf4, byte 16r90, byte 16r80, byte 16r80}) != 0 ||
        blocks->utf8(array[] of {byte 16rf4, byte 16r8f, byte 16rbf, byte 16rbf}) != 1) {
        raise "fail: strict UTF-8 snapshot validation";
    }
    for (i := 0; i < 4; i++) {
        start := ViewerUtf8Part - i;
        data[start:] = face;
        end := viewerutf8end(data, 0);
        if (end != start || viewerutf8end(data, end) != len data ||
            blocks->utf8(data) != 1 || blocks->utf8(data[:end]) != 1 ||
            blocks->utf8(data[end:]) != 1) {
            raise "fail: UTF-8 wire split";
        }
        data[start:] = array[4] of byte;
    }
}


# EN: Check both directions, stable tie keys, overlap, a malformed final
# field, and both sides of the byte-sized permutation boundary.
# RU: Проверить направления, равные ключи, перекрытие, неверное последнее
# поле и обе стороны границы байтовых индексов.
checkorder(blocks: Filebytes)
{
    keys := array of byte "1b\tx\n0c\ty\n1a\tz\n1b\tx\n1b\tw\n";
    out := array[5] of byte;
    if (blocks->order(keys, 0, out) != 5 || int out[0] != 1 || int out[1] != 2 ||
        int out[2] != 4 || int out[3] != 0 || int out[4] != 3 ||
        blocks->order(keys[:len keys-1], 0, out) != -1 || int out[1] != 2 ||
        blocks->order(keys, 1, keys[:5]) != 5 || int keys[0] != 1 || int keys[1] != 4 ||
        int keys[2] != 0 || int keys[3] != 3 || int keys[4] != 2) {
        raise "fail: order keys";
    }
    rows := "";
    for (i := 0; i <= Filebytes->Rows; i++) {
        rows += "0\t\n";
    }
    dst := array[Filebytes->Rows+1] of byte;
    if (blocks->order(array of byte rows, 0, dst) != -1 ||
        blocks->order(array of byte rows[3:], 0, dst[1:]) != Filebytes->Rows ||
        int dst[Filebytes->Rows] != Filebytes->Rows-1) {
        raise "fail: byte index boundary";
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
        checkutf8(blocks);
        checkorder(blocks);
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
