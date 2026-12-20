# Copyright (c) 2026 bhgv
# EN: Validate a workspace image and submit an atomic scene import.
# RU: Проверить растр из рабочего каталога и записать импорт одной правкой.

# EN: Open the root scene's import dialog or report the unavailable target.
# RU: Открыть диалог импорта сцены или сообщить о недоступной цели.
beginimagefield(desktop: ref DesktopState, slot: int)
{
    beginvectorfield(desktop, slot, Idedeskpane->ReadImageImport);
    if (!desktop.modal) {
        objectnote(desktop, frametext(desktop, "Open a root timeline with a free library slot and an unlocked visible layer.",
            "Откройте таймлайн сцены со свободным слотом и видимым незаблокированным слоем."), 0);
    }
}

# EN: Snapshot the exact frame and layer, then display an ordinary VFS path.
# RU: Запомнить кадр и слой и показать обычный путь в рабочем каталоге.
bindimageimport(desktop: ref DesktopState, target: string)
{
    desktop.imagebinding = target;
    desktop.fields->set(desktop.field, "/image.png", 1);
    desktop.modal = desktop.desk->ImageImportModal;
}

# EN: Encode the checked bytes in one allocation for the canonical library record.
# RU: Закодировать проверенные байты в одном буфере для записи библиотеки.
librarybase64(bytes: array of byte): string
{
    digits := array of byte "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    result := array[((len bytes+2)/3)*4] of byte;
    out := 0;
    for (i := 0; i < len bytes; i += 3) {
        first := int bytes[i];
        second := 0;
        third := 0;
        if (i+1 < len bytes) {
            second = int bytes[i+1];
        }
        if (i+2 < len bytes) {
            third = int bytes[i+2];
        }
        result[out++] = digits[first >> 2];
        result[out++] = digits[((first & 3) << 4) | (second >> 4)];
        result[out] = byte '=';
        result[out+1] = byte '=';
        if (i+1 < len bytes) {
            result[out] = digits[((second & 15) << 2) | (third >> 6)];
        }
        if (i+2 < len bytes) {
            result[out+1] = digits[third & 63];
        }
        out += 2;
    }
    return string result;
}

# EN: Read once through the workspace and reuse the native decoder to verify pixels and dimensions.
# RU: Один раз прочитать файл из рабочей области и проверить пиксели и размеры штатным декодером.
importsceneimage(desktop: ref DesktopState, path: string): string
{
    panes := desktop.panes;
    owner := desktop.windows[desktop.filetarget-1];
    revision := desktop.fieldrevision;
    info := panecall(owner, panes->VectorControl, "", ref Uibridge->Message(Uibridge->Request,
        0, panes->ReadImageImport, revision, 0, 0, ""));
    if (info.status != Idecore->Ok || info.transfer != desktop.imagebinding) {
        return frametext(desktop, "Scene changed. Reopen image import.", "Сцена изменилась. Откройте импорт заново.");
    }
    (status, data) := desktop.files->readbytes(desktop.sys, path, 196608);
    if (status != Idefileops->Ok || len data == 0) {
        return frametext(desktop, "Choose an image in the workspace up to 192 KiB.",
            "Укажите изображение из рабочего каталога размером до 192 КиБ.");
    }
    native := load Fircompiler Fircompiler->PATH;
    if (native == nil) {
        return frametext(desktop, "Image decoder unavailable.", "Декодер растра недоступен.");
    }
    (header, nil) := native->scene(data, Fircompiler->SceneImage);
    if (len header == 0) {
        return frametext(desktop, "Invalid PNG, JPEG or GIF, or too many pixels.",
            "Некорректный PNG, JPEG или GIF либо слишком много пикселей.");
    }
    (nil, target) := desktop.sys->tokenize(info.transfer, "|");
    result := panecall(owner, panes->VectorControl, string header + "|" + librarybase64(data),
        ref Uibridge->Message(Uibridge->Request, 0, panes->ApplyImageImport, revision, 0, int hd target, hd tl target));
    if (result.status != Idecore->Ok) {
        return frametext(desktop, "The scene changed or cannot hold this image.",
            "Сцена изменилась или в ней превышен лимит ресурсов.");
    }
    objectnote(desktop, frametext(desktop, "Image imported. Save the SVG.", "Изображение импортировано. Сохраните SVG."), 1);
    return "";
}
