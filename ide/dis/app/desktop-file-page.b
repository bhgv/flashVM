# Copyright (c) 2027 bhgv
# EN: Read-only ranked VFS pages. Use a small permutation or retain the
# offset and one page in a heap. The Limbo service owns the directory.
# RU: Страницы VFS только для чтения. Использовать малую перестановку
# либо хранить в куче смещение и страницу. Каталог читает служба Limbo.


FileBatch: con 60; # Cached rows per request / Строк в окне кэша.


# EN: Skip reserved root endpoints, including numbered parser ports.
# Preserve ordinary user files named ide-* and all subdirectory names.
# RU: Скрывать служебные узлы корня и нумерованные порты анализа.
# Сохранять обычные имена ide-* и содержимое подкаталогов.
fileendpoint(name: string): int
{
    if (name == ".channels" || name == ".execctl" || name == ".varref" ||
        name == "rpc/" || name == "ide-assets/" || name == "fonts/" ||
        name == "ide-dir-sub-0" || name == "ide-dir-sub-1" ||
        name == "ide-dir-event-0" || name == "ide-dir-event-1") {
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


include "desktop-file-rank.b";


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


# EN: Format one visible row. Derive the extension only if it was not
# needed for sorting. Keep the original display name for opening the file.
# RU: Сформировать видимую строку. Вычислить расширение, если оно ещё не
# потребовалось при сортировке. Сохранить исходное имя для открытия.
viewerrow(item: ref ViewerItem, date: string): string
{
    size := string item.size;
    kind := item.kind;
    if (item.folder) {
        size = "-";
        kind = "/";
    } else if (kind == "") {
        kind = viewerkind(item.name);
    }
    return item.name + "\t" + kind + "\t" + size + "\t" + date + "\n";
}


# EN: Find an extension within the last component. Ignore a leading dot.
# RU: Найти расширение в последнем компоненте. Не учитывать начальную точку.
viewerkind(name: string): string
{
    for (j := len name-1; j > 0 && name[j] != '/'; j--) {
        if (name[j] == '.' && name[j-1] != '/') {
            return viewerfold(name[j+1:]);
        }
    }
    return "";
}


# EN: Use fixed-width decimal order for byte sizes and signed timestamps.
# The unsigned timestamp bias preserves order across the Unix epoch.
# RU: Равная ширина чисел сохраняет порядок размеров и времени. Сдвиг
# временной метки позволяет сравнивать даты по обе стороны эпохи Unix.
viewerkeys(item: ref ViewerItem, column: int): string
{
    group := "1";
    if (item.folder) {
        group = "0";
    }
    if (!column) {
        return group + item.name + "\t\n";
    }
    key := item.kind;
    if (column == 2 && !item.folder) {
        key = string item.size;
    } else if (column == 3) {
        key = string (big item.stamp + big 2147483648);
    }
    if (column >= 2 && key != "") {
        key = "0000000000000000000"[len key:] + key;
    }
    return group + key + "\t" + item.name + "\n";
}


# EN: Rank a small snapshot in one call. Return empty on refusal so the
# original heap can process the same rows without another VFS read.
# RU: Упорядочить небольшой снимок за один вызов. При отказе вернуть пустую
# строку для передачи тех же записей в кучу без повторного обращения к VFS.
viewerordered(sys: Sys, blocks: Filebytes, items: array of ref ViewerItem, offset, order, limit: int): string
{
    if (offset >= len items) {
        return string len items + "\n";
    }
    keys := "";
    for (i := 0; i < len items; i++) {
        if ((order >> 1) == 2 && items[i].size < big 0) {
            return "";
        }
        keys += viewerkeys(items[i], order >> 1);
    }
    indices := array[len items] of byte;
    if (blocks->order(array of byte keys, order & 1, indices) != len items) {
        return "";
    }
    page := string len items + "\n";
    date := "";
    stamp := 0;
    for (i = offset; i < len items && i-offset < limit; i++) {
        item := items[int indices[i]];
        if (date == "" || stamp != item.stamp) {
            stamp = item.stamp;
            date = viewerdate(sys, stamp);
        }
        page += viewerrow(item, date);
    }
    return page;
}


# EN: Transfer previously collected rows into the bounded selection heap.
# RU: Передать уже собранные строки в ограниченную кучу отбора.
viewerflush(heap, items: array of ref ViewerItem, order: int): int
{
    count := 0;
    for (i := 0; i < len items; i++) {
        count = viewerretain(heap, count, order, items[i]);
    }
    return count;
}


# EN: Extract the page from the heap in reverse order. Serialize exact
# names separately from type, 64-bit byte count and UTC date.
# RU: Извлечь страницу из кучи в обратном порядке. Отделить точные
# имена от типа, 64-битного размера в байтах и даты UTC.
viewerpage(sys: Sys, heap: array of ref ViewerItem, count, offset, order, total: int): string
{
    if (count <= offset) {
        return string total + "\n";
    }
    parts := array[(count-offset+FileBatch-1)/FileBatch] of string;
    date := "";
    stamp := 0;
    while (count > offset) {
        item := heap[0];
        count--;
        if (date == "" || stamp != item.stamp) {
            stamp = item.stamp;
            date = viewerdate(sys, stamp);
        }
        block := (count-offset)/FileBatch;
        parts[block] = viewerrow(item, date) + parts[block];
        if (count > offset) {
            viewersift(heap, count, order, heap[count]);
        }
    }
    for (stride := 1; stride < len parts; stride *= 2) {
        for (i := 0; i+stride < len parts; i += 2*stride) {
            parts[i] += parts[i+stride];
            parts[i+stride] = "";
        }
    }
    return string total + "\n" + parts[0];
}


# EN: Form a best-effort revision from the VFS directory identity and timestamps.
# RU: Сформировать версию по идентичности и времени каталога в VFS.
viewerrevision(sys: Sys, info: Sys->Dir): string
{
    return sys->sprint("%d:%bd:%d:%d:%bd", info.dev, info.qid.path, info.qid.vers, info.mtime, info.length);
}


# EN: A single basename mask uses the native cursor and ranked tree. Keep
# the existing traversal for path masks and globs that expand braces inside classes.
# RU: Одна маска имени использует нативный курсор и дерево. Маски пути и
# фигурные скобки внутри классов обычных масок сохраняют существующий обход.
viewerbasename(mask: string, explicit: int): int
{
    bracket := 0;
    for (i := 0; i < len mask; i++) {
        c := mask[i];
        if (c == '/' || (!explicit && bracket && (c == '{' || c == '}'))) {
            return 0;
        }
        if (c == '[') {
            bracket = 1;
        } else if (c == ']') {
            bracket = 0;
        }
    }
    return 1;
}


# EN: Open and stat via Sys, then give only that VFS cursor to the native ranker.
# RU: Открыть и проверить в Sys, затем передать нативному модулю только этот курсор.
viewernative(sys: Sys, ranker: Dirrank, path, mask: string, order, offset, complete: int): string
{
    fd := sys->open(path, Sys->OREAD);
    if (fd == nil) {
        return "!";
    }
    (status, info) := sys->fstat(fd);
    if (status < 0 || !(info.mode & Sys->DMDIR)) {
        return "!";
    }
    result := ranker->read(fd, array of byte mask, order, offset,
        (1-complete)*FileBatch, path == "/", len path+(path != "/"));
    if (complete && result != "!") {
        return viewerrevision(sys, info) + "\n" + result;
    }
    return result;
}


# EN: Rank a legacy @ page or a complete = snapshot with a VFS identity header.
# RU: Упорядочить страницу @ либо полный снимок = с метаданными каталога.
viewerranked(sys: Sys, query: string, offset: int): string
{
    if (len query < 4 || query[1] < '0' || query[1] > '7' || offset < 0 || offset > ViewerMaxOffset) {
        return "!";
    }
    complete := query[0] == '=';
    if (complete && offset != 0) {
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
    stamp := "";
    path := query[end+1:];
    if (!chooserpath(path)) {
        return "!";
    }
    mask := query[2:end];
    recursive := len mask >= 3 && mask[:3] == "**/";
    if (recursive) {
        mask = mask[3:];
    }
    if (mask == "." || mask == "..") {
        return "!";
    }
    explicit := (len mask >= 3 && mask[:3] == "re:") ||
        (len mask >= 5 && mask[:5] == "text:");
    if (!recursive && viewerbasename(mask, explicit)) {
        ranker := load Dirrank Dirrank->PATH;
        if (ranker != nil) {
            return viewernative(sys, ranker, path, mask, order, offset, complete);
        }
    }
    if (explicit) {
        return "!";
    }
    masks := filecomponents(mask);
    blocks := load Filebytes Filebytes->PATH;
    if (masks == nil) {
        return "!";
    }
    patterns := array[len masks] of list of array of byte;
    for (i := 0; i < len masks; i++) {
        patterns[i] = filemaskbytes(blocks, masks[i]);
    }
    heap := array[offset+FileBatch] of ref ViewerItem;
    small: array of ref ViewerItem;
    if (blocks != nil) {
        small = array[Filebytes->Rows] of ref ViewerItem;
    }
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
        if (complete && prefix == "") {
            stamp = viewerrevision(sys, info) + "\n";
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
        extensions := fileextensions(masks[depth]);
        base := len path + len prefix + (path != "/");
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
                if (below && (!folder || !viewermatchfast(blocks, patterns[depth], masks[depth], name[:len name-1]))) {
                    continue;
                }
                if ((below || recursive) && folder) {
                    next := prefix + name;
                    if (base + len name <= 256) {
                        if (scheduled == ViewerMaxBatches) {
                            return "!";
                        }
                        todo = (next, depth+below) :: todo;
                        scheduled++;
                    }
                    continue;
                }
                if (base + len name > 256 || (folder && len masks > 1)) {
                    continue;
                }
                kind := "";
                if (!folder) {
                    if (extensions != nil) {
                        kind = viewerextension(extensions, name);
                        if (kind == "") {
                            continue;
                        }
                        if (len kind+1 == len name) {
                            kind = "";
                        }
                    } else {
                        if (!viewermatchfast(blocks, patterns[depth], masks[depth], name)) {
                            continue;
                        }
                        if ((order >> 1) == 1) {
                            kind = viewerkind(name);
                        }
                    }
                }
                total++;
                if (total > ViewerMaxOffset) {
                    return "!";
                }
                item := ref ViewerItem(prefix + name, kind, entries[i].length, entries[i].mtime, folder);
                if (small != nil) {
                    if (total <= len small) {
                        small[total-1] = item;
                        continue;
                    }
                    if (complete) {
                        heap = array[2*len small] of ref ViewerItem;
                    }
                    count = viewerflush(heap, small, order);
                    small = nil;
                }
                if (complete && count == len heap) {
                    capacity := 2*count;
                    if (capacity > ViewerMaxOffset) {
                        capacity = ViewerMaxOffset;
                    }
                    larger := array[capacity] of ref ViewerItem;
                    larger[:] = heap;
                    heap = larger;
                }
                count = viewerretain(heap, count, order, item);
            }
        }
        fd = nil;
    }
    if (small != nil) {
        limit := FileBatch;
        if (complete) {
            limit = total;
        }
        page := viewerordered(sys, blocks, small[:total], offset, order, limit);
        if (page != "") {
            return stamp + page;
        }
        if (complete) {
            heap = array[total] of ref ViewerItem;
        }
        count = viewerflush(heap, small[:total], order);
    }
    return stamp + viewerpage(sys, heap, count, offset, order, total);
}
