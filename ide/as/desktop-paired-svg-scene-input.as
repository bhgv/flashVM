// Copyright (c) 2026 bhgv
// EN: Route displayed scene controls to ordered timeline and asset commands.
// RU: Направлять команды показанной панели в очередь таймлайна и ресурсов.


// EN: Measure one pointer press against the pane's scene controls.
// RU: Проверить нажатие по элементам сцены панели.
desktopSVGSceneHit = function(editor, x, y) {
    var code = 0;
    var header = editor.pane.getInstanceAtDepth(14);
    if (!!header * header.hitTest(x, y, false)) {
        code = 300;
    }
    var panel = editor.pane.getInstanceAtDepth(15);
    if (!!panel * panel.hitTest(x, y, false)) {
        code = panel.getChildDepthAtPoint(x, y);
        if (!code) {
            code = 301;
        }
    }
    return code;
};


// EN: Queue a scene edit and repaint from the worker's immutable response.
// RU: Поставить правку сцены в очередь и обновить панель по ответу потока.
queueDesktopScene = function(editor, mode, argument) {
    editor.sceneNotice = "";
    var queued = _root.queueDesktopEditorJob(editor, ["scene", mode, argument], false);
};


// EN: Start a file import without allowing Save or another edit to pass its position.
// RU: Начать импорт файла, удержав сохранение и последующие правки за ним в очереди.
importDesktopSVGImage = function(editor, path) {
    if (!editor.sceneImport * !!path) {
        var placeholder = [["scene", "noop", 0], false];
        placeholder.fitting = true;
        var stored = editor.queue.push(placeholder);
        editor.sceneNotice = "Reading image";
        var task = _root.readDesktopSVGImage(path);
        editor.sceneImport = task;
        var watched = task.onDone(function(reply) {
            editor.sceneImport = false;
            if (!editor.closed) {
                if (!reply.status * !!reply.value) {
                    var fields = reply.value.split("|");
                    var image = [];
                    var stored = image.push(fields[0], fields[1] * 1, fields[2] * 1, fields[3]);
                    placeholder[0] = ["scene", "import", "", image];
                    editor.sceneNotice = "";
                } else {
                    editor.sceneNotice = "Could not read PNG, JPEG or GIF.";
                }
                placeholder.fitting = false;
                var sent = _root.sendDesktopEditorJob(editor);
            }
        });
        var painted = _root.paintDesktopSVGScenePanel(editor);
        var shown = _root.presentDesktopEditor(editor.pane);
    }
};


// EN: Finish a copied name/path entry by routing the appropriate action.
// RU: Завершить ввод имени или пути и направить соответствующую команду.
submitDesktopSceneEntry = function(editor, action, value, identity) {
    if (!action.indexOf("import")) {
        var queued = _root.importDesktopSVGImage(editor, value);
    } else {
        if (!action.indexOf("export")) {
            var exported = _root.exportDesktopSVGMovie(editor, value);
        } else {
            if (!action.indexOf("frameFile")) {
                var scripted = _root.loadDesktopSVGFrameSource(editor, identity, value);
            } else {
                if (!action.indexOf("frameSave")) {
                    var recovered = _root.recoverDesktopSVGFrameSource(editor, identity, value);
                } else {
                    var queued = _root.queueDesktopScene(editor, action, value);
                }
            }
        }
    }
};


// EN: Apply one displayed scene control ID to the focused pane.
// RU: Выполнить команду по ID показанного элемента активной панели.
pressDesktopSVGScene = function(editor, code) {
    var view = editor.frame[9];
    if (code - 22) {
        var stopped = _root.stopDesktopSVGPlayback(editor);
    }
    if (!(code - 300)) {
        editor.sceneOpen = !editor.sceneOpen;
        var resized = _root.resizeDesktopSVGPage(editor);
    }
    if (code - 62) {
        var ended = _root.stopDesktopSVGTest(editor);
    }
    if (Math.max(0, 5 - code)) {
        editor.sceneTab = code;
    }
    if (Math.max(0, code - 29) * !Math.max(0, code - 37)) {
        var queued = _root.queueDesktopScene(editor, "layerSelect", code - 30);
    }
    if (!(code - 10)) {
        var field = _root.openDesktopSVGField(editor, 0, "New layer name", "", "layerAdd", 65);
    }
    if (!(code - 11)) {
        var field = _root.openDesktopSVGField(editor, 0, "Layer name", view[2][view[1]][0], "layerName", 65);
    }
    if (!(code - 12)) {
        var queued = _root.queueDesktopScene(editor, "layerVisible", 0);
    }
    if (!(code - 13) + !(code - 14)) {
        var queued = _root.queueDesktopScene(editor, "layerOrder", 1 - 2 * !(code - 14));
    }
    if (!(code - 15)) {
        var queued = _root.queueDesktopScene(editor, "layerRemove", 0);
    }
    if (!(code - 20) + !(code - 21)) {
        editor.timelineOrigin = Math.min(109, Math.max(1, editor.timelineOrigin + 12 * (2 * !(code - 21) - 1)));
    }
    if (!(code - 22)) {
        if (editor.scenePlaying) {
            var stopped = _root.stopDesktopSVGPlayback(editor);
        } else {
            editor.scenePlaying = true;
        }
    }
    if (Math.max(0, code - 22) * !Math.max(0, code - 27)) {
        var mode = ["keyCopy", "keyBlank", "keyRemove", "keyTween", "keyStop"][code - 23];
        var queued = _root.queueDesktopScene(editor, mode, 0);
    }
    if (!(code - 28)) {
        var label = "";
        if (view[10][view[0]]) {
            label = view[10][view[0]];
        }
        var field = _root.openDesktopSVGField(editor, view[0], "Label for frame " + view[0], label, "frameLabel", 65);
    }
    if (Math.max(0, code - 100) * !Math.max(0, code - 220)) {
        var queued = _root.queueDesktopScene(editor, "seek", code - 100);
    }
    var library = view[3];
    var selected = Math.max(0, Math.min(library.length - 1, editor.libraryCursor));
    if (!(code - 50) + !(code - 52)) {
        editor.libraryCursor = Math.max(0, Math.min(library.length - 1, selected + 2 * !(code - 52) - 1));
    }
    if (!(code - 53) * !editor.sceneImport) {
        var field = _root.openDesktopSVGField(editor, 0, "Image path in workspace", "", "import", 1024);
    }
    if (!(code - 54) * !!editor.frame[5].length) {
        var field = _root.openDesktopSVGField(editor, 0, "Symbol name", "", "define", 65);
    }
    if (!(code - 58)) {
        var field = _root.openDesktopSVGField(editor, 0, "Group current layer as symbol", "", "groupDefine", 65);
    }
    if (library.length * Math.max(0, code - 54) * !Math.max(0, code - 57)) {
        var mode = ["place", "update", "assetRemove"][code - 55];
        var queued = _root.queueDesktopScene(editor, mode, library[selected][0]);
    }
    var movie = _root.pressDesktopSVGMovieControl(editor, view, code);
    var shown = _root.paintDesktopSVGPane(editor);
};
