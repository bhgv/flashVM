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


// EN: Fit the stage to the full drawing area. Floating controls use its sibling layer.
// RU: Вписать лист в полную область рисования. Палитра находится на соседнем слое.
resizeDesktopSVGPage = function(editor) {
    var pane = editor.pane;
    var width = pane._hitWidth;
    var height = pane._hitHeight;
    var scale = Math.max(1 / 1000, Math.min((width - 2 * editor.gutter - 14) / 1000, (height - 70) / 600));
    pane._vectorScale = scale;
    editor.scale = scale;
    editor.paper._x = (width - 10 - 1000 * scale) / 2;
    editor.paper._y = 56;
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

// EN: For a shifted camera, clip only the on-screen copy to the paper bounds.
// RU: При сдвиге камеры обрезать только экранное представление по краям страницы.
projectDesktopSVG = function(editor) {
    var camera = editor.frame[4];
    var paths = editor.paths;
    var scale = editor.scale;
    var width = 1000 * scale;
    var height = 600 * scale;
    var zoomed = Math.abs(camera[0] - 100) + Math.abs(camera[1] - 500) + Math.abs(camera[2] - 300);
    var old = editor.paper.getInstanceAtDepth(2);
    if (zoomed) {
        paths._visible = true;
        paths._xscale = 100;
        paths._yscale = 100;
        var display = scale * camera[0] / 100;
        var pixels = paths.snapshotBitmap(Math.max(1, Math.floor(width)), Math.max(1, Math.floor(height)),
            display, display, width / 2 - camera[1] * display, height / 2 - camera[2] * display, true);
        paths._visible = false;
        if (pixels) {
            // EN: A removable clip owns the static texture through camera reset.
            // RU: Съёмный клип удерживает статический растр до сброса камеры.
            if (!old) {
                old = editor.paper.createEmptyMovieClip("cameraProjection", 2);
            }
            var attached = old.attachBitmap(pixels, 1, "never", false);
        }
    } else {
        if (old) {
            var removed = old.removeMovieClip();
        }
        paths._xscale = scale * 100;
        paths._yscale = scale * 100;
        paths._visible = true;
    }
};
