// Copyright (c) 2026 bhgv
// EN: Edit one source breakpoint condition in the active debugger reader.
// RU: Редактировать условие точки останова в активном просмотрщике.

desktopDebugCondition = false; // Pending edit in the current debugger source pane.


// EN: Open the input with the last acknowledged condition at that line.
// RU: Открыть поле с последним подтверждённым условием на строке.
openDesktopDebugCondition = function(editor, line) {
    var previous = _root.clearDesktopDebugCondition();
    var points = _root.desktopBreakpointLines(editor.path);
    var expression = points["if" + line] || "";
    if (editor.debugUnit) {
        var list = editor.editor.moviePoints;
        var at = 0;
        while (at < list.length) {
            var point = list[at];
            if (point[0] == editor.debugUnit && point[1] == line && point[2]) {
                expression = point[4] || "";
            }
            at = at + 1;
        }
    }
    var field = _root.makeDesktopEditorModel(expression, 0, expression.length);
    var scalars = _root.setDesktopEditorScalars(field);
    var coordinates = _root.setDesktopEditorCoordinates(field);
    field.navigation = _root.makeDesktopEditorNavigation(field);
    field.editor = editor;
    field.line = line;
    desktopDebugCondition = field;
    var painted = _root.paintDesktopDebugCondition(field);
};


// EN: Edit one captured scalar using the same single-line control as breakpoint conditions.
// RU: Править скаляр снимка в том же однострочном поле, что и условие точки.
openDesktopWatchValue = function(watch, value, pane) {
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
    field.guest = watch.localEditor.sceneMovie;
    field.stop = field.guest.debugStop;
    desktopDebugCondition = field;
    var painted = _root.paintDesktopDebugCondition(field);
};


// EN: Write through the owning guest latch only if the captured stop is still current.
// RU: Передать правку владельцу только для той же остановки.
applyDesktopWatchValue = function(field) {
    var watch = field.valueWatch;
    var guest = watch.localEditor.sceneMovie;
    var member = field.member;
    var parent = member[0];
    if (watch.ready && guest == field.guest && guest.debugStop == field.stop &&
        guest.setWatchValue(field.stop, parent.charAt(0), parent.substr(1) * 1, member[3], field.text)) {
        var refreshed = _root.wakeDesktopSVGDebug(watch.localEditor);
        var done = _root.clearDesktopDebugCondition();
    } else {
        field.problem = "Value rejected. Check its type and the current stop.";
        var painted = _root.paintDesktopDebugCondition(field);
    }
};


// EN: Render the existing single-line input style and two decision buttons.
// RU: Нарисовать штатное однострочное поле и две кнопки подтверждения.
paintDesktopDebugCondition = function(field) {
    var pane = field.editor.pane;
    var width = Math.min(390, pane._hitWidth - 14);
    if (!field.clip) {
        field.clip = pane.createEmptyMovieClip("pointCondition", 28);
        field.clip._x = 7;
        field.clip._y = 51;
    }
    var clip = field.clip;
    var bg = _root.paintDesktopSVGRect(clip, 0, 0, width, 69, 15067108);
    var title = _root.desktopCodeText(clip, "label", 1, 5, 1, width - 10, 20, 2057612);
    title.text = "Breakpoint condition · line " + field.line;
    if (field.valueWatch) {
        title.text = field.problem || ("Edit " + field.member[3] + " · " + field.member[2]);
    }
    var body = _root.desktopCodeText(clip, "body", 2, 5, 22, width - 10, 21, 2057612);
    body.background = true;
    body.backgroundColor = 16777215;
    body.text = field.text;
    field.pane = clip;
    var selection = _root.paintDesktopField(field);
    var apply = _root.paintDesktopSVGSceneButton(clip, 3, "Apply", [width - 125, 45, 59, 21], false);
    var cancel = _root.paintDesktopSVGSceneButton(clip, 4, "Cancel", [width - 64, 45, 59, 21], false);
    var shown = _root.presentDesktopEditor(pane);
};


// EN: Remove the editor overlay and its keyboard focus.
// RU: Удалить поле условия и снять фокус клавиатуры.
clearDesktopDebugCondition = function() {
    var field = desktopDebugCondition;
    if (field) {
        desktopDebugCondition = false;
        var retired = field.clip.removeMovieClip();
        if (!field.editor.closed) {
            var shown = _root.presentDesktopEditor(field.editor.pane);
        }
    }
};


// EN: Send the condition to the source point owner. Empty input sets an ordinary point.
// RU: Передать условие владельцу точки. Пустое поле ставит обычную точку.
applyDesktopDebugCondition = function(field) {
    var editor = field.editor;
    var expression = field.text;
    if (field.valueWatch) {
        var written = _root.applyDesktopWatchValue(field);
    } else {
        if (editor.debugUnit) {
            var queued = _root.putDesktopMoviePoint(editor.editor, editor.debugUnit, field.line, true, false, expression);
        } else {
            var command = "line " + field.line + " " + editor.path;
            if (expression) {
                command = "if " + field.line + " " + editor.path + "\t" + expression;
            }
            var queued = desktopChromeCommands.push([1, 43, command]);
        }
        var closed = _root.clearDesktopDebugCondition();
    }
};


// EN: Handle text on the local field, consuming keys before other editors see them.
// RU: Принять текст локального поля до передачи клавиш другим редакторам.
handleDesktopDebugConditionKey = function(kind, code, phase, text, control) {
    var field = desktopDebugCondition;
    if (field) {
        if (field.editor.closed) {
            var closed = _root.clearDesktopDebugCondition();
        } else {
            var first = Math.min(field.anchor, field.caret);
            var last = Math.max(field.anchor, field.caret);
            if (kind == 4 && text) {
                var changed = _root.replaceDesktopField(field, first, last, text);
            }
            if (kind == 1 && phase) {
                if (code == 13) {
                    var sent = _root.applyDesktopDebugCondition(field);
                }
                if (code == 27) {
                    var closed = _root.clearDesktopDebugCondition();
                }
                if (code == 8 || code == 46) {
                    if (first == last && code == 8) {
                        first = field.step(first, 0 - 1);
                    }
                    if (first == last && code == 46) {
                        last = field.step(last, 1);
                    }
                    var replaced = _root.replaceDesktopField(field, first, last, "");
                }
                if (control && code == 65) {
                    field.anchor = 0;
                    field.caret = field.text.length;
                }
                if (control && code == 86 && desktopEditorClipboard) {
                    var pasted = _root.replaceDesktopField(field, first, last, desktopEditorClipboard);
                }
                if (code == 35 || code == 36 || code == 37 || code == 39) {
                    var navigate = field.navigation;
                    navigate(code, control, desktopEditorShift);
                }
            }
            if (desktopDebugCondition) {
                var painted = _root.paintDesktopDebugCondition(field);
            }
        }
    }
    return !!field;
};


// EN: Consume presses on the two field buttons or close on a click outside.
// RU: Обработать две кнопки поля или закрыть его по нажатию снаружи.
pressDesktopDebugCondition = function(editor, x, y) {
    var field = desktopDebugCondition;
    var handled = false;
    if (field) {
        var hit = field.clip.getChildDepthAtPoint(x, y);
        if (field.editor == editor && hit) {
            handled = true;
            if (hit == 3) {
                var sent = _root.applyDesktopDebugCondition(field);
            }
            if (hit == 4) {
                var closed = _root.clearDesktopDebugCondition();
            }
        } else {
            var closed = _root.clearDesktopDebugCondition();
        }
    }
    return handled;
};
