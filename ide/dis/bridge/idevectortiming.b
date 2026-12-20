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


# EN: Split a checked timeline or library prefix after timing at offset at.
# Retain exact script rows for the clip merge and return the first definition offset.
# RU: Разделить проверенный таймлайн или префикс после строки темпа с позиции at.
# Для слияния клипа вернуть начало определений и точные строки кода.
movieheader(rows: string, at: int): (int, string)
{
    scripts := "";
    while (at < len rows && (rows[at] == 'S' || rows[at] == 'N')) {
        end := librarylineend(rows, at);
        if (rows[at] == 'S') {
            scripts += rows[at:end];
        }
        at = end;
    }
    return (at, scripts);
}


# EN: Insert, replace or remove one label at frame in checked rows, stopping before
# the first library definition. The SVG parser checks uniqueness before publication.
# RU: Вставить, заменить или удалить метку кадра в проверенных строках до начала
# библиотеки. Парсер SVG проверит уникальность до публикации.
movielabel(rows: string, frame: int, name: string): string
{
    first := 0;
    tail := 0;
    while (first < len rows && (rows[first] == 'M' || rows[first] == 'S' || rows[first] == 'N')) {
        end := librarylineend(rows, first);
        if (rows[first] == 'N') {
            bar := first + 2;
            while (rows[bar] != '|') {
                bar++;
            }
            number := int rows[first+2:bar];
            if (number >= frame) {
                if (number == frame) {
                    tail = end;
                }
                break;
            }
        }
        first = tail = end;
    }
    row := "";
    if (name != "") {
        row = "N|" + string frame + "|" + name + "\n";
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
    if (rows == "" || frame < 1 || frame > SceneFrames || field < FrameLabel || field > FrameMinimum) {
        return ("", "", "");
    }
    if (field == FrameLabel) {
        if (!write) {
            (nil, label, nil) := mixedexposure(doc, frame);
            return (label, doc.project, rows);
        }
        if (text != "" && !validobjectid(text)) {
            return ("", "", "");
        }
        rows = movielabel(rows, frame, text);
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
