// Copyright (c) 2026 bhgv
// EN: Paint one compiler error in its staged source pane.
// RU: Показать ошибку компилятора в подготовленном окне исходника.


// EN: Decode the error for this scene. Color the selected range and place the
// compiler text below the source. Keep all geometry with the pane's MovieClip.
// RU: Прочитать ошибку для текущей сцены. Подсветить выделение и поместить
// текст компилятора под исходником. Геометрия принадлежит MovieClip окна.
function drawDesktopDiagnostic() {
    if (!(!desktopOpen) * !desktopWire.substr(29, 8).indexOf(desktopTicket) * !(!desktopWire.substr(69))) {
        var oldMirror = desktopMirror;
        desktopMirror = ("0x" + desktopWire.substr(37, 8)) * 1;
        var resolved = _root.resolveDesktopMirror();
        desktopMirror = oldMirror;
        var pane = desktopMirrorSource;
        if (pane.body) {
            var first = ("0x" + desktopWire.substr(53, 8)) * 1;
            var last = ("0x" + desktopWire.substr(61, 8)) * 1;
            if (!(first - pane._desktopAnchor) * !(last - pane._desktopCaret)) {
                var selection = pane.body.setSelectionPreview(first, last, 16762827, 10953011);
            }
            var line = ("0x" + desktopWire.substr(45, 8)) * 1;
            var strip = _root.paintDesktopErrorStrip(pane, line, desktopWire.substr(69));
        }
    }
}
