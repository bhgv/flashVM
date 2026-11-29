# Copyright (c) 2026 bhgv
# EN: Capture the current native array behind each compiler-emitted record path.
# RU: Захватывать текущий нативный массив по каждому пути из компилятора.


# EN: Reserve array shape and validate its entire leaf extent before publication.
# RU: Зарезервировать форму массива и проверить весь диапазон до публикации.
recordarray(root: ref Projection, path: string, ok, count, remaining: int): ref Projection
{
    if (!ok) {
        raise "nil ancestor of a Styxfield array";
    }
    if (count > remaining) {
        raise "too many live leaves in Styxfield record";
    }
    branch := projectionpath(root, path);
    branch.length = count;
    return branch;
}


# EN: Publish anchored int array storage using typed numeric path components.
# RU: Опубликовать захваченное хранилище int с числовыми компонентами пути.
recordints(group: ref Group, branch: ref Projection, path: string, writable, used: int,
    items: array of int): int
{
    for (i := 0; i < len items; ++i) {
        name := string i;
        field := publishintref(path+"."+name, writable, ref items[i]);
        group.fields[used++] = field;
        branch.children = ref Projection(name, -1, field, nil) :: branch.children;
    }
    return used;
}


# EN: Publish anchored big array storage using each index's exact 64-bit value.
# RU: Опубликовать захваченное хранилище big с точными значениями по индексам.
recordbigs(group: ref Group, branch: ref Projection, path: string, writable, used: int,
    items: array of big): int
{
    for (i := 0; i < len items; ++i) {
        name := string i;
        field := publishbigref(path+"."+name, writable, ref items[i]);
        group.fields[used++] = field;
        branch.children = ref Projection(name, -1, field, nil) :: branch.children;
    }
    return used;
}


# EN: Publish anchored string array storage, preserving nil and empty strings.
# RU: Опубликовать захваченное хранилище строк с сохранением nil и пустых строк.
recordstrings(group: ref Group, branch: ref Projection, path: string, writable, used: int,
    items: array of string): int
{
    for (i := 0; i < len items; ++i) {
        name := string i;
        field := publishstringref(path+"."+name, writable, ref items[i]);
        group.fields[used++] = field;
        branch.children = ref Projection(name, -1, field, nil) :: branch.children;
    }
    return used;
}
