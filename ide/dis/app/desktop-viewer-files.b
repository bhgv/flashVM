# Copyright (c) 2026 bhgv
# EN: Read-only workspace file pages and UTF-8 models for the AS3 viewer.
# RU: Чтение страниц каталога и моделей UTF-8 для просмотрщика AS3.

include "filebytes.m";
include "dirrank.m";

ViewerUtf8Part: con 524288; # EN/RU: Target bytes per validated record / цель в байтах для записи.
ViewerPage: con 10; # Entries visible at once / Записей на странице.
ViewerMaxOffset: con 65536; # Directory cursor bound in entries / Предел смещения в записях.
ViewerMaxBatches: con 1024; # Bounded directory read attempts / Число порций чтения каталога.
# EN: Largest byte count whose padded Base64 plus k!STL! fits a signed string.
# RU: Учитываем дополнение Base64 и k!STL! в знаковой длине строки.
ViewerBase64Bytes: con ((2147483647 - 6) / 4) * 3;


# EN: Preserve exact visible names. Newlines and control characters cannot
# occupy the line-delimited transport; directories end in a slash.
# RU: Сохранять точные имена. Переводы строк и управляющие символы
# исключаются из построчного протокола; каталог заканчивается косой чертой.
viewerentry(entry: Sys->Dir): string
{
    name := entry.name;
    if (name == "" || name == "." || name == ".." || (len name > 63 && len array of byte name > 255)) {
        return "";
    }
    for (i := 0; i < len name; i++) {
        if (name[i] < ' ' || name[i] == '/') {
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
    if (len path > 0 && (path[0] == '@' || path[0] == '=')) {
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


# EN: Split a validated UTF-8 snapshot before the next complete scalar.
# Avoid signed overflow in first + size for a final short fragment.
# RU: Разделить проверенный UTF-8 между символами. Исключить переполнение
# суммы позиции и размера в последней порции.
viewerutf8end(bytes: array of byte, first: int): int
{
    if (len bytes - first <= ViewerUtf8Part) {
        return len bytes;
    }
    last := first + ViewerUtf8Part;
    while ((int bytes[last] & 16rc0) == 16r80) {
        last--;
    }
    return last;
}


# EN: Validate a private VFS snapshot before exposing any text record.
# Keep the normal reply path for small inputs, STL and portable runtimes.
# RU: Проверить весь частный снимок VFS до выдачи первой записи. Для малых
# файлов, STL и переносимой ВМ использовать обычный ответ.
viewersnapshot(sys: Sys, files: Idefileops, path: string): (string, array of byte)
{
    if (files == nil || !chooserpath(path) || path == "/") {
        return ("!", nil);
    }
    (status, info) := sys->stat(path);
    if (status < 0 || (info.mode & Sys->DMDIR)) {
        return ("!", nil);
    }
    if (len path >= 4 && viewerfold(path[len path-4:]) == ".stl") {
        return (viewerstl(sys, files, path), nil);
    }
    if (info.length > big ViewerUtf8Part) {
        blocks := load Filebytes Filebytes->PATH;
        if (blocks != nil) {
            (code, bytes) := files->readbytes(sys, path, Idefileops->WholeFile);
            if (code != Idefileops->Ok || blocks->utf8(bytes) != 1) {
                return ("!", nil);
            }
            return ("k", bytes);
        }
    }
    (result, contents) := files->read(sys, path, Idefileops->WholeFile);
    if (result != Idefileops->Ok) {
        return ("!", nil);
    }
    return ("k" + contents, nil);
}


# EN: Return one complete string for local callers with no named reply lane.
# RU: Вернуть строку целиком для локальных вызовов без канала ответа.
viewerread(sys: Sys, files: Idefileops, path: string): string
{
    (reply, bytes) := viewersnapshot(sys, files, path);
    if (len bytes) {
        return reply + string bytes;
    }
    return reply;
}


# EN: Encode the checked bytes in one allocation for the canonical library record.
# RU: Закодировать проверенные байты в одном буфере для записи библиотеки.
librarybase64(bytes: array of byte): string
{
    digits := array of byte "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    result := array[((len bytes+2)/3)*4] of byte;
    out := 0;
    i := 0;
    if (len bytes >= Filebytes->Block) {
        blocks := load Filebytes Filebytes->PATH;
        while (blocks != nil && i < len bytes) {
            count := len bytes - i;
            if (count > Filebytes->Block) {
                count = Filebytes->Block;
            }
            size := ((count+2)/3)*4;
            if (blocks->encode64(bytes[i:i+count], result[out:out+size]) != size) {
                break;
            }
            i += count;
            out += size;
        }
    }
    # EN: Full blocks end on triple boundaries, so Limbo can finish any remaining tail.
    # RU: Граница полного блока кратна трём, поэтому остаток можно обработать в Limbo.
    for (; i < len bytes; i += 3) {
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
    if (status < 0 || (info.mode & Sys->DMDIR) || info.length > big ViewerBase64Bytes) {
        return "!";
    }
    (result, data) := files->readbytes(sys, path, ViewerBase64Bytes);
    if (result != Idefileops->Ok || len data == 0) {
        return "!";
    }
    return "k" + librarybase64(data);
}


# EN: Read path once through files. An exact little-endian record count
# identifies binary STL even with a solid header. Keep the UTF-8 source
# contract for text and reject NULs, truncated binary.
# RU: Один раз прочитать path через files. Точное число записей little-endian
# отличает двоичный STL даже с заголовком solid. Для текста сохранить UTF-8,
# отклонить нули, усечённый двоичный файл.
viewerstl(sys: Sys, files: Idefileops, path: string): string
{
    (result, data) := files->readbytes(sys, path, Idefileops->WholeFile);
    if (result != Idefileops->Ok || len data == 0) {
        return "!";
    }
    if (len data >= 134 && (len data-84)%50 == 0 && (int data[80] | (int data[81] << 8) |
        (int data[82] << 16) | (int data[83] << 24)) == (len data-84)/50) {
        if (len data > ViewerBase64Bytes) {
            return "!";
        }
        return "k!STL!" + librarybase64(data);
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
