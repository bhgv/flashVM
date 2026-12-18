// Copyright (c) 2026 bhgv
// EN: Paint and hit-test a scrollbar in its owner's local coordinates.
// RU: Рисовать и проверять полосу прокрутки в координатах её владельца.


// EN: Return thumb length, travel and offset for the displayed interval.
// RU: Вернуть длину бегунка, ход и смещение для видимого интервала.
desktopScrollbarGeometry = function(length, total, visible, fraction) {
    var thumb = Math.min(length, Math.max(12, Math.round(length * visible / Math.max(1, total))));
    var travel = length - thumb;
    return [thumb, travel, Math.round(travel * Math.max(0, Math.min(1, fraction)))];
};


// EN: Paint the track and thumb with the palette shared by terminal and drawing.
// RU: Нарисовать дорожку и бегунок в общем стиле терминала и рисунка.
paintDesktopScrollbar = function(clip, x, y, length, vertical, geometry) {
    var thickness = 10;
    var width = length + (thickness - length) * vertical;
    var height = thickness + (length - thickness) * vertical;
    var track = _root.paintDesktopSVGRect(clip, x, y, width, height, 14214375);
    if (geometry[1]) {
        x = x + geometry[2] * !vertical;
        y = y + geometry[2] * vertical;
        width = geometry[0] * !vertical + thickness * vertical;
        height = thickness * !vertical + geometry[0] * vertical;
        var thumb = _root.paintDesktopSVGRect(clip, x + 1, y + 1, width - 2, height - 2, 8822952);
    }
};


// EN: Preserve the grab point inside a thumb; center it after a track press.
// RU: Сохранить точку захвата бегунка; при клике по дорожке центрировать его.
desktopScrollbarGrab = function(point, geometry) {
    var offset = point - geometry[2];
    if (Math.max(0, 0 - offset) + Math.max(0, offset - geometry[0])) {
        offset = geometry[0] / 2;
    }
    return offset;
};


// EN: Convert drag position and grab offset to a clamped position along the track.
// RU: Преобразовать позицию и смещение захвата в долю хода бегунка.
desktopScrollbarFraction = function(point, grab, geometry) {
    return Math.max(0, Math.min(1, (point - grab) / Math.max(1, geometry[1])));
};
