# Copyright (c) 2026 bhgv
# EN: Read the attached player's immutable SWD index without transferring script text to the desktop.
# RU: Прочитать неизменяемый указатель SWD, не передавая исходники заранее.

# EN: Copy path and byte ranges of one exact source bundle for the reader.
# RU: Скопировать пути и байтовые диапазоны одной версии исходников для просмотрщика.
flashcatalog(state, epoch: string): string
{
    source := sys->open(state[:symbolbase(state)] + ".debug-sources", Sys->OREAD);
    if (source == nil) {
        return nil;
    }
    header := "";
    remaining := array[4096] of byte;
    last := byte 0;
    for (used := 0; used < 2097152;) {
        count := sys->read(source, remaining, len remaining);
        if (count <= 0) {
            return nil;
        }
        for (i := 0; i < count; ++i) {
            next := remaining[i];
            if (next >= byte 127 || (next < byte 32 && next != byte '\n')) {
                return nil;
            }
            if (next == byte '\n' && last == byte '\n') {
                return flashcatrows(header + string remaining[:i], epoch, used+i+1);
            }
            last = next;
        }
        header += string remaining[:count];
        used += count;
    }
    return nil;
}

# EN: Resolve workspace aliases and publish exact offsets into the embedded fallback.
# RU: Разрешить имена в рабочей области и выдать точные смещения встроенных исходников.
flashcatrows(header, epoch: string, offset: int): string
{
    (count, rows) := sys->tokenize(header, "\n");
    if (count < 1 || hd rows != epoch) {
        return nil;
    }
    catalog := epoch + "\n";
    for (rows = tl rows; rows != nil; rows = tl rows) {
        (fields, columns) := sys->tokenize(hd rows, " ");
        if (fields != 2 || !decimal(hd tl columns) || big hd tl columns > big 16777216) {
            return nil;
        }
        label := symbolunhex(hd columns);
        size := int hd tl columns;
        if (label == nil || offset > 20971520 - size) {
            return nil;
        }
        path := flashcatalogpath(label);
        catalog += symbolhex(path) + " " + string offset + " " + string size + "\n";
        offset += size;
    }
    return catalog;
}

# EN: Use a canonical workspace filename when available, otherwise retain the authored label.
# RU: Использовать каноническое имя рабочей области либо сохранить авторское имя.
flashcatalogpath(label: string): string
{
    path := flashsourcepath(label);
    if (path != "") {
        return path;
    }
    for (i := 0; i < len label; ++i) {
        if (label[i] == '\\') {
            label[i] = '/';
        }
    }
    if (label != "" && label[0] != '/') {
        label = "/" + label;
    }
    return label;
}
