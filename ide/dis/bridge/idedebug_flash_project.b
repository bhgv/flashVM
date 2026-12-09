# Copyright (c) 2026 bhgv
# EN: Compile workspace scripts into a complete, explicitly supplied Flash scene.
# RU: Собирать файлы рабочей области в явно заданную сцену Flash.

# EN: Resolve one scene plan with A @unit placeholders. Compile each listed
# source once. Return its compiled SWF/SWD pair, the used workspace paths or an error.
# RU: Заполнить план сцены с A @unit. Собрать каждый файл один раз, включить
# его точный текст в SWD и вернуть пару образов, пути или ошибку.
buildflashscene(tools: Fircompiler, files: Idefileops, path, manifest: string, edits: list of ref Edit):
    (array of byte, list of string, string)
{
    (status, recipe) := files->readbytes(sys, path, Idefileops->MaxBytes);
    if (status != Idefileops->Ok) {
        return (nil, nil, "Could not read the Flash scene plan.");
    }
    manifest = symbolsource(manifest, "/");
    (mapstatus, mapping) := files->readbytes(sys, manifest, Fircompiler->MaxWorkspaceSource);
    if (mapstatus != Idefileops->Ok) {
        return (nil, nil, "Could not read the Flash scene script list.");
    }
    sources := array[4096] of string;
    (nil, rows) := sys->tokenize(string mapping, "\n");
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        (fields, words) := sys->tokenize(row, " \t\r");
        if (!fields) {
            continue;
        }
        if (fields != 2 || !decimal(hd words)) {
            return (nil, nil, "Use a source unit and path on each line of the Flash script list.");
        }
        unit := int hd words;
        if (unit <= 0 || unit >= len sources || sources[unit] != nil) {
            return (nil, nil, "Invalid or duplicate Flash scene source unit: " + hd words);
        }
        source := symbolsource(hd tl words, manifest);
        if (source == nil) {
            return (nil, nil, "Could not resolve Flash scene source: " + hd tl words);
        }
        sources[unit] = source;
    }
    actions := array[len sources] of string;
    headers, used: list of string;
    plan: list of string;
    previous := "";
    (nil, tokens) := sys->tokenize(string recipe, " \t\r\n");
    if (tokens == nil || hd tokens != "SWLP1") {
        return (nil, nil, "Expected an SWLP1 scene plan.");
    }
    for (; tokens != nil; tokens = tl tokens) {
        word := hd tokens;
        original := word;
        if (word[0] == '@') {
            if (previous != "A" || !decimal(word[1:])) {
                return (nil, nil, "Use @unit only as an A record's action operand.");
            }
            unit := int word[1:];
            if (unit <= 0 || unit >= len sources || sources[unit] == nil) {
                return (nil, nil, "Unknown Flash scene source unit: " + word);
            }
            if (actions[unit] == nil) {
                source := sources[unit];
                (status, text) := rebuildsource(files, source, Fircompiler->MaxFrameSource, edits);
                if (status != Idefileops->Ok) {
                    return (nil, nil, "Could not read Flash scene source: " + source);
                }
                (compiled, bytecode, nil, diagnostic, nil, line, nil, nil, nil, nil) :=
                    tools->compile(Fircompiler->AS2, Fircompiler->DebugActions, 0, text, string unit);
                if (compiled != Fircompiler->Ok) {
                    return (nil, nil, sys->sprint("%s:%d %s", source, line, diagnostic));
                }
                actions[unit] = reloadhex(bytecode);
                used = source :: used;
                headers = (string unit + " " + reloadhex(text) + " " + symbolhex(source) + "\n") :: headers;
            }
            word = actions[unit];
        }
        plan = word :: plan;
        previous = original;
    }
    if (headers == nil) {
        return (nil, nil, "The scene plan has no mapped Flash scripts.");
    }
    # EN: Join once after substitutions. / RU: Соединить один раз после подстановок.
    forward: list of string;
    for (; plan != nil; plan = tl plan) {
        forward = hd plan :: forward;
    }
    # EN: Prepend the source table to the plan in one byte array.
    # RU: Поместить таблицу исходников перед планом в один массив байтов.
    complete := array[len forward * 2 + len headers + 1] of string;
    index := 0;
    for (; headers != nil; headers = tl headers) {
        complete[index++] = hd headers;
    }
    complete[index++] = "\n";
    for (; forward != nil; forward = tl forward) {
        complete[index++] = hd forward;
        complete[index++] = " ";
    }
    length := 0;
    for (i := 0; i < len complete; ++i) {
        length += len complete[i];
        if (length > Fircompiler->MaxScenePlan) {
            return (nil, nil, "The compiled Flash scene exceeds the linker size limit.");
        }
    }
    input := array[length] of byte;
    offset := 0;
    for (i = 0; i < len complete; ++i) {
        part := array of byte complete[i];
        input[offset:] = part;
        offset += len part;
    }
    (bundle, diagnostic) := tools->scene(input, Fircompiler->SceneDebug);
    return (bundle, used, diagnostic);
}


