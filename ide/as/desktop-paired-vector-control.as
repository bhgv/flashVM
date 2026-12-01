// Copyright (c) 2026 bhgv
// EN: Give the vector pane's visible controls first claim on primary input.
// RU: Отдать первичный ввод видимым средствам управления векторной панели.


// EN: Use the picked pane and stage pixel. Return true after setting its control proposal.
// RU: Использовать выбранную панель и пиксель сцены. Вернуть true после подготовки команды.
function routeDesktopVectorControl() {
    var control = false;
    if (!(desktopPointerCode - 1)) {
        var tools = desktopPointerPane.getInstanceAtDepth(12);
        var command = tools.getChildDepthAtPoint(desktopPointerX, desktopPointerY);
        var zoom = desktopPointerPane.getInstanceAtDepth(9);
        var reset = desktopPointerPane.getInstanceAtDepth(10);
        if (command) {
            desktopPointerOffset = 0 - command - 1;
            control = true;
        } else {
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
    }
    return control;
}
