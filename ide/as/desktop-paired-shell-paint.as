// Copyright (c) 2026 bhgv
// EN: Paint the terminal viewport locally and submit only completed lines to DisVM.
// RU: Рисовать терминал локально и передавать в DisVM только готовые строки.


// EN: Publish the borrowed terminal overlay as one partial desktop update.
// RU: Опубликовать наложение терминала отдельным обновлением стола.
presentDesktopShell = function(terminal) {
    desktopPresentation = desktopPresentation + 1;
    var shown = hostInput.publishFrame(desktopPresentation, true, terminal.slot, terminal.pane.shellBody);
};


// EN: Draw the vertical scrollbar against the field's actual wrapped row range.
// RU: Нарисовать вертикальную полосу по реальному диапазону перенесённых строк.
paintDesktopShellBar = function(terminal) {
    var overlay = terminal.pane.shellBody;
    var field = overlay.text;
    var rows = Math.max(1, field.bottomScroll - field.scroll + 1);
    var range = field.maxscroll - 1;
    var geometry = _root.desktopScrollbarGeometry(field._height, range + rows, rows,
        (field.scroll - 1) / Math.max(1, range));
    var before = terminal.scrollBar;
    var changed = true;
    if (before) {
        changed = Math.abs(before[0] - geometry[0]) + Math.abs(before[1] - geometry[1]) +
            Math.abs(before[2] - geometry[2]) + Math.abs(overlay.barHeight - field._height);
    }
    terminal.pageRows = rows;
    if (changed) {
        terminal.scrollBar = geometry;
        overlay.barHeight = field._height;
        var cleared = overlay.scrollBar.clear();
        var painted = _root.paintDesktopScrollbar(overlay.scrollBar, field._width, 0, field._height, true, geometry);
    }
};


// EN: Keep the pane background and live text as sibling layers. Set the
// field's scroll after assigning text so native wrap determines the final row.
// RU: Хранить фон и текст окна на соседних слоях. Задать прокрутку после текста,
// чтобы последнюю строку определяли действительные переносы.
paintDesktopShell = function(terminal, publish) {
    var pane = terminal.pane;
    var view = terminal.frame;
    if (!!pane.body * !!view * !terminal.closed) {
        var body = pane.body;
        var width = Math.max(1, body._width - 10);
        var height = body._height;
        var overlay = pane.shellBody;
        if (overlay) {
            if (Math.abs(width - overlay.text._width) + Math.abs(height - overlay.bodyHeight) +
                Math.abs(body._x - overlay._x) + Math.abs(body._y - overlay._y)) {
                var removed = overlay.removeMovieClip();
                overlay = false;
            }
        }
        if (!overlay) {
            overlay = pane.createEmptyMovieClip("shellBody", 6);
            overlay._x = body._x;
            overlay._y = body._y;
            overlay.bodyHeight = height;
            overlay.barHeight = 0;
            var filled = _root.paintDesktopSVGRect(overlay, 0, 0, body._width, body._height, 15922161);
            var field = overlay.createTextField("text", 1, 0, 0, width, height);
            var bar = overlay.createEmptyMovieClip("scrollBar", 2);
            var input = overlay.createTextField("input", 3, 0, Math.max(0, height - 18), width, 18);
            var style = body.getNewTextFormat();
            var styled = field.setNewTextFormat(style);
            var entryStyle = input.setNewTextFormat(style);
            field.multiline = true;
            field.wordWrap = true;
            body.text = "";
        }
        var field = overlay.text;
        var input = overlay.input;
        var running = !!(view[3] + 1);
        var transcriptHeight = Math.max(1, height - 18 * running);
        var newGeometry = Math.abs(transcriptHeight - field._height);
        if (newGeometry) {
            field._height = transcriptHeight;
        }
        var newTranscript = Math.abs(view[1].length - field.text.length) + !!field.text.indexOf(view[1]);
        if (newTranscript) {
            field.text = view[1];
        }
        input._visible = running;
        if (Math.abs(view[6].length - input.text.length) + !!input.text.indexOf(view[6])) {
            input.text = view[6];
        }
        var active = terminal.focused * (view[3] + 1);
        var selection = input.setSelectionPreview((view[2] + 1) * !!active - 1,
            (view[3] + 1) * !!active - 1, 13426431, 2315690);
        if (running) {
            input.hscroll = Math.max(0, (view[3] + 2) * 7 - width);
        }
        if (newTranscript + newGeometry + !terminal.scrollBar + terminal.follow * !terminal.atEnd) {
            field.scroll = terminal.top + terminal.follow * (field.maxscroll - terminal.top);
            terminal.top = field.scroll;
            terminal.atEnd = !(terminal.top - field.maxscroll);
            var drawn = _root.paintDesktopShellBar(terminal);
        }
        if (publish) {
            var shown = _root.presentDesktopShell(terminal);
        }
    }
};


// EN: Follow new input and output, then send committed lines through the pipe.
// RU: Следовать за новым вводом и выводом, готовые строки отправлять в канал.
applyDesktopShellReply = function(terminal, view) {
    terminal.frame = view;
    terminal.follow = true;
    var painted = _root.paintDesktopShell(terminal, true);
    if (!!view[4] + view[5]) {
        var parts = [];
        if (view[4]) {
            parts = [view[4]];
        }
        var sent = _root.queueDesktopEditorExchange(terminal, "e", parts, 0, 0, function(result) {
            if (!terminal.closed * (!!result.status + !!result.value.indexOf("k"))) {
                var shown = _root.desktopEditorError(terminal, "Shell input was refused. Up recalls the command.");
            }
        });
    }
};
