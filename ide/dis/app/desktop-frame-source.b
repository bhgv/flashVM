# Copyright (c) 2026 bhgv
# EN: Coordinate dialect editors, frame compilation and workspace source files.
# RU: Связать редакторы диалектов, компиляцию кадров и файлы рабочего каталога.


# EN: Select the English or Russian message for this desktop's confirmed language.
# RU: Выбрать английское или русское сообщение по подтверждённому языку стола.
frametext(desktop: ref DesktopState, english, russian: string): string
{
    if (desktop.lessonlanguage) {
        return russian;
    }
    return english;
}


# EN: Explain where to persist an applied frame in the scene or clip at slot.
# RU: Подсказать, как сохранить принятый кадр в сцене или клипе окна slot.
framesaved(desktop: ref DesktopState, slot, frame: int): string
{
    if (librarydraftstate(desktop, slot) != nil) {
        return frametext(desktop, "Frame " + string frame + " updated. Apply the timeline, then save the SVG.",
            "Кадр " + string frame + " изменён. Примените таймлайн и сохраните SVG.");
    }
    return frametext(desktop, "Frame " + string frame + " updated. Save the SVG.",
        "Кадр " + string frame + " изменён. Сохраните SVG.");
}


# EN: Check a frozen draft of the given profile with the project's frame compiler.
# Return hex or the empty marker, source line, UTF-8 byte span and error. The source stays private.
# RU: Проверить снимок черновика заданного диалекта компилятором кадров проекта.
# Вернуть hex или признак пустоты, строку, байтовый диапазон UTF-8 и ошибку. Исходник остаётся в черновике.
checkscripttext(desktop: ref DesktopState, text: string, profile: int): (string, int, int, int, string)
{
    bytes := array of byte text;
    if (len bytes > FrameSourceLimit) {
        return ("", 0, -1, 0, frametext(desktop, "Source exceeds 8192 UTF-8 bytes.", "Код длиннее 8192 байт UTF-8."));
    }
    if (!len bytes) {
        return ("~", 0, -1, 0, "");
    }
    native := load Fircompiler Fircompiler->PATH;
    if (native == nil) {
        return ("", 0, -1, 0, frametext(desktop, "Frame compiler is unavailable.", "Компилятор кадров недоступен."));
    }
    line, offset, length: int;
    error: string;
    language := Fircompiler->AS2;
    if (profile == 1) {
        language = Fircompiler->AS1;
    }
    if (profile == 3) {
        (line, offset, length, error) = as3clipdiagnostic(native, bytes);
    } else {
        (status, nil, nil, diagnostic, nil, row, start, span, nil, note) :=
            native->compile(language, Fircompiler->Actions, 0, bytes, "");
        if (status != Fircompiler->Ok) {
            error = diagnostic;
            if (note != "") {
                error = note;
            } else if (diagnostic == "AS2 View rejected this syntax or exceeded a profile limit") {
                error = frametext(desktop, "AS2 frame syntax is invalid or outside the supported profile.",
                    "Синтаксис кадра AS2 неверен или выходит за пределы поддерживаемого профиля.");
            }
            (line, offset, length) = (row, start, span);
        }
    }
    if (error != "") {
        return ("", line, offset, length, error);
    }
    return (runhex(bytes), 0, -1, 0, "");
}


# EN: Bind the shelf command to slot's displayed scene revision before opening
# the source editor, clearing one script or prompting for its workspace file.
# RU: Привязать команду полки к показанной ревизии окна до открытия редактора,
# очистки скрипта или запроса имени файла в рабочем каталоге.
framesourcecommand(desktop: ref DesktopState, slot, operation, profile: int)
{
    panes := desktop.panes;
    if (operation == panes->ImportFrameSource || operation == panes->ExportFrameSource) {
        beginvectorfieldprofile(desktop, slot, operation, profile);
        if (!desktop.modal) {
            name := "AS" + string profile;
            objectnote(desktop, frametext(desktop, "No " + name + " source on this frame.",
                "В этом кадре нет кода " + name + "."), 0);
        }
        return;
    }
    result := panecall(desktop.windows[slot-1], panes->VectorControl, "",
        ref Uibridge->Message(Uibridge->Request, 0, operation, desktop.shown[slot-1].revision, profile, 0, ""));
    if (result.status != Idecore->Ok) {
        objectnote(desktop, frametext(desktop, "Reopen the current frame.", "Откройте кадр заново."), 0);
    } else if (operation == panes->ReadFrameSource) {
        (nil, nil) = registerscript(desktop, slot, profile, result.rangefirst, result.transfer);
    } else {
        objectnote(desktop, framesaved(desktop, slot, result.rangefirst), 1);
    }
}


# EN: Complete a ticketed file prompt. Check the original revision and frame
# before exclusive recovery or compiled import. Return a retryable error or empty.
# RU: Завершить файловый запрос с билетом. Проверить ревизию и кадр перед
# созданием нового файла или импортом с компиляцией. Вернуть ошибку или пустую строку.
vectorfilefield(desktop: ref DesktopState, path: string): string
{
    if (desktop.modal == desktop.desk->ImageImportModal) {
        return importsceneimage(desktop, path);
    }
    if (desktop.modal == desktop.desk->SceneExportModal) {
        return exportscenefile(desktop, path);
    }
    panes := desktop.panes;
    profile := desktop.fieldprofile;
    name := "AS" + string profile;
    owner := desktop.windows[desktop.filetarget-1];
    info := panecall(owner, panes->VectorControl, "", ref Uibridge->Message(Uibridge->Request,
        0, panes->ReadFrameSource, desktop.fieldrevision, profile, 0, ""));
    changed := frametext(desktop, "Timeline changed. Reopen this field.", "Таймлайн изменился. Откройте поле заново.");
    if (info.status != Idecore->Ok || info.rangefirst != desktop.fieldindex) {
        return changed;
    }
    (nil, fields) := desktop.sys->tokenize(info.transfer, "|");
    epoch := int hd fields;
    saved := hd tl tl tl tl fields;
    files := desktop.files;
    if (desktop.modal == desktop.desk->FrameExportModal) {
        if (saved == "~" || files->writebytes(desktop.sys, path, as3unhex(saved), 1) != files->Ok) {
            return frametext(desktop, "Choose an unused writable path.", "Укажите новое имя файла для записи.");
        }
        objectnote(desktop, frametext(desktop, name + " source saved.", "Исходник " + name + " сохранён."), 1);
        return "";
    }
    (status, text) := files->read(desktop.sys, path, FrameSourceLimit);
    if (status != files->Ok || text == "") {
        return frametext(desktop, "Choose a UTF-8 file of 1 to 8192 bytes.", "Выберите файл UTF-8 от 1 до 8192 байт.");
    }
    (encoded, line, nil, nil, error) := checkscripttext(desktop, text, profile);
    if (error != "") {
        if (line > 0) {
            error = string line + " " + error;
        }
        return error;
    }
    result := panecall(owner, panes->VectorControl, "", ref Uibridge->Message(Uibridge->Request,
        0, panes->ApplyFrameSource, epoch, profile, info.rangefirst, string profile + "|" + saved + "|" + encoded));
    if (result.status != Idecore->Ok) {
        return changed;
    }
    objectnote(desktop, framesaved(desktop, desktop.filetarget, info.rangefirst), 1);
    return "";
}
