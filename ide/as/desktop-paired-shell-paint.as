// Copyright (c) 2026 bhgv
// EN: Update only the terminal's text and submit committed lines off the owner.
// RU: Обновлять только текст терминала и отправлять готовые строки в другом потоке.


// EN: Show a calculated viewport over the pane's retained background. The
// overlay covers the preceding body during a native partial repaint.
// RU: Показать просчитанный текст на сохранённом фоне окна. Наложение закрывает
// прежний текст при частичной перерисовке.
paintDesktopShell = function(terminal, publish) {
    var pane = terminal.pane;
    var view = terminal.frame;
    if (!!pane.body * !!view * !terminal.closed) {
        var overlay = pane.shellBody;
        if (!overlay) {
            var body = pane.body;
            overlay = pane.createEmptyMovieClip("shellBody", 6);
            overlay._x = body._x;
            overlay._y = body._y;
            var filled = overlay.beginFill(15922161);
            var moved = overlay.moveTo(0, 0);
            var edge = overlay.lineTo(body._width, 0);
            var edge = overlay.lineTo(body._width, body._height);
            var edge = overlay.lineTo(0, body._height);
            var edge = overlay.lineTo(0, 0);
            var finished = overlay.endFill();
            var field = overlay.createTextField("text", 1, 0, 0, body._width, body._height);
            var style = body.getNewTextFormat();
            var styled = field.setNewTextFormat(style);
            field.multiline = true;
            field.wordWrap = true;
            body.text = "";
        }
        overlay.text.text = view[1];
        var active = terminal.focused * (view[3] + 1);
        var selection = overlay.text.setSelectionPreview((view[2] + 1) * !!active - 1,
            (view[3] + 1) * !!active - 1, 13426431, 2315690);
        if (publish) {
            desktopPresentation = desktopPresentation + 1;
            var shown = hostInput.publishFrame(desktopPresentation, true, terminal.slot, overlay);
        }
    }
};


// EN: Present a worker publication, then send a completed line through the
// shared asynchronous file/pipe exchange. Terminal input can keep running.
// RU: Показать результат потока и отправить готовую строку через асинхронный
// обмен файлами и каналами. Обработка ввода терминала продолжается.
applyDesktopShellReply = function(terminal, view) {
    terminal.frame = view;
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
