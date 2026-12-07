// Copyright (c) 2026 bhgv
// EN: Paint one ruler axis with ten intervals and whole labels.
// RU: Рисовать ось линейки с десятью промежутками и целыми подписями.


// EN: Set a ruler caption in a box that fits the full line and its insets.
// RU: Разместить подпись линейки в поле, вмещающем строку с отступами.
paintDesktopSVGRulerLabel = function(clip, name, depth, text, box, align) {
    var label = clip.createTextField(name, depth, box[0], box[1], box[2], 13);
    var format = label.getNewTextFormat();
    format.size = 7;
    if (Math.max(0, depth - 521)) {
        format.size = Math.max(4, Math.min(7, Math.floor((box[2] - 4) * 5 / (3 * text.length))));
    }
    format.color = 2437954;
    format.align = align;
    var styled = label.setNewTextFormat(format);
    label.text = text;
};


// EN: Paint ticks along the selected axis of layout, relative to zero, in the given ruler strip.
// RU: Нарисовать отметки заданной оси проекции относительно нуля в полосе линейки.
paintDesktopSVGRulerAxis = function(clip, axis, layout, zero, strip) {
    var horizontal = !axis;
    var extent = layout[axis];
    var scale = layout[2];
    var start = layout[3 + axis];
    var spacing = 40 + 10 * horizontal;
    var step = Math.max(1, Math.ceil(spacing / (scale * 10))) * 10;
    var tenth = step / 10;
    var mark = Math.ceil((start - zero) / tenth);
    var position = (mark * tenth + zero - start) * scale;
    var index = 0;
    while (Math.max(0, extent - position)) {
        var pixel = Math.max(0, Math.min(extent - 1, Math.round(position)));
        var major = !(mark % 10);
        var length = 2 + 2 * !(mark % 5) + 3 * major;
        var x = horizontal * pixel - length * axis;
        var y = axis * pixel - length * horizontal;
        var tick = _root.paintDesktopSVGRect(clip, x, y, 1 + (length - 1) * axis,
            1 + (length - 1) * horizontal, 6909803);
        if (major) {
            var drawn = _root.paintDesktopSVGTickNumber(clip, axis, index, mark * tenth, pixel, extent, strip);
            index = index + 1;
        }
        mark = mark + 1;
        position = (mark * tenth + zero - start) * scale;
    }
};


// EN: Label a major tick inside the strip, beside its mark and clear of the viewport.
// RU: Подписать основное деление внутри линейки, рядом со штрихом и вне холста.
paintDesktopSVGTickNumber = function(clip, axis, index, unit, pixel, extent, strip) {
    var text = "" + unit;
    var name = "tick" + axis + "_" + index;
    var depth = 10 + axis * 512 + index;
    if (!axis) {
        var width = Math.ceil(4.2 * text.length) + 4;
        if (!Math.max(0, pixel + 2 + width - extent)) {
            var drawn = _root.paintDesktopSVGRulerLabel(clip, name, depth, text,
                [pixel + 2, 0 - strip, width], "left");
        }
    } else {
        if (!Math.max(0, pixel + 14 - extent)) {
            var drawn = _root.paintDesktopSVGRulerLabel(clip, name, depth, text,
                [0 - strip, pixel + 1, strip], "left");
        }
    }
};
