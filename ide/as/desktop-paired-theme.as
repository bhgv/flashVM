// Copyright (c) 2026 bhgv
// EN: Route paired desktop item roles to the original AS chrome recipes.
// RU: Подобрать исходные AS-сценарии оформления для элементов парной IDE.

// EN: Bind the recipe to the clip and copied item dimensions and state.
// RU: Привязать сценарий к клипу, размерам и состоянию элемента.
function paintDesktopTheme() {
    desktopChromeClip = desktopPane;
    chromeWidth = desktopW;
    chromeHeight = desktopH;
    chromeActive = desktopActiveItem * 1;
    chromeSelected = !desktopWire.substr(100, 1).indexOf("3") * 1;
    chromePreviewScale = 1;
    chromePreviewWidth = chromeWidth;
    chromePreviewHeight = chromeHeight;
    chromeMiniature = 0;
    desktopLightLabel = false;
    if (desktopBand) {
        desktopPaint = _root.paintChromeWindowCard();
        desktopPaint = _root.paintChromeWindowHeader();
    }
    if (desktopTab) {
        desktopPaint = _root.paintChromeTabButton();
        desktopLightLabel = !chromeActive;
    }
    if (!(desktopId - 10)) {
        desktopPaint = _root.paintChromeDesktopBackground();
    }
    if (!(desktopId - 11)) {
        desktopPaint = _root.paintChromeRailLeft();
    }
    if (!(desktopId - 12)) {
        desktopPaint = _root.paintChromeRailRight();
    }
    if (!(desktopId - 55) * !desktopBand) {
        desktopPaint = _root.paintChromeToolPalette();
    }
    if (!(desktopId - 57)) {
        desktopPaint = _root.paintChromeInputField();
    }
    if (!(desktopId - 60)) {
        desktopPaint = _root.paintChromeAtlasCard();
    }
    if (!(desktopId - 63)) {
        desktopPaint = _root.paintChromeTopBar();
        desktopLightLabel = true;
    }
    if (!(desktopId - 71)) {
        desktopPaint = _root.paintChromeToolPointer();
    }
    var buttons = "|41|42|43|44|45|46|47|48|49|50|51|52|53|54|56|58|59|64|65|66|67|68|69|70|72|73|74|75|76|77|78|79|80|81|82|83|84|85|86|87|152|153|";
    if (buttons.indexOf("|" + desktopId + "|") + 1) {
        desktopPaint = _root.paintChromeToolScroll();
        desktopLightLabel = !chromeSelected;
    }
    if (!(desktopId - 88)) {
        desktopLightLabel = true;
    }
}
