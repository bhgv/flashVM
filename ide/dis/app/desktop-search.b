# Copyright (c) 2026 bhgv
# EN: Read one workspace directory for the AS3 search worker. Paths are VFS names.
# RU: Прочитать один каталог рабочей области для потока поиска AS3. Пути относятся к VFS.


# EN: Admit ordinary source files and visible child directories. A slash marks
# a directory. Empty names and line separators cannot become protocol records.
# RU: Допустить исходники и видимые вложенные каталоги. Каталог отмечен косой
# чертой. Пустое имя и разделители строк не могут попасть в запись протокола.
searchentry(entry: Sys->Dir): string
{
    name := entry.name;
    if (name == "" || name[0] == '.') {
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
    case domains->suffix(name) {
    ".as" or ".as1" or ".as2" or ".as3" or ".b" or ".m" or ".swlp" or ".xml" or ".txt" =>
        return name;
    }
    return "";
}


# EN: Copy newline-delimited child names on the source port after the editor
# generation check. Retain the FD only for this call. A lone ! marks incomplete I/O.
# RU: После проверки поколения окна вернуть имена через канал исходников.
# Дескриптор живёт только до возврата. Отдельная строка ! означает неполное чтение.
searchfolder(sys: Sys, path: string): string
{
    if (path == "" || path[0] != '/' || path[len path - 1] != '/') {
        return "!\n";
    }
    for (i := 0; i < len path; i++) {
        if (path[i] < ' ' || (i > 0 && path[i-1] == '/' && path[i] == '.')) {
            return "!\n";
        }
    }
    dir := sys->open(path, Sys->OREAD);
    if (dir == nil) {
        return "!\n";
    }
    (status, info) := sys->fstat(dir);
    if (status < 0 || !(info.mode & Sys->DMDIR)) {
        return "!\n";
    }
    listing := "";
    for (batch := 0; batch < 256; batch++) {
        (count, entries) := sys->dirread(dir);
        if (count < 0 || count != len entries) {
            break;
        }
        if (count == 0) {
            return listing;
        }
        for (i = 0; i < count; i++) {
            child := searchentry(entries[i]);
            if (child != "") {
                if (len listing + len child > 65532) {
                    return listing + "!\n";
                }
                listing += child + "\n";
            }
        }
    }
    return listing + "!\n";
}
