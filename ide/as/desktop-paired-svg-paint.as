// Copyright (c) 2026 bhgv
// EN: Replay ready paths into FlashVM MovieClips using their stable identity.
// RU: Воспроизводить готовые контуры в MovieClip FlashVM по устойчивому ID.


// EN: Apply copied width, color and fill to the owner's path MovieClip.
// RU: Установить скопированные толщину, цвет и заливку на клипе контура.
beginDesktopSVGPath = function(clip, style) {
    var paint = style[3];
    if (paint) {
        var pen = clip.lineStyle();
        if (style[1]) {
            pen = clip.lineStyle(style[1], paint[0], paint[2]);
        }
        if (style[2]) {
            if (paint[3] + 1) {
                var box = style[4];
                var matrix = [];
                matrix.a = Math.max(1, box[2] - box[0]) * 20 / 32768;
                matrix.b = 0;
                matrix.c = 0;
                matrix.d = 1;
                matrix.tx = (box[0] + box[2]) / 2;
                matrix.ty = (box[1] + box[3]) / 2;
                var filled = clip.beginGradientFill("linear", [style[0], paint[3]], [paint[1], paint[1]], [0, 255], matrix);
            } else {
                var filled = clip.beginFill(style[0], paint[1]);
            }
        }
    } else {
        if (style[2]) {
            var noStroke = clip.lineStyle();
            var filled = clip.beginFill(style[0]);
        } else {
            var stroke = clip.lineStyle(style[1], style[0], 100);
        }
    }
};


// EN: Append a bounded plan fragment and preserve its last contour origin.
// RU: Добавить часть плана и сохранить начало последнего контура.
replayDesktopSVGPath = function(path, source) {
    var clip = path.clip;
    if (path.target) {
        clip = path.target;
    }
    var words = source.split(",");
    var at = 0;
    while (Math.max(0, words.length - at)) {
        var verb = words[at] * 1;
        var x = words[at + 1] * 1;
        var y = words[at + 2] * 1;
        if (!verb) {
            path.x = x;
            path.y = y;
            var moved = clip.moveTo(x, y);
        } else {
            if (!(verb - 4)) {
                var closed = clip.lineTo(path.x, path.y);
            } else {
                if (!(verb - 2)) {
                    var curved = clip.curveTo(words[at + 3] * 1, words[at + 4] * 1, x, y);
                    at = at + 2;
                } else {
                    if (!(verb - 3)) {
                        var cubic = clip.cubicCurveTo(words[at + 3] * 1, words[at + 4] * 1,
                            words[at + 5] * 1, words[at + 6] * 1, x, y);
                        at = at + 4;
                    } else {
                        var line = clip.lineTo(x, y);
                    }
                }
            }
        }
        at = at + 3;
    }
};

// EN: Rebind an already delivered path using the same ordered native commands.
// RU: Перепривязать доставленный контур теми же нативными командами по порядку.
reuseDesktopSVGPath = function(path, plan) {
    var placed = _root.placeDesktopSVGObject(path.clip, plan[2]);
    var started = _root.beginDesktopSVGPath(path.clip, plan[0]);
    var parts = plan[1];
    var at = 0;
    while (Math.max(0, parts.length - at)) {
        var drawn = _root.replayDesktopSVGPath(path, parts[at]);
        at = at + 1;
    }
    var closed = path.clip.endFill();
    path.ready = true;
};


// EN: Draw a filled axis-aligned rectangle on a borrowed local clip.
// RU: Нарисовать прямоугольную заливку на заимствованном клипе.
paintDesktopSVGRect = function(clip, x, y, w, h, color) {
    var paint = clip.beginFill(color);
    paint = clip.moveTo(x, y);
    paint = clip.lineTo(x + w, y);
    paint = clip.lineTo(x + w, y + h);
    paint = clip.lineTo(x, y + h);
    paint = clip.lineTo(x, y);
    paint = clip.endFill();
};


// EN: Set the visible drawing extent. Retain the document scale after the first fit.
// RU: Задать видимую область рисования, сохраняя масштаб после первой подгонки.
resizeDesktopSVGPage = function(editor) {
    var pane = editor.pane;
    var width = pane._hitWidth;
    var height = pane._hitHeight;
    editor.rulerWidth = 27;  // EN/RU: Left ruler in pixels / ширина левой линейки в пикселях.
    editor.rulerHeight = 13; // EN/RU: Top ruler in pixels / высота верхней линейки в пикселях.
    // EN: On narrow panes move the four icon buttons below the four value cells.
    // RU: В узкой панели четыре кнопки располагаются под четырьмя числовыми полями.
    editor.propertyWrap = !!Math.max(0, 4 * (44 + 22) - (width - 2 * editor.gutter - 6));
    editor.paper._x = editor.gutter - 11 + editor.rulerWidth;
    editor.paper._y = 43 + 19 * editor.propertyWrap + editor.rulerHeight;
    editor.drawWidth = Math.max(1, width - editor.paper._x - editor.gutter - 12);
    editor.drawHeight = Math.max(1, height - editor.paper._y - 14);
    if (!editor.scale) {
        editor.scale = Math.max(1 / 1000, Math.min(editor.drawWidth / 1000, editor.drawHeight / 600));
    }
    pane._vectorScale = editor.scale;
    var mask = pane.createEmptyMovieClip("drawingMask", 28);
    mask._x = editor.paper._x;
    mask._y = editor.paper._y;
    var rectangle = _root.paintDesktopSVGRect(mask, 0, 0, editor.drawWidth, editor.drawHeight, 0);
    var clipped = editor.paper.setMask(mask);
};


// EN: Add a viewport and bind its companion without moving the editor window.
// RU: Добавить область просмотра и привязать палитру без перемещения редактора.
bindDesktopSVG = function(editor, pane) {
    var reset = _root.resetDesktopSVGOnion(editor);
    editor.pane = pane;
    editor.paths = false;
    editor.inkPreview = [];
    editor.painted = [];
    editor.palette = "";
    editor.cameraKey = "";
    editor.guideKey = "";
    editor.transformIds = []; // EN/RU: Dragged paths in the current clip tree / контуры жеста в текущем дереве.
    editor.hiddenPath = false;
    editor.nodePreview = false;
    editor.projectionDirty = true;
    if (pane) {
        pane._desktopVector = editor;
        var width = pane._hitWidth;
        var gutter = Math.max(2, Math.min(34, Math.floor(width / 4)));
        editor.gutter = gutter;
        editor.paper = pane.createEmptyMovieClip("drawing", 8);
        var resized = _root.resizeDesktopSVGPage(editor);
        editor.paths = editor.paper.createEmptyMovieClip("paths", 1);
    }
    var palette = _root.bindDesktopScenePalette(editor);
    var drafts = _root.bindDesktopClipWindows(editor, desktopFrontWidth, desktopFrontHeight);
};

// EN: Apply a camera transform to retained artwork under the pane's viewport mask.
// RU: Применить камеру к сохранённым контурам под маской области просмотра.
projectDesktopSVG = function(editor) {
    var view = _root.desktopSVGRulerLayout(editor);
    var paths = editor.paths;
    paths._xscale = view[2] * 100;
    paths._yscale = view[2] * 100;
    paths._x = 0 - view[3] * view[2];
    paths._y = 0 - view[4] * view[2];
};
