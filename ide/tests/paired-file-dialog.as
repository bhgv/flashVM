// Copyright (c) 2026 bhgv
// EN: Drive a property window and the right-shelf file chooser on the paired desktop.
// RU: Проверить окно свойств и файловые команды правой полки в парной IDE.

dialogStock = onTerminalEvent; // Base paired desktop handler / штатный обработчик IDE.
dialogStep = 0; // Test state advanced only after acknowledgements / шаг после подтверждения.
dialogMadeFolder = false; // Native project directory reply / готовность каталога проекта.


// EN: Make a workspace folder for the chooser's directory navigation.
// RU: Создать каталог рабочего пространства для проверки навигации.
asinc function makeDialogTestFolder() {
    return vfs.mkdir("/Copies");
}


// EN: Send the same completed shelf menu action used by the production worker.
// RU: Передать ту же подтверждённую команду полки, что и в штатном потоке меню.
dialogShelf = function(action) {
    var result = [false, 0, desktopMenuOffset, desktopMenuOpen, desktopMenuBody, 1, action, 0];
    var applied = _root.applyDesktopChromeState(4, result);
};


// EN: Deliver a press and release of the chosen button on the displayed modal.
// RU: Нажать и отпустить кнопку показанного окна.
dialogPress = function(panel, id, files) {
    var button = panel.getInstanceAtDepth(id);
    var point = [];
    point.x = 7;
    point.y = 7;
    var mapped = button.localToGlobal(point);
    var route = _root.routeDesktopSVGPropertyPointer;
    if (files) {
        route = _root.routeDesktopFilePointer;
    }
    var down = route(2, 1, 2, point.x, point.y);
    var up = route(2, 1, 3, point.x, point.y);
};


// EN: Return the row button for a byte-for-byte name on the current page.
// RU: Вернуть строку текущей страницы для точного имени.
dialogFindRow = function(rows, name) {
    var index = 0;
    var hit = 0;
    while (!hit * Math.max(0, rows.length - index)) {
        var row = rows[index][0];
        if (!(row.length - name.length) * !row.indexOf(name)) {
            hit = 40 + index;
        }
        index = index + 1;
    }
    return hit;
};


// EN: Exercise visual value editing, directory navigation and saving/reopening.
// RU: Проверить визуальную числовую правку, переход по каталогам и сохранение/открытие.
dialogTestStage = function(editor, step) {
    var handled = false;
    if (!step) {
        var task = _root.makeDialogTestFolder();
        var watched = task.onDone(function(reply) {
            dialogMadeFolder = !reply.status;
        });
        var selected = _root.queueDesktopEditorJob(editor, ["tool", 18], false);
        var selected = _root.queueDesktopEditorJob(editor, ["point", 1, 150, 150, 2, false], false);
        var selected = _root.queueDesktopEditorJob(editor, ["point", 3, 150, 150, 2, false], false);
        handled = true;
    }
    if (!(step - 1) * dialogMadeFolder * !!editor.frame[5].length) {
        var focus = _root.focusDesktopSVG(editor);
        var field = _root.pressDesktopSVGNumericControls(editor, 90);
        var property = desktopFront.getInstanceAtDepth(21);
        var incremented = _root.dialogPress(property, 71, false);
        var applied = _root.dialogPress(property, 73, false);
        handled = true;
    }
    if (!(step - 2) * !editor.objectIdEdit * !(editor.frame[5][0][0] - 101) * !!editor.pane.getInstanceAtDepth(19)) {
        var saved = _root.dialogShelf(27);
        handled = true;
    }
    return handled;
};
