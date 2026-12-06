implement Idebuiltins;
include "sys.m";
include "idefileops.m";
include "idecomplete.m";
include "idebuiltins.m";
include "idevalue.m";
include "vfsnative.m";


# Split the five columns of a provider row, retaining empty cells.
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


# Restore the original order of the argument rows for the current declaration.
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


# Read a fresh provider snapshot from the mounted assets or a standalone package.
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


# Return independent provider rows for publication into Idecomplete.
actionscript(): array of ref Idecomplete->Item
{
    return catalog(load Sys Sys->PATH, "actionscript");
}


limbo(): array of ref Idecomplete->Item
{
    return catalog(load Sys Sys->PATH, "limbo");
}


# Produce overload-aware parameter help from an admitted bounded candidate result.
# candidates/name/argument and copy/result semantics follow idebuiltins.m.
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


# Expand the positional fields of the external conversion description.
description(template: string, values: array of string): string
{
    parts := "";
    start := 0;
    field := 0;
    for (i := 0; i + 1 < len template && field < len values; i++) {
        if (template[i:i+2] == "%s") {
            parts += template[start:i] + values[field++];
            start = i + 2;
            i++;
        }
    }
    return parts + template[start:];
}


# Build optional library completion from the actual Limbo value module's reflected types.
# No arguments; returns independent Items or nil when the optional module is absent.
# Only metadata is loaded: no receiver getter, conversion or method is evaluated.
projection(): array of ref Idecomplete->Item
{
    values := load Idevalue Idevalue->PATH;
    if(values == nil){
        return nil;
    }
    sys := load Sys Sys->PATH;
    metadata := catalog(sys, "projection");
    if (len metadata != 2 || len metadata[0].parameters != 2) {
        return nil;
    }
    template := metadata[0];
    types := values->types();
    count := 1; # Additional tofloat alias of reflected real, not a second floating type.
    for(i := 0; i < len types; i++){
        if(types[i].helper != ""){
            count++;
        }
    }
    result := array[count] of ref Idecomplete->Item;
    next := 0;
    for(i = 0; i < len types; i++){
        t := types[i];
        if(t.helper == ""){
            continue;
        }
        name := "Projection." + t.helper;
        bits := "";
        if(t.bits != 0){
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
        if(t.kind == Idevalue->Real){
            alias := metadata[1];
            alias.parameters = arguments;
            result[next++] = alias;
        }
    }
    return result;
}
