// Copyright (c) 2026 bhgv
// EN: Apply only the current pane's changed paths and decorations.
// RU: Применять только изменённые контуры и оформление текущей панели.

// EN/RU: Append a bounded plan fragment / Добавить ограниченную часть плана.
collectDesktopSVGPath = function(editor, wanted, offset) {
    var queued = _root.queueDesktopEditorJob(editor, ["path", wanted.id, offset, wanted.part], function(result) {
        if (!editor.closed * !!editor.paths * !(editor.geometry - wanted.generation)) {
            var current = editor.painted[wanted.id];
            if (!!current * !(current.delivery - wanted.delivery)) {
                if (!offset) {
                    current.partCount = result[8];
                    current.target = current.clip;
                    if (result[9]) {
                        var placed = _root.placeDesktopSVGObject(current.clip, result[9]);
                        current.target = current.clip.createEmptyMovieClip("part" + current.part, current.part + 1);
                    }
                }
                if (!result[1].indexOf("path")) {
                    if (!offset) {
                        current.style = result[6];
                        current.matrix = result[7];
                        current.parts = [];
                        var placed = _root.placeDesktopSVGObject(current.target, result[7]);
                        var first = _root.beginDesktopSVGPath(current.target, result[6]);
                    }
                    var copied = current.parts.push(result[3]);
                    var drawn = _root.replayDesktopSVGPath(current, result[3]);
                    if (!result[5]) {
                        var more = _root.collectDesktopSVGPath(editor, wanted, result[4]);
                    } else {
                        var end = current.target.endFill();
                        if (!(current.partCount - 1) * !result[9]) {
                            editor.plans[wanted.id] = [current.style, current.parts, current.matrix];
                        }
                        var shown = _root.finishDesktopSVGPart(editor, current);
                    }
                }
                if (!result[1].indexOf("image")) {
                    var image = _root.receiveDesktopSVGImage(editor, current, result, offset);
                }
            }
        }
    });
};


// EN: Finish a displayed leaf, then read the next leaf or publish the owning clip.
// RU: Завершить компонент и запросить следующий либо опубликовать клип экземпляра.
finishDesktopSVGPart = function(editor, state) {
    if (Math.max(0, state.partCount - state.part - 1)) {
        state.part = state.part + 1;
        var more = _root.collectDesktopSVGPath(editor, state, 0);
    } else {
        state.ready = true;
        var shown = _root.finishDesktopSVGFrame(editor);
    }
};


// EN: Publish a complete pane after all currently visible path clips are ready.
// RU: Показать панель после готовности всех видимых контуров.
finishDesktopSVGFrame = function(editor) {
    var ids = editor.pathIds;
    var at = 0;
    while (Math.max(0, ids.length - at) * editor.painted[ids[at]].ready) {
        at = at + 1;
    }
    if (!(at - ids.length) * !!editor.frame) {
        // EN/RU: Retire completed previews once their paths are visible / Снять предпросмотр после показа контуров.
        var left = [];
        var count = 0;
        while (Math.max(0, editor.inkPreview.length - count)) {
            var ink = editor.inkPreview[count];
            if (ink.committed) {
                var removed = ink.clip.removeMovieClip();
            } else {
                var kept = left.push(ink);
            }
            count = count + 1;
        }
        editor.inkPreview = left;
        var paper = editor.paper;
        if (!paper._svgWhite) {
            var backdrop = _root.paintDesktopSVGRect(paper, 0, 0,
                1000 * editor.scale, 600 * editor.scale, 16777215);
            paper._svgWhite = true;
        }
        var draft = _root.paintDesktopSVGDraft(editor);
        var camera = editor.frame[4].join("|");
        if (draft + editor.projectionDirty + !!camera.indexOf(editor.cameraKey) +
            Math.abs(camera.length - editor.cameraKey.length)) {
            var project = _root.projectDesktopSVG(editor);
            editor.projectionDirty = false;
            editor.cameraKey = camera;
        }
        var drawn = _root.presentDesktopEditor(editor.pane);
        if (editor.sceneTesting * editor.scenePlaying * editor.frame[9][7]) {
            var stopped = _root.stopDesktopSVGPlayback(editor);
            var painted = _root.paintDesktopSVGScenePanel(editor);
        }
        var preview = _root.scheduleDesktopSVGPlayback(editor);
    }
};


// EN: Consume a checked worker reply and display only the current pane.
// RU: Принять проверенный ответ потока и обновить только текущую панель.
applyDesktopSVG = function(editor, response) {
    if (!response[1].indexOf("copy")) {
        desktopSVGClipboard = response[2];
    }
    if (!response[1].indexOf("svg")) {
        editor.frame = response;
        if (editor.paths) {
            var view = _root.paintDesktopSVGPane(editor);
        }
    }
};


// EN: Update copied tool state and shape identities in the owner's clip tree.
// RU: Обновить инструменты и ID фигур в дереве владельца.
paintDesktopSVGPane = function(editor) {
    var view = editor.frame;
    var style = view[3];
    var pane = editor.pane;
    var key = style.join("|") + "|" + view[4][0] + "|" + (!(style[0] - 6) * !!view[5].length);
    if (!!key.indexOf(editor.palette) + Math.abs(editor.palette.length - key.length)) {
        editor.palette = key;
        var tools = _root.paintDesktopVectorTools(pane, pane._hitWidth, style[0]);
        var palette = _root.paintDesktopVectorPalette(pane, pane._hitWidth, pane._hitHeight, editor.gutter,
            "00000000" + _root.desktopEditorWord(style[1]) + _root.desktopEditorWord(style[2]) +
            _root.desktopEditorWord(style[3]), style[0]);
    }
    var ids = view[2];
    var order = ids.join(",");
    var previous = editor.pathIds.join(",");
    if (!!order.indexOf(previous) + Math.abs(order.length - previous.length)) {
        var paths = _root.updateDesktopSVGPaths(editor, ids);
    }
    var names = _root.paintDesktopSVGId(editor);
    var timeline = _root.paintDesktopSVGScenePanel(editor);
    var shown = _root.finishDesktopSVGFrame(editor);
};
