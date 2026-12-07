// Copyright (c) 2026 bhgv
// EN: Admit checked frame source into the SVG queue without blocking input.
// RU: Принимать проверенный код кадра в очередь SVG, сохраняя отклик ввода.


// EN: Copy the specified workspace source for the displayed frame. A queued
// Save or export observes the source only after the compiler accepted it.
// RU: Скопировать файл исходника в показанный кадр. Очередь сохранения и
// экспорта увидит код только после подтверждения компилятором.
loadDesktopSVGFrameSource = function(editor, frame, path) {
    if (!editor.sceneScriptTask * !!path) {
        var placeholder = [["view"], false];
        placeholder.fitting = true;
        var queued = editor.queue.push(placeholder);
        editor.sceneNotice = "Checking AS2 for frame " + frame;
        var task = _root.readDesktopSVGFrameSource(path, _root.desktopCompileFrame, _root.desktopFrameHex);
        editor.sceneScriptTask = task;
        var watched = task.onDone(function(reply) {
            editor.sceneScriptTask = false;
            if (!editor.closed) {
                var value = reply.value;
                editor.sceneNotice = "Frame " + frame + " AS2 file or compiler unavailable";
                if (!reply.status * !!value) {
                    if (!value.indexOf("k")) {
                        placeholder[0] = ["putFrameSource", frame, value.substr(1)];
                        editor.sceneNotice = "";
                    } else {
                        editor.sceneNotice = "Frame " + frame + " " + value.substr(1);
                    }
                }
                placeholder.fitting = false;
                var sent = _root.sendDesktopEditorJob(editor);
            }
        });
        var painted = _root.paintDesktopSVGScenePanel(editor);
        var shown = _root.presentDesktopEditor(editor.pane);
    }
};


// EN: Freeze one script in queue order and write it without overwriting a source file.
// RU: Зафиксировать исходник по порядку очереди и записать его в новый файл.
recoverDesktopSVGFrameSource = function(editor, frame, path) {
    if (!editor.sceneScriptTask * !!path) {
        editor.sceneScriptTask = true;
        editor.sceneNotice = "Saving AS2 source";
        var queued = _root.queueDesktopEditorJob(editor, ["readFrameSource", frame], function(reply) {
            if (reply[2]) {
                var task = _root.saveDesktopSVGFrameSource(path, reply[2], _root.desktopFrameBytes);
                editor.sceneScriptTask = task;
                var watched = task.onDone(function(result) {
                    editor.sceneScriptTask = false;
                    if (!editor.closed) {
                        editor.sceneNotice = "Choose an unused path for AS2 source";
                        if (!result.status * !!result.value) {
                            editor.sceneNotice = "AS2 source saved";
                        }
                        var painted = _root.paintDesktopSVGScenePanel(editor);
                        var shown = _root.presentDesktopEditor(editor.pane);
                    }
                });
            } else {
                editor.sceneScriptTask = false;
                editor.sceneNotice = "This frame has no AS2 source";
                var painted = _root.paintDesktopSVGScenePanel(editor);
                var shown = _root.presentDesktopEditor(editor.pane);
            }
        });
        var painted = _root.paintDesktopSVGScenePanel(editor);
        var shown = _root.presentDesktopEditor(editor.pane);
    }
};


// EN: Route Movie tab actions for the current acknowledged frame and selection.
// RU: Направить команды Movie для подтверждённого кадра и выделения.
pressDesktopSVGMovieControl = function(editor, view, code) {
    if (!(code - 60) * !!editor.frame[5].length) {
        var value = "" + Math.max(1, view[8]);
        var field = _root.openDesktopSVGField(editor, 0, "Button target frame", value, "linkFrame", 65);
    }
    if (!(code - 61)) {
        var cleared = _root.queueDesktopScene(editor, "clearFrame", "");
    }
    if (!(code - 62)) {
        var tested = _root.testDesktopSVGMovie(editor);
    }
    if (!(code - 87)) {
        var debugging = _root.testDesktopSVGMovie(editor, 0, true);
    }
    if (!(code - 89)) {
        var output = _root.showDesktopSVGTestOutput(editor);
    }
    if (!(code - 63) * !editor.sceneExport) {
        var field = _root.openDesktopSVGFile(editor, "Export SWF", "export", 0, "scene.swf", true);
    }
    if (!(code - 64) * !editor.sceneScriptTask) {
        var field = _root.openDesktopSVGFile(editor, "Load AS2 for frame " + view[0], "frameFile", view[0], "", false);
    }
    if (!(code - 65)) {
        editor.sceneNotice = "";
        var queued = _root.queueDesktopEditorJob(editor, ["putFrameSource", view[0], ""], false);
    }
    var action = ("," + view[9].join(",") + ",").indexOf("," + view[0] + ",") + 1;
    if (!(code - 66) * !!action * !editor.sceneScriptTask) {
        var field = _root.openDesktopSVGFile(editor, "Save AS2 for frame " + view[0], "frameSave", view[0],
            "frame-" + view[0] + ".as2", true);
    }
    if (!(code - 67)) {
        var edited = _root.openDesktopSVGFrameEditor(editor);
    }
    if (!(code - 68) + !(code - 69)) {
        var index = code - 68;
        var titles = ["Frame rate (1–60 FPS)", "Minimum frames (0 for Auto)"];
        var field = _root.openDesktopSVGField(editor, index, titles[index],
            "" + view[11][index], "movieTiming", 16);
    }
};
