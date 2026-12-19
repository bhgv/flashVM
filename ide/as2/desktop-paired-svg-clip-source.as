// Copyright (c) 2026 bhgv
// EN: Open and maintain one source buffer per MovieClip and language.
// RU: Открывать и вести по одному исходнику для каждого языка MovieClip.


// EN: Look up a published record using its one-based slot.
// RU: Найти запись опубликованного вида по её номеру.
desktopClipEntry = function(editor, slot) {
    var list = editor.frame[9][3];
    var at = 0;
    var entry = false;
    while (!entry * Math.max(0, list.length - at)) {
        if (!(list[at][0] - slot)) {
            entry = list[at];
        }
        at = at + 1;
    }
    return entry;
};


// EN: Reserve disjoint draft keys for the sixteen definitions of each profile.
// RU: Развести ключи черновиков шестнадцати определений каждого профиля.
desktopClipDraftKey = function(slot, profile) {
    var offsets = [0, 16, 0, 32];
    return slot + offsets[profile];
};


// EN: Keep the original AS2 metadata field and assign AS1 and AS3 their own fields.
// RU: Сохранить поле AS2 и предоставить отдельные поля AS1 и AS3.
desktopClipSourceField = function(profile) {
    var fields = [0, 3, 2, 4];
    return fields[profile];
};


// EN: Treat an absent slot in a legacy record as an empty source.
// RU: Считать отсутствующее поле старой записи пустым исходником.
desktopClipSourceValue = function(info, field) {
    var source = info[field];
    if (!source) {
        source = "";
    }
    return source;
};


// EN: Open the existing code window or obtain its source from the document queue.
// RU: Поднять существующее окно кода или получить исходник по очереди документа.
openDesktopClipSource = function(editor, slot, profile) {
    if (profile != 1 && profile != 3) {
        profile = 2;
    }
    var key = _root.desktopClipDraftKey(slot, profile);
    var entry = _root.desktopClipEntry(editor, slot);
    if (!!entry[3] * !editor.closed) {
        var draft = editor.clipDrafts[key];
        var added = !draft;
        var replacing = false;
        if (!!draft * !!(draft.number - entry[3])) {
            replacing = true;
            var retired = _root.requestDesktopClipClose(draft, function() {
                var opened = _root.openDesktopClipSource(editor, slot, profile);
            }, false);
        }
        if (!draft) {
            draft = [];
            desktopClipWindowSerial = desktopClipWindowSerial + 1;
            draft.windowId = desktopClipWindowSerial;
            draft.editor = editor;
            draft.slot = slot;
            if (profile == 2) {
                draft.debugUnit = slot * 128 + 1;
            }
            draft.number = entry[3];
            draft.title = entry[1];
            draft.key = key;
            draft.profile = profile;
            draft.sourceField = _root.desktopClipSourceField(profile);
            draft.language = "as" + profile;
            draft.queue = [];
            draft.rows = 0;
            draft.base = 0;
            draft.saved = 0;
            draft.synced = 0;
            var offset = draft.windowId - 7 * Math.floor(draft.windowId / 7);
            draft.x = 150 + 18 * offset;
            draft.y = 70 + 18 * offset;
            draft.message = "Reading MovieClip source";
            editor.clipDrafts[key] = draft;
            var bound = _root.bindDesktopClipWindow(draft, desktopFrontWidth, desktopFrontHeight);
            var reading = _root.readDesktopClipSource(draft);
        }
        if (!replacing) {
            var raised = _root.focusDesktopClipWindow(draft, added);
        }
    }
};


// EN: Copy accepted UTF-8 bytes off-owner before starting the standard editor worker.
// RU: Скопировать принятые байты UTF-8 в рабочем потоке до запуска редактора.
readDesktopClipSource = function(draft) {
    var editor = draft.editor;
    var queued = _root.queueDesktopEditorJob(editor, ["clipSourceRead", draft.slot], function(reply) {
        if (!draft.closed * !editor.closed) {
            var info = reply[2];
            if (!!info * !(info[0] - draft.number)) {
                draft.original = _root.desktopClipSourceValue(info, draft.sourceField);
                var task = _root.readDesktopFrameText(draft.original, _root.desktopFrameBytes, _root.desktopFrameUTF8Text);
                draft.check = task;
                var observed = task.onDone(function(result) {
                    if (!draft.closed * !editor.closed) {
                        draft.check = false;
                        var value = result.value;
                        if (!result.status * !!value * !value.indexOf("k")) {
                            draft.message = "";
                            var started = _root.startDesktopEditorWorker(draft, value.substr(1), 0, 0);
                            var resized = _root.resizeDesktopEditor(draft);
                        } else {
                            draft.message = "Could not read the MovieClip source";
                        }
                        var shown = _root.showDesktopClipSource(draft);
                    }
                });
            } else {
                var closed = _root.closeDesktopClipWindow(draft);
            }
        }
    });
};


// EN: Show the current editor status and publish the floating layer.
// RU: Показать состояние редактора и опубликовать плавающий слой.
showDesktopClipSource = function(draft) {
    draft.pane.status.text = draft.message;
    var controls = _root.paintDesktopClipButtons(draft);
    var shown = _root.presentDesktopEditor();
};


// EN: Keep titles current and retire drafts whose exact definition was dropped.
// RU: Обновить заголовки и закрыть черновики удалённых определений.
syncDesktopClipSources = function(editor) {
    var at = 1;
    while (Math.max(0, editor.clipDrafts.length - at)) {
        var draft = editor.clipDrafts[at];
        if (draft) {
            var entry = _root.desktopClipEntry(editor, draft.slot);
            if (!!entry[3] * !(entry[3] - draft.number)) {
                draft.title = entry[1];
                draft.pane._desktopSourceTitle = draft.title + " · AS" + draft.profile;
                draft.pane.caption.text = draft.pane._desktopSourceTitle;
                if (draft.detached) {
                    draft.detached = false;
                    draft.buttonsDrawn = false;
                    draft.message = "";
                    var shown = _root.showDesktopClipSource(draft);
                }
            } else {
                if (_root.dirtyDesktopClipDraft(draft)) {
                    if (!draft.detached) {
                        draft.detached = true;
                        draft.buttonsDrawn = false;
                        draft.message = "MovieClip was removed. Undo or copy the draft.";
                        var shown = _root.showDesktopClipSource(draft);
                    }
                } else {
                    var closed = _root.closeDesktopClipWindow(draft);
                }
            }
        }
        at = at + 1;
    }
};
