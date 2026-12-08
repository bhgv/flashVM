# Copyright (c) 2026 bhgv
# EN: Copy and encode the desktop's bounded history of saved files.
# RU: Копировать и кодировать ограниченный список сохранённых файлов.

implement Iderecent;
include "iderecent.m";


# Return a fresh bounded history, deduplicating exact paths without touching disk.
# Empty paths leave the copied history unchanged. Caller owns all returned values.
remember(paths: array of string, path: string): array of string
{
    result := array[Limit] of string;
    used := 0;
    if (path != "") {
        result[used++] = path;
    }
    for (index := 0; index < len paths && used < len result; index++) {
        if (paths[index] != "" && paths[index] != path) {
            result[used++] = paths[index];
        }
    }
    return result;
}


# Encode display-only labels. Replace controls before adding separators; preserve
# the original full paths solely in the application owner for Open admission.
labels(paths: array of string, limit: int): string
{
    result := "";
    for (index := 0; index < limit && index < Limit; index++) {
        name := "(empty)";
        if (index < len paths && paths[index] != "") {
            name = paths[index];
        }
        if (len name > 28) {
            name = name[len name - 28:];
        }
        for (scalar := 0; scalar < len name; scalar++) {
            value := name[scalar];
            if (value < 32 || value == 127 || value == 16r85 || value == 16r2028 || value == 16r2029) {
                name[scalar] = ' ';
            }
        }
        result += string (index + 1) + ": " + name + "\n";
    }
    return result;
}


# Use scalar lengths so the stored list can contain file names with whitespace.
# Хранить длины в символах, чтобы имена могли содержать пробелы и переводы строк.
encode(paths: array of string): string
{
    text := "";
    for (index := 0; index < len paths && index < Limit; index++) {
        if (paths[index] != "" && len paths[index] <= 256) {
            text += string len paths[index] + ":" + paths[index];
        }
    }
    return text;
}


decode(text: string): array of string
{
    paths := array[Limit] of string;
    at := 0;
    for (index := 0; index < Limit && at < len text; index++) {
        size := 0;
        start := at;
        while (at < len text && text[at] >= '0' && text[at] <= '9' && at - start < 3) {
            size = size * 10 + text[at++] - '0';
        }
        if (size <= 0 || size > 256 || at >= len text || text[at++] != ':' || size > len text - at) {
            break;
        }
        paths[index] = text[at:at + size];
        at += size;
    }
    return paths;
}
