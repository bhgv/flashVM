# Copyright (c) 2026 bhgv
# EN: Import immutable help projects into new writable workspace directories.
# RU: Импортировать неизменяемые проекты справки в новые редактируемые каталоги.


# EN: Accept only a generated example identifier, never a path.
# RU: Принять только сгенерированный идентификатор, а не путь.
helpkey(key: string): int
{
    if (len key != 32 || key[:4] != "edit") {
        return 0;
    }
    for (i := 4; i < len key; i++) {
        c := key[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) {
            return 0;
        }
    }
    return 1;
}


# EN: Validate an archive-relative file path, rejecting traversal and empty components.
# RU: Проверить относительный путь архива, запретить переходы и пустые компоненты.
helpmember(path: string): int
{
    if (path == "" || len path > 512) {
        return 0;
    }
    first := 0;
    for (i := 0; i <= len path; i++) {
        if (i == len path || path[i] == '/') {
            if (i == first || path[first] == '.') {
                return 0;
            }
            first = i + 1;
        } else {
            c := path[i];
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.')) {
                return 0;
            }
        }
    }
    return 1;
}


# EN: Reserve a new writable directory; existing projects are never overwritten.
# RU: Зарезервировать новый каталог, никогда не перезаписывая существующие проекты.
helpworkdir(sys: Sys, key: string): string
{
    for (i := 1; i <= 1024; i++) {
        path := "/HelpExample-" + key + "-" + string i;
        (status, nil) := sys->stat(path);
        if (status >= 0) {
            continue;
        }
        directory := sys->create(path, Sys->OREAD, Sys->DMDIR | 8r777);
        if (directory != nil) {
            return path;
        }
        return "";
    }
    return "";
}


# EN: Make parents under the newly reserved directory only, respecting nested packages.
# RU: Создать родителей только внутри нового каталога, сохраняя вложенные пакеты.
helpparents(sys: Sys, root, name: string): int
{
    for (i := 0; i < len name; i++) {
        if (name[i] == '/') {
            path := root + "/" + name[:i];
            (status, info) := sys->stat(path);
            if (status < 0) {
                if (sys->create(path, Sys->OREAD, Sys->DMDIR | 8r777) == nil) {
                    return 0;
                }
            } else if (!(info.mode & Sys->DMDIR)) {
                return 0;
            }
        }
    }
    return 1;
}


# EN: Admit only editable sources into editor windows; all other members stay on disk.
# RU: Открывать в редакторах только исходники; остальные файлы оставить на диске.
helpeditable(name: string): int
{
    ext := domains->suffix(name);
    return ext == ".as" || ext == ".as1" || ext == ".as2" || ext == ".as3" ||
        ext == ".b" || ext == ".m" || ext == ".bs" || ext == ".swlp";
}


# EN: Read and validate all members before creating the project. Each write is
# exclusive and confined to the new workspace directory. Return root or error.
# RU: До создания проекта проверить все файлы. Записи эксклюзивны и ограничены
# новым каталогом. Вернуть корень или ошибку.
copyhelpproject(desktop: ref DesktopState, key, prefix: string, names: list of string): (string, string)
{
    count := len names;
    if (count < 2 || count > 1024 || !helpeditable(hd names)) {
        return ("", "Invalid help project manifest.");
    }
    payload := array[count] of (string, array of byte);
    total := 0;
    index := 0;
    for (rows := names; rows != nil; rows = tl rows) {
        name := hd rows;
        if (!helpmember(name)) {
            return ("", "Invalid help project member.");
        }
        for (prior := 0; prior < index; prior++) {
            (previous, nil) := payload[prior];
            if (previous == name) {
                return ("", "Duplicate help project member.");
            }
        }
        asset := prefix + "/" + name;
        (found, info) := desktop.sys->stat(asset);
        if (found < 0 || (info.mode & Sys->DMDIR) || info.length < big 0 ||
            info.length > big Idefileops->MaxBytes || info.length > big (33554432 - total)) {
            return ("", "Invalid help project member size: " + name);
        }
        limit := int info.length;
        if (limit == 0) {
            limit = 1;
        }
        (status, data) := desktop.files->readbytes(desktop.sys, asset, limit);
        if (status != Idefileops->Ok || len data != int info.length) {
            return ("", "Cannot read complete help project: " + name);
        }
        total += len data;
        payload[index++] = (name, data);
    }
    root := helpworkdir(desktop.sys, key);
    if (root == "") {
        return ("", "Cannot create a new help project directory.");
    }
    for (i := 0; i < count; i++) {
        (name, data) := payload[i];
        if (!helpparents(desktop.sys, root, name) ||
            desktop.files->writebytes(desktop.sys, root + "/" + name, data, 1) != Idefileops->Ok) {
            return ("", "Incomplete project left at " + root + ": " + name);
        }
    }
    return (root, "");
}


# EN: Open the manifest entry, then as many sibling source editors as fit. The
# full directory is always available via ordinary file browsing. Save entry and
# member identities to keep subsequent Build actions on the same project.
# RU: Открыть точку входа и доступное число соседних редакторов. Полный каталог
# доступен через обычный файловый диалог. Запомнить вход и файлы для сборки.
openhelpproject(desktop: ref DesktopState, key: string): int
{
    if (!helpkey(key)) {
        return 0;
    }
    prefix := "/ide-assets/help/example-source/examples/edit/project/" + key;
    (status, manifest) := desktop.files->read(desktop.sys, prefix + ".tsv", Idefileops->MaxBytes);
    if (status != Idefileops->Ok) {
        return 0;
    }
    (count, names) := desktop.sys->tokenize(manifest, "\n");
    if (count < 2) {
        objectnote(desktop, "Invalid help project manifest.", 0);
        return 1;
    }
    (root, problem) := copyhelpproject(desktop, key, prefix, names);
    if (root == "") {
        objectnote(desktop, problem, 0);
        return 1;
    }
    entrypath := root + "/" + hd names;
    problem = activateworkspacefile(desktop, entrypath, 0);
    if (problem != "") {
        objectnote(desktop, root + ": " + problem, 0);
        return 1;
    }
    entry := desktop.active;
    paths: list of string;
    for (rows := names; rows != nil; rows = tl rows) {
        path := root + "/" + hd rows;
        paths = path :: paths;
        if (path != entrypath && helpeditable(path)) {
            problem = activateworkspacefile(desktop, path, 0);
        }
    }
    if (desktop.active != entry) {
        panefocuslost(desktop.windows[desktop.active-1], desktop.panes, desktop.codec);
        desktop.active = entry;
    }
    desktop.projecttabstamp++;
    # Entry and members are known even before the first successful compiler run.
    desktop.projecttabs[entry-1] = ref ProjectTabs(desktop.windows[entry-1], entrypath, paths, 0, desktop.projecttabstamp);
    desktop.buildsource = entry;
    desktop.buildinclude = "";
    desktop.control = 0;
    desktop.shift = 0;
    return 1;
}
