# Copyright (c) 2026 bhgv
# EN: Read IDE completion catalogues and make independent call tips for the editor.
# RU: Читать каталоги автодополнения и создавать отдельные подсказки для редактора.

implement Idebuiltins;
include "sys.m";
include "idefileops.m";
include "idecomplete.m";
include "idebuiltins.m";
include "idevalue.m";
include "vfsnative.m";


# EN: Split a provider line into five fields, preserving empty cells. Return a
# fresh array or nil for any other field count.
# RU: Разделить строку каталога на пять полей, сохраняя пустые. Вернуть новый
# массив или nil, если полей больше или меньше пяти.
fields(line: string): array of string
{
    row := array[5] of string;
    start := 0;
    column := 0;
    for (i := 0; i < len line; i++) {
        if (line[i] == '\t') {
            if (column == len row - 1) {
                return nil;
            }
            row[column++] = line[start:i];
            start = i + 1;
        }
    }
    if (column != len row - 1) {
        return nil;
    }
    row[column] = line[start:];
    return row;
}


# EN: Attach the prepended parameters to entry in catalogue order. Allocate
# the entry's parameter array and retain the existing records. Nil inputs skip the update.
# RU: Записать parameters в entry в порядке каталога. Создать массив параметров
# и использовать существующие записи. При nil в любом аргументе пропустить обновление.
setparameters(entry: ref Idecomplete->Item, parameters: list of ref Idecomplete->Parameter)
{
    if (entry == nil || parameters == nil) {
        return;
    }
    count := len parameters;
    entry.parameters = array[count] of ref Idecomplete->Parameter;
    for (; parameters != nil; parameters = tl parameters) {
        entry.parameters[--count] = hd parameters;
    }
}


# EN: Load the provider named name using sys for I/O. Return fresh items, or
# nil for an unavailable or malformed catalogue. May mount the installed volume
# in the caller's namespace and block on filesystem operations.
# RU: Через sys прочитать каталог с именем name. Вернуть новые записи или nil,
# если каталог недоступен либо повреждён. Может монтировать установленный том
# в пространстве имён вызывающего процесса и ждать завершения файловых операций.
catalog(sys: Sys, name: string): array of ref Idecomplete->Item
{
    files := load Idefileops Idefileops->PATH;
    if (sys == nil || files == nil) {
        return nil;
    }
    path := "help/providers/" + name + ".tsv";
    (status, contents) := files->read(sys, "/ide-assets/" + path, Idefileops->MaxBytes);
    if (status != Idefileops->Ok) {
        (status, contents) = files->read(sys, path, Idefileops->MaxBytes);
    }
    if (status != Idefileops->Ok) {
        # A standalone hosted console can use the same installed catalogue volume.
        # Самостоятельная консоль может подключить тот же том каталога.
        archive := "help/catalog.zip";
        (available, nil) := sys->stat(archive);
        if (available == 0) {
            vfs := load Vfsnative Vfsnative->PATH;
            if (vfs != nil) {
                vfs->mountvolume(archive, "/ide-assets/help", 0);
                (status, contents) = files->read(sys, "/ide-assets/" + path, Idefileops->MaxBytes);
            }
        }
    }
    if (status != Idefileops->Ok) {
        return nil;
    }
    (lines, remaining) := sys->tokenize(contents, "\n");
    items := array[lines] of ref Idecomplete->Item;
    current: ref Idecomplete->Item;
    parameters: list of ref Idecomplete->Parameter;
    used := 0;
    for (; remaining != nil; remaining = tl remaining) {
        line := hd remaining;
        if (len line == 0 || line[0] == '#') {
            continue;
        }
        row := fields(line);
        if (row == nil || row[2] == "") {
            return nil;
        }
        if (row[0] == "item") {
            if (len row[1] != 1 || row[1][0] < '0' || row[1][0] > '0' + Operator) {
                return nil;
            }
            setparameters(current, parameters);
            current = ref Idecomplete->Item(row[2], int row[1], row[3], row[4], nil);
            items[used++] = current;
            parameters = nil;
        } else if (row[0] == "parameter" && current != nil && row[1] != "" &&
                   (row[3] == "0" || row[3] == "1")) {
            parameters = ref Idecomplete->Parameter(row[1], row[2], int row[3], row[4]) :: parameters;
        } else {
            return nil;
        }
    }
    setparameters(current, parameters);
    return items[:used];
}


# EN: Read fresh ActionScript declarations for Idecomplete. Return nil when
# the catalogue cannot be loaded. Reads may block the caller.
# RU: Прочитать свежие декларации ActionScript для Idecomplete. Вернуть nil,
# если каталог не загрузился. Чтение может блокировать вызывающий поток.
actionscript(): array of ref Idecomplete->Item
{
    return catalog(load Sys Sys->PATH, "actionscript");
}


