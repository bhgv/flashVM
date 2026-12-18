// Copyright (c) 2026 bhgv
// EN: Route displayed scene controls to ordered timeline and asset commands.
// RU: Направлять команды показанной панели в очередь таймлайна и ресурсов.


// EN: Resolve one screen point to a button in the editor's visible palette.
// RU: Найти кнопку видимой палитры редактора по экранным координатам.
desktopSVGSceneHit = function(editor, x, y) {
    var code = 0;
    var palette = editor.scenePalette;
    var panel = palette.controls;
    if (!!panel * !!palette._visible) {
        var depth = panel.getChildDepthAtPoint(x, y);
        if (depth) {
            if (panel.getInstanceAtDepth(depth)._desktopIdentity) {
                code = depth;
            }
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
submitDesktopSceneEntry = function(editor, action, value, identity, uncompressed) {
    if (!action.indexOf("import")) {
        var queued = _root.importDesktopSVGImage(editor, value);
    } else {
        if (!action.indexOf("export")) {
            var exported = _root.exportDesktopSVGMovie(editor, value, uncompressed);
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


// EN: Apply a tab, layout or scroll command to the editor's palette without changing its movie.
// RU: Переключить вкладку, вид или прокрутку палитры, сохранив запущенный ролик редактора.
pressDesktopSVGSceneView = function(editor, code) {
    var view = editor.frame[9];
    var handled = false;
    var changed = false;
    if (code >= 1 && code <= 4) {
        handled = true;
        if (editor.sceneTab != code) {
            if (code == 2) {
                var revealed = _root.revealDesktopSVGTimelineFrame(editor, view[0]);
                var frontRow = view[2].length - 1 - view[1];
                editor.timelineLayerTop = Math.max(0, frontRow - editor.scenePalette.timelineGrid[3] + 1);
            }
            editor.sceneTab = code;
            changed = true;
        }
    }
    if (code == desktopSVGSceneLayoutID && editor.sceneTab == 2) {
        editor.timelineGridMode = !editor.timelineGridMode;
        editor.scenePalette.listSelection = "";
        var revealed = _root.revealDesktopSVGTimelineFrame(editor, view[0]);
        var frontRow = view[2].length - 1 - view[1];
        editor.timelineLayerTop = Math.max(0, frontRow - editor.scenePalette.timelineGrid[3] + 1);
        handled = true;
        changed = true;
    }
    if (code == desktopSVGSceneUpID || code == desktopSVGSceneDownID) {
        var delta = 1;
        if (code == desktopSVGSceneUpID) {
            delta = 0 - 1;
        }
        handled = true;
        changed = _root.scrollDesktopSVGSceneList(editor, delta);
    }
    if (changed) {
        var painted = _root.paintDesktopSVGScenePanel(editor);
        var shown = _root.presentDesktopEditor();
    }
    return handled;
};


// EN: Apply a displayed document control to the focused pane.
// RU: Выполнить команду документа по ID показанного элемента активной панели.
pressDesktopSVGSceneDocument = function(editor, code) {
    var view = editor.frame[9];
    if (code != 22) {
        var stopped = _root.stopDesktopSVGPlayback(editor);
    }
    if (code != 62 && code != 87 && code != 89) {
        var ended = _root.stopDesktopSVGTest(editor);
    }
    if (Math.max(0, code - 29) * !Math.max(0, code - 37)) {
        var queued = _root.queueDesktopScene(editor, "layerSelect", code - 30);
    }
    if (editor.sceneTab == 1) {
        var acted = _root.pressDesktopSVGLayerRow(editor, view[2], code);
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
        var paged = _root.pageDesktopSVGTimeline(editor, 2 * !(code - 21) - 1);
    }
    if (!(code - 38) + !(code - 39)) {
        var scrolled = _root.scrollDesktopSVGTimelineLayers(editor, 1 - 2 * !(code - 38));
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
    if (!(code - 86) * !!view[12]) {
        var parent = _root.queueDesktopScene(editor, "symbolExit", 0);
    }
    if (!(code - 29)) {
        editor.onionEnabled = !editor.onionEnabled;
    }
    var handled = _root.pressDesktopSVGObjects(editor, code);
    var cell = _root.desktopSVGTimelineTarget(editor, code);
    if (cell.length) {
        var queued = _root.queueDesktopScene(editor, "cell", cell);
    }
    var library = _root.pressDesktopLibraryControls(editor, code);
    var movie = _root.pressDesktopSVGMovieControl(editor, view, code);
    var shown = _root.paintDesktopSVGPane(editor);
};


// EN: Route a displayed palette control to the view or its document worker.
// RU: Направить команду показанного элемента виду или потоку документа.
pressDesktopSVGScene = function(editor, code) {
    if (!_root.pressDesktopSVGSceneView(editor, code)) {
        var pressed = _root.pressDesktopSVGSceneDocument(editor, code);
    }
};
