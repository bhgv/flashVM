// Copyright (c) 2026 bhgv
// EN: Draw paper rulers and non-document guide overlays on the display owner.
// RU: Рисовать линейки и направляющие листа у владельца отображения.


// EN: Return this pane's transient construction settings, creating them once.
// RU: Вернуть настройки разметки панели, создавая их при первом обращении.
desktopSVGRulerState = function(editor) {
    if (!editor.rulers) {
        var state = [];
        state.origin = [0, 0];
        state.vertical = [];
        state.horizontal = [];
        state.snapGuides = false;
        state.snapNodes = false;
        state.setOrigin = false;
        state.originPending = false;
        editor.rulers = state;
    }
    return editor.rulers;
};


// EN: Return viewport pixel extent, scale and document coordinates at its top left.
// RU: Вернуть экранные размеры, масштаб и координаты левого верхнего угла листа.
desktopSVGRulerLayout = function(editor) {
    var scale = editor.scale;
    var camera = editor.frame[4];
    var effective = scale * camera[0] / 100;
    return [editor.drawWidth, editor.drawHeight, effective,
        camera[1] - editor.drawWidth / (2 * effective), camera[2] - editor.drawHeight / (2 * effective)];
};


// EN: Paint one ruler using whole-number ticks relative to its custom zero.
// RU: Нарисовать линейку с целыми отметками относительно заданного нуля.
paintDesktopSVGRulerAxis = function(clip, axis, extent, scale, start, zero) {
    var horizontal = !axis;
    var step = Math.max(1, Math.ceil(28 / (scale * 10))) * 10;
    var unit = Math.ceil((start - zero) / step) * step;
    var position = (unit + zero - start) * scale;
    var index = 0;
    while (Math.max(0, extent - position)) {
        var x = horizontal * position - 11 * axis;
        var y = axis * position - 11 * horizontal;
        var tick = _root.paintDesktopSVGRect(clip, x, y, 1 + 4 * axis, 1 + 4 * horizontal, 6909803);
        var caption = clip.createTextField("tick" + axis + "_" + index, 10 + axis * 512 + index,
            x + 2 * horizontal, y - 1, 27, 11);
        var format = caption.getNewTextFormat();
        format.size = 7;
        format.color = 3224633;
        var styled = caption.setNewTextFormat(format);
        caption.text = "" + unit;
        index = index + 1;
        unit = unit + step;
        position = (unit + zero - start) * scale;
    }
};


// EN: Limit construction lines to the displayed paper and avoid rebuilding on unchanged frames.
// RU: Ограничить разметку видимым листом и не перестраивать при неизменном кадре.
paintDesktopSVGRulers = function(editor) {
    var pane = editor.pane;
    var state = _root.desktopSVGRulerState(editor);
    var layout = _root.desktopSVGRulerLayout(editor);
    var key = layout.join("|") + "|" + state.origin.join("|") + "|" + state.vertical.join(",") +
        "|" + state.horizontal.join(",") + "|" + state.setOrigin + "|" + !!editor.sceneTesting;
    var old = pane.getInstanceAtDepth(17);
    var previous = "";
    if (old) {
        previous = old.key;
    }
    if (!!key.indexOf(previous) + Math.abs(key.length - previous.length)) {
        var clip = pane.createEmptyMovieClip("rulers", 17);
        clip.key = key;
        clip._x = editor.paper._x;
        clip._y = editor.paper._y;
        if (!editor.sceneTesting) {
            var width = layout[0];
            var height = layout[1];
            var scale = layout[2];
            var top = _root.paintDesktopSVGRect(clip, 0, 0 - 13, width, 11, 14213342);
            var left = _root.paintDesktopSVGRect(clip, 0 - 13, 0, 11, height, 14213342);
            var corner = _root.paintDesktopSVGRect(clip, 0 - 13, 0 - 13, 11, 11, 12765126 - 3576421 * state.setOrigin);
            var zero = clip.createTextField("zero", 1, 0 - 13, 0 - 15, 13, 14);
            zero.text = "0";
            var ticks = _root.paintDesktopSVGRulerAxis(clip, 0, width, scale, layout[3], state.origin[0]);
            var ticks = _root.paintDesktopSVGRulerAxis(clip, 1, height, scale, layout[4], state.origin[1]);
            var marks = _root.paintDesktopSVGConstruction(clip, state, layout);
        }
    }
};


// EN: Draw the zero marker and guidelines clipped to the page projection.
// RU: Нарисовать ноль и направляющие в пределах проекции листа.
paintDesktopSVGConstruction = function(clip, state, layout) {
    var width = layout[0];
    var height = layout[1];
    var scale = layout[2];
    var zeroX = (state.origin[0] - layout[3]) * scale;
    var zeroY = (state.origin[1] - layout[4]) * scale;
    if (!!(state.origin[0] + state.origin[1]) * !Math.max(0, 0 - zeroX) *
        !Math.max(0, zeroX - width) * !Math.max(0, 0 - zeroY) * !Math.max(0, zeroY - height)) {
        var startX = Math.max(0, zeroX - 4);
        var startY = Math.max(0, zeroY - 4);
        var cross = _root.paintDesktopSVGRect(clip, startX, Math.max(0, Math.min(height - 1, zeroY)),
            Math.min(width, zeroX + 5) - startX, 1, 3452305);
        var cross = _root.paintDesktopSVGRect(clip, Math.max(0, Math.min(width - 1, zeroX)), startY, 1,
            Math.min(height, zeroY + 5) - startY, 3452305);
    }
    var at = 0;
    while (Math.max(0, state.vertical.length - at)) {
        var x = (state.vertical[at] - layout[3]) * scale;
        if (!Math.max(0, 0 - x) * Math.max(0, width - x)) {
            var line = _root.paintDesktopSVGRect(clip, x, 0, 1, height, 3452305);
        }
        at = at + 1;
    }
    at = 0;
    while (Math.max(0, state.horizontal.length - at)) {
        var y = (state.horizontal[at] - layout[4]) * scale;
        if (!Math.max(0, 0 - y) * Math.max(0, height - y)) {
            var line = _root.paintDesktopSVGRect(clip, 0, y, width, 1, 3452305);
        }
        at = at + 1;
    }
};
