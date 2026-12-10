// Copyright (c) 2026 bhgv
// EN: Sample the caret and selection published by a live editor during paced SDL input.
// RU: Измерять каретку и выделение живого редактора при дозированном вводе SDL.

var cadencePresent = _root.presentDesktopEditor; // Production publisher / Штатная публикация.
var cadenceTextVerified = false; // Final typed suffix checked / Проверен конец набранного текста.
var cadenceId = 0; // Latest painted input sequence / Номер последнего показанного ввода.
var cadenceDeadline = getTimer() + 22000; // Fixture deadline / Срок проверки.

var cadenceHistory = 0; // Undo and redo verification stage / Этап проверки Undo и Redo.
var cadenceAlphabet = "abcdefghijklmnopqrstuvwxyz"; // Repeated input / Повторяемый ввод.
var cadenceTyped = cadenceAlphabet + cadenceAlphabet + cadenceAlphabet + cadenceAlphabet.substr(0, 18);


// EN: Encode the input whose caret is in view, even when a batch coalesces several edits.
// RU: Определить номер ввода по каретке вида, даже когда несколько правок объединены.
editorCadenceStep = function(view) {
    var caret = view[5][4];
    var revision = view[6];
    var step = 0;
    if (revision > 0) {
        step = revision;
        if (revision == 96 && caret < 55809) {
            if (caret >= 55745) {
                step = 96 + 55809 - caret;
            } else {
                step = 161 + Math.floor((55509 - caret) / 122);
                if (caret < 47823 && view[5][5] == 47823) {
                    step = 224 + 47823 - caret;
                }
            }
        }
    }
    return step;
};


// EN: Put a tiny test stamp on the same pane before production publishes the new caret.
// RU: Поместить метку проверки в то же окно перед публикацией новой каретки.
presentDesktopEditor = function(pane, geometryChanged) {
    var editor = desktopEditors[desktopEditorActive];
    if (editor && editor.frame && editor.path == "/long.as2" && editor.pane == pane) {
        var view = editor.frame;
        var step = _root.editorCadenceStep(view);
        if (view[6] == 96 && view[5][4] >= 55745) {
            cadenceTextVerified = view[2].indexOf(cadenceTyped) >= 0;
        }
        var stamp = pane.editorCadenceStamp;
        var color = 0;
        if (!stamp || (view[6] == 0 && view[5][4] == 55713 && pane.editorCadenceColor == 241)) {
            color = 241;
            if (view[5][4] == 55713) {
                color = 242;
            }
        }
        if (step > cadenceId && step <= 240) {
            cadenceId = step;
            color = step;
        }
        if (color) {
            pane.editorCadenceColor = color;
            if (!stamp) {
                stamp = pane.createEmptyMovieClip("editorCadenceStamp", pane.getNextHighestDepth());
            }
            var cleared = stamp.clear();
            var fill = stamp.beginFill(15859712 + color);
            var point = stamp.moveTo(6, 6);
            var point = stamp.lineTo(13, 6);
            var point = stamp.lineTo(13, 13);
            var point = stamp.lineTo(6, 13);
            var point = stamp.lineTo(6, 6);
            var finished = stamp.endFill();
        }
    }
    return _root.cadencePresent(pane, geometryChanged);
};


// EN: Check the selection and then undo and redo only the last committed character.
// RU: Проверить выделение, затем отменить и вернуть ровно последний введённый символ.
checkEditorCadenceHistory = function(editor) {
    var view = editor.frame;
    if (cadenceHistory == 0 && cadenceTextVerified && view[6] == 96 &&
        view[5][4] == 47807 && view[5][5] == 47823) {
        cadenceHistory = 1;
    } else {
        if (cadenceHistory == 1) {
            cadenceHistory = 2;
            var undone = _root.queueDesktopEditorJob(editor, ["key", 90, true, false, ""], false);
        } else {
            if (cadenceHistory == 2 && view[6] == 97 && view[5][4] == 55808 &&
                view[2].indexOf(cadenceTyped.substr(0, 95)) >= 0 && view[2].indexOf(cadenceTyped) < 0) {
                cadenceHistory = 3;
                var redone = _root.queueDesktopEditorJob(editor, ["key", 89, true, false, ""], false);
            } else {
                if (cadenceHistory == 3 && view[6] == 98 && view[5][4] == 55809 &&
                    view[2].indexOf(cadenceTyped) >= 0) {
                    cadenceHistory = 4;
                }
            }
        }
    }
};


// EN: Poll after the final SDL frame and close through the regular menu.
// RU: Проверить состояние после последнего кадра SDL и закрыть через штатное меню.
pollEditorCadence = function() {
    var editor = desktopEditors[desktopEditorActive];
    if (cadenceId == 240 && !editor.pending && !editor.queue.length) {
        var checked = _root.checkEditorCadenceHistory(editor);
    }
    if (cadenceHistory == 4 || getTimer() > cadenceDeadline) {
        if (cadenceHistory == 4) {
            trace("PASS paired long source typing, arrow repeats and Shift selection");
        } else {
            trace("FAIL paired long source at step " + cadenceId + ", history " + cadenceHistory);
        }
        var quit = desktopChromeCommands.push([1, 7, ""]);
    } else {
        var next = setTimeout(_root.pollEditorCadence, 100);
    }
};

var cadencePoll = setTimeout(_root.pollEditorCadence, 100); // First poll / Первый опрос.
