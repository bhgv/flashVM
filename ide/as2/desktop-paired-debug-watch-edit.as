// Copyright (c) 2026 bhgv
// EN: Edit captured Watch values through their owning Dis or FlashVM session.
// RU: Править захваченные значения Watch через сеанс Dis или FlashVM.


// EN: Edit one captured scalar using the same single-line control as breakpoint conditions.
// RU: Править скаляр снимка в том же однострочном поле, что и условие точки.
openDesktopWatchValue = function(watch, row, pane) {
    var value = row[0];
    var previous = _root.clearDesktopDebugCondition();
    var text = value[4] || "";
    var field = _root.makeDesktopEditorModel(text, 0, text.length);
    var scalars = _root.setDesktopEditorScalars(field);
    var coordinates = _root.setDesktopEditorCoordinates(field);
    field.navigation = _root.makeDesktopEditorNavigation(field);
    field.editor = [];
    field.editor.pane = pane;
    field.valueWatch = watch;
    field.member = value;
    if (watch.disStop) {
        field.disPath = row[1].substr(watch.disRoot.length + 1);
        field.disFrame = watch.disFrame;
        field.stop = watch.disStop;
    } else {
        field.guest = watch.localEditor.sceneMovie;
        field.stop = field.guest.debugStop;
    }
    desktopDebugCondition = field;
    var painted = _root.paintDesktopDebugCondition(field);
};


// EN: Write through the owning guest latch only if the captured stop is still current.
// RU: Передать правку владельцу только для той же остановки.
applyDesktopWatchValue = function(field) {
    if (field.disPath) {
        if (!field.valueWatch.writePending) {
            var sent = _root.submitDesktopDisWatchValue(field);
        }
    } else {
        if (!field.pending) {
            var queued = _root.pollDesktopMovieWatchValue(field);
        }
    }
};


// EN: Poll a queued edit on the same guest, retaining rejected text for correction.
// RU: Опросить правку у того же гостя, оставив отклонённый текст для исправления.
pollDesktopMovieWatchValue = function(field) {
    var watch = field.valueWatch;
    var guest = watch.localEditor.sceneMovie;
    var member = field.member;
    var parent = member[0];
    var reply = false;
    if (guest && guest == field.guest && (field.pending || (watch.ready && guest.debugStop == field.stop))) {
        reply = guest.pollWatchValue(field.stop, parent.charAt(0), parent.substr(1) * 1, member[3], field.text);
    }
    if (reply == null) {
        field.pending = true;
        var awake = _root.wakeDesktopSVGDebug(watch.localEditor);
    } else {
        if (reply) {
            var done = _root.clearDesktopDebugCondition();
        } else {
            field.pending = false;
            field.problem = "Value rejected. Check its type and the current stop.";
            var painted = _root.paintDesktopDebugCondition(field);
        }
    }
};


// EN: Offer edits for captured scalars addressed by declared names or array indices.
// RU: Предлагать правку скалярам с именованным путём или индексом массива.
desktopDisWatchEditable = function(watch, row) {
    var type = row[0][2];
    var path = row[1];
    var editable = watch.disStop && watch.writable && path && !watch.writePending &&
        (type == "word" || type == "byte" || type == "big" || type == "number" || type == "string") &&
        watch.paths[path] && watch.paths[path][0] == row[0];
    if (editable) {
        var parts = path.split("/");
        var index = 1;
        while (index < parts.length && parts[index].indexOf("2b") != 0) {
            index = index + 1;
        }
        editable = index == parts.length;
    }
    return !!editable;
};


// EN: Encode the user's numeric spelling and bind the request to the original frame and value.
// RU: Закодировать введённое число и привязать запрос к исходному кадру и значению.
submitDesktopDisWatchValue = function(field) {
    var watch = field.valueWatch;
    if (!watch.ready || !watch.writable || watch.disStop != field.stop || watch.disFrame != field.disFrame) {
        field.problem = "The selected stop or frame changed.";
    } else {
        var string = field.member[2] == "string";
        var expected = field.member[8];
        var bytes = _root.desktopFrameTextBytes(field.text);
        var encoded = "";
        if (string) {
            encoded = "73";
            if (expected == "-") {
                expected = "";
            }
            expected = "73" + expected;
        }
        var digits = "0123456789abcdef";
        var at = 0;
        var valid = bytes && ((string && bytes.length <= 40) || (!string && bytes.length > 0 && bytes.length <= 48));
        while (valid && at < bytes.length) {
            var byte = bytes[at];
            valid = byte >= 32 && byte != 127 && (string || byte < 127);
            if (valid) {
                encoded = encoded + digits.charAt(byte >> 4) + digits.charAt(byte & 15);
            }
            at = at + 1;
        }
        if (valid) {
            field.pending = true;
            watch.writePending = field;
            var point = field.stop + " " + field.disFrame + " " + field.disPath + " " + expected + " " + encoded;
            var sent = desktopChromeCommands.push([1, 65, point]);
        } else {
            field.problem = "Enter a number in at most 48 characters.";
            if (string) {
                field.problem = "Enter a single line of up to 40 UTF-8 bytes.";
            }
        }
    }
    var painted = _root.paintDesktopDebugCondition(field);
};


// EN: Refresh every alias that changed within this same retained stop.
// RU: Отметить все пути к значениям, изменённым в пределах этой остановки.
markDesktopDisWatchChanges = function(watch, before) {
    var at = 0;
    while (at < watch.pathOrder.length) {
        var path = watch.pathOrder[at];
        var key = watch.paths[path][2] + "/" + path;
        if (before[key] && before[key] != watch.values[key]) {
            watch.changed[path] = true;
        }
        at = at + 1;
    }
};


// EN: Finish the exact outstanding edit, retaining the editor on a refusal.
// RU: Завершить ожидающую правку, оставив редактор открытым при отказе.
finishDesktopDisWatchValue = function(watch, applied) {
    var field = watch.writePending;
    watch.writePending = false;
    if (field && field == desktopDebugCondition) {
        field.pending = false;
        if (applied) {
            var closed = _root.clearDesktopDebugCondition();
        } else {
            field.problem = "Value rejected. Check its type and the current stop.";
            var painted = _root.paintDesktopDebugCondition(field);
        }
    }
};
