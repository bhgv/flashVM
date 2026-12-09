# Copyright (c) 2026 bhgv
# EN: Read rebuild inputs from accepted editor snapshots or the workspace VFS.
# RU: Читать входы пересборки из принятых снимков редактора либо VFS проекта.


# EN: Return a bounded exact buffer, preferring the revision applied for this session.
# RU: Вернуть точный буфер в пределах лимита, предпочитая применённую ревизию.
rebuildsource(files: Idefileops, path: string, limit: int, edits: list of ref Edit): (int, array of byte)
{
    for (; edits != nil; edits = tl edits) {
        edit := hd edits;
        if (edit.path == path && edit.buffered) {
            data := array of byte edit.after;
            if (len data > limit) {
                return (Idefileops->TooLarge, nil);
            }
            return (Idefileops->Ok, data);
        }
    }
    return files->readbytes(sys, path, limit);
}


# EN: Relocate a point from the admitted old source into the exact rebuild input.
# RU: Перенести точку из прежнего снимка в точный исходник пересборки.
reloadline(edits: list of ref Edit, files: Idefileops, path: string, line: int): int
{
    for (; edits != nil && (hd edits).path != path; edits = tl edits) {
    }
    if (edits == nil || line <= 0) {
        return line;
    }
    (status, data) := rebuildsource(files, path, Fircompiler->MaxWorkspaceSource, edits);
    if (status != Idefileops->Ok) {
        return 0;
    }
    return reloadtextline((hd edits).before, string data, line);
}


# EN: Preserve all applied includes alongside the primary Limbo source.
# RU: Сохранить применённые include рядом с основным исходником Limbo.
disrebuildoverlays(edits: list of ref Edit, entry: string): array of (string, array of byte)
{
    includes := array[len edits] of (string, array of byte);
    index := 0;
    for (; edits != nil; edits = tl edits) {
        file := hd edits;
        if (file.buffered && file.path != entry) {
            includes[index++] = (file.path, array of byte file.after);
        }
    }
    return includes[:index];
}