# EN: Count the path (including its NUL) and pair for one FVP1 record.
# RU: Записать длины пути с NUL и пары SWF/SWD для одной записи FVP1.
flashprojectheader(path: array of byte, pair: int): array of byte
{
    header := array[8 + len path] of byte;
    for (i := 0; i < 4; ++i) {
        shift := 24 - i * 8;
        header[i] = byte (len path >> shift);
        header[i+4] = byte (pair >> shift);
    }
    if (len path) {
        header[8:] = path;
    }
    return header;
}


# EN: Compile all declared movies before returning a single replacement upload.
# An edit must occur in a script actually referenced by a configured scene.
# RU: Собрать все объявленные фильмы перед единой загрузкой. Правки должны
# принадлежать скриптам, которые используются в настроенных сценах.
buildflashproject(tools: Fircompiler, files: Idefileops, path, manifest: string,
    rows: list of string, edits: list of ref Edit): (array of byte, string)
{
    (root, used, diagnostic) := buildflashscene(tools, files, path, manifest, edits);
    if (root == nil) {
        return (nil, diagnostic);
    }
    segments := root :: flashprojectheader(nil, len root) :: (array of byte "FVP1") :: nil;
    extent := len root + 12;
    paths: list of string;
    for (; rows != nil; rows = tl rows) {
        (count, words) := sys->tokenize(hd rows, " \t\r");
        if (!count) {
            continue;
        }
        if (count != 4 || hd words != "movie" || (hd tl words)[0] != '/' || len paths == 8) {
            return (nil, "Use up to eight movie /asset.swf /scene.swlp /scripts.txt rows after flash-scene.");
        }
        asset := hd tl words;
        for (prior := paths; prior != nil; prior = tl prior) {
            if (hd prior == asset) {
                return (nil, "Duplicate Flash movie path: " + asset);
            }
        }
        (pair, sources, error) := buildflashscene(tools, files, hd tl tl words, hd tl tl tl words, edits);
        if (pair == nil) {
            return (nil, asset + ": " + error);
        }
        for (; sources != nil; sources = tl sources) {
            used = hd sources :: used;
        }
        name := array of byte asset;
        if (len name > 1025) {
            return (nil, "Flash movie path is too long: " + asset);
        }
        terminated := array[len name + 1] of {* => byte 0};
        terminated[0:] = name;
        header := flashprojectheader(terminated, len pair);
        extent += len header + len pair;
        if (extent > 64*1024*1024) {
            return (nil, "The Flash project exceeds the playback upload limit.");
        }
        paths = asset :: paths;
        segments = pair :: header :: segments;
    }
    for (; edits != nil; edits = tl edits) {
        for (source := used; source != nil && hd source != (hd edits).path; source = tl source) {
        }
        if (source == nil) {
            return (nil, "The Flash project does not reference the edited file " + (hd edits).path);
        }
    }
    if (paths == nil) {
        return (root, nil);
    }
    bundle := array[extent] of byte;
    for (; segments != nil; segments = tl segments) {
        part := hd segments;
        extent -= len part;
        bundle[extent:] = part;
    }
    return (bundle, nil);
}


# EN: Read both selected ordinary files from the IDE VFS and stage an additive
# SWD attach on the current catalog generation. Only the matched owner commits.
# RU: Прочитать выбранные файлы в VFS IDE и подготовить подключение SWD к
# текущему поколению каталога. Фиксацию выполняет соответствующий владелец.
flashsymbols(state, point: string): int
{
    (count, paths) := sys->tokenize(point, "\t");
    if (count != 2 || (hd paths)[0] != '/' || (hd tl paths)[0] != '/') {
        return Invalid;
    }
    files := load Idefileops Idefileops->PATH;
    if (files == nil) {
        return Unsupported;
    }
    (swfstatus, swf) := files->readbytes(sys, hd paths, Idefileops->MaxBytes);
    (swdstatus, swd) := files->readbytes(sys, hd tl paths, Idefileops->MaxBytes);
    if (swfstatus != Idefileops->Ok || swdstatus != Idefileops->Ok || len swf < 8 || len swd < 8) {
        return Refused;
    }
    epoch := flashfield(flashrows(state), "debug.image=");
    if (!decimal(epoch) || !flashcommand(state, "symbols-begin " + epoch + " " + string (len swf + len swd))) {
        return Refused;
    }
    position := 0;
    for (parts := swf :: swd :: nil; parts != nil; parts = tl parts) {
        data := hd parts;
        for (start := 0; start < len data;) {
            end := start + 768;
            if (end > len data) {
                end = len data;
            }
            if (!flashcommand(state, "symbols-bytes " + epoch + " " + string position + " " + reloadhex(data[start:end]))) {
                return Refused;
            }
            position += end - start;
            start = end;
        }
    }
    if (!flashcommand(state, "symbols-commit " + epoch + " " + string len swf)) {
        return Refused;
    }
    return Ok;
}
