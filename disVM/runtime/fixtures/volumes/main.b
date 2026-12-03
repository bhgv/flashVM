# Copyright (c) 2026 bhgv
# EN: Exercise ordinary Sys APIs on production volume mounts.
# RU: Проверить штатные операции Sys на настоящих томах.
implement Volumes;
include "sys.m";
include "witness.m";
Volumes: module { init: fn(); };
sys: Sys; # Borrowed builtin module.


# EN: Require one condition and report the current VM I/O error on failure.
# RU: Проверить условие и вывести текущую ошибку ввода-вывода VM при сбое.
check(ok: int, message: string)
{
    if (!ok) {
        raise message + ": " + sys->sprint("%r");
    }
}


# EN: Read a file through a new Sys descriptor and check its exact contents and EOF.
# RU: Прочитать файл новым дескриптором Sys, проверить байты и конец файла.
readexact(path: string, expected: string)
{
    file := sys->open(path, Sys->OREAD);
    check(file != nil, "open " + path);
    data := array[len expected] of byte;
    check(sys->readn(file, data, len data) == len data && string data == expected, "read " + path);
    check(sys->read(file, data, 1) == 0, "EOF " + path);
}


# EN: Check an immutable tree, including implicit directories and file range reads.
# RU: Проверить неизменяемое дерево, выведенные каталоги и чтение диапазонов файла.
readonly(root: string)
{
    readexact(root + "/sub/guide.txt", "vector guide");
    readexact(root + "/sub/урок.txt", "utf8 name");
    check(sys->open(root + "/sub/guide.txt", Sys->OWRITE) == nil, "readonly open " + root);
    check(sys->create(root + "/new", Sys->OWRITE, 8r666) == nil, "readonly create " + root);
    check(sys->remove(root + "/sub/guide.txt") == -1, "readonly remove " + root);
    check(sys->open(root + "/sub/link", Sys->OREAD) == nil, "link omitted " + root);
    dir := sys->open(root + "/sub", Sys->OREAD);
    check(dir != nil, "directory " + root);
    (status, info) := sys->fstat(dir);
    check(status == 0 && info.name == "sub" && (info.mode & Sys->DMDIR) != 0, "directory stat " + root);
    total := 0;
    for (;;) {
        (count, children) := sys->dirread(dir);
        check(count >= 0, "dirread " + root);
        if (count == 0)
            break;
        check(children != nil && len children == count, "directory batch " + root);
        total += count;
    }
    check(total == 43, "directory count " + root);
    file := sys->open(root + "/sub/large.bin", Sys->OREAD);
    other := sys->open(root + "/sub/large.bin", Sys->OREAD);
    check(file != nil && other != nil, "independent open " + root);
    (status, info) = sys->stat(root + "/sub/large.bin");
    check(status == 0 && info.length == big 196608, "file length " + root);
    data := array[4] of byte;
    check(sys->seek(file, big -4, Sys->SEEKEND) == big 196604, "end seek " + root);
    check(sys->readn(file, data, 4) == 4 && string data == "0123", "end range " + root);
    check(sys->seek(file, big 65537, Sys->SEEKSTART) == big 65537, "backward seek " + root);
    check(sys->readn(file, data, 4) == 4 && string data == "1230", "seek data " + root);
    check(sys->readn(other, data, 4) == 4 && string data == "0123", "independent cursor " + root);
    check(sys->seek(file, big -1, Sys->SEEKSTART) == big -1, "negative seek " + root);
    check(sys->seek(file, big 0, Sys->SEEKRELA) == big 65541, "failed seek preserves cursor " + root);
}


