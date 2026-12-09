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


# EN: Compile a replacement Dis image; retain the exact failed source if it was supplied in memory.
# RU: Собрать сменный образ Dis. При ошибке сохранить точный исходник, если он передан из памяти.
compiledisreload(compiler: Fircompiler, path: string, data: array of byte,
    edits: list of ref Edit, result: ref Reply): (array of byte, array of byte, string)
{
    includes := disrebuildoverlays(edits, path);
    (status, image, symbols, diagnostic, nil, line, offset, length, file, note) :=
        compiler->compileworkspace(0, data, path, includes);
    if (status == Fircompiler->Ok && image != nil && symbols != nil) {
        return (image, symbols, nil);
    }
    if (file != nil) {
        path = file;
        data = nil;
        for (index := 0; index < len includes; ++index) {
            (name, buffer) := includes[index];
            if (name == file) {
                data = buffer;
                break;
            }
        }
    }
    if (line > 0) {
        if (note == nil) {
            note = diagnostic;
        }
        result.builderror = ref BuildError(path, note, line, offset, length, data);
    }
    return (nil, nil, sys->sprint("%s:%d %s", path, line, diagnostic));
}


# EN: Compile AS2 for one debug unit and report any failure against its captured bytes.
# RU: Собрать AS2 для отладочной единицы и при ошибке вернуть координаты по переданному снимку.
compileasreload(compiler: Fircompiler, path, unit: string, data: array of byte,
    result: ref Reply): (array of byte, string)
{
    (status, actions, nil, diagnostic, nil, line, offset, length, nil, note) :=
        compiler->compile(Fircompiler->AS2, Fircompiler->DebugActions, 0, data, unit);
    if (status == Fircompiler->Ok) {
        return (actions, nil);
    }
    if (line > 0) {
        if (note == nil) {
            note = diagnostic;
        }
        result.builderror = ref BuildError(path, note, line, offset, length, data);
    }
    return (nil, sys->sprint("%s:%d %s", path, line, diagnostic));
}
