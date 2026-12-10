// Copyright (c) 2026 bhgv
// EN: Sample the caret and selection published by a live editor during paced SDL input.
// RU: Измерять каретку и выделение живого редактора при дозированном вводе SDL.

var cadencePresent = _root.presentDesktopEditor; // Production publisher / Штатная публикация.
var cadenceTextVerified = false; // Final typed suffix checked / Проверен конец набранного текста.
var cadenceId = 0; // Latest painted input sequence / Номер последнего показанного ввода.
var cadenceDeadline = getTimer() + 22000; // Fixture deadline / Срок проверки.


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
            var alphabet = "abcdefghijklmnopqrstuvwxyz";
            var typed = alphabet + alphabet + alphabet + alphabet.substr(0, 18);
            cadenceTextVerified = view[2].indexOf(typed) >= 0;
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


// EN: Check the final anchor and caret after Shift+Left, and close through the regular menu.
// RU: Проверить каретку и опору после Shift+Left и закрыть через штатное меню.
pollEditorCadence = function() {
    var editor = desktopEditors[desktopEditorActive];
    if (cadenceId == 240 && !editor.pending && !editor.queue.length) {
        if (cadenceTextVerified && editor.frame[6] == 96 && editor.frame[5][4] == 47807 && editor.frame[5][5] == 47823) {
            trace("PASS paired long source typing, arrow repeats and Shift selection");
        }
        var quit = desktopChromeCommands.push([1, 7, ""]);
    } else {
        if (getTimer() > cadenceDeadline) {
            trace("FAIL paired long source at step " + cadenceId);
            var quit = desktopChromeCommands.push([1, 7, ""]);
        } else {
            var next = setTimeout(_root.pollEditorCadence, 100);
        }
    }
};

var cadencePoll = setTimeout(_root.pollEditorCadence, 100); // First poll / Первый опрос.