# EN: Create persistent SQLite data, exercise mutations and ensure removed IDs cannot reattach.
# RU: Создать постоянные данные SQLite, проверить изменения и изоляцию удалённых идентификаторов.
sqlwrite()
{
    dir := sys->create("/vol-db/frames", Sys->OREAD, Sys->DMDIR | 8r777);
    check(dir != nil, "SQLite mkdir");
    check(sys->create("/vol-db/frames", Sys->OREAD, Sys->DMDIR | 8r777) == nil, "SQLite duplicate directory");
    check(sys->chdir("/vol-db/frames") == 0, "SQLite chdir");
    fd := sys->create("state", Sys->OWRITE | Sys->OEXCL, 8r666);
    check(fd != nil, "SQLite create");
    check(sys->write(fd, array of byte "ABC", 3) == 3, "SQLite initial write");
    check(sys->seek(fd, big 5, Sys->SEEKSTART) == big 5, "SQLite grow seek");
    check(sys->write(fd, array[] of {byte 'Z'}, 1) == 1, "SQLite grow write");
    check(sys->create("state", Sys->OWRITE | Sys->OEXCL, 8r666) == nil, "SQLite exclusive create");
    check(sys->remove("/vol-db/frames") == -1, "SQLite nonempty directory");
    old := sys->create("old", Sys->OWRITE, 8r666);
    check(old != nil && sys->write(old, array of byte "A", 1) == 1, "SQLite old row");
    check(sys->remove("old") == 0, "SQLite unlink");
    fresh := sys->create("old", Sys->OWRITE, 8r666);
    check(fresh != nil && sys->write(fresh, array of byte "B", 1) == 1, "SQLite new row");
    check(sys->write(old, array of byte "C", 1) == -1, "SQLite removed descriptor recovery");
    readexact("old", "B");
    check(sys->remove("old") == 0, "SQLite remove new row");
    check(sys->chdir("/") == 0, "restore cwd");
}


# EN: Read persistent binary SQLite data and enforce readonly mode after reopening.
# RU: Прочитать постоянные двоичные данные SQLite и проверить режим чтения после открытия.
sqlread()
{
    dir := sys->open("/vol-db/frames", Sys->OREAD);
    check(dir != nil, "SQLite directory");
    (count, entries) := sys->dirread(dir);
    check(count == 1 && entries[0].name == "state" && entries[0].length == big 6, "SQLite list");
    fd := sys->open("/vol-db/frames/state", Sys->OREAD);
    check(fd != nil, "SQLite open");
    data := array[6] of byte;
    check(sys->readn(fd, data, 6) == 6, "SQLite read");
    check(string data[0:3] == "ABC" && int data[3] == 0 && int data[4] == 0 && int data[5] == int 'Z',
        "SQLite binary bytes and sparse gap");
}


# EN: Verify mounted modules are loadable and held fids survive namespace unmount.
# RU: Проверить загрузку модулей с тома и жизнь открытого файла после размонтирования.
init()
{
    sys = load Sys Sys->PATH;
    for (roots := "/vol-zip" :: "/vol-tar" :: "/vol-tgz" :: "/vol-iso" :: "/vol-git" :: "/vol-sqlar" :: nil;
        roots != nil; roots = tl roots)
        readonly(hd roots);
    witness := load Witness "/vol-zip/witness.dis";
    check(witness != nil && witness->value() == 37, "load module from archive");
    check(sys->create("/vol-zip/no-dir", Sys->OREAD, Sys->DMDIR | 8r777) == nil, "archive mkdir");
    check(sys->chdir("/vol-git/sub") == 0, "Git chdir");
    readexact("guide.txt", "vector guide");
    check(sys->chdir("/") == 0, "restore cwd");
    (status, nil) := sys->stat("/vol-db/frames");
    if (status != 0)
        sqlwrite();
    else {
        check(sys->open("/vol-db/frames/state", Sys->ORDWR) == nil, "SQLite readonly open");
        check(sys->remove("/vol-db/frames/state") == -1, "SQLite readonly remove");
    }
    sqlread();
    held := sys->open("/vol-zip/sub/guide.txt", Sys->OREAD);
    check(held != nil && sys->unmount(nil, "/vol-zip") == 0, "unmount archive");
    data := array[12] of byte;
    check(sys->readn(held, data, 12) == 12 && string data == "vector guide", "held archive file");
    check(sys->open("/vol-zip/sub/guide.txt", Sys->OREAD) == nil, "archive removed from namespace");
    sys->print("PASS DisVM volumes\n");
}
