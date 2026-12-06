# Copyright (c) 2026 bhgv
# EN: Apply file chooser edits in the workspace namespace of the desktop.
# RU: Выполнять изменения файлового диалога в пространстве имён рабочего стола.


# EN: Check absolute workspace paths and single-component replacement names.
# RU: Проверить абсолютные пути рабочего каталога и простые имена замены.
choosername(name: string): int
{
    if (name == "" || name == "." || name == ".." || len array of byte name > 255) {
        return 0;
    }
    for (index := 0; index < len name; index++) {
        if (name[index] == '/' || name[index] == 0) {
            return 0;
        }
    }
    return 1;
}


# EN: Return the containing directory of a checked absolute non-root path.
# RU: Вернуть содержащий каталог проверенного абсолютного некорневого пути.
chooserdir(path: string): string
{
    for (index := len path - 1; index > 0; index--) {
        if (path[index] == '/') {
            return path[:index];
        }
    }
    return "/";
}


# EN: Join one basename without duplicating the root slash.
# RU: Добавить одно имя без лишней косой черты у корня.
chooserjoin(folder, name: string): string
{
    if (folder == "/") {
        return "/" + name;
    }
    return folder + "/" + name;
}


# EN: Admit ordinary absolute components, without navigation or an empty leaf.
# RU: Принять обычные абсолютные компоненты без переходов или пустого имени.
chooserpath(path: string): int
{
    if (path == "/") {
        return 1;
    }
    if (len path < 2 || len path > 256 || path[0] != '/') {
        return 0;
    }
    first := 1;
    for (index := 1; index <= len path; index++) {
        if (index == len path || path[index] == '/') {
            if (!choosername(path[first:index])) {
                return 0;
            }
            first = index + 1;
        }
    }
    return 1;
}


# EN: Apply one user-confirmed create, same-directory rename or nonrecursive remove.
# Return an empty diagnostic on success and the new path for rename only.
# RU: Создать каталог, переименовать в том же каталоге либо удалить без обхода дерева.
# Вернуть пустую диагностику при успехе и новый путь при переименовании.
chooseredit(sys: Sys, operation, length: int, payload: string): (string, string, string)
{
    if (length < 1 || length > len payload) {
        return ("Invalid workspace path.", "", "");
    }
    path := payload[:length];
    name := payload[length:];
    if (!chooserpath(path) || (operation != 1 && path == "/")) {
        return ("Invalid workspace path.", "", "");
    }
    if (operation != 3 && !choosername(name)) {
        return ("Enter a valid filename.", "", "");
    }
    case operation {
    1 =>
        if (sys->create(chooserjoin(path, name), Sys->OREAD, Sys->DMDIR | 8r777) != nil) {
            return ("", "", "");
        }
    2 =>
        destination := chooserjoin(chooserdir(path), name);
        if (destination == path) {
            return ("", "", "");
        }
        (exists, nil) := sys->stat(destination);
        if (exists == 0) {
            return ("That name is already in use.", "", "");
        }
        changed := sys->nulldir;
        changed.name = name;
        if (sys->wstat(path, changed) == 0) {
            return ("", path, destination);
        }
    3 =>
        if (name == "" && sys->remove(path) == 0) {
            return ("", path, "");
        }
    * =>
        return ("Unknown file operation.", "", "");
    }
    return (sys->sprint("File operation failed: %r"), "", "");
}


# EN: Retarget an open file or any source beneath a renamed directory.
# RU: Обновить путь открытого файла или исходника внутри переименованного каталога.
chooserretarget(path, oldpath, newpath: string): (int, string)
{
    prefix := len oldpath;
    if (path == oldpath) {
        return (1, newpath);
    }
    if (newpath != "" && len path > prefix && path[:prefix] == oldpath && path[prefix] == '/') {
        return (1, newpath + path[prefix:]);
    }
    return (0, path);
}
