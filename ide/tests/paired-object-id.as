// Copyright (c) 2026 bhgv
// EN: Resolve the reopened object's MovieClip from separately linked ActionScript.
// RU: Найти MovieClip повторно открытого объекта из отдельно собранного ActionScript.

objectIdTerminal = onTerminalEvent; // EN/RU: Production dispatch / штатный обработчик.
objectIdReopened = false;           // EN/RU: Reopen was checked / повторное открытие проверено.


// EN: Wait for two real display objects in the document opened in slot one.
// Quit through the ordinary dispatch only after exact lookup returns their depths.
// RU: Дождаться двух реальных объектов документа, открытого в первом слоте.
// Выйти штатно только после проверки глубин клипов по точным именам.
onTerminalEvent = function() {
    var delay = _root.objectIdTerminal();
    if (!objectIdReopened * desktopReady * !desktopOutgoing) {
        var object = _root.findSVGObject(1, "hero.sprite");
        var other = _root.findSVGObject(1, "reserved");
        var prefix = _root.findSVGObject(1, "hero");
        if (!!object * !!other * !prefix * !(object.getDepth() - 1) * !(other.getDepth() - 2)) {
            objectIdReopened = true;
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            delay = 0;
        }
    }
    return delay;
};
