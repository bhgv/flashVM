// Copyright (c) 2026 bhgv
// EN: Lay out source scrollbars beside the worker's logical viewport.
// RU: Разместить полосы прокрутки рядом с логическим видом исходника.


// EN: Reserve space for both tracks once per pane binding.
// RU: Зарезервировать место под обе дорожки один раз при привязке панели.
reserveDesktopSourceScrollbars = function(pane) {
    var body = pane.body;
    if (!!body * !pane._desktopSourceScrollSpace) {
        pane._desktopSourceScrollSpace = true;
        body._height = Math.max(1, body._height - 12);
    }
};


// EN: Update the retained tracks only when their bounds or thumbs change.
// RU: Обновить дорожки только при изменении границ или бегунков.
paintDesktopSourceScrollbars = function(editor) {
    var pane = editor.pane;
    var body = pane.body;
    var view = editor.frame;
    var visible = view[5][7];
    var verticalRange = Math.max(0, view[5][6] - visible);
    var horizontalRange = body.maxhscroll;
    var height = body._height;
    var width = body._width;
    var left = body._x;
    var top = body._y;
    var vertical = _root.desktopScrollbarGeometry(height, view[5][6], visible,
        (view[7] - 1) / Math.max(1, verticalRange));
    var horizontal = _root.desktopScrollbarGeometry(width, width + horizontalRange, width,
        body.hscroll / Math.max(1, horizontalRange));
    editor.sourceVertical = [vertical, verticalRange];
    editor.sourceHorizontal = [horizontal, horizontalRange];
    var clip = pane.sourceScrollbars;
    var shape = [left, top, width, height, vertical[0], vertical[2], horizontal[0], horizontal[2]].join("/");
    var previous = "";
    if (clip) {
        previous = clip.shape;
    }
    if (!clip + (previous.length - shape.length) + !!previous.indexOf(shape)) {
        clip = pane.createEmptyMovieClip("sourceScrollbars", 15);
        clip.shape = shape;
        var drawn = _root.paintDesktopScrollbar(clip, left + width, top, height, true, vertical);
        var drawn = _root.paintDesktopScrollbar(clip, left, top + height, width, false, horizontal);
    }
};


// EN: Scroll the shaped horizontal viewport without changing the model caret.
// RU: Прокрутить разложенный текст по горизонтали без изменения курсора.
scrollDesktopSourceHorizontal = function(editor, pixels) {
    var body = editor.pane.body;
    var next = Math.max(0, Math.min(body.maxhscroll, Math.round(pixels)));
    editor.horizontal = next;
    if (body.hscroll - next) {
        body.hscroll = next;
        var diagnostic = _root.paintDesktopCompilerMark(editor);
        var drawn = _root.paintDesktopSourceScrollbars(editor);
        var shown = _root.presentDesktopEditor(editor.pane);
    }
};
