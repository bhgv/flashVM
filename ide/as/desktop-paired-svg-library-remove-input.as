// Copyright (c) 2026 bhgv
// EN: Route modal library confirmation and its reference pagination.
// RU: Обрабатывать подтверждение удаления и страницы списка ссылок.


// EN: Apply a command from this exact review while the worker is idle.
// RU: Выполнить команду текущего окна проверки при свободном потоке.
pressDesktopLibraryRemoval = function(dialog, command) {
    if (!dialog.pending) {
        if (!(command - 1) + !(command - 2)) {
            var next = dialog.first + dialog.rows * (2 * !(command - 2) - 1);
            if (!Math.max(0, next - dialog.plan[3].length + 1)) {
                dialog.first = Math.max(0, next);
                var shown = _root.paintDesktopLibraryRemoval(dialog, desktopFrontWidth, desktopFrontHeight);
            }
        }
        if (!(command - 3) * !dialog.plan[4]) {
            var committed = _root.confirmDesktopLibraryRemoval(dialog);
        }
        if (!(command - 4)) {
            var closed = _root.closeDesktopLibraryRemoval();
        }
    }
};


// EN: Require matching native press and release for the irreversible UI action.
// RU: Требовать совпадения нативного нажатия и отпускания для удаления.
routeDesktopLibraryRemoval = function(kind, code, phase, x, y) {
    var dialog = desktopLibraryRemoval;
    var handled = false;
    if (dialog) {
        if (!(kind - 2) * !(code - 1)) {
            var button = dialog.pane.buttons.getChildDepthAtPoint(x, y);
            if (!(phase - 2)) {
                dialog.pressed = button;
            }
            if (!(phase - 3)) {
                if (button * !(dialog.pressed - button)) {
                    var pressed = _root.pressDesktopLibraryRemoval(dialog, button);
                }
                dialog.pressed = 0;
            }
        }
        if (!(kind - 3) * !!hostInput.get("wheel")) {
            var scrolled = _root.pressDesktopLibraryRemoval(dialog, 1 + !!Math.max(0, 0 - hostInput.get("wheel")));
        }
        handled = hostInput.accept();
    }
    return handled;
};


// EN: Keep keyboard cancellation and paging in the review window's focus.
// RU: Оставить отмену и листание клавишами в фокусе окна проверки.
handleDesktopLibraryRemovalKey = function(kind, code, phase) {
    if (!(kind - 1) * !!phase) {
        var command = 4 * !(code - 27) + !(code - 33) + 2 * !(code - 34);
        if (command) {
            var handled = _root.pressDesktopLibraryRemoval(desktopLibraryRemoval, command);
        }
    }
    return true;
};
