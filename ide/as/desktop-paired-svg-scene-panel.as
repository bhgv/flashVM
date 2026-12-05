// Copyright (c) 2026 bhgv
// EN: Paint the scene controls inside the SVG editor's floating palette.
// RU: Рисовать управление сценой в плавающей палитре SVG-редактора.


// EN: Give each scene command a shared glazed button and its own hit depth.
// RU: Дать каждой команде сцены общее оформление кнопки и свою глубину попадания.
paintDesktopSVGSceneButton = function(panel, id, label, box, active) {
    var width = Math.max(1, Math.floor(box[2]) - 2);
    var button = _root.drawDesktopChromeItem(panel, id, id,
        [Math.floor(box[0]), box[1], width, box[3]], 1, "", active);
    var text = button.createTextField("label", 1, 3, 0, Math.max(1, width - 6), box[3]);
    var format = text.getNewTextFormat();
    format.size = 10;
    format.color = 16185078;
    if (active) {
        format.color = 2107702;
    }
    var styled = text.setNewTextFormat(format);
    text.text = label;
    return button;
};


// EN: Paint an equally spaced row of copied command IDs and labels.
// RU: Нарисовать ряд скопированных ID команд и подписей одинаковой ширины.
paintDesktopSVGSceneRow = function(panel, y, width, ids, labels) {
    var size = width / ids.length;
    var index = 0;
    while (Math.max(0, ids.length - index)) {
        var made = _root.paintDesktopSVGSceneButton(panel, ids[index], labels[index], [index * size, y, size, 19], false);
        index = index + 1;
    }
};


// EN: Lay out cached scene controls using a copied worker projection.
// RU: Разместить кэшированные команды сцены по скопированному виду потока.
paintDesktopSVGScenePanel = function(editor) {
    var palette = editor.scenePalette;
    if (palette) {
        var fitted = _root.fitDesktopScenePalette(editor);
        var view = editor.frame[9];
        var width = palette._hitWidth - 14;
        var signature = editor.sceneTab + "|" + editor.timelineOrigin + "|" + editor.timelineLayerTop +
            "|" + editor.libraryCursor + "|" +
            !!editor.scenePlaying + "|" + !!editor.sceneTesting + "|" + editor.movieFrame + "|" +
            !!editor.frameDraft + "|" + !!editor.onionEnabled + "|" + view.join("|") + "|" + editor.sceneNotice;
        if (!(editor.sceneTab - 5)) {
            var rulers = _root.desktopSVGRulerState(editor);
            signature = signature + "|" + editor.frame[5].join("|") + "|" + rulers.origin.join("|") +
                "|" + rulers.snapGuides + "|" + rulers.snapNodes + "|" + rulers.setOrigin;
        }
        var panel = palette.controls;
        if (!panel + !!signature.indexOf(editor.scenePanelKey) + Math.abs(signature.length - editor.scenePanelKey.length)) {
            editor.scenePanelKey = signature;
            panel = palette.createEmptyMovieClip("controls", 3);
            panel._x = 6;
            panel._y = 27;
            desktopScenePalettesDirty = true;
            if (view) {
                var drawn = _root.paintDesktopSVGSceneControls(editor, panel, width, view);
            } else {
                var loading = panel.createTextField("status", 5, 2, 0, width - 4, 18);
                loading.text = "Reading scene…";
            }
        }
    }
};


// EN: Compose one acknowledged tab and its status in the borrowed palette body.
// RU: Собрать подтверждённую вкладку и её состояние в теле палитры.
paintDesktopSVGSceneControls = function(editor, panel, width, view) {
    var tabs = ["Layers", "Timeline", "Library", "Movie"];
    var count = tabs.length + !!view[12];
    var at = 0;
    while (Math.max(0, tabs.length - at)) {
        var tab = _root.paintDesktopSVGSceneButton(panel, at + 1, tabs[at],
            [width * at / count, 0, width / count, 19], !(editor.sceneTab - at - 1));
        at = at + 1;
    }
    if (view[12]) {
        var back = _root.paintDesktopSVGSceneButton(panel, 86, "Back", [width * at / count, 0, width / count, 19], false);
    }
    var painters = [_root.paintDesktopSVGLayers, _root.paintDesktopSVGTimeline,
        _root.paintDesktopSVGLibrary, _root.paintDesktopSVGMovie, _root.paintDesktopSVGObjects];
    var paint = painters[editor.sceneTab - 1];
    var drawn = paint(editor, panel, width, view);
    var timeline = !(editor.sceneTab - 2);
    var label = view[10][view[0]];
    var buttonWidth = Math.min(60, width / 4);
    var grid = editor.scenePalette.timelineGrid;
    var y = 60 + timeline * grid[3] * desktopSVGTimelineRowHeight +
        20 * (!(editor.sceneTab - 4) + !(editor.sceneTab - 3)) + 40 * !(editor.sceneTab - 5);
    var statusX = 2;
    var statusRight = timeline * 2 * buttonWidth;
    if (timeline) {
        var control = _root.paintDesktopSVGSceneButton(panel, 28, "Label",
            [width - buttonWidth, y, buttonWidth, 19], !!label);
        var onion = _root.paintDesktopSVGSceneButton(panel, 29, "Onion",
            [width - 2 * buttonWidth, y, buttonWidth, 19], editor.onionEnabled);
        if (Math.max(0, view[2].length - grid[3])) {
            var up = _root.paintDesktopSVGSceneButton(panel, 38, "↑", [0, y, 18, 19], false);
            var down = _root.paintDesktopSVGSceneButton(panel, 39, "↓", [18, y, 18, 19], false);
            statusX = 38;
        }
        var shapeToggle = _root.paintDesktopSVGSceneButton(panel, 70, "Shape",
            [statusX, y, buttonWidth, 19], false);
        statusX = statusX + buttonWidth;
    }
    if (!(editor.sceneTab - 1)) {
        var lock = "Lock";
        if (view[2][view[1]][5]) {
            lock = "Unlock";
        }
        var control = _root.paintDesktopSVGSceneButton(panel, 71, lock,
            [width - 2 * buttonWidth, y, buttonWidth, 19], view[2][view[1]][5]);
        var control = _root.paintDesktopSVGSceneButton(panel, 72, "Objects",
            [width - buttonWidth, y, buttonWidth, 19], false);
        statusRight = 2 * buttonWidth;
    }
    var notice = panel.createTextField("status", 5, statusX, y,
        Math.max(1, width - statusX - 2 - statusRight), 18);
    notice.text = editor.sceneNotice;
    if (!editor.sceneNotice * timeline * !!label) {
        notice.text = "Frame " + view[0] + " · " + label;
    }
    if (!editor.sceneNotice * timeline * !label) {
        notice.text = "Frame " + view[0];
    }
    if (!editor.sceneNotice * !(editor.sceneTab - 4)) {
        notice.text = _root.desktopSVGMovieStatus(editor, view);
    }
    if (view[5]) {
        notice.text = view[5];
    }
    if (editor.frameDraft) {
        panel._alpha = 55;
    }
};
