// Copyright (c) 2026 bhgv
// EN: Present the selected debugger's commands in a movable desktop window.
// RU: Показывать команды выбранного отладчика в отдельном перемещаемом окне.

// EN: Open the single per-desktop debugger tool at its saved position.
// RU: Открыть единственный пульт отладчика в сохранённой позиции.
showDesktopDebugRemote = function() {
    var previous = desktopDebugRemote;
    var x = previous.x;
    var y = previous.y;
    if (!previous) {
        x = Math.max(84, desktopFrontWidth - 350);
        y = 28;
    }
    desktopDebugRemote = _root.openDesktopFloatingNote(previous, "Debugger controls", "",
        x, y, false, false, "debugRemote");
};


// EN: Draw two columns of sufficiently large debugger controls in the note pane.
// RU: Нарисовать две колонки кнопок управления в плавающем окне.
paintDesktopDebugRemote = function(pane, width) {
    var captions = "Pause|Continue|Step in|Step over|Step out|Panels|Break|Clear break|Attach Flash|Attach Dis|Detach|Profile|StyxRPC";
    var labels = captions.split("|");
    pane.details._visible = false;
    var cell = Math.floor((width - 16) / 2);
    var at = 0;
    while (at < labels.length) {
        var row = Math.floor(at / 2);
        var column = at - 2 * row;
        var drawn = _root.paintDesktopSVGSceneButton(pane, 40 + at, labels[at],
            [8 + column * cell, 29 + row * 30, cell - 4, 27], false);
        at = at + 1;
    }
};


// EN: Consume a command press while leaving title and close handling to the window.
// RU: Обработать нажатие команды, оставив заголовок и закрытие оконному контроллеру.
pressDesktopDebugRemote = function(note, hit) {
    var commands = "39|40|41|42|54|5|43|44|37|38|45|46|51";
    var actions = commands.split("|");
    var index = hit - 40;
    var handled = note.debugRemote && index >= 0 && index < actions.length;
    if (handled) {
        var sent = _root.dispatchDesktopChromeCommand(1, actions[index] * 1);
    }
    return handled;
};
