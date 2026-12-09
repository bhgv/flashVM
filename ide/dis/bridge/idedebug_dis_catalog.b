# Copyright (c) 2026 bhgv
# EN: Resolve copied module metadata and declared sidecars into debugger source tabs.
# RU: Разрешать метаданные модулей и объявленные карты во вкладки исходников отладчика.


# EN: Keep exact runtime coordinates apart from the IDE's local source paths.
# RU: Хранить точные координаты цели отдельно от локальных путей IDE.
DisImage: adt
{
    path: string;           # Hex of the exact native module path.
    name: string;           # Authored implements name.
    instructions: int;      # Expected original Dis instruction count.
    index: int;             # Positive native catalog index, zero for declared images.
    revision: string;       # Native symbol byte revision.
    size: int;              # Embedded symbol stream extent, zero for sidecars.
    anchor: string;         # Source paths resolve from this IDE path.
    sidecar: string;        # IDE file containing the map, if available.
    files: list of string;  # Canonical readable source paths in file-table order.
    symbols: array of byte; # Cached embedded map following an explicit lookup.
};


# EN: Find an image by the runtime's exact path spelling.
# RU: Найти образ по точному пути целевой VM.
disimage(images: list of ref DisImage, path: string): ref DisImage
{
    for (; images != nil; images = tl images) {
        if ((hd images).path == path) {
            return hd images;
        }
    }
    return nil;
}


# EN: Resolve the known module's adjacent map or its basename in the shared IDE workspace.
# RU: Найти карту рядом с известным модулем либо по имени в рабочей области IDE.
dissidecar(path: string): (string, array of byte)
{
    if (len path < 5 || path[len path - 4:] != ".dis") {
        return (nil, nil);
    }
    path = path[:len path - 4] + ".sbl";
    data := symbolread(path);
    if (data == nil) {
        path = "/" + path[symbolbase(path):];
        data = symbolread(path);
    }
    return (path, data);
}


# EN: Return only source files reachable via the IDE's own VFS capabilities.
# RU: Вернуть исходники, доступные через собственные разрешения VFS IDE.
discatalogfiles(rows: list of string, anchor: string, draft: int): list of string
{
    files: list of string;
    for (; rows != nil; rows = tl rows) {
        path := dissymbolsource(symbolunhex(hd rows), anchor, draft);
        if (path != nil) {
            files = path :: files;
        }
    }
    ordered: list of string;
    for (; files != nil; files = tl files) {
        ordered = hd files :: ordered;
    }
    return ordered;
}


# EN: Add a copied catalog entry, consulting the exact matching local sidecar when present.
# RU: Добавить копию записи каталога, проверив соответствие локальной карты модулю.
discatalogimage(scripts: Limboscript, row: string, index, draft: int): ref DisImage
{
    pathhex := disfield(row, "pathhex");
    path := symbolunhex(pathhex);
    name := symbolunhex(disfield(row, "namehex"));
    instructions := int disfield(row, "instructions");
    if (path == nil || name == nil || instructions <= 0) {
        return nil;
    }
    size := int disfield(row, "size");
    revision := disfield(row, "revision");
    (nil, files) := sys->tokenize(disfield(row, "files"), ";");
    if (files != nil || size > 0) {
        return ref DisImage(pathhex, name, instructions, index, revision, size, path, nil,
            discatalogfiles(files, path, draft), nil);
    }
    (anchor, bytes) := dissidecar(path);
    names: list of string;
    if (bytes != nil) {
        (nil, files) := sys->tokenize(scripts->sources(bytes, name, instructions), ";");
        if (files != nil) {
            names = discatalogfiles(tl files, anchor, draft);
            return ref DisImage(pathhex, name, instructions, index, revision, 0, anchor, anchor, names, nil);
        }
    }
    return ref DisImage(pathhex, name, instructions, index, revision, 0, nil, nil, nil, nil);
}


# EN: Read explicitly declared unloaded modules. Relative target names use the launch module's directory.
# RU: Прочитать объявленные незагруженные модули. Относительные пути цели считаются от каталога запуска.
discatalogdeclared(scripts: Limboscript, images: list of ref DisImage, root: string): list of ref DisImage
{
    manifest := symbolread("/.flashvm-dis-modules");
    if (manifest == nil || len manifest > 32768) {
        return images;
    }
    (nil, rows) := sys->tokenize(string manifest, "\n\r");
    for (; rows != nil && len images < 64; rows = tl rows) {
        (count, paths) := sys->tokenize(hd rows, "\t");
        if (count != 2 || (hd paths)[0] == '#') {
            continue;
        }
        target := hd paths;
        if (target[0] != '/') {
            target = root[:symbolbase(root)] + target;
        }
        if (len target < 5 || len array of byte target > 255 || target[len target - 4:] != ".dis") {
            continue;
        }
        path := symbolhex(target);
        actual := disimage(images, path);
        if (actual != nil && actual.sidecar != nil) {
            continue;
        }
        sidecar := hd tl paths;
        data := symbolread(sidecar);
        if (data == nil) {
            continue;
        }
        name: string;
        instructions := 0;
        if (actual != nil) {
            name = actual.name;
            instructions = actual.instructions;
        }
        (nil, files) := sys->tokenize(scripts->sources(data, name, instructions), ";");
        if (files == nil) {
            continue;
        }
        (n, header) := sys->tokenize(hd files, " ");
        if (n != 2 || !decimal(hd tl header)) {
            continue;
        }
        names := discatalogfiles(tl files, sidecar, 0);
        if (actual != nil) {
            actual.sidecar = sidecar;
            actual.anchor = sidecar;
            actual.files = names;
        } else {
            images = ref DisImage(path, symbolunhex(hd header), int hd tl header, 0, nil, 0, sidecar, sidecar,
                names, nil) :: images;
        }
    }
    return images;
}


