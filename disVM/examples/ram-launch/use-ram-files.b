# Copyright (c) 2026 bhgv
# EN: Verify local linking, directory enumeration and ordinary reads of the uploaded files.
# RU: Проверить местную линковку, просмотр каталога и обычное чтение загруженных файлов.
implement UseRamFiles;
include "sys.m";
include "ram-library.m";

UseRamFiles: module { init: fn(); };


# EN: Check a small file's arbitrary bytes, including NUL and non-UTF-8 data.
# RU: Проверить произвольные байты малого файла, включая NUL и данные вне UTF-8.
checksmall(sys: Sys, path: string)
{
    file := sys->open(path, Sys->OREAD);
    bytes := array[4] of byte;
    if (file == nil || sys->readn(file, bytes, len bytes) != len bytes ||
        bytes[0] != byte 0 || bytes[1] != byte 255 || bytes[2] != byte 81 || bytes[3] != byte 0) {
        raise "ordinary RAM file payload differs";
    }
}


# EN: Verify the exact extent and end of the large binary file using the ordinary seek path.
# RU: Проверить точную длину и конец большого двоичного файла через обычный seek.
checklarge(sys: Sys)
{
    file := sys->open("/ram/bulk-данные.bin", Sys->OREAD);
    bytes := array[1] of byte;
    if (file == nil) {
        raise "large file is absent from the receiving VFS";
    }
    (status, info) := sys->fstat(file);
    if (status < 0 || info.length != big 9437185 ||
        sys->seek(file, big -1, Sys->SEEKEND) != big 9437184 ||
        sys->read(file, bytes, 1) != 1 || bytes[0] != byte 254 ||
        sys->read(file, bytes, 1) != 0 ||
        sys->seek(file, big 17, Sys->SEEKEND) != big 9437202 || sys->read(file, bytes, 1) != 0) {
        raise "large RAM file extent or tail differs";
    }
}


# EN: Link the explicitly uploaded .dis image without starting init. Data stays in RAM.
# RU: Слинковать явно загруженный образ .dis без вызова init. Данные остаются в памяти.
init()
{
    sys := load Sys Sys->PATH;
    library := load RamLibrary RamLibrary->PATH;
    if (library == nil || library->answer(2) != 42) {
        raise sys->sprint("ordinary RAM library load failed: %r");
    }
    data := load RamLibrary "/ram/library.raw";
    if (data != nil) {
        raise "ordinary data unexpectedly has Dis module access";
    }
    checklarge(sys);
    checksmall(sys, "/ram/shell.dat");
    checksmall(sys, "/ram/retry.bin");
    empty := sys->open("/ram/empty", Sys->OREAD);
    bytes := array[1] of byte;
    if (empty == nil || sys->read(empty, bytes, 1) != 0 ||
        sys->open(RamLibrary->PATH, Sys->OWRITE) != nil) {
        raise "empty file or immutable mode differs";
    }
    directory := sys->open("/ram", Sys->OREAD);
    if (directory == nil) {
        raise "RAM directory cannot be opened";
    }
    total := 0;
    for (;;) {
        (count, entries) := sys->dirread(directory);
        if (count < 0) {
            raise "RAM directory cannot be listed";
        }
        if (count == 0) {
            break;
        }
        total += len entries;
    }
    if (total != 6) {
        raise sys->sprint("expected six published files, got %d", total);
    }
}
