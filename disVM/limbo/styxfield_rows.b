# Copyright (c) 2026 bhgv
# EN: Extend one existing live projection with the selected record array.
# RU: Дополнить существующую живую проекцию выбранным массивом записей.


# EN: Capture the ordered row references and publish a view for each distinct owner.
# RU: Захватить упорядоченные ссылки строк и опубликовать вид каждого владельца.
addrows[T](build: ref Rowbuild, branch: ref Projection, prefix, separator: string, entries: array of T,
    ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
    bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
    strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
    intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
    bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
    stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
    records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
    choose: ref fn(owner: T): (int, string))
{
    count := len entries;
    if (count > GroupMax-build.rows) {
        raise "too many Styxfield record rows";
    }
    build.rows += count;
    branch.length = count;
    rows := array[count] of ref Projection;
    saved := array[count] of T;
    if (count) {
        saved[:] = entries;
    }
    for (i := 0; i < count; ++i) {
        row := projectbranch(string i);
        row.tablekind = 1;
        rows[i] = row;
        branch.children = row :: branch.children;
        owner := saved[i];
        if (owner == nil) {
            row.nullslot = 1;
            continue;
        }
        for (j := 0; j < i; ++j) {
            if (saved[j] == owner) {
                row.alias = rows[j];
                break;
            }
        }
        if (row.alias == nil) {
            recordleaves(build, row, prefix+separator+row.name, owner, ints, bigs, strings,
                intarrays, bigarrays, stringarrays, records, choose);
        }
    }
}


# EN/RU: See styxfield.m. / См. styxfield.m.
appendrows[T](build: ref Rowbuild, branch: ref Projection, prefix: string, input: (int, array of T),
    ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
    bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
    strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
    intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
    bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
    stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
    records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
    choose: ref fn(owner: T): (int, string))
{
    (ok, entries) := input;
    if (!ok) {
        raise "nil ancestor of a Styxfield record array";
    }
    addrows(build, branch, prefix, ".", entries, ints, bigs, strings,
        intarrays, bigarrays, stringarrays, records, choose);
}



# EN/RU: See styxfield.m. / См. styxfield.m.
appendrow[T](build: ref Rowbuild, branch: ref Projection, prefix: string, input: (int, T),
    ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
    bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
    strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
    intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
    bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
    stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
    records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
    choose: ref fn(owner: T): (int, string))
{
    (ok, owner) := input;
    if (!ok) {
        raise "nil ancestor of a Styxfield tagged record";
    }
    if (build.rows == GroupMax) {
        raise "too many Styxfield record rows";
    }
    ++build.rows;
    if (owner == nil) {
        branch.nullslot = 1;
    } else {
        recordleaves(build, branch, prefix, owner, ints, bigs, strings,
            intarrays, bigarrays, stringarrays, records, choose);
    }
}


# EN: Prepare one typed owner per exact index without copying the inline element.
# RU: Подготовить типизированного владельца для каждого индекса без копии встроенного элемента.
inlineslots[A, T](items: A, extent: ref fn(items: A): int, slot: ref fn(items: A, index: int): T,
    remaining: int): array of T
{
    count := extent(items);
    if (count < 0 || count > remaining) {
        raise "too many Styxfield record rows";
    }
    owners := array[count] of T;
    for (i := 0; i < count; ++i) {
        owners[i] = slot(items, i);
    }
    return owners;
}


# EN/RU: See styxfield.m. / См. styxfield.m.
appendinline[A, T](build: ref Rowbuild, branch: ref Projection, prefix: string,
    input: (int, A), extent: ref fn(items: A): int, slot: ref fn(items: A, index: int): T,
    ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
    bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
    strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
    intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
    bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
    stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
    records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
    choose: ref fn(owner: T): (int, string))
{
    (ok, items) := input;
    if (!ok) {
        raise "nil ancestor of a Styxfield inline array";
    }
    owners := inlineslots(items, extent, slot, GroupMax-build.rows);
    addrows(build, branch, prefix, ".", owners, ints, bigs, strings,
        intarrays, bigarrays, stringarrays, records, choose);
}


# EN/RU: See styxfield.m. / См. styxfield.m.
publishinline[A, T](prefix: string, writable: int, items: A,
    extent: ref fn(items: A): int, slot: ref fn(items: A, index: int): T,
    ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
    bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
    strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
    intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
    bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
    stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
    records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
    choose: ref fn(owner: T): (int, string)): ref Group
{
    owners := inlineslots(items, extent, slot, GroupMax);
    return publishrecords(prefix, writable, owners, ints, bigs, strings,
        intarrays, bigarrays, stringarrays, records, choose);
}