# EN: Read fresh Limbo and Sys declarations for Idecomplete. Return nil when
# the catalogue cannot be loaded. Reads may block the caller.
# RU: Прочитать свежие декларации Limbo и Sys для Idecomplete. Вернуть nil,
# если каталог не загрузился. Чтение может блокировать вызывающий поток.
limbo(): array of ref Idecomplete->Item
{
    return catalog(load Sys Sys->PATH, "limbo");
}


# EN: Select entries matching the qualified name from borrowed candidates.
# argument is a zero-based argument index. Return one copied tip per overload,
# including its selected parameter if present. Reject out-of-range inputs with nil.
# RU: Выбрать записи с полным именем name из массива candidates. argument
# задаёт номер аргумента с нуля. Вернуть копию подсказки для каждой перегрузки
# вместе с выбранным параметром, если он есть. При выходе за пределы вернуть nil.
help(candidates: array of ref Idecomplete->Item, name: string,
     argument: int): array of ref Calltip
{
    if (len candidates > Idecomplete->MaxResults || argument < 0 || argument > 1024) {
        return nil;
    }
    count := 0;
    for (i := 0; i < len candidates; i++) {
        if (candidates[i] != nil && candidates[i].name == name) {
            count++;
        }
    }
    result := array[count] of ref Calltip;
    next := 0;
    for (i = 0; i < len candidates; i++) {
        candidate := candidates[i];
        if (candidate == nil || candidate.name != name) {
            continue;
        }
        active := argument;
        selected: ref Idecomplete->Parameter;
        parameters := candidate.parameters;
        if (active >= len parameters) {
            active = -1;
            if (len parameters > 0) {
                last := parameters[len parameters - 1];
                if (last != nil && len last.name >= 3 && last.name[0:3] == "...") {
                    active = len parameters - 1;
                }
            }
        }
        if (active >= 0 && parameters[active] != nil) {
            p := parameters[active];
            selected = ref Idecomplete->Parameter(p.name, p.type_name, p.optional, p.summary);
        } else {
            active = -1;
        }
        result[next] = ref Calltip(candidate.name, candidate.signature,
            candidate.documentation, active, selected);
        next++;
    }
    return result;
}


# EN: Substitute values for consecutive %s fields in template. Return the
# resulting text, retaining any unmatched part of the template.
# RU: Подставить values вместо последовательных полей %s в template.
# Вернуть итоговый текст с оставшейся частью шаблона.
description(template: string, values: array of string): string
{
    parts := "";
    start := 0;
    field := 0;
    for (i := 0; i + 1 < len template && field < len values; i++) {
        if (template[i:i + 2] == "%s") {
            parts += template[start:i] + values[field++];
            start = i + 2;
            i++;
        }
    }
    return parts + template[start:];
}


# EN: Build fresh Projection declarations from reflected Idevalue types and
# catalogue templates. Loading those inputs may block. Return nil if the module
# or provider data is unavailable or the template shape is invalid.
# RU: Построить свежие декларации Projection по типам Idevalue и шаблонам
# каталога. Получение этих данных может блокировать поток. Вернуть nil,
# если источник недоступен или структура шаблонов неверна.
projection(): array of ref Idecomplete->Item
{
    values := load Idevalue Idevalue->PATH;
    if (values == nil) {
        return nil;
    }
    sys := load Sys Sys->PATH;
    metadata := catalog(sys, "projection");
    if (len metadata != 2 || len metadata[0].parameters != 2) {
        return nil;
    }
    template := metadata[0];
    types := values->types();
    count := 1; # Reserve the tofloat alias for real / Место для псевдонима tofloat типа real.
    for (i := 0; i < len types; i++) {
        if (types[i].helper != "") {
            count++;
        }
    }
    result := array[count] of ref Idecomplete->Item;
    next := 0;
    for (i = 0; i < len types; i++) {
        t := types[i];
        if (t.helper == "") {
            continue;
        }
        name := "Projection." + t.helper;
        bits := "";
        if (t.bits != 0) {
            bits = " (" + string t.bits + " bits)";
        }
        details := description(template.documentation, array[] of {t.name, t.base, bits});
        arguments := array[len template.parameters] of ref Idecomplete->Parameter;
        for (index := 0; index < len arguments; index++) {
            p := template.parameters[index];
            arguments[index] = ref Idecomplete->Parameter(p.name, p.type_name, p.optional, p.summary);
        }
        result[next++] = ref Idecomplete->Item(name, template.kind,
            name + template.signature, details, arguments);
        if (t.kind == Idevalue->Real) {
            alias := metadata[1];
            alias.parameters = arguments;
            result[next++] = alias;
        }
    }
    return result;
}
