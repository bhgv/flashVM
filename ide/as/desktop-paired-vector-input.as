// Copyright (c) 2026 bhgv
// EN: Route pointer coordinates through the vector pane's displayed camera.
// RU: Передавать координаты указателя через показанную камеру векторной панели.


// EN: Use the committed tool for the wheel and map primary input to the paper.
// RU: Направлять колесо по опубликованному инструменту, основную кнопку — по странице.
function routeDesktopVectorPointer() {
    desktopPointerCameraAt = (("0x" + desktopPointerId) * 1 - 1) * 25;
    desktopPointerCamera = desktopFrontVectorCameras.substr(desktopPointerCameraAt, 25);
    if (!(desktopPointerCode - 1)) {
        desktopVectorPointPlaced = _root.placeDesktopVectorPointer();
        if (!desktopVectorPointerInside) {
            desktopPointerId = "00000000";
        }
    } else {
        desktopWheelCodes = "|4|5|8|9|";
        if ((desktopWheelCodes.indexOf("|" + desktopPointerCode + "|") + 1) * (desktopPointerCamera.substr(24, 1) * 1)) {
            desktopVectorPointPlaced = _root.placeDesktopVectorPointer();
        }
    }
}
