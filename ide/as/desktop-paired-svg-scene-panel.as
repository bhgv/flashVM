// Copyright (c) 2026 bhgv
// EN: Paint the SVG scene controls and lay out the stage above the open panel.
// RU: Рисовать управление сценой SVG и размещать лист над открытой панелью.


// EN: Refit the borrowed pane without replacing its native path tree.
// RU: Вписать лист в панель, сохранив нативное дерево контуров.
resizeDesktopSVGPage = function(editor) {
    var pane = editor.pane;
    var width = pane._hitWidth;
    var height = pane._hitHeight - 80 * !!editor.sceneOpen;
    var scale = Math.max(1 / 1000, Math.min((width - 2 * editor.gutter - 4) / 1000, (height - 32) / 600));
    pane._vectorScale = scale;
    editor.scale = scale;
    var paper = editor.paper;
    paper._x = (width - 1000 * scale) / 2;
    paper._y = 28;
    paper._svgWhite = false;
    var cleared = paper.clear();
    editor.guideKey = "";
    editor.projectionDirty = true;
};


// EN: Create one owned button with the given bounds and scene command depth.
// RU: Создать кнопку с указанной геометрией и глубиной команды сцены.
paintDesktopSVGSceneButton = function(panel, id, label, box, active) {
    var clip = panel.createEmptyMovieClip("control" + id, id);
    clip._x = box[0];
    clip._y = box[1];
    var color = 14739684;
    if (active) {
        color = 11457778;
    }
    var background = _root.paintDesktopSVGRect(clip, 0, 0, Math.max(1, box[2] - 1), box[3] - 1, color);
    if (label) {
        var text = clip.createTextField("label", 1, 2, 0, Math.max(1, box[2] - 3), box[3]);
        var format = text.getNewTextFormat();
        format.size = 10;
        format.color = 2107702;
        var styled = text.setNewTextFormat(format);
        text.text = label;
    }
};


// EN: Paint an equally spaced row of copied command IDs and labels.
// RU: Нарисовать ряд скопированных ID команд и подписей одинаковой ширины.
paintDesktopSVGSceneRow = function(panel, y, width, ids, labels) {
    var size = width / ids.length;
    var index = 0;
    while (Math.max(0, ids.length - index)) {
        var made = _root.paintDesktopSVGSceneButton(panel, ids[index], labels[index], [index * size, y, size, 17], false);
        index = index + 1;
    }
};


// EN: Lay out cached scene controls using a copied worker projection.
// RU: Разместить кэшированные команды сцены по скопированному виду потока.
paintDesktopSVGScenePanel = function(editor) {
    var pane = editor.pane;
    var view = editor.frame[9];
    var width = Math.max(1, pane._hitWidth - 2 * editor.gutter - 4);
    var header = pane.getInstanceAtDepth(14);
    if (!header) {
        header = pane.createEmptyMovieClip("sceneToggle", 14);
        header._x = pane._hitWidth - 122;
        header._y = 3;
        var toggle = _root.paintDesktopSVGSceneButton(header, 1, "Scene", [0, 0, 46, 18], false);
    }
    var signature = editor.sceneTab + "|" + editor.timelineOrigin + "|" + editor.libraryCursor + "|" +
        !!editor.scenePlaying + "|" + !!editor.sceneTesting + "|" + editor.movieFrame + "|" +
        view.join("|") + "|" + editor.sceneNotice;
    var panel = pane.getInstanceAtDepth(15);
    if (editor.sceneOpen * (!panel + !!signature.indexOf(editor.scenePanelKey) +
        Math.abs(signature.length - editor.scenePanelKey.length))) {
        editor.scenePanelKey = signature;
        panel = pane.createEmptyMovieClip("scenePanel", 15);
        panel._x = editor.gutter + 2;
        panel._y = pane._hitHeight - 80;
        var shade = _root.paintDesktopSVGRect(panel, 0, 0, width, 78, 15922423);
        var tabs = ["Layers", "Timeline", "Library", "Movie"];
        var at = 0;
        while (Math.max(0, tabs.length - at)) {
            var tab = _root.paintDesktopSVGSceneButton(panel, at + 1, tabs[at],
                [width * at / tabs.length, 0, width / tabs.length, 17], !(editor.sceneTab - at - 1));
            at = at + 1;
        }
        if (!(editor.sceneTab - 1)) {
            var layers = _root.paintDesktopSVGLayers(editor, panel, width, view);
        } else {
            if (!(editor.sceneTab - 2)) {
                var frames = _root.paintDesktopSVGTimeline(editor, panel, width, view);
            } else {
                if (!(editor.sceneTab - 3)) {
                    var library = _root.paintDesktopSVGLibrary(editor, panel, width, view);
                } else {
                    var movie = _root.paintDesktopSVGMovie(editor, panel, width);
                }
            }
        }
        var timeline = !(editor.sceneTab - 2);
        var label = view[10][view[0]];
        var labelWidth = Math.min(60, width / 3);
        if (timeline) {
            var control = _root.paintDesktopSVGSceneButton(panel, 28, "Label",
                [width - labelWidth, 58, labelWidth, 17], !!label);
        }
        var notice = panel.createTextField("status", 5, 2, 58, Math.max(1, width - 4 - timeline * labelWidth), 18);
        notice.text = editor.sceneNotice;
        if (!editor.sceneNotice * timeline * !!label) {
            notice.text = "Frame " + view[0] + " · " + label;
        }
        if (!editor.sceneNotice * !(editor.sceneTab - 4)) {
            notice.text = _root.desktopSVGMovieStatus(editor, view);
        }
        if (view[5]) {
            notice.text = view[5];
        }
    }
    if (!editor.sceneOpen * !!panel) {
        var removed = panel.removeMovieClip();
    }
};
