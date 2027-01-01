# Copyright (c) 2027 bhgv
# EN: Read-only ranked VFS pages. Retain at most the offset, one page
# and one lookahead row. All directory work runs on the Limbo service.
# RU: Упорядоченные страницы VFS только для чтения. Хранить не более
# смещения, страницы и одной следующей строки. Каталог читает служба Limbo.


FileBatch: con 60; # Cached rows per request / Строк в окне кэша.


# EN: Skip reserved root endpoints, including numbered parser ports.
# Preserve ordinary user files named ide-* and all subdirectory names.
# RU: Скрывать служебные узлы корня и нумерованные порты анализа.
# Сохранять обычные имена ide-* и содержимое подкаталогов.
fileendpoint(name: string): int
{
    if (name == ".channels" || name == ".execctl" || name == ".varref" ||
        name == "rpc/" || name == "ide-assets/" || name == "fonts/") {
        return 1;
    }
    if (len name == 11 && name[:10] == "ide-files-" && name[10] >= '0' && name[10] <= '3') {
        return 1;
    }
    if (name == "ide-source" || name == "ide-debug-state" || name == "ide-link-scene" ||
        name == "ide-compile-frame") {
        return 1;
    }
    if (len name <= 13 || name[:13] != "ide-analysis-") {
        return 0;
    }
    for (i := 13; i < len name; i++) {
        if (name[i] < '0' || name[i] > '9') {
            return 0;
        }
    }
    return 1;
}


# EN: Metadata belongs to the current query. Directory names end with /.
# RU: Данные текущего запроса. Имя каталога заканчивается на /.
ViewerItem: adt
{
    name: string;    # Exact name / Точное имя.
    kind: string;    # Folded extension / Расширение в нижнем регистре.
    size: big;       # Bytes / Байты.
    stamp: int;      # Unix seconds / Секунды Unix.
    folder: int;     # Directory first / Каталог в начале.
};


# EN: Compare exact names to break ties. Keep folders first even in
# descending order. The low bit reverses the requested primary column.
# RU: При равенстве сравнивать имена. Каталоги всегда идут первыми.
# Младший бит меняет направление основного столбца.
viewerearlier(a, b: ref ViewerItem, order: int): int
{
    if (a.folder != b.folder) {
        return a.folder;
    }
    reverse := order & 1;
    case order >> 1 {
    0 =>
        if (a.name != b.name) {
            return (a.name < b.name) != reverse;
        }
    1 =>
        if (a.kind != b.kind) {
            return (a.kind < b.kind) != reverse;
        }
    2 =>
        if (!a.folder && a.size != b.size) {
            return (a.size < b.size) != reverse;
        }
    3 =>
        if (a.stamp != b.stamp) {
            return (a.stamp < b.stamp) != reverse;
        }
    }
    return a.name < b.name;
}


# EN: Restore the max heap after replacing its root with item.
# Only the first count elements belong to this request.
# RU: Восстановить кучу после замены корня элементом item.
# Текущему запросу принадлежат первые count элементов.
viewersift(heap: array of ref ViewerItem, count, order: int, item: ref ViewerItem)
{
    pos := 0;
    for (;;) {
        child := 2*pos+1;
        if (child >= count) {
            break;
        }
        if (child+1 < count && viewerearlier(heap[child], heap[child+1], order)) {
            child++;
        }
        if (!viewerearlier(item, heap[child], order)) {
            break;
        }
        heap[pos] = heap[child];
        pos = child;
    }
    heap[pos] = item;
}


# EN: Keep the smallest len heap entries from all batches, returning new count.
# RU: Сохранить первые len heap записей из всех порций, вернуть новое число.
viewerretain(heap: array of ref ViewerItem, count, order: int, item: ref ViewerItem): int
{
    if (count == len heap) {
        if (viewerearlier(item, heap[0], order)) {
            viewersift(heap, count, order, item);
        }
        return count;
    }
    pos := count;
    while (pos > 0) {
        parent := (pos-1)/2;
        if (!viewerearlier(heap[parent], item, order)) {
            break;
        }
        heap[pos] = heap[parent];
        pos = parent;
    }
    heap[pos] = item;
    return count+1;
}


# EN: Format positive Sys->Dir timestamps as UTC minutes without a host
# locale dependency. Zero or negative values mean unavailable in this view.
# RU: Показать положительное время Sys->Dir в UTC с точностью до минуты
# без зависимости от локали хоста. Неположительное время не выводится.
viewerdate(sys: Sys, seconds: int): string
{
    if (seconds <= 0) {
        return "-";
    }
    days := seconds/86400;
    year := 1970;
    # Positive signed seconds reach only 2038; all cycles start on leap years.
    # Знаковое положительное время не дальше 2038; цикл начинается високосным годом.
    if (days < 730) {
        year += days/365;
        days %= 365;
    } else {
        days -= 730;
        year = 1972 + (days/1461)*4;
        days %= 1461;
        if (days >= 366) {
            days -= 366;
            year += 1 + days/365;
            days %= 365;
        }
    }
    lengths := array[] of {31,28,31,30,31,30,31,31,30,31,30,31};
    if (year%4 == 0 && (year%100 != 0 || year%400 == 0)) {
        lengths[1] = 29;
    }
    month := 0;
    while (days >= lengths[month]) {
        days -= lengths[month];
        month++;
    }
    return sys->sprint("%04d-%02d-%02d %02d:%02d", year, month+1, days+1, (seconds/3600)%24, (seconds/60)%60);
}


