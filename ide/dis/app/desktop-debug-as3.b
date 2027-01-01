# Copyright (c) 2026 bhgv
# EN: Rebuild a paused native AS3 project from its exact sources and applied drafts.
# RU: Пересобирать нативный проект AS3 из точных исходников и принятых правок.

As3InputLimit: con 9; # Matches the native AS3 editor project limit.


# EN: Retain the selected source order and original scene snapshot on the Dis owner.
# RU: Хранить порядок исходников и снимок плана сцены у владельца Dis.
As3MovieProject: adt
{
    inputs: array of (string, array of byte); # Entry first, then sources and optional scene.
};


# EN: Decode exact compiler-generated hexadecimal path or source bytes.
# RU: Декодировать точные шестнадцатеричные байты пути или исходника из компилятора.
as3unhex(text: string): array of byte
{
    if (len text & 1) {
        return nil;
    }
    data := array[len text / 2] of byte;
    for (i := 0; i < len data; ++i) {
        value := 0;
        for (n := 0; n < 2; ++n) {
            digit := text[2*i+n];
            if (digit >= '0' && digit <= '9') {
                digit -= '0';
            } else if (digit >= 'a' && digit <= 'f') {
                digit -= 'a' - 10;
            } else {
                return nil;
            }
            value = (value << 4) | digit;
        }
        data[i] = byte value;
    }
    return data;
}


# EN: Preserve the ordinary editor's slot when its only name is a lesson
# or draft label. Paired AS3 has the source in ABC1, so its unused source
# field carries the same E record as AVM1. Keep the Apply generation separate.
# RU: Сохранить окно обычного редактора, даже если у примера или черновика
# есть только заголовок. В парном AS3 исходник уже есть в ABC1. В свободном
# поле передаём запись E как для AVM1. Поколение пересборки остаётся отдельно.
publisheditorrun(desktop: ref DesktopState, slot: int, name, intent: string,
    result: Idedeskpane->Reply, includes: array of (string, array of byte))
{
    if (intent != "debug") {
        publishrun(desktop, 2, 0, name, result.launchsource, nil, result.artifact);
        return;
    }
    source := result.launchsource;
    session := 0;
    if (domains->suffix(name) == ".as3") {
        session = rememberas3movie(desktop, result.symbols, includes);
        if (desktop.snapshotmode == "paired-as3") {
            source = "E|" + string slot + "|" + runhex(array of byte name) + "\n";
        }
    } else if (desktop.snapshotmode == "paired-as3") {
        publishstandalonedebug(desktop, slot, name, source, result.symbols, result.artifact);
        return;
    }
    publishrun(desktop, 3, session, name, source, result.symbols, result.artifact);
}


# EN: Save every selected source including dependencies discovered through VFS.
# RU: Сохранить каждый выбранный исходник, включая найденные через VFS зависимости.
rememberas3movie(desktop: ref DesktopState, symbols: array of byte,
    includes: array of (string, array of byte)): int
{
    desktop.as3movie = nil;
    (size, rows) := desktop.sys->tokenize(string symbols, "\n");
    if (size < 2 || size > As3InputLimit + 1 || hd rows != "ABC1") {
        return 0;
    }
    inputs := array[As3InputLimit] of (string, array of byte);
    used := 0;
    for (rows = tl rows; rows != nil; rows = tl rows) {
        row := hd rows;
        for (space := 0; space < len row && row[space] != ' '; ++space) {
        }
        path := string as3unhex(row[:space]);
        if (path == "" || space == len row) {
            return 0;
        }
        data := as3unhex(row[space+1:]);
        if (data == nil && space+1 < len row) {
            return 0;
        }
        inputs[used++] = (path, data);
    }
    for (i := 0; i < len includes && used < len inputs; ++i) {
        (path, nil) := includes[i];
        if (domains->suffix(path) == ".swlp") {
            inputs[used++] = includes[i];
        }
    }
    desktop.as3movie = ref As3MovieProject(inputs[:used]);
    desktop.as3movieid++;
    return desktop.as3movieid;
}


# EN: Overlay counted workspace paths and scalar lengths from the editor message.
# RU: Наложить правки по путям и длинам в скалярных символах из сообщения редактора.
as3movieinputs(original: array of (string, array of byte), edits: string): array of (string, array of byte)
{
    inputs := array[As3InputLimit] of (string, array of byte);
    used := len original;
    for (i := 0; i < used; ++i) {
        inputs[i] = original[i];
    }
    for (at := 0; at < len edits;) {
        for (space := at; space < len edits && edits[space] >= '0' && edits[space] <= '9'; ++space) {
        }
        if (space == at || space - at > 5 || space == len edits || edits[space] != ' ') {
            return nil;
        }
        length := int edits[at:space];
        for (end := space+1; end < len edits && edits[end] != '\n'; ++end) {
        }
        if (length > Fircompiler->MaxSource || length > len edits - end - 1) {
            return nil;
        }
        path := edits[space+1:end];
        if (!chooserpath(path) || (domains->suffix(path) != ".as3" && domains->suffix(path) != ".as")) {
            return nil;
        }
        at = end+1;
        data := array of byte edits[at:at+length];
        if (len data > Fircompiler->MaxSource) {
            return nil;
        }
        for (slot := 0; slot < used; ++slot) {
            (name, nil) := inputs[slot];
            if (name == path) {
                break;
            }
        }
        if (slot == len inputs) {
            return nil;
        }
        inputs[slot] = (path, data);
        if (slot == used) {
            ++used;
        }
        at += length;
    }
    return inputs[:used];
}


# EN: Return a checked candidate without disturbing the current guest or admitting any edit.
# RU: Вернуть проверенный образ, не меняя текущий ролик и не принимая правку заранее.
rebuildas3movie(desktop: ref DesktopState, generation: int, source: string): Idedeskpane->Reply
{
    result: Idedeskpane->Reply;
    result.status = Idecore->Conflict;
    project := desktop.as3movie;
    if (project == nil || generation != desktop.as3movieid) {
        result.diagnostic = "The AS3 project is no longer active.";
        return result;
    }
    inputs := as3movieinputs(project.inputs, source);
    compiler := load Idecompiler Idecompiler->PATH;
    native := load Fircompiler Fircompiler->PATH;
    if (inputs == nil || compiler == nil || native == nil) {
        result.diagnostic = "Could not read the applied AS3 project sources.";
        return result;
    }
    (path, text) := inputs[0];
    (stage, image, symbols, message, nil, line, nil, nil, file, note) :=
        compiler->project(native, 0, 1, text, path, inputs[1:]);
    if (stage != Fircompiler->Ok) {
        result.diagnostic = message;
        if (line > 0) {
            if (file == "") {
                file = path;
            }
            result.diagnostic = file + ":" + string line + ": " + note;
        }
        return result;
    }
    result.status = Idecore->Ok;
    result.revision = 0;
    result.saved = 0;
    result.anchor = 0;
    result.caret = 0;
    result.transfer = runhex(symbols) + "\n" + runhex(image);
    return result;
}
