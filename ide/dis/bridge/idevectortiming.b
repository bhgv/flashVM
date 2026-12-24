# Copyright (c) 2026 bhgv
# EN: Read and splice timing and labels in the leading rows of one checked timeline.
# RU: Читать и менять темп и метки в начальных строках проверенного таймлайна.


# EN: Read FPS, minimum and the first offset after M from validated rows or a
# detached prefix. Absent timing inherits 12 FPS and automatic duration.
# RU: Прочитать частоту, минимум и конец M из проверенных строк или отдельного
# префикса. При отсутствии M взять 12 кадров/с и автоматическую длину.
movietiming(rows: string): (int, int, int)
{
    if (rows == "" || rows[0] != 'M') {
        return (SceneDefaultFps, 0, 0);
    }
    end := librarylineend(rows, 0);
    bar := 2;
    while (rows[bar] != '|') {
        bar++;
    }
    return (int rows[2:bar], int rows[bar+1:end-1], end);
}


# EN: Serialize checked FPS and minimum. Omit the default unless preserving an
# existing explicit row on a round trip through a detached timeline.
# RU: Записать проверенную частоту и минимум. Стандартную пару указывать только
# для сохранения явной строки после редактирования отдельного таймлайна.
timingrow(rate, minimum, explicit: int): string
{
    if (!explicit && rate == SceneDefaultFps && !minimum) {
        return "";
    }
    return "M|" + string rate + "|" + string minimum + "\n";
}


# EN: Skip labels and frame scripts in checked rows after timing, before definitions.
# RU: Пропустить метки и скрипты проверенного таймлайна между темпом и определениями.
movieheader(rows: string, at: int): int
{
    while (at < len rows && movierow(rows[at])) {
        at = librarylineend(rows, at);
    }
    return at;
}


# EN: Recognize timeline metadata after the optional timing row.
# RU: Распознать метаданные таймлайна после необязательной строки темпа.
movierow(code: int): int
{
    return code == 'N' || code == 'I' || code == 'S' || code == 'J';
}


# EN: Locate one source or label row in the checked timeline. Return its start, the
# next offset and the old payload. Missing rows use a zero-width insertion point.
# RU: Найти строку S или N в проверенном таймлайне. Вернуть начало, смещение
# следующей строки и прежние данные. Для новой строки границы совпадают.
movierange(rows: string, frame, kind: int): (int, int, string)
{
    at := 0;
    insert := -1;
    while (at < len rows && (rows[at] == 'M' || movierow(rows[at]))) {
        end := librarylineend(rows, at);
        if (rows[at] == kind) {
            bar := at + 2;
            while (rows[bar] != '|') {
                bar++;
            }
            number := int rows[at+2:bar];
            if (number == frame) {
                return (at, end, rows[bar+1:end-1]);
            }
            if (number > frame) {
                break;
            }
            insert = -1;
        } else if (kind != 'N' && rows[at] == 'N' && insert < 0) {
            insert = at;
        }
        at = end;
    }
    if (insert >= 0) {
        at = insert;
    }
    return (at, at, "");
}


# EN: Splice the selected metadata row, preserving all other dialects.
# RU: Заменить выбранную строку метаданных, сохранив остальные диалекты.
moviesplice(rows: string, frame, kind: int, text: string): string
{
    (first, tail, old) := movierange(rows, frame, kind);
    if (text == old) {
        return rows;
    }
    row := "";
    if (text != "") {
        row[0] = kind;
        row += "|" + string frame + "|" + text + "\n";
    }
    return rows[:first] + row + rows[tail:];
}


# EN: Read the field of a checked document or validate its replacement text.
# Return the value, project and rows. Empty project signals rejection, never mutate doc.
# RU: Прочитать поле проверенного документа или проверить текст замены.
# Вернуть значение, проект и строки. Пустой проект означает отказ, doc не меняется.
moviefield(doc: ref Document, frame, field, write: int, text: string): (string, string, string)
{
    rows := doc.scene;
    if (rows == "" || frame < 1 || frame > SceneFrames || field < FrameLabel || field > FrameScriptAS3) {
        return ("", "", "");
    }
    if (field == FrameLabel || field >= FrameScript) {
        kind := 'N';
        if (field == FrameScript) {
            kind = 'S';
        } else if (field == FrameScriptAS1) {
            kind = 'I';
        } else if (field == FrameScriptAS3) {
            kind = 'J';
        }
        (nil, nil, old) := movierange(rows, frame, kind);
        if (!write || text == old) {
            return (old, doc.project, rows);
        }
        if (text != "" && ((kind == 'N' && !validobjectid(text)) || (kind != 'N' && !sceneaction(text)))) {
            return ("", "", "");
        }
        rows = moviesplice(rows, frame, kind, text);
    } else {
        (rate, minimum, after) := movietiming(rows);
        value := rate;
        if (field == FrameMinimum) {
            value = minimum;
        }
        if (!write || text == string value) {
            return (string value, doc.project, rows);
        }
        if (len text < 1 || len text > 3 || string int text != text) {
            return ("", "", "");
        }
        if (field == FrameRate) {
            rate = int text;
        } else {
            minimum = int text;
        }
        if (rate < 1 || rate > SceneMaxFps || minimum < 0 || minimum > SceneFrames) {
            return ("", "", "");
        }
        rows = timingrow(rate, minimum, 0) + rows[after:];
    }
    if (rows == doc.scene) {
        return (text, doc.project, rows);
    }
    return (text, withclipmetadata(doc, rows), rows);
}

# EN: Move all source rows with a key in one staged prefix. A destination
# script reserves its dialect. Fail atomically if both frames contain it.
# RU: Перенести скрипты ключа в подготовленном префиксе. Скрипт назначения
# занимает свой диалект. При конфликте ничего не записывать.
movekeysource(prefix: string, source, target: int): (int, string)
{
    mask := 0;
    kinds := "ISJ";
    for (index := 0; index < len kinds; index++) {
        kind := kinds[index];
        (nil, nil, old) := movierange(prefix, source, kind);
        (nil, nil, occupied) := movierange(prefix, target, kind);
        if (occupied != "") {
            if (old != "") {
                return (-1, "");
            }
            continue;
        }
        mask |= 1 << index;
        if (old != "") {
            prefix = moviesplice(prefix, source, kind, "");
            prefix = moviesplice(prefix, target, kind, old);
        }
    }
    return (mask, prefix);
}