# EN: Extract the page from the heap in reverse order. Serialize exact
# names separately from type, 64-bit byte count and UTC date.
# RU: Извлечь страницу из кучи в обратном порядке. Отделить точные
# имена от типа, 64-битного размера в байтах и даты UTC.
viewerpage(sys: Sys, heap: array of ref ViewerItem, count, offset, order, total: int): string
{
    page := "";
    while (count > offset) {
        item := heap[0];
        count--;
        {
            size := string item.size;
            kind := item.kind;
            if (item.folder) {
                size = "-";
                kind = "/";
            }
            page = item.name + "\t" + kind + "\t" + size + "\t" + viewerdate(sys, item.stamp) + "\n" + page;
        }
        if (count > offset) {
            viewersift(heap, count, order, heap[count]);
        }
    }
    return string total + "\n" + page;
}


# EN: Parse @, one sort digit, optional name mask, newline and the
# absolute directory. Reject malformed or incomplete enumerations.
# RU: Разобрать @, цифру сортировки, маску имени, перевод строки и
# абсолютный каталог. Отклонить ошибки протокола и неполное чтение.
viewerranked(sys: Sys, query: string, offset: int): string
{
    if (len query < 4 || query[1] < '0' || query[1] > '7' || offset < 0 || offset > ViewerMaxOffset) {
        return "!";
    }
    order := query[1]-'0';
    end := 2;
    while (end < len query && query[end] != '\n') {
        end++;
    }
    if (end == len query || end-2 > ViewerMaskLimit+3) {
        return "!";
    }
    path := query[end+1:];
    if (!chooserpath(path)) {
        return "!";
    }
    mask := query[2:end];
    recursive := len mask >= 3 && mask[:3] == "**/";
    if (recursive) {
        mask = mask[3:];
    }
    masks := filecomponents(mask);
    blocks := load Filebytes Filebytes->PATH;
    if (masks == nil) {
        return "!";
    }
    heap := array[offset+FileBatch] of ref ViewerItem;
    count := 0;
    total := 0;
    remaining := ViewerMaxBatches;
    todo := ("", 0) :: nil;
    scheduled := 1;
    seen: list of (int, big);
    while (todo != nil) {
        (prefix, depth) := hd todo;
        below := depth < len masks-1;
        todo = tl todo;
        folderpath := path;
        if (prefix != "") {
            folderpath = chooserjoin(path, prefix[:len prefix-1]);
        }
        fd := sys->open(folderpath, Sys->OREAD);
        if (fd == nil) {
            if (prefix == "") {
                return "!";
            }
            continue;
        }
        (status, info) := sys->fstat(fd);
        if (status < 0 || !(info.mode & Sys->DMDIR)) {
            if (prefix == "") {
                return "!";
            }
            continue;
        }
        if (recursive && !below && info.qid.path != big 0) {
            visited := 0;
            for (prior := seen; prior != nil; prior = tl prior) {
                (dev, id) := hd prior;
                if (dev == info.dev && id == info.qid.path) {
                    visited = 1;
                    break;
                }
            }
            if (visited) {
                continue;
            }
            seen = (info.dev, info.qid.path) :: seen;
        }
        for (;;) {
            if (remaining <= 0) {
                return "!";
            }
            remaining--;
            (n, entries) := sys->dirread(fd);
            if (n < 0 || n != len entries) {
                return "!";
            }
            if (n == 0) {
                break;
            }
            for (i := 0; i < n; i++) {
                name := viewerentry(entries[i]);
                if (name == "" || (folderpath == "/" && fileendpoint(name))) {
                    continue;
                }
                folder := name[len name-1] == '/';
                if (below && (!folder || !viewermatchfast(blocks, masks[depth], name[:len name-1]))) {
                    continue;
                }
                if ((below || recursive) && folder) {
                    next := prefix + name;
                    if (len chooserjoin(path, next) <= 256) {
                        if (scheduled == ViewerMaxBatches) {
                            return "!";
                        }
                        todo = (next, depth+below) :: todo;
                        scheduled++;
                    }
                    continue;
                }
                if ((!folder && !viewermatchfast(blocks, masks[depth], name)) ||
                    len chooserjoin(path, prefix + name) > 256 || (folder && len masks > 1)) {
                    continue;
                }
                kind := "";
                if (!folder) {
                    for (j := len name-1; j > 0; j--) {
                        if (name[j] == '.') {
                            kind = viewerfold(name[j+1:]);
                            break;
                        }
                    }
                }
                total++;
                if (total > ViewerMaxOffset) {
                    return "!";
                }
                item := ref ViewerItem(prefix + name, kind, entries[i].length, entries[i].mtime, folder);
                count = viewerretain(heap, count, order, item);
            }
        }
        fd = nil;
    }
    return viewerpage(sys, heap, count, offset, order, total);
}
