# Copyright (c) 2026 bhgv
# EN: Validate stored source and identities without running the authored code.
# RU: Проверять сохранённый код и идентичность без исполнения исходника.


# EN: Check the copied source envelope without compiling or executing it.
# RU: Проверить оболочку скопированного исходника без компиляции и исполнения.
sceneaction(text: string): int
{
    if (len text < 2 || len text > SceneActionHex || len text%2 != 0) {
        return 0;
    }
    for (i := 0; i < len text; i++) {
        c := text[i];
        if (!(c >= '0' && c <= '9') && !(c >= 'a' && c <= 'f')) {
            return 0;
        }
    }
    return 1;
}


# EN: Admit one completed group as a linked MovieClip. Record its serial
# and linkage only after checking the registration rectangle and script.
# RU: Принять законченную группу как MovieClip. Записать номер и ID после
# проверки рамки регистрации и кода.
sceneclip(sys: Sys, line: string, r: ref Reader, groups, clipnumbers: array of int,
    clipids: array of string): int
{
    words := sceneitems(sys, line, "|", 7);
    if (words == nil) {
        return 0;
    }
    slot := integer(words[1], r)-1;
    number := integer(words[2], r);
    id := words[3];
    width := integer(words[4], r);
    height := integer(words[5], r);
    return slot >= 0 && slot < SceneSlots && groups[slot] &&
        (words[6] == "~" || sceneaction(words[6])) &&
        sceneclipidentity(slot, number, id, width, height, clipnumbers, clipids);
}


# EN: Reserve a unique MovieClip number and export ID with a bounded registration rectangle.
# RU: Зарезервировать уникальные номер и ID MovieClip с ограниченной рамкой регистрации.
sceneclipidentity(slot, number: int, id: string, width, height: int,
    clipnumbers: array of int, clipids: array of string): int
{
    if (clipnumbers[slot] || number <= 0 || !validobjectid(id) || width < 1 || width > 1000 ||
        height < 1 || height > 600) {
        return 0;
    }
    for (i := 0; i < SceneSlots; i++) {
        if (clipnumbers[i] == number || clipids[i] == id) {
            return 0;
        }
    }
    clipnumbers[slot] = number;
    clipids[slot] = id;
    return 1;
}


# EN: Admit one AS1 or AS3 variant for an already declared MovieClip.
# RU: Принять один вариант AS1 или AS3 уже объявленного MovieClip.
sceneclipsource(sys: Sys, line: string, r: ref Reader, numbers, sources: array of int): int
{
    words := sceneitems(sys, line, "|", 4);
    if (words == nil || !sceneaction(words[3])) {
        return 0;
    }
    slot := integer(words[1], r)-1;
    profile := integer(words[2], r);
    if (r.bad || slot < 0 || slot >= len numbers || !numbers[slot] || (profile != 1 && profile != 3)) {
        return 0;
    }
    mask := 1 << profile;
    if ((sources[slot] & mask) != 0) {
        return 0;
    }
    sources[slot] |= mask;
    return 1;
}
