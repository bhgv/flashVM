// Copyright (c) 2026 bhgv
// EN: Give the vector pane's visible header buttons first claim on primary input.
// RU: Отдать первичный ввод видимым кнопкам заголовка векторной панели.


// EN: Use the picked pane and stage pixel. Return true after setting its control proposal.
// RU: Использовать выбранную панель и пиксель сцены. Вернуть true после подготовки команды.
function routeDesktopVectorControl() {
    var control = false;
    if (!(desktopPointerCode - 1)) {
        var zoom = desktopPointerPane.getInstanceAtDepth(9);
        var reset = desktopPointerPane.getInstanceAtDepth(10);
        if (zoom.hitTest(desktopPointerX, desktopPointerY, false)) {
            desktopPointerOffset = 0 - 21;
            control = true;
        } else {
            if (reset.hitTest(desktopPointerX, desktopPointerY, false)) {
                desktopPointerOffset = 0 - 21;
                if (!(desktopPointerPhase - 1)) {
                    desktopPointerCode = 12;
                }
                control = true;
            }
        }
    }
    return control;
}
