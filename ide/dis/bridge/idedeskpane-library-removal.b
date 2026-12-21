# Copyright (c) 2026 bhgv
# EN: Review and remove direct MovieClip instances in the authoritative scene.
# RU: Просматривать и удалять прямые экземпляры MovieClip в исходной сцене.

RemovalPageSize: con 6; # Reference locations per bounded reply / число мест использования в ответе.

RemovalReview: adt {
    first: int;       # Zero-based first location on the page / начало страницы.
    total: int;       # Count of all locations, including other pages / число всех мест.
    rows: string;     # Scope, layer, frame and count per line / область, слой, кадр и число.
};


# EN: Record a usage, retaining only this page in the channel payload.
# RU: Учесть место использования, сохраняя для канала только текущую страницу.
removalusage(review: ref RemovalReview, scope, layer, frame: string, count: int)
{
    if (!count) {
        return;
    }
    if (review.total >= review.first && review.total < review.first + RemovalPageSize) {
        review.rows += scope + "|" + layer + "|" + frame + "|" + string count + "\n";
    }
    review.total++;
}


# EN: Read a field from a validated row. End stops at the delimiter or LF.
# RU: Прочитать поле проверенной строки до разделителя или перевода строки.
removalfield(rows: string, first: int): (string, int)
{
    end := first;
    while (end < len rows && rows[end] != '|' && rows[end] != '\n') {
        end++;
    }
    return (rows[first:end], end + 1);
}


# EN: Identify linked static or timeline definitions. A plain group is not a MovieClip.
# RU: Найти статическое или анимированное определение; обычная группа не является MovieClip.
removalname(rows: string, target: int): string
{
    for (at := 0; at < len rows; at = libraryrowend(rows, at)) {
        code := rows[at];
        if (code != 'C' && code != 'T') {
            continue;
        }
        (slot, next) := removalfield(rows, at + 2);
        if (int slot != target) {
            continue;
        }
        if (code == 'T') {
            (nil, next) = removalfield(rows, next);
        }
        (nil, next) = removalfield(rows, next);
        (name, nil) := removalfield(rows, next);
        return name;
    }
    return "";
}


# EN: Walk every stored key and group. On commit, copy all unaffected rows verbatim.
# RU: Обойти все сохранённые ключи и группы. При записи копировать остальные строки дословно.
removalrows(rows: string, target: int, review: ref RemovalReview, apply: int): string
{
    revised := "";
    kept := 0;
    scope := "";
    layer := "";
    frame := "";
    uses := 0;
    for (at := 0; at < len rows;) {
        end := libraryrowend(rows, at);
        code := rows[at];
        if (code == 'K' || code == 'L' || code == 'E') {
            removalusage(review, scope, layer, frame, uses);
            uses = 0;
        }
        if (code == 'L') {
            (layer, nil) = removalfield(rows, at + 2);
        } else if (code == 'K') {
            (frame, nil) = removalfield(rows, at + 2);
        } else if (code == 'E') {
            scope = "";
        } else if (code == 'T' || code == 'G' || code == 'C' || code == 'U') {
            (slot, next) := removalfield(rows, at + 2);
            if (code == 'G') {
                (name, countat) := removalfield(rows, next);
                (original, nil) := removalfield(rows, countat);
                children := 0;
                (children, end) = removalgroup(rows, end, target, review, int slot, name);
                if (apply && (int slot == target || children != int original)) {
                    revised += rows[kept:at];
                    if (int slot != target) {
                        revised += rows[at:countat] + removalkeepgroup(rows, countat, end, target, children);
                    }
                    kept = end;
                }
            } else if (int slot == target) {
                if (code == 'T') {
                    while (rows[end] != 'E') {
                        end = libraryrowend(rows, end);
                    }
                    end = libraryrowend(rows, end);
                }
                if (apply) {
                    revised += rows[kept:at];
                    kept = end;
                }
            } else if (code == 'T') {
                (nil, next) = removalfield(rows, next);
                (nil, next) = removalfield(rows, next);
                (scope, nil) = removalfield(rows, next);
            }
        } else if (code == 'P') {
            (nil, next) := removalfield(rows, at + 2);
            (slot, nil) := removalfield(rows, next);
            if (int slot == target) {
                uses++;
                if (apply) {
                    revised += rows[kept:at];
                    kept = end;
                }
            }
        }
        at = end;
    }
    removalusage(review, scope, layer, frame, uses);
    if (!apply) {
        return "";
    }
    return revised + rows[kept:];
}


# EN: Count referenced group children and return the surviving count and next row.
# RU: Подсчитать ссылки в группе и вернуть число остальных потомков и следующую строку.
removalgroup(rows: string, at, target: int, review: ref RemovalReview, slot: int, name: string): (int, int)
{
    kept := 0;
    uses := 0;
    while (at < len rows && rows[at] == 'A') {
        (child, nil) := removalfield(rows, at + 2);
        if (int child == target) {
            uses++;
        } else {
            kept++;
        }
        at = libraryrowend(rows, at);
    }
    if (slot != target) {
        removalusage(review, name, "", "0", uses);
    }
    return (kept, at);
}


# EN: Repair the group count and preserve the original artwork of surviving children.
# RU: Обновить число потомков, сохранив исходную графику остальных элементов группы.
removalkeepgroup(rows: string, countat, end, target, count: int): string
{
    result := string count + "\n";
    for (at := libraryrowend(rows, countat); at < end;) {
        after := libraryrowend(rows, at);
        (slot, nil) := removalfield(rows, at + 2);
        if (int slot != target) {
            result += rows[at:after];
        }
        at = after;
    }
    return result;
}


# EN: Run both phases at the owner-checked revision and put the edit on the scene Undo stack.
# RU: Выполнить обе фазы по проверенной ревизии и записать правку в историю сцены.
libraryremovalcontrol(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message): (int, string)
{
    if (!cursor.mixed || cursor.mode != 0 || cursor.layers == nil ||
        event.first < 1 || event.first > Idevector->SceneSlots || event.second < 0 ||
        event.second > len doc.scene / RemovalPageSize) {
        return (Idecore->Conflict, "");
    }
    name := removalname(doc.scene, event.first);
    if (name == "") {
        return (Idecore->Invalid, "");
    }
    apply := event.code == ApplyLibraryRemoval;
    review := ref RemovalReview(event.second * RemovalPageSize, 0, "");
    rows := removalrows(doc.scene, event.first, review, apply);
    if (!apply) {
        return (Idecore->Ok, name + "|" + string review.total + "\n" + review.rows);
    }
    offset := vector->rootlayerstart(rows);
    if (offset < 0 || !applysceneprefix(cursor, vector, doc, rows[:offset], rows[offset:])) {
        return (Idecore->Invalid, "");
    }
    return (Idecore->Ok, "");
}
