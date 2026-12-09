// Copyright (c) 2026 bhgv
// EN: Outline the atlas viewport over the retained live previews.
// RU: Нарисовать рамку области просмотра поверх живых миниатюр карты.


// EN: Keep the viewport interior transparent so the document previews remain visible.
// RU: Оставить середину рамки прозрачной, чтобы были видны миниатюры документов.
function drawDesktopAtlasViewport() {
    desktopAtlasPlaced = _root.placeDesktopItem();
    if (desktopOwner) {
        desktopPane = desktopOwner.createEmptyMovieClip("item" + desktopId, desktopSeen);
        desktopPane._dragRasterKey = 0 - 4; // EN/RU: Fixed camera outline / неподвижная рамка камеры.
        desktopPane._x = desktopX;
        desktopPane._y = desktopY;
        desktopPane._hitWidth = desktopW;
        desktopPane._hitHeight = desktopH;
        desktopChromeClip = desktopPane;
        chromeWidth = desktopW;
        chromeHeight = desktopH;
        desktopPaint = _root.paintChromeAtlasFrame();
    }
}
