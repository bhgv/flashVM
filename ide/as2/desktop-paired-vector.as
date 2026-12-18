// Copyright (c) 2026 bhgv
// EN: Admit one counted geometry stream in the currently staged scene.
// RU: Принять один поток геометрии с объявленной длиной в собираемом снимке.


// EN: Retain the pane and immutable metadata separately from owner drawing state.
// RU: Удержать панель и неизменяемые метаданные отдельно от состояния отрисовки.
function beginDesktopVector() {
    if (!(!desktopOpen) * !desktopVectorFailed) {
        var ticket = desktopWire.substr(29, 8);
        var slot = desktopWire.substr(37, 8);
        var total = ("0x" + desktopWire.substr(45, 8)) * 1;
        var version = desktopWire.substr(61);
        var key = "|" + slot + "|";
        desktopMirror = ("0x" + slot) * 1;
        var resolved = _root.resolveDesktopMirror();
        if (Math.abs(ticket.indexOf(desktopTicket)) + desktopVectorRemaining + !desktopMirrorSource
            + Math.abs(version.indexOf("00000002")) + desktopVectorSlots.indexOf(key) + 1
            + !total + Math.max(0, 56 - total) + Math.max(0, total - 1230000)) {
            desktopVectorFailed = true;
        } else {
            var job = [];
            job.slot = slot;
            job.index = desktopMirror - 1;
            job.revision = desktopWire.substr(53, 8);
            job.pane = desktopMirrorSource;
            job.width = desktopSourceWidth;
            job.height = desktopSourceHeight;
            job.total = total;
            desktopVectorSlots = desktopVectorSlots + key;
            desktopVectorReceive = job;
            desktopVectorRemaining = total;
            desktopVectorRead = 0;
            desktopVectorChunks = [];
        }
    }
}
