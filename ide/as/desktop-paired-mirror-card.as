// Copyright (c) 2026 bhgv
// EN: Decorate the card and the optional readable left-shelf caption.
// RU: Нарисовать карточку и при необходимости читаемый заголовок на левой полке.


// EN: Fill the visible target; cap the title inside a complete shelf header.
// RU: Залить видимую область и ограничить подпись целой полосой заголовка.
function paintDesktopMirrorCard() {
    desktopChromeClip = desktopPane;
    chromeWidth = desktopW;
    chromeHeight = desktopH;
    chromeActive = !desktopWire.substr(100, 1).indexOf("1") * 1;
    chromePreviewScale = 1;
    chromePreviewWidth = chromeWidth;
    chromePreviewHeight = chromeHeight;
    chromeMiniature = 0;
    if (desktopShelfMirror) {
        desktopPaint = _root.paintChromeMiniatureCard();
        if (desktopShelfTitle) {
            desktopPaint = _root.paintChromeWindowHeader();
        }
    } else {
        desktopPaint = _root.paintChromeAtlasMiniature();
    }
    if (desktopShelfTitle) {
        if (TextField) {
            desktopMirrorTitle = desktopPane.createTextField("title", 2, 3, 2, desktopW - 6, 16);
            desktopMirrorFormat = desktopMirrorTitle.getNewTextFormat();
            desktopMirrorFormat.size = 9;
            desktopMirrorFormat.color = 16185078;
            desktopMirrorFormatted = desktopMirrorTitle.setNewTextFormat(desktopMirrorFormat);
            desktopMirrorTitle.text = desktopWire.substr(125);
        }
    }
}
