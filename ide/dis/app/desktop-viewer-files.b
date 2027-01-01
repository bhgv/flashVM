# Copyright (c) 2026 bhgv
# EN: Read-only workspace file pages and UTF-8 models for the AS3 viewer.
# RU: Чтение страниц каталога и моделей UTF-8 для просмотрщика AS3.

ViewerPage: con 10; # Entries visible at once / Записей на странице.
ViewerMaxOffset: con 65536; # Directory cursor bound in entries / Предел смещения в записях.
ViewerMaxBatches: con 1024; # Bounded directory read attempts / Число порций чтения каталога.
ViewerBinaryLimit: con 786432; # 512 Base64 fragments / 512 порций Base64.
ViewerStlBytes: con 204884; # 84 + 50 * 4096 binary STL / 4096 двоичных граней.
ViewerMaxBytes: con 131072; # 32 Ki UTF-16 units with room for UTF-8 / Бюджет UTF-8.


# EN: Preserve exact visible names. Newlines and control characters cannot
# occupy the line-delimited transport; directories end in a slash.
# RU: Сохранять точные имена. Переводы строк и управляющие символы
# исключаются из построчного протокола; каталог заканчивается косой чертой.
viewerentry(entry: Sys->Dir): string
{
    name := entry.name;
    if (!choosername(name)) {
        return "";
    }
    for (i := 0; i < len name; i++) {
        if (name[i] < ' ') {
            return "";
        }
    }
    if (entry.mode & Sys->DMDIR) {
        return name + "/";
    }
    return name;
}


include "desktop-file-mask.b";
include "desktop-file-page.b";


# EN: Read a page from the VFS namespace. The FD belongs to the service call
# and is released on return. A leading 1 indicates another page, 0 the end,
# and ! a refusal. Offset counts admitted entries, including directories.
# RU: Прочитать страницу VFS. Дескриптор принадлежит вызову службы.
# Начальная 1 означает следующую страницу, 0 конец, ! отказ.
# Смещение считает принятые записи, включая каталоги.
viewerlist(sys: Sys, path: string, offset: int): string
{
    if (len path > 0 && path[0] == '@') {
        return viewerranked(sys, path, offset);
    }
    if (!chooserpath(path) || offset < 0 || offset > ViewerMaxOffset) {
        return "!";
    }
    dir := sys->open(path, Sys->OREAD);
    if (dir == nil) {
        return "!";
    }
    (status, info) := sys->fstat(dir);
    if (status < 0 || !(info.mode & Sys->DMDIR)) {
        return "!";
    }
    listing := "";
    count := 0;
    for (batch := 0; batch < ViewerMaxBatches; batch++) {
        (n, entries) := sys->dirread(dir);
        if (n < 0 || n != len entries) {
            break;
        }
        if (n == 0) {
            return "0\n" + listing;
        }
        for (i := 0; i < n; i++) {
            child := viewerentry(entries[i]);
            if (child == "") {
                continue;
            }
            if (count == offset + ViewerPage) {
                return "1\n" + listing;
            }
            if (count >= offset) {
                listing += child + "\n";
            }
            count++;
        }
    }
    return "!";
}


# EN: Read a bounded strict UTF-8 snapshot through the standard file service.
# Prefix success with k. Never borrow an editor draft or modify a file.
# RU: Прочитать ограниченный UTF-8 через штатную службу файлов.
# Префикс k означает успех. Не брать черновик редактора и не менять файл.
viewerread(sys: Sys, files: Idefileops, path: string): string
{
    if (!chooserpath(path) || path == "/" || files == nil) {
        return "!";
    }
    (status, info) := sys->stat(path);
    if (status < 0 || (info.mode & Sys->DMDIR)) {
        return "!";
    }
    if (len path >= 4 && viewerfold(path[len path-4:]) == ".stl") {
        return viewerstl(sys, files, path);
    }
    (result, contents) := files->read(sys, path, ViewerMaxBytes);
    if (result != Idefileops->Ok) {
        return "!";
    }
    return "k" + contents;
}


# EN: Encode the checked bytes in one allocation for the canonical library record.
# RU: Закодировать проверенные байты в одном буфере для записи библиотеки.
librarybase64(bytes: array of byte): string
{
    digits := array of byte "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    result := array[((len bytes+2)/3)*4] of byte;
    out := 0;
    for (i := 0; i < len bytes; i += 3) {
        first := int bytes[i];
        second := 0;
        third := 0;
        if (i+1 < len bytes) {
            second = int bytes[i+1];
        }
        if (i+2 < len bytes) {
            third = int bytes[i+2];
        }
        result[out++] = digits[first >> 2];
        result[out++] = digits[((first & 3) << 4) | (second >> 4)];
        result[out] = byte '=';
        result[out+1] = byte '=';
        if (i+1 < len bytes) {
            result[out] = digits[((second & 15) << 2) | (third >> 6)];
        }
        if (i+2 < len bytes) {
            result[out+1] = digits[third & 63];
        }
        out += 2;
    }
    return string result;
}


# EN: Read one complete ordinary VFS file. Return k and its binary-safe
# payload through the text port or ! on refusal. The file stays unchanged.
# RU: Прочитать обычный файл VFS целиком. Вернуть k с данными в текстовом
# канале или ! при отказе. Содержимое файла не изменяется.
viewerbinary(sys: Sys, files: Idefileops, path: string): string
{
    if (!chooserpath(path) || path == "/" || files == nil) {
        return "!";
    }
    (status, info) := sys->stat(path);
    if (status < 0 || (info.mode & Sys->DMDIR) || info.length > big ViewerBinaryLimit) {
        return "!";
    }
    (result, data) := files->readbytes(sys, path, ViewerBinaryLimit);
    if (result != Idefileops->Ok || len data == 0) {
        return "!";
    }
    return "k" + librarybase64(data);
}


# EN: Read path once through files. An exact little-endian record count
# identifies binary STL even with a solid header. Keep the UTF-8 source
# contract for text and reject NULs, truncated binary and oversized inputs.
# RU: Один раз прочитать path через files. Точное число записей little-endian
# отличает двоичный STL даже с заголовком solid. Для текста сохранить UTF-8,
# отклонить нули, усечённый двоичный файл и превышение размера.
viewerstl(sys: Sys, files: Idefileops, path: string): string
{
    (result, data) := files->readbytes(sys, path, ViewerStlBytes);
    if (result != Idefileops->Ok || len data == 0) {
        return "!";
    }
    if (len data >= 134 && (len data-84)%50 == 0 && data[82] == byte 0 && data[83] == byte 0 &&
        (int data[80] | (int data[81] << 8)) == (len data-84)/50) {
        return "k!STL!" + librarybase64(data);
    }
    if (len data > ViewerMaxBytes) {
        return "!";
    }
    text := string data;
    encoded := array of byte text;
    if (len encoded != len data) {
        return "!";
    }
    for (i := 0; i < len data; i++) {
        if (data[i] == byte 0 || data[i] != encoded[i]) {
            return "!";
        }
    }
    if (len text >= 5 && text[:5] == "!STL!") {
        return "!";
    }
    return "k" + text;
}
