# Copyright (c) 2026 bhgv
# EN: Resolve copied debugger metadata in the IDE's own VFS.
# RU: Разрешать копии данных отладчика в VFS самой IDE.


# EN: Decode a checked hexadecimal label into a copied UTF-8 string.
# RU: Декодировать проверенную шестнадцатеричную подпись в копию строки UTF-8.
symbolunhex(text: string): string
{
    if (text == "-" || (len text & 1) != 0 || len text > 512) {
        return nil;
    }
    data := array[len text / 2] of byte;
    for (at := 0; at < len data; ++at) {
        value := 0;
        for (digit := 0; digit < 2; ++digit) {
            nibble := symbolnibble(text[at * 2 + digit]);
            if (nibble < 0) {
                return nil;
            }
            value = (value << 4) | nibble;
        }
        if (value < 32 || value == 127) {
            return nil;
        }
        data[at] = byte value;
    }
    return string data;
}


# EN: Convert one wire hex digit or reject it with -1.
# RU: Преобразовать одну hex-цифру протокола либо вернуть -1.
symbolnibble(ch: int): int
{
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return ch - 'a' + 10;
    }
    return -1;
}


# EN: Hex-encode a normalized path without adding separators to the wire.
# RU: Закодировать нормализованный путь без добавления разделителей в протокол.
symbolhex(text: string): string
{
    digits := "0123456789abcdef";
    data := array of byte text;
    encoded := "";
    for (at := 0; at < len data; ++at) {
        value := int data[at];
        encoded[len encoded] = digits[value >> 4];
        encoded[len encoded] = digits[value & 15];
    }
    return encoded;
}


# EN: Return the first character after the last slash, or zero without slashes.
# RU: Вернуть позицию после последней косой черты или ноль при её отсутствии.
symbolbase(path: string): int
{
    for (at := len path; at > 0; --at) {
        if (path[at-1] == '/') {
            return at;
        }
    }
    return 0;
}


# EN: Read one complete ordinary symbol file using VFS file operations, on the
# session owner. Reject an unknown, oversized, short or changing file.
# RU: Прочитать обычный файл символов операциями VFS в задаче сессии.
# Отклонить файл неизвестного размера, слишком большой, неполный или изменившийся.
symbolread(path: string): array of byte
{
    file := sys->open(path, Sys->OREAD);
    if (file == nil) {
        return nil;
    }
    (status, info) := sys->fstat(file);
    if (status < 0 || info.length <= big 0 || info.length > big (4 * 1024 * 1024) ||
        (info.mode & Sys->DMDIR) != 0) {
        return nil;
    }
    data := array[int info.length] of byte;
    if (sys->readn(file, data, len data) != len data) {
        return nil;
    }
    extra := array[1] of byte;
    if (sys->read(file, extra, 1) != 0) {
        return nil;
    }
    return data;
}


# EN: Turn an authored path into a readable IDE document. Relative names are
# resolved adjacent to the selected symbol file or in-memory script.
# RU: Превратить путь из символов в читаемый документ IDE. Относительные имена
# берутся рядом с выбранным файлом символов или скриптом в памяти.
symbolsource(path, anchor: string): string
{
    if (path == "") {
        return nil;
    }
    if (path[0] != '/') {
        path = anchor[:symbolbase(anchor)] + path;
    }
    file := sys->open(path, Sys->OREAD);
    if (file == nil) {
        return nil;
    }
    (status, info) := sys->fstat(file);
    if (status < 0 || (info.mode & Sys->DMDIR) != 0 || info.length > big 65536) {
        return nil;
    }
    canonical := sys->fd2path(file);
    if (canonical != "" && canonical[0] == '/' && len array of byte canonical <= 256) {
        return canonical;
    }
    return nil;
}


# EN: Resolve an exact compiled script's own source in a separate IDE workspace.
# RU: Разрешить собственный исходник скомпилированного скрипта в отдельной рабочей области IDE.
dissymbolsource(path, anchor: string, draft: int): string
{
    if (path == "/__limbo_script_generated") {
        return nil;
    }
    local := symbolsource(path, anchor);
    if (local == nil && path == anchor && len path > 3 && path[len path - 3:] == ".bs") {
        local = symbolsource("/" + path[symbolbase(path):], "/");
    }
    if (local == nil && path != "" && path[0] != '/' && len anchor > 4 && anchor[len anchor - 4:] == ".dis") {
        local = symbolsource("/" + path, "/");
    }
    if (local == nil && draft && path != "" && path[0] == '/' && len array of byte path <= 256) {
        return path;
    }
    return local;
}


# EN: Identify a local run whose source map was compiled from an editor snapshot.
# RU: Определить локальный запуск с картой исходников из снимка редактора.
disdraft(endpoint: ref Endpoint): int
{
    pick route := endpoint.target {
    Dis =>
        return route.localkey != "";
    }
    return 0;
}


# EN: Keep the names even if the IDE cannot read the source. Remote targets
# can expose their sibling .sbl and source under the IDE workspace root.
# RU: Сохранить имена даже без доступа к исходнику. Удалённая VM может
# предоставить соседний .sbl и исходник в корне рабочей области IDE.
dissymbols(endpoint: ref Endpoint, row: string): string
{
    pathhex := disfield(row, "pathhex");
    anchor := symbolunhex(pathhex);
    symbols := disfield(row, "symbols");
    if (symbols == "") {
        pc := disfield(row, "sourcepc");
        if (!decimal(pc) || len pc > 10) {
            return nil;
        }
        (data, name, mapped, count) := dispointdata(endpoint, pathhex);
        if (data == nil) {
            return nil;
        }
        anchor = mapped;
        scripts := load Limboscript Limboscript->PATH;
        if (scripts != nil) {
            symbols = scripts->symbols(data, name, int pc, count);
        }
    }
    (count, parts) := sys->tokenize(symbols, " ");
    if (count != 5) {
        return nil;
    }
    line := hd parts;
    column := hd tl parts;
    path := dissymbolsource(symbolunhex(hd tl tl parts), anchor, disdraft(endpoint));
    encoded := "-";
    if (path != "") {
        encoded = symbolhex(path);
    }
    return line + " " + column + " " + encoded + " " + hd tl tl tl parts + " " + hd tl tl tl tl parts;
}
