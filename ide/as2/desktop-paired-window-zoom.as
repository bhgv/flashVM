// Copyright (c) 2026 bhgv
// EN: Admit window-scale events from SDL and publish their local transform.
// RU: Принять изменение масштаба окна из SDL и применить его локально.


// EN: Consume a reserved wheel or pinch step only if a movable SDI title
// owns the point. Document and table commands stay available to their handler.
// RU: Снять предложенный шаг колеса или щипка только над заголовком SDI.
// Остальные команды доступны обработчикам документа и стола.
function takeDesktopWindowZoom(step) {
    desktopPointerX = hostInput.get("x");
    desktopPointerY = hostInput.get("y");
    var picked = _root.pickDesktopPane();
    var handled = false;
    var pane = desktopPointerPane;
    if (!(!pane) * pane._dragRasterKey * !pane._desktopMaximized * !(Math.min(8, pane._dragRasterKey) - pane._dragRasterKey)) {
        var point = [];
        point.x = desktopPointerX;
        point.y = desktopPointerY;
        var transformed = pane.globalToLocal(point);
        if (!(Math.min(0, point.y) - point.y) * Math.max(0, pane._dragRasterHeader - point.y)) {
            var taken = hostInput.accept();
            if (taken) {
                var resized = _root.zoomDesktopWindow(pane, step);
                handled = true;
            }
        }
    }
    return handled;
}
