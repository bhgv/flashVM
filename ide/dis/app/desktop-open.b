# Copyright (c) 2026 bhgv
# EN: Open workspace files in the document owner selected by their suffix.
# RU: Открывать файлы проекта во владельце документа, выбранном по расширению.


# EN: Choose the graphics owner for SVG and the source owner for text.
# RU: Выбирать графический редактор для SVG и текстовый для остальных файлов.
workspacekind(path: string): int
{
    if (domains->suffix(path) == ".svg") {
        return Idedeskpane->Vector;
    }
    return Idedeskpane->Editor;
}


# EN: Select the live document for path or reserve a free slot after reading
# and validating it. Return its one-based slot, creation flag and diagnostic.
# RU: Выбрать открытый документ либо занять ячейку после чтения и проверки
# файла. Вернуть номер от единицы, признак создания и сообщение об ошибке.
openworkspacefile(sys: Sys, panes: Idedeskpane, files: Idefileops, windows: array of chan of Idedeskpane->Request,
    shown: array of Idedeskpane->Reply, notices: chan of int, path: string, active: int): (int, int, string)
{
    kind := workspacekind(path);
    free := -1;
    for (index := 0; index < len windows; index++) {
        if (windows[index] == nil) {
            if (free < 0) {
                free = index;
            }
        } else if (shown[index].kind == kind && shown[index].path == path) {
            return (index + 1, 0, "");
        }
    }
    if (kind == panes->Vector && shown[active - 1].kind == kind && shown[active - 1].path == "") {
        # The vector owner admits a replacement only for a saved, idle document.
        result := panecall(windows[active - 1], panes->Open, path, nil);
        if (result.status == Idecore->Ok) {
            return (active, 0, "");
        }
    }
    if (free < 0) {
        return (0, 0, "Desktop window limit reached. Close a window before opening " + path);
    }
    limit := 65536;
    if (kind == panes->Vector) {
        limit = Idevector->MaxSVG;
    }
    (status, contents) := files->read(sys, path, limit);
    if (status != files->Ok) {
        return (0, 0, "Cannot read " + path + " (" + string status + ").");
    }
    owner := panes->startnotified(kind, path, contents, notices, free + 1);
    if (owner == nil) {
        return (0, 0, "Cannot open " + path + " in its editor.");
    }
    windows[free] = owner;
    return (free + 1, 1, "");
}


# EN: Open one workspace path, register a newly created source and focus its owner.
# Return an empty string on success or the diagnostic. File and pane calls can block.
# RU: Открыть путь проекта, зарегистрировать новый источник и передать фокус владельцу.
# Вернуть пустую строку или диагностику. Файловые операции и запросы могут ждать.
activateworkspacefile(desktop: ref DesktopState, path: string, debugopen: int): string
{
    selected, created: int;
    problem: string;
    if (debugopen) {
        (selected, problem) = openlocaldebug(desktop, path);
    } else {
        (selected, created, problem) = openworkspacefile(desktop.sys, desktop.panes, desktop.files,
            desktop.windows, desktop.shown, desktop.notices, path, desktop.active);
    }
    if (selected == 0) {
        return problem;
    }
    if (created) {
        desktop.mdirevision = registersource(desktop.membership, desktop.mdirevision, selected,
            workspacekind(path), desktop.families, desktop.draftnames, path);
    }
    if (selected != desktop.active) {
        panefocuslost(desktop.windows[desktop.active - 1], desktop.panes, desktop.codec);
        desktop.active = selected;
        desktop.control = 0;
        desktop.shift = 0;
    }
    return "";
}


# EN: Admit a file command whose source owner still matches the generation that
# the shelf captured. Layout-only title or geometry changes can occur during sync.
# RU: Принять файловую команду по поколению владельца исходника, даже если
# синхронизация успела поменять заголовок или геометрию раскладки.
shelffiletarget(codec: Uibridge, target: string, windows: array of chan of Idedeskpane->Request,
    generations: array of int): int
{
    data := array of byte target;
    if (len data != 16) {
        return 0;
    }
    (validslot, slot) := codec->parseword(data, 0);
    (validgeneration, generation) := codec->parseword(data, 8);
    if (!validslot || !validgeneration || slot < 1 || slot > len windows || windows[slot - 1] == nil ||
        generation <= 0 || generations[slot - 1] != generation) {
        return 0;
    }
    return slot;
}


# Keep only successful saves in the paired welcome list.
# В список приветствия попадают только успешно сохранённые файлы.
remembersaved(desktop: ref DesktopState, path: string)
{
    desktop.recentpaths = desktop.recents->remember(desktop.recentpaths, path);
    if (desktop.paired) {
        desktop.files->write(desktop.sys, desktop.recents->Store, desktop.recents->encode(desktop.recentpaths));
    }
}