# EN: Publish a single ordered source index after all entries match the advertised revision.
# RU: Опубликовать единый список исходников после проверки версии всех записей.
discatalog(endpoint: ref Endpoint, commands, results: ref Sys->FD, version: string): string
{
    if (!decimal(version) || endpoint.discatalogrev == version) {
        return nil;
    }
    scripts := load Limboscript Limboscript->PATH;
    summary := disrpc(endpoint, commands, results, "catalog 0");
    if (scripts == nil || disfield(summary, "ok") != "true" || disfield(summary, "version") != version) {
        return nil;
    }
    count := int disfield(summary, "count");
    if (count < 0 || count > 64) {
        return nil;
    }
    images: list of ref DisImage;
    root: string;
    for (index := count; index > 0; --index) {
        row := disrpc(endpoint, commands, results, "catalog " + string index);
        if (disfield(row, "ok") != "true") {
            return nil;
        }
        image := discatalogimage(scripts, row, index, disdraft(endpoint));
        if (image != nil) {
            images = image :: images;
            root = symbolunhex(image.path);
        }
    }
    if (disfield(disrpc(endpoint, commands, results, "catalog 0"), "version") != version) {
        return nil;
    }
    endpoint.disimages = images;
    if (!disdraft(endpoint)) {
        endpoint.disimages = discatalogdeclared(scripts, images, root);
    }
    endpoint.discatalogrev = version;
    endpoint.disrootimage = symbolhex(root);
    text := "dis:" + string endpoint.disgeneration + ":" + version + "\n";
    first := disimage(endpoint.disimages, endpoint.disrootimage);
    if (first != nil) {
        text += discatalogrows(first.files, 65536 - len text);
    }
    for (entry := endpoint.disimages; entry != nil && len text < 65536; entry = tl entry) {
        if (hd entry == first) {
            continue;
        }
        text += discatalogrows((hd entry).files, 65536 - len text);
    }
    return text;
}


# EN: Encode complete source rows within the view's remaining budget.
# RU: Закодировать полные строки исходников в оставшийся лимит представления.
discatalogrows(files: list of string, remaining: int): string
{
    out := "";
    for (; files != nil; files = tl files) {
        row := symbolhex(hd files) + "\n";
        if (len row > remaining - len out) {
            break;
        }
        out += row;
    }
    return out;
}


# EN: Read a local sidecar or the exact revision of a compiled script's embedded map.
# RU: Прочитать локальную карту либо точную версию карты скомпилированного скрипта.
disimagebytes(endpoint: ref Endpoint, image: ref DisImage): array of byte
{
    if (image.sidecar != nil) {
        return symbolread(image.sidecar);
    }
    if (image.symbols != nil || image.size <= 0 || image.size > 4 * 1024 * 1024) {
        return image.symbols;
    }
    pick route := endpoint.target {
    Dis =>
        data := array[image.size] of byte;
        prefix := "catalog-sbl " + string image.index + " " + image.revision + " ";
        for (at := 0; at < len data;) {
            row := disrpc(endpoint, route.commands, route.results, prefix + string at);
            hex := disfield(row, "hex");
            if (disfield(row, "ok") != "true" || disfield(row, "offset") != string at ||
                !discopyhex(data, at, hex)) {
                return nil;
            }
            at += len hex / 2;
        }
        image.symbols = data;
    }
    return image.symbols;
}


# EN: Copy complete hex pairs into the caller's bounded buffer without Unicode conversion.
# RU: Скопировать полные hex-пары в ограниченный буфер без преобразования Unicode.
discopyhex(data: array of byte, offset: int, hex: string): int
{
    if (len hex == 0 || (len hex & 1) != 0 || len hex / 2 > len data - offset) {
        return 0;
    }
    for (i := 0; i < len hex; i += 2) {
        hi := symbolnibble(hex[i]);
        lo := symbolnibble(hex[i+1]);
        if (hi < 0 || lo < 0) {
            return 0;
        }
        data[offset + i / 2] = byte ((hi << 4) | lo);
    }
    return 1;
}
