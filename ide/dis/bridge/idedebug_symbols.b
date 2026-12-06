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
            ch := text[at * 2 + digit];
            if (ch >= '0' && ch <= '9') {
                value = value * 16 + ch - '0';
            } else if (ch >= 'a' && ch <= 'f') {
                value = value * 16 + ch - 'a' + 10;
            } else {
                return nil;
            }
        }
        if (value < 32 || value == 127) {
            return nil;
        }
        data[at] = byte value;
    }
    return string data;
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


# EN: Keep the names even if the IDE cannot read the source. Remote targets
# can expose their sibling .sbl and source under the IDE workspace root.
# RU: Сохранить имена даже без доступа к исходнику. Удалённая VM может
# предоставить соседний .sbl и исходник в корне рабочей области IDE.
dissymbols(row: string): string
{
    anchor := symbolunhex(disfield(row, "pathhex"));
    symbols := disfield(row, "symbols");
    if (symbols == "") {
        name := symbolunhex(disfield(row, "namehex"));
        pc := disfield(row, "sourcepc");
        count := disfield(row, "instructions");
        if (name == "" || !decimal(pc) || len pc > 10 || !decimal(count) || len count > 10 ||
            len anchor < 5 || anchor[len anchor-4:] != ".dis" || (int disfield(row, "flags") & 6) != 0) {
            return nil;
        }
        anchor = anchor[:len anchor-4] + ".sbl";
        data := symbolread(anchor);
        if (data == nil) {
            workspace := "/" + anchor[symbolbase(anchor):];
            if (workspace != anchor) {
                data = symbolread(workspace);
                anchor = workspace;
            }
        }
        if (data == nil) {
            return nil;
        }
        scripts := load Limboscript Limboscript->PATH;
        if (scripts != nil) {
            symbols = scripts->symbols(data, name, int pc, int count);
        }
    }
    (count, parts) := sys->tokenize(symbols, " ");
    if (count != 5) {
        return nil;
    }
    line := hd parts;
    column := hd tl parts;
    path := symbolsource(symbolunhex(hd tl tl parts), anchor);
    encoded := "-";
    if (path != "") {
        encoded = symbolhex(path);
    }
    return line + " " + column + " " + encoded + " " + hd tl tl tl parts + " " + hd tl tl tl tl parts;
}
