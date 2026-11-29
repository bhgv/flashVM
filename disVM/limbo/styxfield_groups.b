# Copyright (c) 2026 bhgv
# EN: Build named projections and own their scalar publications as a group.
# RU: Собирать именованные проекции и владеть скалярными публикациями группой.

GroupMax: con 64; # Separate caps for scalar exports and captured record positions.


# EN: Allocate ownership slots before making the first publication.
# RU: Выделить слоты владения до первой публикации.
newgroup(prefix: string, writable, count: int): ref Group
{
    if (len prefix < 2 || prefix[0] != '/' ||
        (writable != 0 && writable != 1) || count < 0 || count > GroupMax) {
        raise "invalid Styxfield group";
    }
    return ref Group(array[count] of ref Field, nil);
}


# EN: Withdraw every installed leaf and discard the local message.
# RU: Снять каждое установленное поле и отбросить локальное сообщение.
Group.close(group: self ref Group)
{
    group.message = nil;
    for (i := 0; i < len group.fields; ++i) {
        field := group.fields[i];
        if (field != nil) {
            field.close();
            group.fields[i] = nil;
        }
    }
}


# EN: Ensure a failed scalar reservation cannot leave a publication outside the group.
# RU: Проверить ёмкость до резервирования, чтобы поле всегда принадлежало группе.
recordspace(used: int)
{
    if (used >= GroupMax) {
        raise "too many live leaves in Styxfield record";
    }
}


# EN: Install one row's scalar and array accessors into the group's exact slot arena.
# RU: Установить аксессоры одной записи в хранилище точных слотов группы.
recordleaves[T](build: ref Rowbuild, root: ref Projection, prefix: string, owner: T,
    ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
    bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
    strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
    intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
    bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
    stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
    records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
    choose: ref fn(owner: T): (int, string))
{
    count := len ints + len bigs + len strings + len intarrays + len bigarrays + len stringarrays + len records;
    if (owner == nil || count > GroupMax || (count == 0 && choose == nil)) {
        raise "invalid native record owner or fields";
    }
    group := build.group;
    writable := build.writable;
    used := build.used;
    active := 0;
    if (choose != nil) {
        tag: string;
        (active, tag) = choose(owner);
        if (active <= 0 || tag == nil) {
            raise "unknown native Styxfield record case";
        }
        leaf := projectionpath(root, "tag");
        leaf.literal = tag;
        root.tablekind = 1;
    }
    for (; ints != nil; ints = tl ints) {
        (branchid, name, access) := hd ints;
        if (branchid && branchid != active) {
            continue;
        }
        recordspace(used);
        leaf := projectionpath(root, name);
        leaf.field = publishint(prefix+"-"+name, writable, owner, access);
        group.fields[used++] = leaf.field;
    }
    for (; bigs != nil; bigs = tl bigs) {
        (branchid, name, access) := hd bigs;
        if (branchid && branchid != active) {
            continue;
        }
        recordspace(used);
        leaf := projectionpath(root, name);
        leaf.field = publishbigref(prefix+"-"+name, writable, (owner, access));
        group.fields[used++] = leaf.field;
    }
    for (; strings != nil; strings = tl strings) {
        (branchid, name, access) := hd strings;
        if (branchid && branchid != active) {
            continue;
        }
        recordspace(used);
        leaf := projectionpath(root, name);
        leaf.field = publishstringref(prefix+"-"+name, writable, (owner, access));
        group.fields[used++] = leaf.field;
    }
    for (; intarrays != nil; intarrays = tl intarrays) {
        (branchid, name, access) := hd intarrays;
        if (branchid && branchid != active) {
            continue;
        }
        (ok, items) := access(owner);
        branch := recordarray(root, name, ok, len items, GroupMax-used);
        used = recordints(group, branch, prefix+"-"+name, writable, used, items);
    }
    for (; bigarrays != nil; bigarrays = tl bigarrays) {
        (branchid, name, access) := hd bigarrays;
        if (branchid && branchid != active) {
            continue;
        }
        (ok, items) := access(owner);
        branch := recordarray(root, name, ok, len items, GroupMax-used);
        used = recordbigs(group, branch, prefix+"-"+name, writable, used, items);
    }
    for (; stringarrays != nil; stringarrays = tl stringarrays) {
        (branchid, name, access) := hd stringarrays;
        if (branchid && branchid != active) {
            continue;
        }
        (ok, items) := access(owner);
        branch := recordarray(root, name, ok, len items, GroupMax-used);
        used = recordstrings(group, branch, prefix+"-"+name, writable, used, items);
    }
    build.used = used;
    if (records != nil) {
        if (build.adapter == nil) {
            build.adapter = load Styxfield "$self";
            if (build.adapter == nil) {
                raise "cannot link the active Styxfield instance";
            }
        }
        for (; records != nil; records = tl records) {
            (branchid, name, expand) := hd records;
            if (branchid == 0 || branchid == active) {
                branch := projectionpath(root, name);
                expand(owner, build.adapter, build, branch, prefix+"-"+name);
            }
        }
    }
}


# EN/RU: See styxfield.m. / См. styxfield.m.
publishrecord[T](prefix: string, writable: int, owner: T,
    ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
    bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
    strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
    intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
    bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
    stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
    records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
    choose: ref fn(owner: T): (int, string)): ref Group
{
    group := newgroup(prefix, writable, GroupMax);
    root := projectbranch(nil);
    {
        build := ref Rowbuild(group, 0, 0, writable, nil);
        recordleaves(build, root, prefix, owner, ints, bigs, strings,
            intarrays, bigarrays, stringarrays, records, choose);
        group.message = projectionmessage(root, build.used, 0);
        group.fields = group.fields[:build.used];
        return group;
    } exception e {
    "*" =>
        group.close();
        raise e;
    }
}


# EN/RU: See styxfield.m. / См. styxfield.m.
publishrecords[T](prefix: string, writable: int, items: array of T,
    ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
    bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
    strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
    intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
    bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
    stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
    records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
    choose: ref fn(owner: T): (int, string)): ref Group
{
    group := newgroup(prefix, writable, GroupMax);
    root := projectbranch(nil);
    {
        build := ref Rowbuild(group, 0, 0, writable, nil);
        addrows(build, root, prefix, "-", items, ints, bigs, strings,
            intarrays, bigarrays, stringarrays, records, choose);
        group.message = projectionmessage(root, build.used, 1);
        group.fields = group.fields[:build.used];
        return group;
    } exception e {
    "*" =>
        group.close();
        raise e;
    }
}
