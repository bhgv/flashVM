// Copyright (c) 2026 bhgv
// EN: Keep the workspace's single-line dialog input on the FlashVM owner.
// RU: Хранить ввод однострочного диалога у владельца FlashVM.


// EN: Show the local Unicode selection through the existing dialog TextField.
// RU: Показать выделение Unicode в существующем TextField диалога.
paintDesktopField = function(field) {
    var body = field.pane.body;
    if (Math.abs(body.text.length - field.text.length) + !!body.text.indexOf(field.text)) {
        body.text = field.text;
    }
    var anchor = field.scalars(field.text, 0, field.anchor);
    var caret = field.scalars(field.text, 0, field.caret);
    body.hscroll = Math.max(0, Math.round(caret * 67 / 10 - body._width + 12));
    var selected = body.setSelectionPreview(anchor, caret, 13426431, 2315690);
};


// EN: Attach validated initial text, or preserve an unsubmitted local draft
// across a repaint caused by another window. No file I/O belongs to the field.
// RU: Подключить начальный текст или сохранить локальный ввод при перерисовке
// из-за другого окна. Поле не выполняет файловый ввод-вывод.
commitDesktopField = function() {
    var pane = desktopFront.getInstanceAtDepth(7).item57;
    var initial = desktopStagedField;
    if (!!pane.body * !!initial) {
        var field = desktopField;
        var ticket = initial[5];
        if (!field + !!(field.fileTicket - ticket) + !ticket * !!field.sent) {
            field = _root.makeDesktopEditorModel(initial[0], initial[1], initial[2]);
            field.fileTicket = ticket;
            field.fileProblem = "";
            var scalars = _root.setDesktopEditorScalars(field);
            var coordinates = _root.setDesktopEditorCoordinates(field);
            field.navigation = _root.makeDesktopEditorNavigation(field);
            desktopField = field;
        }
        field.pane = pane;
        pane.body.multiline = false;
        pane.body.wordWrap = false;
        var shown = _root.paintDesktopField(field);
        if (initial[3]) {
            pane._visible = false;
            var file = _root.bindDesktopWorkspaceFile(initial);
        }
    } else {
        desktopField = false;
        desktopFieldOutgoing = false;
    }
};


// EN: Replace a UTF-16 range atomically, accepting at most 256 Unicode
// scalars and the same printable single-line input as the Dis field.
// RU: Атомарно заменить диапазон UTF-16, принимая до 256 скаляров Unicode
// и те же однострочные символы, что и поле Dis.
replaceDesktopField = function(field, first, last, text) {
    var candidate = field.text.substring(0, first) + text + field.text.substr(last);
    var valid = !Math.max(0, field.scalars(candidate, 0, candidate.length) - 256);
    var at = 0;
    while (valid * Math.max(0, text.length - at)) {
        var code = text.charCodeAt(at);
        var line = ",0,9,10,11,12,13,133,8232,8233,";
        valid = !(line.indexOf("," + code + ",") + 1) * !field.low(code);
        if (field.high(code)) {
            valid = valid * !!Math.max(0, text.length - at - 1) * field.low(text.charCodeAt(at + 1));
            at = at + 1;
        }
        at = at + 1;
    }
    if (valid) {
        field.text = candidate;
        var moved = field.move(first + text.length, false);
    }
    return valid;
};


// EN: Consume admitted native text and navigation locally. Enter and Escape
// each enqueue one control record, preserving order with workspace commands.
// RU: Обработать текст и навигацию локально. Enter и Escape ставят по одной
// управляющей записи с сохранением порядка команд рабочего пространства.
handleDesktopFieldKey = function(kind, code, phase, text, control) {
    var field = desktopField;
    var changed = false;
    if (!field.pending) {
        var first = Math.min(field.caret, field.anchor);
        var last = Math.max(field.caret, field.anchor);
        if (!(kind - 4) * !!text) {
            changed = _root.replaceDesktopField(field, first, last, text);
        } else {
            if (!(code - 16)) {
                desktopEditorShift = !!phase;
            }
            if (phase * (!(code - 13) + !(code - 27))) {
                field.pending = true;
                desktopEditorInputHeld = true;
                desktopFieldOutgoing = [field, !(code - 13)];
            } else {
                if (phase * (!(code - 8) + !(code - 46))) {
                    if (!(first - last)) {
                        if (!(code - 8)) {
                            first = field.step(first, 0 - 1);
                        } else {
                            last = field.step(last, 1);
                        }
                    }
                    changed = _root.replaceDesktopField(field, first, last, "");
                }
                if (phase * control * !(code - 65)) {
                    field.anchor = 0;
                    field.caret = field.text.length;
                    changed = true;
                }
                if (phase * control * (!(code - 67) + !(code - 88)) * (last - first)) {
                    desktopEditorClipboard = field.text.substring(first, last);
                    if (!(code - 88)) {
                        changed = _root.replaceDesktopField(field, first, last, "");
                    }
                }
                if (phase * control * !(code - 86) * !!desktopEditorClipboard) {
                    changed = _root.replaceDesktopField(field, first, last, desktopEditorClipboard);
                }
                if (phase * (!(code - 35) + !(code - 36) + !(code - 37) + !(code - 39))) {
                    var navigate = field.navigation;
                    navigate(code, control, desktopEditorShift);
                    changed = true;
                }
            }
        }
        if (changed) {
            var painted = _root.paintDesktopField(field);
            var shown = _root.presentDesktopEditor();
        }
    }
    return true;
};


// EN: Encode only the pending final value, using the current layout ticket.
// RU: Закодировать только готовое значение с текущим билетом раскладки.
offerDesktopField = function() {
    var command = desktopFieldOutgoing;
    desktopFieldOutgoing = false;
    if (command[1]) {
        var ticket = desktopFrontTicket;
        if (command[0].fileTicket) {
            ticket = _root.desktopEditorWord(command[0].fileTicket);
        }
        desktopOutgoing = "fvd1:000000010000000100010036" + ticket + "0000000000000000" + command[0].text;
    } else {
        desktopOutgoing = "fvd1:00000004000000000000001b000000010000000000000000";
    }
    command[0].sent = true;
};
